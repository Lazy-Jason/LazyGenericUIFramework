// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Components/DynamicEntryBoxBase.h"
#include "GameplayTagContainer.h"
#include "UIExtensionPointWidget.generated.h"

class UUILayoutWidget;

/**
 * UI Extension Point Widget
 *
 * A visual placeholder widget that can be placed directly in UMG Designer.
 * Acts as an extension point where widgets can be dynamically added at runtime.
 *
 * Inspired by Lyra's UIExtensionPointWidget approach with architectural improvements:
 * - Place these widgets directly in your HUD layout in UMG Designer
 * - Set the SlotTag property to identify what content goes here
 * - Widgets automatically register with the parent layout
 * - No manual GetSlotContainer mapping needed!
 *
 * Uses UDynamicEntryBoxBase for efficient dynamic widget management:
 * - Built-in widget pooling and reuse
 * - Automatic lifecycle management
 * - Proper Slate resource handling
 *
 * =============================================================================
 * TWO-LEVEL LAYOUT ARCHITECTURE (Separation of Concerns)
 * =============================================================================
 *
 * This widget participates in a two-level layout system where responsibilities
 * are clearly separated between parent and child:
 *
 * LEVEL 1 - Parent Container's Responsibility:
 * -------------------------------------------
 * The parent container (Canvas Panel, Overlay, etc.) is responsible for
 * configuring THIS Extension Point widget's slot (size, position, anchors).
 *
 * LEVEL 2 - Extension Point's Responsibility (THIS WIDGET):
 * ---------------------------------------------------------
 * This Extension Point widget is responsible for configuring how ITS CHILDREN
 * are laid out. Configure these in UMG Designer:
 * - Entry Box Type: Overlay, Horizontal, Vertical, Wrap, etc.
 * - Entry Horizontal/Vertical Alignment: Fill, Left, Center, Right, etc.
 * - Entry Size Rule: Fill, Automatic, etc. (HBox/VBox only)
 *
 * Why This Matters:
 * -----------------
 * This separation ensures scalability and maintainability:
 * - Parent decides where Extension Point goes and how big it is
 * - Extension Point decides how to layout its children (set in Designer)
 * - Children are positioned according to the chosen layout type
 *
 * Flexibility:
 * ------------
 * Unlike hardcoded approaches, this widget supports ANY layout type:
 * - Overlay: Stack widgets on top of each other (most common for HUD)
 * - Horizontal: Line up widgets left-to-right (toolbars, action bars)
 * - Vertical: Stack widgets top-to-bottom (notification lists, menus)
 * - Wrap: Flow widgets with wrapping (badges, tags, inventory items)
 *
 * Designer Configuration Required:
 * --------------------------------
 * When placing Extension Points in UMG Designer, the PARENT CONTAINER must
 * configure the Extension Point's slot appropriately:
 *
 * For Canvas Panel Parents:
 * - Set Anchors to (0,0,1,1) for full fill
 * - Set Offsets to (0,0,0,0)
 * - Or configure specific anchors/offsets for desired size/position
 *
 * For Overlay Parents:
 * - Set Horizontal Alignment = Fill
 * - Set Vertical Alignment = Fill
 *
 * For other container types, configure according to that container's slot type.
 *
 * This is standard UMG practice and matches Lyra's approach.
 *
 * Usage in UMG Designer:
 * 1. Add this widget to your layout (appears as "UI Extension Point" in palette)
 * 2. Set the SlotTag property (e.g., "UI.Slot.Reticle")
 * 3. Configure the Extension Point's slot in its parent container (see above)
 * 4. Done! Children added at runtime will automatically fill correctly
 *
 * Example Layout Hierarchy:
 * ```
 *   Canvas Panel (Root)
 *   ├─ UIExtensionPointWidget (SlotTag = "UI.Slot.HealthBar")
 *   │  └─ Canvas Slot: Anchors(0,0,1,1), Offsets(0,0,0,0) ← PARENT'S CONFIG
 *   │     └─ [Children use HAlign_Fill/VAlign_Fill] ← THIS WIDGET'S CONFIG
 *   ├─ UIExtensionPointWidget (SlotTag = "UI.Slot.Reticle")
 *   │  └─ Canvas Slot: Anchors(0.5,0.5,0.5,0.5), Offsets(-25,-25,25,25)
 *   └─ UIExtensionPointWidget (SlotTag = "UI.Slot.Minimap")
 *      └─ Canvas Slot: Anchors(1,0,1,0), Offsets(-200,10,-10,210)
 * ```
 *
 * Runtime Usage:
 * ```cpp
 * // Widgets are added through UILayoutWidget or UILayoutManagerSubsystem
 * LayoutManager->ActivateSlot(FGameplayTag::RequestGameplayTag("UI.Slot.HealthBar"));
 * ```
 */
UCLASS(Meta = (DisplayName = "UI Extension Point"))
class LAZYGENERICUIFRAMEWORK_API UUIExtensionPointWidget : public UDynamicEntryBoxBase
{
	GENERATED_BODY()

public:
	UUIExtensionPointWidget(const FObjectInitializer& ObjectInitializer);

	//~ Begin UWidget Interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	//~ End UWidget Interface

	/**
	 * Get the slot tag for this extension point
	 */
	UFUNCTION(BlueprintPure, Category = "Extension Point")
	FGameplayTag GetSlotTag() const { return SlotTag; }

	/**
	 * Add a widget to this extension point by class
	 * PREFERRED: Uses DynamicEntryBoxBase's efficient pooling system
	 *
	 * @param WidgetClass The widget class to instantiate
	 * @return The created widget instance
	 */
	UFUNCTION(BlueprintCallable, Category = "Extension Point")
	UUserWidget* AddExtensionWidgetByClass(TSubclassOf<UUserWidget> WidgetClass);

	/**
	 * Add a pre-created widget instance to this extension point
	 * LEGACY SUPPORT: Use AddExtensionWidgetByClass for better performance
	 *
	 * @param Widget The widget instance to add
	 * @return The widget instance (may be different from input due to pooling)
	 */
	UFUNCTION(BlueprintCallable, Category = "Extension Point")
	UUserWidget* AddExtensionWidget(UUserWidget* Widget);

	/**
	 * Remove a widget from this extension point
	 *
	 * @param Widget The widget to remove
	 * @return True if removed successfully
	 */
	UFUNCTION(BlueprintCallable, Category = "Extension Point")
	bool RemoveExtensionWidget(UUserWidget* Widget);

	/**
	 * Remove all widgets from this extension point
	 */
	UFUNCTION(BlueprintCallable, Category = "Extension Point")
	void ClearExtensionWidgets();

	/**
	 * Get all widgets currently in this extension point
	 */
	UFUNCTION(BlueprintPure, Category = "Extension Point")
	TArray<UUserWidget*> GetExtensionWidgets() const;

protected:

	/**
	 * Called when a widget is added to this extension point
	 * Override in Blueprint for custom behavior
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Extension Point")
	void OnExtensionWidgetAdded(UUserWidget* Widget);
	virtual void OnExtensionWidgetAdded_Implementation(UUserWidget* Widget);

	/**
	 * Called when a widget is removed from this extension point
	 * Override in Blueprint for custom behavior
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Extension Point")
	void OnExtensionWidgetRemoved(UUserWidget* Widget);
	virtual void OnExtensionWidgetRemoved_Implementation(UUserWidget* Widget);

protected:
	/**
	 * The gameplay tag that identifies this extension point slot
	 * Set this in the UMG Designer to specify what kind of content goes here
	 *
	 * Example tags:
	 * - UI.Slot.Reticle
	 * - UI.Slot.HealthBar
	 * - UI.Slot.Minimap
	 * - UI.Slot.Notifications
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Extension Point", meta = (Categories = "UI.Slot"))
	FGameplayTag SlotTag;

	/**
	 * Whether to show a debug label in the editor with the slot tag name
	 * Helps identify extension points during UI design
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Extension Point")
	bool bShowDebugLabel = true;

	/**
	 * Track extension widgets to their entry widgets
	 * Maps the user's widget instance to the DynamicEntryBoxBase's managed entry
	 */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UUserWidget>, TObjectPtr<UUserWidget>> ExtensionMapping;
};
