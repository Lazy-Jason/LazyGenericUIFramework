// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "UI/UIUserWidgetBase.h"
#include "GameplayTagContainer.h"
#include "Interfaces/ISlotDataReceiver.h"
#include "UILayoutWidget.generated.h"

class UUIExtensionPointWidget;

/**
 * Base class for UI layout widgets
 *
 * Layouts define the structure of your UI and contain named slots (extension points)
 * where widgets can be dynamically added at runtime.
 *
 * Lyra-Style Auto-Discovery System:
 * Simply add UUIExtensionPointWidget instances directly in UMG Designer!
 * - Each extension point widget has a SlotTag property
 * - Extension points auto-register with this layout on construct
 * - No manual mapping or GetSlotContainer override needed!
 *
 * Context Injection Support:
 * Implements ISlotDataReceiver to receive context data when the layout is created.
 * Override OnSlotActivatedWithData to receive fresh data (e.g., the current pawn after transformation).
 *
 * Usage:
 * 1. Create a Blueprint based on this class
 * 2. Add UUIExtensionPointWidget(s) to your layout in UMG Designer
 * 3. Set each one's SlotTag (e.g., "UI.Slot.Reticle", "UI.Slot.HealthBar")
 * 4. (Optional) Override OnSlotActivatedWithData to receive context data
 * 5. Done! The layout manager will automatically find and use them
 *
 * The extension points are discovered at runtime when they call RegisterExtensionPoint
 * during their NativeConstruct, so there's no tedious manual mapping required!
 *
 * Example Layout:
 * ```
 * Canvas Panel (Root)
 * ├─ UIExtensionPointWidget (SlotTag = "UI.Slot.HealthBar")
 * ├─ UIExtensionPointWidget (SlotTag = "UI.Slot.Reticle")
 * └─ UIExtensionPointWidget (SlotTag = "UI.Slot.Minimap")
 * ```
 *
 * Runtime Usage:
 * ```cpp
 * // Add widgets to slots
 * Layout->AddWidgetToSlot(
 *     FGameplayTag::RequestGameplayTag("UI.Slot.HealthBar"),
 *     HealthBarWidget
 * );
 *
 * // Or use the layout manager with context injection
 * LayoutManager->ApplyPolicyToLayer(Policy, LayerTag, ContextData);
 * ```
 */
UCLASS(Abstract, Blueprintable)
class LAZYGENERICUIFRAMEWORK_API UUILayoutWidget : public UUIUserWidgetBase, public ISlotDataReceiver
{
	GENERATED_BODY()

public:
	UUILayoutWidget(const FObjectInitializer& ObjectInitializer);

	//~ Begin UUserWidget Interface
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	//~ End UUserWidget Interface

	//~ Begin UCommonActivatableWidget Interface
	virtual void NativeOnActivated() override;
	//~ End UCommonActivatableWidget Interface

	//~=============================================================================
	// Extension Point Registration (Auto-discovery system)
	//~=============================================================================

	/**
	 * Register an extension point widget with this layout
	 * Called automatically by UUIExtensionPointWidget in NativeConstruct
	 * @param SlotTag The slot tag for this extension point
	 * @param ExtensionPoint The extension point widget to register
	 */
	void RegisterExtensionPoint(FGameplayTag SlotTag, UUIExtensionPointWidget* ExtensionPoint);

	/**
	 * Unregister an extension point widget from this layout
	 * Called automatically by UUIExtensionPointWidget in NativeDestruct
	 */
	void UnregisterExtensionPoint(FGameplayTag SlotTag, UUIExtensionPointWidget* ExtensionPoint);

	/**
	 * Get all registered extension points in this layout
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	TArray<UUIExtensionPointWidget*> GetExtensionPoints() const;

	/**
	 * Get a specific extension point by slot tag
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	UUIExtensionPointWidget* GetExtensionPoint(FGameplayTag SlotTag) const;

	//~=============================================================================
	// Widget Management API
	//~=============================================================================

	/**
	 * Add a widget to a specific slot by class (PREFERRED - uses efficient pooling)
	 * The slot must have a registered UUIExtensionPointWidget with matching SlotTag
	 * @param SlotTag The slot to add to
	 * @param WidgetClass The widget class to instantiate from the pool
	 * @param ZOrder Optional ZOrder for layering within the slot (currently ignored)
	 * @return The widget instance created from the pool, or nullptr if failed
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	UUserWidget* AddWidgetToSlotByClass(FGameplayTag SlotTag, TSubclassOf<UUserWidget> WidgetClass, int32 ZOrder = 0);

	/**
	 * Add a widget to a specific slot by instance (LEGACY - less efficient)
	 * The slot must have a registered UUIExtensionPointWidget with matching SlotTag
	 * NOTE: Due to widget pooling, the returned widget may be a DIFFERENT instance than the one passed in
	 * @param SlotTag The slot to add to
	 * @param Widget The widget to add (can be ANY UUserWidget!)
	 * @param ZOrder Optional ZOrder for layering within the slot
	 * @return The actual widget instance that was added (from pooling system), or nullptr if failed
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	UUserWidget* AddWidgetToSlot(FGameplayTag SlotTag, UUserWidget* Widget, int32 ZOrder = 0);

	/**
	 * Remove a widget from its slot
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	bool RemoveWidgetFromSlot(FGameplayTag SlotTag, UUserWidget* Widget);

	/**
	 * Remove all widgets from a specific slot
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	void ClearSlot(FGameplayTag SlotTag);

	/**
	 * Remove all widgets from all slots
	 */
	UFUNCTION(BlueprintCallable, Category = "Layout")
	void ClearAllSlots();

	/**
	 * Check if a slot exists in this layout
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	bool HasSlot(FGameplayTag SlotTag) const;

	/**
	 * Get all widgets currently in a slot
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	TArray<UUserWidget*> GetWidgetsInSlot(FGameplayTag SlotTag) const;

	/**
	 * Get all available slot tags in this layout
	 * Returns the tags of all registered extension points
	 */
	UFUNCTION(BlueprintPure, Category = "Layout")
	TArray<FGameplayTag> GetAvailableSlots() const;

protected:
	/**
	 * Called when a widget is added to a slot
	 * Override to perform custom setup
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Layout")
	void OnWidgetAddedToSlot(FGameplayTag SlotTag, UUserWidget* Widget);
	virtual void OnWidgetAddedToSlot_Implementation(FGameplayTag SlotTag, UUserWidget* Widget);

	/**
	 * Called when a widget is removed from a slot
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Layout")
	void OnWidgetRemovedFromSlot(FGameplayTag SlotTag, UUserWidget* Widget);
	virtual void OnWidgetRemovedFromSlot_Implementation(FGameplayTag SlotTag, UUserWidget* Widget);

	virtual void OnSlotActivatedWithData_Implementation(UObject* Data) override;
	virtual void OnSlotDeactivating_Implementation() override;

	/**
	 * Discover and register all extension points in the widget tree
	 * Called automatically in NativeConstruct and lazily on-demand after widget pooling
	 */
	void DiscoverExtensionPoints();

	/**
	 * Recursively find extension points in a widget and its children
	 */
	void FindExtensionPointsRecursive(UWidget* Widget, TArray<UUIExtensionPointWidget*>& OutExtensionPoints);

private:
	/**
	 * Map of registered extension point widgets (SlotTag -> ExtensionPointWidget)
	 * These are auto-discovered in NativeConstruct by walking the WidgetTree
	 *
	 * Mutable to support lazy discovery when widget is reused from CommonUI's widget pool.
	 * When pooled, NativeConstruct isn't called again, but the widget tree is preserved,
	 * so we can re-discover extension points on first access.
	 */
	UPROPERTY()
	mutable TMap<FGameplayTag, TObjectPtr<UUIExtensionPointWidget>> ExtensionPoints;
};
