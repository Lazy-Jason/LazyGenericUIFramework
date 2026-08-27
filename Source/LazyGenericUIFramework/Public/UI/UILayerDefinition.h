// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CommonInputModeTypes.h"
#include "UILayerDefinition.generated.h"

class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;

/**
 * Defines a UI layer's properties and behavior
 *
 * UI layers provide structured stacking and input management for widgets.
 * Each layer is identified by a gameplay tag and configured with:
 * - Display order (Z-order)
 * - Input handling mode
 * - Mouse behavior
 * - Layer interaction rules
 *
 * Usage:
 * 1. Create a UILayerDefinition data asset
 * 2. Assign a unique gameplay tag (e.g., "UI.Layer.Game")
 * 3. Configure ZOrder, InputMode, and behavior flags
 * 4. Add to UILayerSettings in project settings
 */
UCLASS(BlueprintType)
class LAZYGENERICUIFRAMEWORK_API UUILayerDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UUILayerDefinition();

	/**
	 * Unique identifier for this layer
	 * Use tags like "UI.Layer.Game", "UI.Layer.Menu", etc.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layer")
	FGameplayTag LayerTag;

	/**
	 * Display name for editor/debug purposes
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layer")
	FText LayerName;

	/**
	 * Display order (higher = rendered on top)
	 * Recommended ranges:
	 * - 0-99: Background/Game layers
	 * - 100-199: HUD/Gameplay UI
	 * - 200-299: Menus
	 * - 300-399: Modals/Popups
	 * - 400+: System/Critical UI
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layer", meta = (ClampMin = "0"))
	int32 ZOrder = 0;

	/**
	 * Input mode when widgets are active on this layer
	 * - Menu: UI-only input (game paused conceptually)
	 * - GameAndUI: Both game and UI receive input
	 * - Game: Game input only
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	ECommonInputMode InputMode = ECommonInputMode::Menu;

	/**
	 * Mouse behavior for this layer
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	EMouseCaptureMode MouseCaptureMode = EMouseCaptureMode::NoCapture;

	/**
	 * Whether this layer blocks input to layers below it
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bBlocksLowerLayers = true;

	/**
	 * Whether this layer suspends/pauses the game
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bSuspendsGame = false;

	/**
	 * Whether widgets on this layer should hide layers below
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bHidesLayersBelow = false;

	/**
	 * Whether to show mouse cursor when this layer is active
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	bool bShowMouseCursor = true;

	/**
	 * OPTIONAL: Custom widget stack class for this layer
	 *
	 * If specified, this Blueprint subclass of UCommonActivatableWidgetStack will be used
	 * instead of the default C++ class. This allows you to:
	 * - Configure RootContentWidgetClass in Blueprint (for default input mode when stack is empty)
	 * - Customize stack behavior per layer
	 * - Add layer-specific visual effects or transitions
	 *
	 * If null, uses the default UCommonActivatableWidgetStack class.
	 *
	 * Example: Create WBP_WidgetStack_Game with RootContentWidgetClass = WBP_StackStub_Game
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stack Configuration")
	TSubclassOf<UCommonActivatableWidgetStack> CustomStackClass;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
