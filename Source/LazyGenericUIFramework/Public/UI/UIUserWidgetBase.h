// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/ULazyActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "UIUserWidgetBase.generated.h"

/**
 * Base class for all UI widgets in the Lazy Generic UI Framework
 * Extends ULazyActivatableWidget for automatic layer-based input configuration
 *
 * Features:
 * - Gameplay tag identification
 * - Automatic input mode based on layer (via ULazyActivatableWidget)
 * - Blueprint-friendly base for custom widgets
 */
UCLASS(Abstract, Blueprintable)
class LAZYGENERICUIFRAMEWORK_API UUIUserWidgetBase : public ULazyActivatableWidget
{
	GENERATED_BODY()

protected:
	/** Unique identifier for this widget using gameplay tags */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FGameplayTag WidgetTag = FGameplayTag();

public:
	/** Get the gameplay tag identifier for this widget */
	UFUNCTION(BlueprintPure, Category = "UI")
	FGameplayTag& GetWidgetTag() { return WidgetTag; }

	/** Set the gameplay tag identifier for this widget */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void SetWidgetTag(const FGameplayTag& Tag) { WidgetTag = Tag; }
};
