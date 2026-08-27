# Context Injection Pattern - Usage Guide

## Overview

The plugin now supports **Context Injection** - a senior-level pattern for passing guaranteed-fresh data to widgets during creation, eliminating race conditions and "wait one frame" hacks.

## What Was Added

### 1. UIManagerSubsystem::PushWidgetToLayer
- Added optional `ContextData` parameter
- Automatically injects data into widgets implementing `ISlotDataReceiver`

### 2. UILayoutManagerSubsystem::ApplyPolicyToLayer
- Added optional `ContextData` parameter
- Passes data through to `UIManager->PushWidgetToLayer`
- Layout widgets can implement `ISlotDataReceiver` to receive context

### 3. UILayoutManagerSubsystem::ActivateSlotWithData
- Now supports **re-entry** - calling it on an already-active slot updates the widget's data instead of failing
- Perfect for refreshing UI after transformations or possession changes

## Why This Solves Your Problem

### The Race Condition (Before)
```cpp
// CharacterTransformManager
PC->Possess(NewPawn);                    // Line 116
OnTransformationStarted.Broadcast();     // Line 133

// Your Blueprint responds:
ApplyPolicyToLayer(BlobPolicy, UI.Layer.Game);
  └─ Layout Widget Created
      └─ NativeConstruct fires
          └─ GetOwningPlayerPawn() ❌ MIGHT STILL SEE OLD PAWN!
```

### The Fix (After)
```cpp
// CharacterTransformManager
PC->Possess(NewPawn);
OnTransformationStarted.Broadcast();

// Your Blueprint responds:
APawn* NewPawn = PC->GetPawn(); // Fresh, guaranteed correct
ApplyPolicyToLayer(BlobPolicy, UI.Layer.Game, NewPawn);
  └─ Layout Widget Created
      └─ NativeConstruct fires
      └─ OnSlotActivatedWithData fires ✅ RECEIVES GUARANTEED FRESH PAWN!
```

---

## How To Use

### Step 1: Make Your Layout Widget Implement ISlotDataReceiver

**Blueprint:**
1. Open your layout widget (e.g., `WBP_SlimeBlobLayout`)
2. Class Settings → Interfaces → Add `SlotDataReceiver`
3. Implement Event `OnSlotActivatedWithData`

**C++:**
```cpp
UCLASS()
class UMySlimeBlobLayout : public UUILayoutWidget, public ISlotDataReceiver
{
    GENERATED_BODY()

public:
    virtual void OnSlotActivatedWithData_Implementation(UObject* Data) override;
};

void UMySlimeBlobLayout::OnSlotActivatedWithData_Implementation(UObject* Data)
{
    // Cast to the expected type
    if (ASlimePlayerCharacterBase* NewCharacter = Cast<ASlimePlayerCharacterBase>(Data))
    {
        // NOW you have the guaranteed correct character!
        UpdateHealthBar(NewCharacter);
        UpdateStaminaBar(NewCharacter);
        PlayTransformAnimation(NewCharacter);
    }
}
```

### Step 2: Pass Context When Applying Policy

**Blueprint:**
```
OnTransformationStarted (Event)
  ↓
Get Controlled Pawn (from Player Controller)
  ↓
Apply Policy To Layer
  - Policy: DA_SlimeBlobPolicy
  - Layer Tag: UI.Layer.Game
  - Context Data: ← CONNECT THE PAWN HERE!
  - Activate Auto Slots: True
```

**C++:**
```cpp
void ASlime_PlayerController::OnTransformationStarted()
{
    UUILayoutManagerSubsystem* LayoutManager = GetLocalPlayer()->GetSubsystem<UUILayoutManagerSubsystem>();

    // Get the NEW pawn (guaranteed fresh after Possess)
    APawn* NewPawn = GetPawn();

    // Apply policy WITH context injection
    LayoutManager->ApplyPolicyToLayer(
        BlobPolicy,
        FGameplayTag::RequestGameplayTag("UI.Layer.Game"),
        NewPawn  // ← This is passed to OnSlotActivatedWithData!
    );
}
```

### Step 3: (Optional) Update Slot Widgets Too

For slot widgets (like health bars, opening shot screens, etc.), you can ALSO pass context when activating them:

**Blueprint:**
```
ActivateSlotWithData
  - Slot Tag: UI.Slot.PlayerStats
  - Data: ← Pass the new character here
```

**C++:**
```cpp
// Immediately after applying policy, push fresh data to specific slots
LayoutManager->ActivateSlotWithData(
    FGameplayTag::RequestGameplayTag("UI.Slot.OpeningShot"),
    NewPawn
);
```

This works even if the slot was already auto-activated by the policy, thanks to the re-entry fix!

---

## Important Notes

### ✅ What This Does
- Provides a **deterministic** way to pass fresh data to widgets
- Eliminates the `GetOwningPlayerPawn()` race condition
- Works for **both** layout widgets and slot widgets
- Allows **updating** already-active widgets with new data

### ❌ What This Does NOT Do
- Does NOT make `GetOwningPlayerPawn()` magically work in `NativeConstruct`
- Does NOT fix widgets that don't implement `ISlotDataReceiver`
- Does NOT automatically update all widgets when you transform

### 💡 Best Practice
Move ALL critical initialization OUT of `NativeConstruct` and INTO `OnSlotActivatedWithData`:

```cpp
// ❌ BAD - Unreliable
void NativeConstruct()
{
    Super::NativeConstruct();
    APawn* Pawn = GetOwningPlayerPawn(); // Might be stale!
    SetupUI(Pawn);
}

// ✅ GOOD - Guaranteed fresh
void NativeConstruct()
{
    Super::NativeConstruct();
    // Only basic setup here (no pawn-dependent logic)
}

void OnSlotActivatedWithData_Implementation(UObject* Data)
{
    if (APawn* Pawn = Cast<APawn>(Data))
    {
        SetupUI(Pawn); // Always has the correct pawn!
    }
}
```

---

## Example: Full Character Transformation Flow

**CharacterTransformManager.cpp**
```cpp
bool UCharacterTransformManager::TransformToTemporaryForm(const FTransformationMetadata& Metadata)
{
    // ... spawn and setup new character ...

    PC->Possess(CurrentTemporaryForm);  // Line 116
    OnTransformationStarted.Broadcast(); // Line 133

    return true;
}
```

**YourController.cpp** (or Blueprint)
```cpp
void ASlime_PlayerController::OnCharacterTransformed()
{
    UUILayoutManagerSubsystem* LayoutManager = GetLocalPlayer()->GetSubsystem<UUILayoutManagerSubsystem>();

    // Get the NEW pawn - this is now guaranteed correct
    APawn* NewPawn = GetPawn();

    // Apply the Blob UI layout WITH context
    LayoutManager->ApplyPolicyToLayer(
        BlobUIPolicy,
        FGameplayTag::RequestGameplayTag("UI.Layer.Game"),
        NewPawn,  // ← Context injection!
        true      // Auto-activate slots
    );

    // Optionally: Explicitly update specific slots
    LayoutManager->ActivateSlotWithData(
        FGameplayTag::RequestGameplayTag("UI.Slot.OpeningShot"),
        NewPawn
    );
}
```

**WBP_SlimeBlobLayout.cpp** (your layout widget)
```cpp
void UWBP_SlimeBlobLayout::OnSlotActivatedWithData_Implementation(UObject* Data)
{
    if (ASlimePlayerCharacterBase* BlobCharacter = Cast<ASlimePlayerCharacterBase>(Data))
    {
        // This is GUARANTEED to be the new Blob character!
        PlayBlobIntroAnimation(BlobCharacter);
        UpdateBlobSpecificUI(BlobCharacter);
    }
}
```

---

## Benefits

✅ **No Race Conditions**: Data is passed explicitly, not queried from global state
✅ **No Frame Delays**: Everything happens atomically in the same frame
✅ **Project-Agnostic**: This pattern works for ANY project (vehicle systems, spectator mode, etc.)
✅ **Reusable**: You can update widgets with new data anytime without recreating them
✅ **Type-Safe**: You control what data is passed and how it's cast
✅ **Senior-Level**: Uses dependency injection, not "wait and hope" patterns

---

## Troubleshooting

**Q: My widget still shows old data!**
A: Make sure you're implementing `ISlotDataReceiver` AND moving your initialization logic into `OnSlotActivatedWithData`.

**Q: OnSlotActivatedWithData never fires!**
A: Check that you're passing `ContextData` when calling `ApplyPolicyToLayer` or `ActivateSlotWithData`.

**Q: Can I use this for non-character data?**
A: Yes! Pass ANY UObject* - inventory data, quest data, vehicle data, etc.

**Q: What if my widget doesn't implement ISlotDataReceiver?**
A: The context won't be injected, but the widget will still be created normally.

---

**Last Updated:** 2026-02-02
**Plugin Version:** 1.1.0
**Author:** Job Omondiale / Claude Sonnet 4.5
