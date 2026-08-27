// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ISlotDataReceiver.generated.h"

/**
 * Interface for widgets that can receive data when their slot is activated.
 *
 * Implement this interface on slot widgets to receive structured data
 * when the slot is activated via ActivateSlotWithData().
 *
 * This provides a standardized way to pass context information to slot widgets
 * without coupling the Layout Manager to specific widget implementations.
 *
 * Example:
 * ```cpp
 * class UInteractionPrompt : public UCommonActivatableWidget, public ISlotDataReceiver
 * {
 *     virtual void OnSlotActivatedWithData_Implementation(UObject* Data) override
 *     {
 *         if (UInteractionData* InteractionData = Cast<UInteractionData>(Data))
 *         {
 *             SetInteractionText(InteractionData->GetPromptText());
 *         }
 *     }
 * };
 * ```
 */
UINTERFACE(MinimalAPI, Blueprintable, Meta = (DisplayName = "Slot Data Receiver"))
class USlotDataReceiver : public UInterface
{
	GENERATED_BODY()
};

class LAZYGENERICUIFRAMEWORK_API ISlotDataReceiver
{
	GENERATED_BODY()

public:
	/**
	 * Called when the slot is activated with optional data.
	 * Use this to initialize or update the widget with context-specific information.
	 *
	 * @param Data Optional data object passed during activation. Can be nullptr.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Slot")
	void OnSlotActivatedWithData(UObject* Data);

	/**
	 * Called just before the slot is deactivated.
	 * Use this for cleanup or to trigger exit animations.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Slot")
	void OnSlotDeactivating();
};
