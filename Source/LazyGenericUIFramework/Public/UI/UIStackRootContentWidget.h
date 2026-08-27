// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "CommonInputModeTypes.h"
#include "UIStackRootContentWidget.generated.h"

/**
 * Base class for widget stack root content
 *
 * This widget serves as the default/fallback content for a UCommonActivatableWidgetStack.
 * It provides the input configuration that should be active when the stack is empty.
 *
 * CRITICAL: CommonUI requires each stack to have a RootContentWidget for proper
 * input routing through the action router. Without this, GetDesiredInputConfig()
 * will not be called and input mode switching will not work.
 *
 * Usage:
 * 1. Create a Blueprint inheriting from this class (e.g., WBP_StackStub_Game)
 * 2. Configure InputMode and MouseCaptureMode in the Blueprint
 * 3. Assign the Blueprint to UILayerDefinition->RootContentWidgetClass
 *
 * Example Configurations:
 * - Game Layer: InputMode=Game, MouseCapture=NoCapture, ShowCursor=false
 * - Menu Layer: InputMode=Menu, MouseCapture=NoCapture, ShowCursor=true
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class LAZYGENERICUIFRAMEWORK_API UUIStackRootContentWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UUIStackRootContentWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Input mode for this stack when empty
	 * - Game: Game input only (default for gameplay layers)
	 * - Menu: UI input only (default for menu layers)
	 * - GameAndUI: Both game and UI input
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	ECommonInputMode InputMode = ECommonInputMode::Game;

	/**
	 * Mouse capture behavior for this stack when empty
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	EMouseCaptureMode MouseCaptureMode = EMouseCaptureMode::NoCapture;

	/**
	 * Whether to show mouse cursor for this stack when empty
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bShowMouseCursor = false;

protected:
	/**
	 * Provides the input configuration to CommonUI's action router
	 * This is automatically called by the action router when this widget is active
	 */
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
};
