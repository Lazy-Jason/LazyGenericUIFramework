// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "UI/UIStackRootContentWidget.h"

UUIStackRootContentWidget::UUIStackRootContentWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Default configuration for gameplay layers
	InputMode = ECommonInputMode::Game;
	MouseCaptureMode = EMouseCaptureMode::NoCapture;
	bShowMouseCursor = false;
}

TOptional<FUIInputConfig> UUIStackRootContentWidget::GetDesiredInputConfig() const
{
	// Create input config from the configured properties
	FUIInputConfig Config(InputMode, MouseCaptureMode);

	// Note: bShowMouseCursor is not part of FUIInputConfig directly
	// The action router handles cursor visibility separately

	return Config;
}
