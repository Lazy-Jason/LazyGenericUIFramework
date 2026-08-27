// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "ULazyActivatableWidget.generated.h"

/**
 * Base Activatable Widget for the Lazy Generic UI Framework.
 *
 * Automatically determines Input Configuration (Input Mode, Mouse Capture)
 * by looking up the UI Layer it resides in.
 *
 * Inherit from this class instead of UCommonActivatableWidget to use Layer-Based Input.
 */
UCLASS()
class LAZYGENERICUIFRAMEWORK_API ULazyActivatableWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	/**
	 * Set the owning layer tag for this widget.
	 * Called automatically by UIManagerSubsystem when widget is pushed to a layer.
	 */
	UFUNCTION(BlueprintCallable, Category = "Layer")
	void SetOwningLayerTag(FGameplayTag InLayerTag) { OwningLayerTag = InLayerTag; }

	/** Get the owning layer tag */
	UFUNCTION(BlueprintPure, Category = "Layer")
	FGameplayTag GetOwningLayerTag() const { return OwningLayerTag; }

	//~ Begin UCommonActivatableWidget Interface
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	//~ End UCommonActivatableWidget Interface

protected:
	//~ Begin UCommonActivatableWidget Interface
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	//~ End UCommonActivatableWidget Interface

	/** The layer this widget belongs to, set when pushed via UIManagerSubsystem */
	UPROPERTY(BlueprintReadOnly, Category = "Layer")
	FGameplayTag OwningLayerTag;

private:
	/** Resolve which layer this widget belongs to (cached, parent hierarchy, or stack search) */
	FGameplayTag ResolveOwningLayer() const;

	/** Walk up parent hierarchy to find a parent with valid OwningLayerTag */
	FGameplayTag FindLayerTagInParentHierarchy() const;

	/** Search all layer stacks to find which contains this widget */
	FGameplayTag FindLayerTagViaStackSearch() const;
};
