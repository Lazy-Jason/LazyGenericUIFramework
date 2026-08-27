# Lazy Generic UI Framework

A comprehensive, Lyra-inspired UI framework for Unreal Engine 5 featuring layer-based stacking, policy-driven configuration, and an extensible layout system with CommonUI integration.

![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)
![Engine](https://img.shields.io/badge/Unreal%20Engine-5.3+-green.svg)
![License](https://img.shields.io/badge/license-BSD%203--Clause-orange.svg)

> **Full API reference:** [lazyblog.jobomondiale.com/plugin-docs/ui-framework](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/getting-started/installation)

---

## 🎯 Features

### Layer System
- **Layer-based UI stacking** with CommonUI integration
- **Gameplay tag identification** for type-safe layer management
- **Automatic layer registration** and lifecycle management
- **Z-order configuration** for precise layer ordering
- **Input mode management** per layer (Menu, GameAndUI, Game)

### Policy System
- **Data-driven configuration** with no hardcoded UI structure
- **Reusable UI layouts** across game modes and characters
- **Auto-activation support** for default widgets
- **Runtime policy switching** for dynamic UI changes

### Layout System
- **Auto-discovery extension points** - no manual mapping required!
- **Slot-based widget injection** using gameplay tags
- **Dynamic widget activation/deactivation**
- **Widget pooling** via DynamicEntryBoxBase
- **Blueprint-friendly** workflow

### Architecture Benefits
✅ Clean separation of concerns
✅ Project-agnostic design
✅ Maintainable and scalable
✅ Type-safe with gameplay tags
✅ Zero hardcoded UI dependencies
✅ Well-documented codebase

---

## 📦 Installation

### Method 1: Plugin in Your Project
1. Copy `LazyGenericUIFramework` folder to `YourProject/Plugins/`
2. Regenerate project files
3. Build your project

### Method 2: Engine Plugin
1. Copy `LazyGenericUIFramework` folder to `Engine/Plugins/`
2. Restart Unreal Editor
3. Enable the plugin in your project

---

## 🚀 Quick Start

### 1. Enable CommonUI

In your project's `.uproject` file:
```json
"Plugins": [
    {
        "Name": "CommonUI",
        "Enabled": true
    },
    {
        "Name": "LazyGenericUIFramework",
        "Enabled": true
    }
]
```

### 2. Define Gameplay Tags

Create gameplay tags in **Project Settings > Gameplay Tags**:

```
UI.Layer.Game       // Main gameplay HUD
UI.Layer.Menu       // Menus and overlays
UI.Layer.Modal      // Modal dialogs

UI.Slot.HealthBar   // Health display slot
UI.Slot.Weapon      // Weapon UI slot
UI.Slot.Minimap     // Minimap slot
```

### 3. Create Layer Definitions

Create `UILayerDefinition` data assets for each layer:

**DA_GameLayer**:
- LayerTag: `UI.Layer.Game`
- ZOrder: `100`
- InputMode: `GameAndUI`
- bShowMouseCursor: `false`

**DA_MenuLayer**:
- LayerTag: `UI.Layer.Menu`
- ZOrder: `200`
- InputMode: `Menu`
- bShowMouseCursor: `true`

### 4. Configure Layer Settings

In **Project Settings > Plugins > Lazy Generic UI Framework > UI Layer Settings**:
- Add your layer definitions to the `UILayers` array
- Set `DefaultLayerTag` (optional)
- Enable `bAutoSortLayersByZOrder`

### 5. Create Layout Widgets

**WBP_GameLayout** (extends `UILayoutWidget`):
1. Create Canvas Panel (Root)
2. Add `UIExtensionPointWidget` for each slot:
   - Set `SlotTag` to `UI.Slot.HealthBar`
   - Set `SlotTag` to `UI.Slot.Weapon`
   - Set `SlotTag` to `UI.Slot.Minimap`

### 6. Create UI Policy

Create `UILayoutPolicy` data asset **DA_PlayerPolicy**:
- PolicyName: "Default Player HUD"
- LayoutClass: `WBP_GameLayout`
- SlotMappings:
  - `UI.Slot.HealthBar` → `WBP_HealthBar` (Auto-Activate: ✓)
  - `UI.Slot.Weapon` → `WBP_WeaponUI` (Auto-Activate: ✓)
  - `UI.Slot.Minimap` → `WBP_Minimap` (Auto-Activate: ✗)

### 7. Create Game HUD

**WBP_GameHud** (extends `GameHud`):
1. Add Overlay widget named "LayerContainer"
2. Override `GetLayerContainer()` → Return Overlay reference
3. Compile and save

### 8. Apply in Game

**PlayerController or GameMode**:
```cpp
void AMyPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // Get Layout Manager
    ULocalPlayer* LocalPlayer = GetLocalPlayer();
    UUILayoutManagerSubsystem* LayoutManager =
        LocalPlayer->GetSubsystem<UUILayoutManagerSubsystem>();

    // Apply policy
    LayoutManager->ApplyPolicyToLayer(
        PlayerPolicy,
        FGameplayTag::RequestGameplayTag("UI.Layer.Game"),
        true  // Auto-activate slots
    );

    // Manually activate additional slots
    LayoutManager->ActivateSlot(
        FGameplayTag::RequestGameplayTag("UI.Slot.Minimap")
    );
}
```

---

## 📚 Core Components

### UUIUserWidgetBase
Base class for all widgets in the framework. Extends `UCommonActivatableWidget`.

### UUILayerDefinition (Data Asset)
Defines a UI layer's properties:
- LayerTag (gameplay tag)
- ZOrder (display order)
- InputMode (Menu/GameAndUI/Game)
- MouseCaptureMode
- Behavior flags

### UUILayerSettings (Developer Settings)
Project-wide layer configuration accessible in Project Settings.

### UUILayoutPolicy (Data Asset)
Complete UI layout configuration:
- LayoutClass (root layout widget)
- SlotMappings (slot tag → widget class)
- Auto-activation flags

### UUIExtensionPointWidget
Visual placeholder for dynamic widget injection. Place in UMG Designer with a SlotTag.

### UUILayoutWidget
Root layout widget with auto-discovery of extension points.

### UUIManagerSubsystem (GameInstance Subsystem)
Global layer registry and widget management.

### UUILayoutManagerSubsystem (LocalPlayer Subsystem)
Per-player layout policy and slot management.

### UGameHud
Main HUD widget that creates and manages all layer stacks.

---

## 🎨 Example Workflow

### Creating a Character-Specific HUD

**1. Create Layout Widget** (`WBP_SoldierLayout`):
```
Canvas Panel
├─ UIExtensionPointWidget (UI.Slot.Ammo)
├─ UIExtensionPointWidget (UI.Slot.Grenades)
└─ UIExtensionPointWidget (UI.Slot.HealthBar)
```

**2. Create Policy** (`DA_SoldierPolicy`):
- LayoutClass: `WBP_SoldierLayout`
- Slot Mappings:
  - `UI.Slot.Ammo` → `WBP_AmmoCounter` (Auto: ✓)
  - `UI.Slot.Grenades` → `WBP_GrenadeUI` (Auto: ✓)
  - `UI.Slot.HealthBar` → `WBP_HealthBar` (Auto: ✓)

**3. Apply in Code**:
```cpp
void ASoldierCharacter::OnPossessed()
{
    UUILayoutManagerSubsystem* LayoutManager = GetLayoutManager();
    LayoutManager->ApplyPolicyToLayer(SoldierPolicy, UI_Layer_Game);
}
```

### Runtime Slot Management

```cpp
// Activate/deactivate slots dynamically
LayoutManager->ActivateSlot(UI_Slot_NightVision);
LayoutManager->DeactivateSlot(UI_Slot_NightVision);

// Check if slot is active
if (LayoutManager->IsSlotActive(UI_Slot_Weapon))
{
    // Do something
}

// Get widget instance
UUserWidget* Widget = LayoutManager->GetSlotWidget(UI_Slot_HealthBar);
```

---

## 🏗️ Architecture Overview

```
GameInstance
└─ UUIManagerSubsystem (Global layer registry)
    └─ Registered Layers (UI.Layer.*)
        └─ UCommonActivatableWidgetStack (per layer)

LocalPlayer
└─ UUILayoutManagerSubsystem (Per-player layout)
    └─ Active Policy + Layout
        └─ Active Slot Widgets (UI.Slot.*)

GameHud (UGameHud)
└─ Layer Container (Overlay/Canvas)
    ├─ Layer Stack (UI.Layer.Game)
    ├─ Layer Stack (UI.Layer.Menu)
    └─ Layer Stack (UI.Layer.Modal)

Layout Widget (UUILayoutWidget)
└─ Extension Points (auto-discovered)
    ├─ UIExtensionPointWidget (UI.Slot.HealthBar)
    ├─ UIExtensionPointWidget (UI.Slot.Weapon)
    └─ UIExtensionPointWidget (UI.Slot.Minimap)
```

---

## 🔧 Advanced Usage

### Custom Layer Stack Configuration

Override `ConfigureLayerStack` in your GameHud Blueprint:
```cpp
void UMyGameHud::ConfigureLayerStack_Implementation(
    UCommonActivatableWidgetStack* Stack,
    UUILayerDefinition* LayerDefinition)
{
    Super::ConfigureLayerStack_Implementation(Stack, LayerDefinition);

    // Custom configuration
    Stack->SetTransitionDuration(0.5f);
    // ... additional setup
}
```

### Blueprint Events

**UILayoutWidget** provides Blueprint events:
- `OnWidgetAddedToSlot(SlotTag, Widget)`
- `OnWidgetRemovedFromSlot(SlotTag, Widget)`

**UIExtensionPointWidget** provides:
- `OnExtensionWidgetAdded(Widget)`
- `OnExtensionWidgetRemoved(Widget)`

### Subscribing to Events

```cpp
// Subscribe to layers ready
UIManager->OnLayersReady.AddDynamic(this, &AMyClass::OnLayersReady);

// Subscribe to slot activation
LayoutManager->OnSlotActivated.AddDynamic(this, &AMyClass::OnSlotActivated);
```

---

## 📋 Best Practices

1. **Use Gameplay Tags** for all layer and slot identification
2. **Create separate policies** for different game states (gameplay, vehicle, spectator)
3. **Mark common widgets** as auto-activate in policies
4. **Override GetLayerContainer()** in Blueprint, not C++
5. **Test with CommonUI input** to verify layer input modes
6. **Use ZOrder strategically**: 0-99 (background), 100-199 (HUD), 200-299 (menus), 300+ (modals)

---

## 🐛 Troubleshooting

### Layers Not Appearing
- Verify `GetLayerContainer()` is overridden in Blueprint
- Check layer definitions are added to UILayerSettings
- Ensure GameHud widget is added to viewport

### Extension Points Not Found
- Confirm SlotTag is set on UIExtensionPointWidget
- Verify layout widget extends UILayoutWidget
- Check layout is properly constructed before slot activation

### Input Not Working
- Verify InputMode is set correctly in layer definition
- Check bShowMouseCursor setting
- Ensure CommonUI is enabled and configured

---

## 🤝 Contributing

Released under the BSD 3-Clause licence. Issues and pull requests are welcome.

---

## 📄 License

BSD 3-Clause. See [LICENSE](LICENSE).

---

## 📚 Documentation

- [Installation](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/getting-started/installation)
- [Entry points](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/getting-started/entry-points)
- [UUIManagerSubsystem](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/classes/uuimanagersubsystem) — layer stacking and widget push/pop
- [UUILayoutManagerSubsystem](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/classes/uuilayoutmanagersubsystem) — slot activation and policies
- [UUILayerSettings](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/classes/uuilayersettings) — project-wide layer configuration
- [ISlotDataReceiver](https://lazyblog.jobomondiale.com/plugin-docs/ui-framework/interface/islotdatareceiver) — receive data on slot activation

Also in this repository: [QUICKSTART.md](QUICKSTART.md) and
[CONTEXT_INJECTION_GUIDE.md](CONTEXT_INJECTION_GUIDE.md).

---

## 👨‍💻 Author

**Job Omondiale** — gameplay and tools programmer.

- Portfolio: [jobomondiale.com](https://jobomondiale.com)
- Writing: [lazyblog.jobomondiale.com](https://lazyblog.jobomondiale.com)
- GitHub: [@Lazy-Jason](https://github.com/Lazy-Jason)

Built for and shipped in **Slime Slinger**.

---

## 🙏 Credits

Inspired by Epic Games' Lyra UI system architecture.

Built with ❤️ for scalable, maintainable UI development.
