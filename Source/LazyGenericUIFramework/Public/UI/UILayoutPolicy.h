// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "UILayoutPolicy.generated.h"

class UUILayoutWidget;

/**
 * Maps a slot tag to a widget class
 * Defines which widget should appear in which slot
 *
 * This struct is the core of the data-driven UI system.
 * It creates a mapping between:
 * - A slot tag (identifies a position in the UI layout)
 * - A widget class (the widget to display at that position)
 * - Auto-activation flag (whether to show immediately)
 *
 * Example:
 * SlotTag: "UI.Slot.HealthBar"
 * WidgetClass: WBP_HealthBarWidget
 * bAutoActivate: true
 */
USTRUCT(BlueprintType)
struct FSlotWidgetMapping
{
	GENERATED_BODY()

	/**
	 * The slot tag identifying where this widget goes
	 * Example: "UI.Slot.Weapon", "UI.Slot.HealthBar"
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mapping", meta = (Categories = "UI.Slot"))
	FGameplayTag SlotTag;

	/**
	 * The widget class to create and add to this slot
	 * Can be ANY UUserWidget - no inheritance required
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mapping", meta = (AllowedClasses = "/Script/UMG.UserWidget", AssetBundles = "UI"))
	TSoftClassPtr<UUserWidget> WidgetClass;

	/**
	 * Should this widget be automatically activated when the policy is applied?
	 * If true, widget appears immediately. If false, must call ActivateSlot() manually.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mapping")
	bool bAutoActivate = false;

	FSlotWidgetMapping()
		: bAutoActivate(false)
	{
	}
};

/**
 * Defines a complete UI layout policy
 *
 * This is the heart of the data-driven UI system. A policy is a complete,
 * reusable configuration that specifies:
 * - What layout widget to use (the visual structure)
 * - What widgets go in which slots (the content)
 * - Which widgets activate automatically (the default state)
 *
 * Policies enable you to:
 * - Switch entire UI layouts at runtime
 * - Reuse UI configurations across game modes
 * - Configure UI without code changes
 * - Support different roles/characters with different HUDs
 *
 * Usage Example:
 * ```cpp
 * // In Blueprint or C++
 * UUILayoutManagerSubsystem* LayoutManager = GetLocalPlayer()->GetSubsystem<UUILayoutManagerSubsystem>();
 * LayoutManager->ApplyPolicyToLayer(MyPolicy, FGameplayTag::RequestGameplayTag("UI.Layer.Game"));
 *
 * // Activate additional slots later
 * LayoutManager->ActivateSlot(FGameplayTag::RequestGameplayTag("UI.Slot.Minimap"));
 * ```
 *
 * Creation Steps:
 * 1. Create this DataAsset in editor
 * 2. Set the layout class (your root layout widget)
 * 3. Add slot mappings (slot tag → widget class)
 * 4. Mark slots as auto-activate if desired
 * 5. Apply at runtime using UILayoutManagerSubsystem
 */
UCLASS(BlueprintType)
class LAZYGENERICUIFRAMEWORK_API UUILayoutPolicy : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UUILayoutPolicy();

	/**
	 * Display name for this policy
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policy")
	FText PolicyName;

	/**
	 * The layout widget class to use with this policy
	 * This is the root widget that contains all the slots (extension points)
	 *
	 * Example: WBP_DefaultGameLayout, WBP_VehicleLayout
	 *
	 * The layout widget should extend UUILayoutWidget and contain
	 * UUIExtensionPointWidget instances for each slot.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policy", meta = (AllowedClasses = "/Script/UMG.UserWidget", AssetBundles = "UI"))
	TSoftClassPtr<UUILayoutWidget> LayoutClass;

	/**
	 * Mappings of slot tags to widget classes
	 * Each entry defines what widget goes in what slot
	 *
	 * Tip: Use descriptive slot tags like:
	 * - UI.Slot.Weapon
	 * - UI.Slot.HealthBar
	 * - UI.Slot.Minimap
	 * - UI.Slot.Inventory
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Policy")
	TArray<FSlotWidgetMapping> SlotMappings;

	/**
	 * Find a slot mapping by slot tag
	 * @param SlotTag The slot tag to find
	 * @param OutMapping The found mapping
	 * @return True if found, false otherwise
	 */
	UFUNCTION(BlueprintPure, Category = "Policy")
	bool FindSlotMapping(FGameplayTag SlotTag, FSlotWidgetMapping& OutMapping) const;

	/**
	 * Get all slot tags defined in this policy
	 * @return Array of all slot tags
	 */
	UFUNCTION(BlueprintPure, Category = "Policy")
	TArray<FGameplayTag> GetAllSlotTags() const;

	/**
	 * Get all auto-activate slot tags
	 * @return Array of slot tags marked for auto-activation
	 */
	UFUNCTION(BlueprintPure, Category = "Policy")
	TArray<FGameplayTag> GetAutoActivateSlots() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
