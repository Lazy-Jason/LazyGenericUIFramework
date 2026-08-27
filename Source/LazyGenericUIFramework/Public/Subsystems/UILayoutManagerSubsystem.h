// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "GameplayTagContainer.h"
#include "Engine/StreamableManager.h"
#include "UILayoutManagerSubsystem.generated.h"

class UUILayoutWidget;
class UUILayoutPolicy;
class UUIManagerSubsystem;
class UUserWidget;

/**
 * Delegate broadcast when a slot is activated
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSlotActivated, FGameplayTag, SlotTag, UUserWidget*, Widget);

/**
 * Delegate broadcast when a slot is deactivated
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSlotDeactivated, FGameplayTag, SlotTag, UUserWidget*, Widget);

/**
 * Delegate broadcast when a layout policy is successfully applied to a layer
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPolicyApplied, UUILayoutPolicy*, Policy, FGameplayTag, LayerTag);

/**
 * Delegate for async slot activation completion
 */
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnSlotActivatedAsync, FGameplayTag, SlotTag, UUserWidget*, Widget);

/**
 * Local Player Subsystem that manages UI layouts with dynamic slot-based widget injection
 *
 * This system simplifies dynamic UI by using slot tags as the only identifier.
 * No separate feature tags - the slot IS the feature.
 *
 * Key Features:
 * - Policy-driven layout configuration
 * - Slot-based widget activation/deactivation
 * - Per-player layout management
 * - Auto-activation support
 * - Clean lifecycle management
 *
 * Workflow:
 * 1. Apply a layout policy (which creates layout and pushes to layer)
 * 2. Activate slots as needed (creates and shows widgets)
 * 3. Deactivate slots when done (removes and destroys widgets)
 *
 * Example:
 * ```cpp
 * UUILayoutManagerSubsystem* LayoutManager =
 *     GetLocalPlayer()->GetSubsystem<UUILayoutManagerSubsystem>();
 *
 * // Apply policy
 * LayoutManager->ApplyPolicyToLayer(
 *     DefaultPlayerPolicy,
 *     FGameplayTag::RequestGameplayTag("UI.Layer.Game")
 * );
 *
 * // Activate specific slots
 * LayoutManager->ActivateSlot(FGameplayTag::RequestGameplayTag("UI.Slot.Weapon"));
 *
 * // Deactivate when done
 * LayoutManager->DeactivateSlot(FGameplayTag::RequestGameplayTag("UI.Slot.Weapon"));
 * ```
 */
UCLASS()
class LAZYGENERICUIFRAMEWORK_API UUILayoutManagerSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin USubsystem Interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem Interface

	/**
	 * Apply a layout policy and push it to a specific UI layer
	 * This creates the layout widget, pushes it to the specified layer, and optionally activates auto-slots
	 * @param Policy The policy to apply
	 * @param LayerTag The layer to push the layout to (e.g., UI.Layer.Game)
	 * @param ContextData Optional context data to pass to the layout widget (widget must implement ISlotDataReceiver)
	 * @param bActivateAutoSlots Automatically activate slots marked as auto-activate
	 * @return True if successful
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	bool ApplyPolicyToLayer(UUILayoutPolicy* Policy, FGameplayTag LayerTag, UObject* ContextData = nullptr, bool bActivateAutoSlots = true);

	/**
	 * Get the currently active layout policy
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	UUILayoutPolicy* GetActivePolicy() const { return ActivePolicy; }

	/**
	 * Get the currently active layout widget
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	UUILayoutWidget* GetActiveLayout() const { return ActiveLayout; }

	/**
	 * Activate a slot - creates widget and adds to layout
	 * @param SlotTag The slot to activate (e.g., UI.Slot.Weapon)
	 * @return True if widget was created and added successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	bool ActivateSlot(FGameplayTag SlotTag);

	/**
	 * Activate a slot with data - creates widget and passes data via ISlotDataReceiver interface
	 * @param SlotTag The slot to activate
	 * @param Data Optional data to pass to the widget (widget must implement ISlotDataReceiver)
	 * @return True if widget was created and added successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	bool ActivateSlotWithData(FGameplayTag SlotTag, UObject* Data);

	/**
	 * Activate a slot asynchronously - loads widget class async, optionally suspends input during load
	 * Inspired by Lyra's PushStreamedContentToLayer pattern.
	 * @param SlotTag The slot to activate
	 * @param bSuspendInputUntilComplete If true, suspends player input until widget is loaded
	 * @param OnComplete Callback fired when activation completes (or fails)
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	void ActivateSlotAsync(FGameplayTag SlotTag, bool bSuspendInputUntilComplete, FOnSlotActivatedAsync OnComplete);

	/**
	 * Deactivate a slot - removes widget from layout and destroys it
	 * @param SlotTag The slot to deactivate
	 * @return True if widget was removed successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	bool DeactivateSlot(FGameplayTag SlotTag);

	/**
	 * Check if a slot is currently active
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	bool IsSlotActive(FGameplayTag SlotTag) const;

	/**
	 * Get all currently active slot tags
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	TArray<FGameplayTag> GetActiveSlots() const;

	/**
	 * Get the widget instance for a specific slot
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	UUserWidget* GetSlotWidget(FGameplayTag SlotTag) const;

	/**
	 * Clear the current layout and policy
	 * Deactivates all slots and removes the layout from the layer
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	void ClearLayout();

	/**
	 * Preload all widget classes referenced by a policy asynchronously.
	 * Call this as early as possible (e.g. in PossessedBy) so that by the time
	 * ApplyPolicyToLayer runs, all soft class ptrs are already resident and
	 * LoadSynchronous becomes a near-free memory lookup instead of a disk stall.
	 * @param Policy The policy whose assets to preload
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	void PreloadPolicyAssets(UUILayoutPolicy* Policy);

	// Delegates

	/** Called when a slot is activated and its widget is shown */
	UPROPERTY(BlueprintAssignable, Category = "Layout")
	FOnSlotActivated OnSlotActivated;

	/** Called when a slot is deactivated and its widget is hidden */
	UPROPERTY(BlueprintAssignable, Category = "Layout")
	FOnSlotDeactivated OnSlotDeactivated;

	/** Called when a layout policy is successfully applied to a layer */
	UPROPERTY(BlueprintAssignable, Category = "Layout")
	FOnPolicyApplied OnPolicyApplied;

protected:
	/**
	 * Get the UI Manager Subsystem
	 */
	UUIManagerSubsystem* GetUIManager() const;

private:
	/** Currently active layout policy */
	UPROPERTY(Transient)
	TObjectPtr<UUILayoutPolicy> ActivePolicy;

	/** Currently active layout widget */
	UPROPERTY(Transient)
	TObjectPtr<UUILayoutWidget> ActiveLayout;

	/** Map of slot tags to their active widgets */
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UUserWidget>> ActiveSlotWidgets;

	/** The layer tag where the layout is currently pushed */
	FGameplayTag CurrentLayerTag;

	/** Active async loading handles */
	TMap<FGameplayTag, TSharedPtr<FStreamableHandle>> AsyncLoadHandles;

	/** Handle for the preload kick-off from PreloadPolicyAssets */
	TSharedPtr<FStreamableHandle> PolicyPreloadHandle;

	/** Internal implementation that both sync and async activation use */
	bool ActivateSlotInternal(FGameplayTag SlotTag, UObject* Data);
};
