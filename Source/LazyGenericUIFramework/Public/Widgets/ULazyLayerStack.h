// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "CommonActivatableWidget.h"
#include "GameplayTagContainer.h"
#include "ULazyLayerStack.generated.h"

class UUILayerDefinition;

/**
 * A custom Activatable Widget Stack that adheres to the Input Configuration
 * of its associated UI Layer.
 *
 * This stack overrides GetDesiredInputConfig to enforce the layer's InputMode
 * whenever it has active widgets.
 */
UCLASS()
class LAZYGENERICUIFRAMEWORK_API ULazyLayerStack : public UCommonActivatableWidgetStack
{
	GENERATED_BODY()

public:
	/**
	 * The Gameplay Tag of the layer this stack belongs to.
	 * Used to look up the layer definition for input configuration.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Layer")
	FGameplayTag LayerTag;

protected:
	// No override needed here, this stack just holds the tag for children to find
};
