// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "UI/UILayoutWidget.h"
#include "UI/UIExtensionPointWidget.h"
#include "LazyGenericUIFrameworkLog.h"
#include "Components/PanelWidget.h"

UUILayoutWidget::UUILayoutWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UUILayoutWidget::NativeConstruct()
{
	UE_LOG(LogUILayout, Log, TEXT("NativeConstruct: Instance %p constructing"), this);

	Super::NativeConstruct();

	// Discover and register all extension points in the widget tree
	DiscoverExtensionPoints();
}

void UUILayoutWidget::NativeDestruct()
{
	UE_LOG(LogUILayout, Log, TEXT("NativeDestruct: Instance %p destructing (had %d extension points)"), this, ExtensionPoints.Num());

	// Clear all widgets from extension points BEFORE clearing the map
	// This is critical for widget pooling - extension points are child widgets that persist
	for (const auto& Pair : ExtensionPoints)
	{
		if (Pair.Value)
		{
			UE_LOG(LogUILayout, Log, TEXT("NativeDestruct: Clearing widgets from extension point '%s'"),
				*Pair.Key.ToString());
			Pair.Value->ClearExtensionWidgets();
		}
	}

	// Clear extension point references
	ExtensionPoints.Empty();

	Super::NativeDestruct();
}

void UUILayoutWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	// Re-discover extension points if the widget was reused from pool
	// This handles the case where NativeConstruct wasn't called (widget pool reuse)
	if (ExtensionPoints.Num() == 0)
	{
		UE_LOG(LogUILayout, Log, TEXT("NativeOnActivated: Re-discovering extension points for pooled widget %p"), this);
		DiscoverExtensionPoints();
	}
}

//~=============================================================================
// Extension Point Discovery
//~=============================================================================

void UUILayoutWidget::DiscoverExtensionPoints()
{
	TArray<UUIExtensionPointWidget*> FoundExtensionPoints;

	// Use WidgetTree to get all widgets efficiently
	FindExtensionPointsRecursive(this, FoundExtensionPoints);

	// Register all found extension points
	for (UUIExtensionPointWidget* ExtensionPoint : FoundExtensionPoints)
	{
		if (ExtensionPoint && ExtensionPoint->GetSlotTag().IsValid())
		{
			RegisterExtensionPoint(ExtensionPoint->GetSlotTag(), ExtensionPoint);
		}
	}

	UE_LOG(LogUILayout, Log, TEXT("DiscoverExtensionPoints: Instance %p found and registered %d extension points"), this, FoundExtensionPoints.Num());
}

void UUILayoutWidget::FindExtensionPointsRecursive(UWidget* Widget, TArray<UUIExtensionPointWidget*>& OutExtensionPoints)
{
	// Use WidgetTree's built-in method to get all widgets
	if (WidgetTree)
	{
		TArray<UWidget*> AllWidgets;
		WidgetTree->GetAllWidgets(AllWidgets);

		// Filter for extension points
		for (UWidget* ChildWidget : AllWidgets)
		{
			if (UUIExtensionPointWidget* ExtensionPoint = Cast<UUIExtensionPointWidget>(ChildWidget))
			{
				OutExtensionPoints.Add(ExtensionPoint);
			}
		}
	}
}

//~=============================================================================
// Extension Point Registration
//~=============================================================================

void UUILayoutWidget::RegisterExtensionPoint(FGameplayTag SlotTag, UUIExtensionPointWidget* ExtensionPoint)
{
	if (!SlotTag.IsValid())
	{
		UE_LOG(LogUILayout, Error, TEXT("RegisterExtensionPoint: Invalid slot tag"));
		return;
	}

	if (!ExtensionPoint)
	{
		UE_LOG(LogUILayout, Error, TEXT("RegisterExtensionPoint: Null extension point for slot '%s'"), *SlotTag.ToString());
		return;
	}

	// Check if already registered
	if (ExtensionPoints.Contains(SlotTag))
	{
		UE_LOG(LogUILayout, Warning, TEXT("RegisterExtensionPoint: Slot '%s' already has an extension point registered! Replacing..."),
			*SlotTag.ToString());
	}

	ExtensionPoints.Add(SlotTag, ExtensionPoint);

	UE_LOG(LogUILayout, Log, TEXT("RegisterExtensionPoint: Instance %p registered extension point %p for slot '%s'"), this, ExtensionPoint, *SlotTag.ToString());
}

void UUILayoutWidget::UnregisterExtensionPoint(FGameplayTag SlotTag, UUIExtensionPointWidget* ExtensionPoint)
{
	if (!SlotTag.IsValid() || !ExtensionPoint)
	{
		return;
	}

	// Only unregister if it's the same extension point widget
	const TObjectPtr<UUIExtensionPointWidget>* Found = ExtensionPoints.Find(SlotTag);
	if (Found && Found->Get() == ExtensionPoint)
	{
		ExtensionPoints.Remove(SlotTag);
		UE_LOG(LogUILayout, Log, TEXT("UnregisterExtensionPoint: Unregistered extension point for slot '%s'"), *SlotTag.ToString());
	}
}

TArray<UUIExtensionPointWidget*> UUILayoutWidget::GetExtensionPoints() const
{
	TArray<UUIExtensionPointWidget*> Result;
	for (const auto& Pair : ExtensionPoints)
	{
		if (Pair.Value)
		{
			Result.Add(Pair.Value.Get());
		}
	}
	return Result;
}

UUIExtensionPointWidget* UUILayoutWidget::GetExtensionPoint(FGameplayTag SlotTag) const
{
	// Lazy discovery: If extension points map is empty, re-discover them
	// This handles CommonUI widget pooling where NativeConstruct isn't called on reuse
	// Using const_cast is safe here because we're only modifying the mutable ExtensionPoints map
	if (ExtensionPoints.Num() == 0)
	{
		UE_LOG(LogUILayout, Log, TEXT("GetExtensionPoint: Performing lazy discovery for pooled widget %p"), this);
		const_cast<UUILayoutWidget*>(this)->DiscoverExtensionPoints();
	}

	if (const TObjectPtr<UUIExtensionPointWidget>* Found = ExtensionPoints.Find(SlotTag))
	{
		return Found->Get();
	}

	UE_LOG(LogUILayout, Warning, TEXT("GetExtensionPoint: Slot '%s' not found. Available slots: %d"),
		*SlotTag.ToString(), ExtensionPoints.Num());
	return nullptr;
}

//~=============================================================================
// Widget Management API
//~=============================================================================

UUserWidget* UUILayoutWidget::AddWidgetToSlotByClass(const FGameplayTag SlotTag, TSubclassOf<UUserWidget> WidgetClass, const int32 ZOrder)
{
	if (!SlotTag.IsValid()) return nullptr;
	if (!IsValid(WidgetClass)) return nullptr;

	// Find the extension point for this slot
	UUIExtensionPointWidget* ExtensionPoint = GetExtensionPoint(SlotTag);
	if (!ExtensionPoint) return nullptr;
	
	UUserWidget* CreatedWidget = ExtensionPoint->AddExtensionWidgetByClass(WidgetClass);
	if (IsValid(CreatedWidget))
	{
		// Notify with the created widget
		OnWidgetAddedToSlot(SlotTag, CreatedWidget);
		return CreatedWidget;
	}

	UE_LOG(LogUILayout, Error, TEXT("AddWidgetToSlotByClass: Failed to create widget for slot '%s'"), *SlotTag.ToString());
	return nullptr;
}

UUserWidget* UUILayoutWidget::AddWidgetToSlot(const FGameplayTag SlotTag, UUserWidget* Widget, const int32 ZOrder)
{
	if (!SlotTag.IsValid())
	{
		UE_LOG(LogUILayout, Error, TEXT("AddWidgetToSlot: Invalid slot tag"));
		return nullptr;
	}

	if (!Widget)
	{
		UE_LOG(LogUILayout, Error, TEXT("AddWidgetToSlot: Null widget for slot '%s'"), *SlotTag.ToString());
		return nullptr;
	}

	// Find the extension point for this slot
	UUIExtensionPointWidget* ExtensionPoint = GetExtensionPoint(SlotTag);
	if (!ExtensionPoint)
	{
		UE_LOG(LogUILayout, Error, TEXT("AddWidgetToSlot: No extension point found for slot '%s'. Make sure you have a UUIExtensionPointWidget with this SlotTag in your layout!"),
			*SlotTag.ToString());
		return nullptr;
	}

	if (UUserWidget* CreatedWidget = ExtensionPoint->AddExtensionWidget(Widget))
	{
		OnWidgetAddedToSlot(SlotTag, CreatedWidget);
		return CreatedWidget;
	}

	UE_LOG(LogUILayout, Error, TEXT("AddWidgetToSlot: Failed to add widget to slot '%s'"), *SlotTag.ToString());
	return nullptr;
}

bool UUILayoutWidget::RemoveWidgetFromSlot(FGameplayTag SlotTag, UUserWidget* Widget)
{
	if (!SlotTag.IsValid() || !Widget)
	{
		return false;
	}

	// Find the extension point for this slot
	UUIExtensionPointWidget* ExtensionPoint = GetExtensionPoint(SlotTag);
	if (!ExtensionPoint)
	{
		return false;
	}

	// Remove widget from the extension point
	bool bSuccess = ExtensionPoint->RemoveExtensionWidget(Widget);
	if (bSuccess)
	{
		OnWidgetRemovedFromSlot(SlotTag, Widget);
	}

	return bSuccess;
}

void UUILayoutWidget::ClearSlot(FGameplayTag SlotTag)
{
	if (!SlotTag.IsValid())
	{
		return;
	}

	// Find the extension point for this slot
	UUIExtensionPointWidget* ExtensionPoint = GetExtensionPoint(SlotTag);
	if (!ExtensionPoint)
	{
		return;
	}

	// Clear all widgets from the extension point
	ExtensionPoint->ClearExtensionWidgets();

	UE_LOG(LogUILayout, Log, TEXT("ClearSlot: Cleared slot '%s'"), *SlotTag.ToString());
}

void UUILayoutWidget::ClearAllSlots()
{
	TArray<FGameplayTag> SlotTags;
	ExtensionPoints.GetKeys(SlotTags);

	for (const FGameplayTag& SlotTag : SlotTags)
	{
		ClearSlot(SlotTag);
	}

	UE_LOG(LogUILayout, Log, TEXT("ClearAllSlots: Cleared all %d slots"), SlotTags.Num());
}

bool UUILayoutWidget::HasSlot(FGameplayTag SlotTag) const
{
	if (!SlotTag.IsValid())
	{
		return false;
	}

	// Check if we have a registered extension point for this slot
	return ExtensionPoints.Contains(SlotTag);
}

TArray<UUserWidget*> UUILayoutWidget::GetWidgetsInSlot(FGameplayTag SlotTag) const
{
	TArray<UUserWidget*> Result;

	// Get widgets from the extension point
	if (UUIExtensionPointWidget* ExtensionPoint = GetExtensionPoint(SlotTag))
	{
		Result = ExtensionPoint->GetExtensionWidgets();
	}

	return Result;
}

TArray<FGameplayTag> UUILayoutWidget::GetAvailableSlots() const
{
	TArray<FGameplayTag> Result;
	ExtensionPoints.GetKeys(Result);
	return Result;
}

void UUILayoutWidget::OnWidgetAddedToSlot_Implementation(FGameplayTag SlotTag, UUserWidget* Widget)
{
	// Default implementation does nothing
	// Override in Blueprint for custom behavior
}

void UUILayoutWidget::OnWidgetRemovedFromSlot_Implementation(FGameplayTag SlotTag, UUserWidget* Widget)
{
	// Default implementation does nothing
	// Override in Blueprint for custom behavior
}

//~=============================================================================
// ISlotDataReceiver Interface
//~=============================================================================

void UUILayoutWidget::OnSlotActivatedWithData_Implementation(UObject* Data)
{
	// Default implementation does nothing
	// Override in Blueprint or derived C++ classes to receive context data
	// Example: Cast Data to APawn and update UI based on the new pawn
	UE_LOG(LogUILayout, Log, TEXT("OnSlotActivatedWithData: Layout %p received context data (override to use it)"), this);
}

void UUILayoutWidget::OnSlotDeactivating_Implementation()
{
	// Default implementation does nothing
	// Override in Blueprint or derived C++ classes for cleanup before deactivation
}
