// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "UITaggedWidget.generated.h"

/**
 * A widget that automatically shows/hides based on gameplay tags on the owning player.
 *
 * This is inspired by Lyra's LyraTaggedWidget pattern. When the owning player
 * has any of the HiddenByTags, the widget will automatically collapse/hide.
 * When those tags are removed, it will show again.
 *
 * Use Cases:
 * - Hide HUD during cutscenes (Player has "State.Cutscene" tag)
 * - Hide minimap during boss fights (Player has "State.BossFight" tag)
 * - Hide interaction prompts during dialogue (Player has "State.InDialogue" tag)
 *
 * Example:
 * ```
 * HiddenByTags: [State.Cutscene, State.InMenu, State.Dead]
 * → Widget hides automatically when player has any of these tags
 * ```
 *
 * Note: Requires the player to have an AbilitySystemComponent with gameplay tags.
 * If no ASC is found, call SetOwnerTags() manually to update visibility.
 */
UCLASS(Abstract, Blueprintable, Meta = (DisplayName = "UI Tagged Widget"))
class LAZYGENERICUIFRAMEWORK_API UUITaggedWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UUITaggedWidget(const FObjectInitializer& ObjectInitializer);

	//~ Begin UWidget Interface
	virtual void SetVisibility(ESlateVisibility InVisibility) override;
	//~ End UWidget Interface

	//~ Begin UUserWidget Interface
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	//~ End UUserWidget Interface

	/**
	 * Manually set the current tags on the owner.
	 * Use this if you don't have an AbilitySystemComponent or want to override the auto-detection.
	 */
	UFUNCTION(BlueprintCallable, Category = "Visibility")
	void SetOwnerTags(const FGameplayTagContainer& NewTags);

protected:
	/**
	 * If the owning player has any of these tags, this widget will be hidden.
	 * Tags are checked against the player's AbilitySystemComponent.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visibility", meta = (Categories = "State"))
	FGameplayTagContainer HiddenByTags;

	/**
	 * The visibility to use when this widget is shown (not hidden by gameplay tags).
	 */
	UPROPERTY(EditAnywhere, Category = "Visibility")
	ESlateVisibility ShownVisibility = ESlateVisibility::Visible;

	/**
	 * The visibility to use when this widget is hidden by gameplay tags.
	 */
	UPROPERTY(EditAnywhere, Category = "Visibility")
	ESlateVisibility HiddenVisibility = ESlateVisibility::Collapsed;

	/**
	 * Called when the watched tags on the player change.
	 * Override in Blueprint to add custom behavior.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Visibility")
	void		 OnWatchedTagsChanged();
	virtual void OnWatchedTagsChanged_Implementation();

private:
	/** The current tags (either from ASC or manually set) */
	FGameplayTagContainer CurrentOwnerTags;

	/** Tracks if the widget wants to be visible (ignoring tags) */
	bool bWantsToBeVisible = true;

	/** Handle for tag change delegate */
	FDelegateHandle TagChangeDelegateHandle;

	/** Register for tag change events on the owning player */
	void RegisterTagListener();

	/** Unregister from tag change events */
	void UnregisterTagListener();

	/** Check current tags and update visibility */
	void UpdateVisibilityFromTags();

	/** Callback when any gameplay tag changes on the owner */
	void HandleTagChanged(const FGameplayTag Tag, int32 NewCount);
};
