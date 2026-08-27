// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "UI/UILayerDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UUILayerDefinition::UUILayerDefinition()
{
	LayerName = FText::FromString(TEXT("Unnamed Layer"));
	ZOrder = 0;
	InputMode = ECommonInputMode::Menu;
	MouseCaptureMode = EMouseCaptureMode::NoCapture;
	bBlocksLowerLayers = true;
	bSuspendsGame = false;
	bHidesLayersBelow = false;
	bShowMouseCursor = true;
}

#if WITH_EDITOR
EDataValidationResult UUILayerDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = EDataValidationResult::Valid;

	if (!LayerTag.IsValid())
	{
		Context.AddError(FText::FromString(TEXT("Layer tag is not valid. Please assign a gameplay tag.")));
		Result = EDataValidationResult::Invalid;
	}

	if (LayerName.IsEmpty())
	{
		Context.AddWarning(FText::FromString(TEXT("Layer name is empty. Consider adding a descriptive name.")));
		if (Result == EDataValidationResult::Valid)
		{
			Result = EDataValidationResult::NotValidated;
		}
	}

	return Result;
}
#endif
