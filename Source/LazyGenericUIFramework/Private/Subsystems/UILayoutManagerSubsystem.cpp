// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "Subsystems/UILayoutManagerSubsystem.h"
#include "UI/UILayoutWidget.h"
#include "UI/UILayoutPolicy.h"
#include "Subsystems/UIManagerSubsystem.h"
#include "LazyGenericUIFrameworkLog.h"
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "CommonInputSubsystem.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Interfaces/ISlotDataReceiver.h"

void UUILayoutManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UE_LOG(LogUILayoutManager, Log, TEXT("Layout Manager Subsystem initialized for local player"));
}

void UUILayoutManagerSubsystem::Deinitialize()
{
	UE_LOG(LogUILayoutManager, Log, TEXT("Layout Manager Subsystem deinitialized"));

	// Clear everything
	ClearLayout();
	ActivePolicy = nullptr;

	Super::Deinitialize();
}

bool UUILayoutManagerSubsystem::ApplyPolicyToLayer(UUILayoutPolicy* Policy, FGameplayTag LayerTag, UObject* ContextData,
                                                   bool bActivateAutoSlots)
{
	if (!Policy)
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: Null policy provided"));
		return false;
	}

	if (!LayerTag.IsValid())
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: Invalid layer tag"));
		return false;
	}

	// Clear existing layout
	ClearLayout();

	UE_LOG(LogUILayoutManager, Log, TEXT("ApplyPolicyToLayer: Applying policy '%s' to layer '%s'"),
	       *Policy->PolicyName.ToString(), *LayerTag.ToString());

	// Set the new policy
	ActivePolicy = Policy;
	CurrentLayerTag = LayerTag;

	// Load and create the layout widget class
	TSoftClassPtr<UUILayoutWidget> LayoutClassPtr = Policy->LayoutClass;
	if (LayoutClassPtr.IsNull())
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: Policy has no layout class"));
		return false;
	}

	TSubclassOf<UUILayoutWidget> LayoutClass = LayoutClassPtr.LoadSynchronous();
	if (!LayoutClass)
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: Failed to load layout class from '%s'"),
		       *LayoutClassPtr.ToSoftObjectPath().ToString());
		return false;
	}

	// Push layout to layer - this will create the widget and trigger NativeConstruct (which discovers extension points)
	UUIManagerSubsystem* UIManager = GetUIManager();
	if (!UIManager || !UIManager->AreLayersReady())
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: UI Manager not ready or layers not initialized"));
		return false;
	}

	// Let the stack create the widget - NativeConstruct will be called automatically when added to viewport
	// Pass ContextData to UIManager so it can inject it after widget creation
	UCommonActivatableWidget* CreatedWidget = UIManager->PushWidgetToLayer(LayerTag, LayoutClass, ContextData);
	if (!CreatedWidget)
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: Failed to push layout to layer '%s'"),
		       *LayerTag.ToString());
		return false;
	}

	// Capture the created instance
	ActiveLayout = Cast<UUILayoutWidget>(CreatedWidget);
	if (!ActiveLayout)
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ApplyPolicyToLayer: Widget class '%s' is not a UUILayoutWidget"),
		       *LayoutClass->GetName());
		return false;
	}

	UE_LOG(LogUILayoutManager, Log, TEXT("ApplyPolicyToLayer: Layout widget '%s' created and pushed to layer '%s'"),
	       *LayoutClass->GetName(), *LayerTag.ToString());

	// Activate auto-slots if requested.
	// Use the async path so that if a widget class isn't resident yet it loads
	// asynchronously rather than blocking with LoadSynchronous+FlushAsyncLoading.
	// When classes are already preloaded the async path activates synchronously
	// (ActivateSlotAsync calls ActivateSlotInternal directly when IsValid()), so
	// there is no behavioral difference — only the fallback path is safer.
	if (bActivateAutoSlots)
	{
		TArray<FGameplayTag> AutoSlots = Policy->GetAutoActivateSlots();
		UE_LOG(LogUILayoutManager, Log, TEXT("ApplyPolicyToLayer: Activating %d auto-slots (async)"), AutoSlots.Num());

		for (const FGameplayTag& SlotTag : AutoSlots) { ActivateSlotAsync(SlotTag, false, FOnSlotActivatedAsync()); }
	}

	UE_LOG(LogUILayoutManager, Log, TEXT("ApplyPolicyToLayer: Policy applied successfully"));
	OnPolicyApplied.Broadcast(Policy, LayerTag);
	return true;
}

bool UUILayoutManagerSubsystem::ActivateSlot(FGameplayTag SlotTag) { return ActivateSlotInternal(SlotTag, nullptr); }

bool UUILayoutManagerSubsystem::ActivateSlotWithData(FGameplayTag SlotTag, UObject* Data)
{
	return ActivateSlotInternal(SlotTag, Data);
}

void UUILayoutManagerSubsystem::ActivateSlotAsync(FGameplayTag SlotTag, bool bSuspendInputUntilComplete,
                                                  FOnSlotActivatedAsync OnComplete)
{
	if (!SlotTag.IsValid())
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ActivateSlotAsync: Invalid slot tag"));
		OnComplete.ExecuteIfBound(SlotTag, nullptr);
		return;
	}

	if (!ActivePolicy || !ActiveLayout)
	{
		UE_LOG(LogUILayoutManager, Error,
		       TEXT("ActivateSlotAsync: No active policy/layout. Call ApplyPolicyToLayer first."));
		OnComplete.ExecuteIfBound(SlotTag, nullptr);
		return;
	}

	if (IsSlotActive(SlotTag))
	{
		UE_LOG(LogUILayoutManager, Warning, TEXT("ActivateSlotAsync: Slot '%s' already active"), *SlotTag.ToString());
		OnComplete.ExecuteIfBound(SlotTag, GetSlotWidget(SlotTag));
		return;
	}

	// Find the slot mapping
	FSlotWidgetMapping Mapping;
	if (!ActivePolicy->FindSlotMapping(SlotTag, Mapping))
	{
		UE_LOG(LogUILayoutManager, Warning, TEXT("ActivateSlotAsync: No slot mapping found for '%s'"),
		       *SlotTag.ToString());
		OnComplete.ExecuteIfBound(SlotTag, nullptr);
		return;
	}

	TSoftClassPtr<UUserWidget> WidgetClassPtr = Mapping.WidgetClass;
	if (WidgetClassPtr.IsNull())
	{
		OnComplete.ExecuteIfBound(SlotTag, nullptr);
		return;
	}

	// If already loaded, activate synchronously
	if (WidgetClassPtr.IsValid())
	{
		bool bSuccess = ActivateSlotInternal(SlotTag, nullptr);
		OnComplete.ExecuteIfBound(SlotTag, bSuccess ? GetSlotWidget(SlotTag) : nullptr);
		return;
	}

	// Suspend input if requested
	static FName NAME_LoadingSlotWidget("LoadingSlotWidget");
	FName SuspendToken = NAME_None;
	if (bSuspendInputUntilComplete)
	{
		if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetLocalPlayer()))
		{
			SuspendToken = NAME_LoadingSlotWidget;
			SuspendToken.SetNumber(FMath::Rand());
			InputSubsystem->SetInputTypeFilter(ECommonInputType::MouseAndKeyboard, SuspendToken, true);
			InputSubsystem->SetInputTypeFilter(ECommonInputType::Gamepad, SuspendToken, true);
			InputSubsystem->SetInputTypeFilter(ECommonInputType::Touch, SuspendToken, true);
		}
	}

	// Start async load
	FStreamableManager& StreamableManager = UAssetManager::Get().GetStreamableManager();
	TSharedPtr<FStreamableHandle> Handle = StreamableManager.RequestAsyncLoad(
		WidgetClassPtr.ToSoftObjectPath(),
		FStreamableDelegate::CreateWeakLambda(this, [this, SlotTag, SuspendToken, OnComplete]()
		{
			// Resume input
			if (SuspendToken != NAME_None)
			{
				if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(GetLocalPlayer()))
				{
					InputSubsystem->SetInputTypeFilter(ECommonInputType::MouseAndKeyboard, SuspendToken, false);
					InputSubsystem->SetInputTypeFilter(ECommonInputType::Gamepad, SuspendToken, false);
					InputSubsystem->SetInputTypeFilter(ECommonInputType::Touch, SuspendToken, false);
				}
			}

			// Remove from tracking
			AsyncLoadHandles.Remove(SlotTag);

			// Activate the slot now that class is loaded
			bool bSuccess = ActivateSlotInternal(SlotTag, nullptr);
			OnComplete.ExecuteIfBound(SlotTag, bSuccess ? GetSlotWidget(SlotTag) : nullptr);
		}));

	// Track the handle
	AsyncLoadHandles.Add(SlotTag, Handle);

	UE_LOG(LogUILayoutManager, Log, TEXT("ActivateSlotAsync: Started async load for slot '%s'"), *SlotTag.ToString());
}

bool UUILayoutManagerSubsystem::ActivateSlotInternal(FGameplayTag SlotTag, UObject* Data)
{
	if (!SlotTag.IsValid())
	{
		UE_LOG(LogUILayoutManager, Error, TEXT("ActivateSlotInternal: Invalid slot tag"));
		return false;
	}

	if (!ActivePolicy)
	{
		UE_LOG(LogUILayoutManager, Error,
		       TEXT("ActivateSlotInternal: No active policy. Call ApplyPolicyToLayer first."));
		return false;
	}

	if (!ActiveLayout)
	{
		UE_LOG(LogUILayoutManager, Error,
		       TEXT("ActivateSlotInternal: No active layout. Call ApplyPolicyToLayer first."));
		return false;
	}

	// Check if already active
	if (IsSlotActive(SlotTag))
	{
		// If providing new data, update the existing widget instead of failing
		if (Data)
		{
			UUserWidget* ExistingWidget = GetSlotWidget(SlotTag);
			if (ExistingWidget && ExistingWidget->Implements<USlotDataReceiver>())
			{
				ISlotDataReceiver::Execute_OnSlotActivatedWithData(ExistingWidget, Data);
				UE_LOG(LogUILayoutManager, Log, TEXT("ActivateSlotInternal: Updated slot '%s' with new data"),
				       *SlotTag.ToString());
				return true;
			}
		}
		UE_LOG(LogUILayoutManager, Warning, TEXT("ActivateSlotInternal: Slot '%s' already active"),
		       *SlotTag.ToString());
		return false;
	}

	// Find the slot mapping
	FSlotWidgetMapping Mapping;
	if (!ActivePolicy->FindSlotMapping(SlotTag, Mapping))
	{
		UE_LOG(LogUILayoutManager, Warning, TEXT("ActivateSlotInternal: No slot mapping found for '%s'"),
		       *SlotTag.ToString());
		return false;
	}

	// Load widget class
	TSoftClassPtr<UUserWidget> WidgetClassPtr = Mapping.WidgetClass;
	if (WidgetClassPtr.IsNull()) { return false; }

	TSubclassOf<UUserWidget> WidgetClass = WidgetClassPtr.LoadSynchronous();
	if (!WidgetClass) { return false; }

	UUserWidget* ActualWidget = ActiveLayout->AddWidgetToSlotByClass(SlotTag, WidgetClass);
	if (!IsValid(ActualWidget)) { return false; }

	// If the widget is a CommonActivatableWidget, activate it to trigger OnActivated events
	if (UCommonActivatableWidget* ActivatableWidget = Cast<UCommonActivatableWidget>(ActualWidget))
	{
		ActivatableWidget->ActivateWidget();
	}

	// If the widget implements ISlotDataReceiver and we have data, pass it
	if (Data && ActualWidget->Implements<USlotDataReceiver>())
	{
		ISlotDataReceiver::Execute_OnSlotActivatedWithData(ActualWidget, Data);
	}

	ActiveSlotWidgets.Add(SlotTag, ActualWidget);
	OnSlotActivated.Broadcast(SlotTag, ActualWidget);

	UE_LOG(LogUILayoutManager, Log, TEXT("ActivateSlotInternal: Activated slot '%s'"), *SlotTag.ToString());

	return true;
}

bool UUILayoutManagerSubsystem::DeactivateSlot(FGameplayTag SlotTag)
{
	if (!SlotTag.IsValid()) { return false; }

	if (!IsSlotActive(SlotTag)) { return false; }

	TObjectPtr<UUserWidget>* WidgetPtr = ActiveSlotWidgets.Find(SlotTag);
	if (!WidgetPtr || !WidgetPtr->Get()) { return false; }

	UUserWidget* Widget = WidgetPtr->Get();

	// Notify widget of impending deactivation via interface
	if (Widget->Implements<USlotDataReceiver>()) { ISlotDataReceiver::Execute_OnSlotDeactivating(Widget); }

	// If the widget is a CommonActivatableWidget, deactivate it to trigger OnDeactivated events
	if (UCommonActivatableWidget* ActivatableWidget = Cast<UCommonActivatableWidget>(Widget))
	{
		ActivatableWidget->DeactivateWidget();
	}

	// Remove from layout
	if (ActiveLayout) { ActiveLayout->RemoveWidgetFromSlot(SlotTag, Widget); }

	// Remove from tracking
	ActiveSlotWidgets.Remove(SlotTag);

	// Broadcast event
	OnSlotDeactivated.Broadcast(SlotTag, Widget);

	UE_LOG(LogUILayoutManager, Log, TEXT("DeactivateSlot: Deactivated slot '%s'"), *SlotTag.ToString());
	return true;
}

bool UUILayoutManagerSubsystem::IsSlotActive(FGameplayTag SlotTag) const { return ActiveSlotWidgets.Contains(SlotTag); }

TArray<FGameplayTag> UUILayoutManagerSubsystem::GetActiveSlots() const
{
	TArray<FGameplayTag> ActiveSlots;
	ActiveSlotWidgets.GetKeys(ActiveSlots);
	return ActiveSlots;
}

UUserWidget* UUILayoutManagerSubsystem::GetSlotWidget(FGameplayTag SlotTag) const
{
	const TObjectPtr<UUserWidget>* FoundWidget = ActiveSlotWidgets.Find(SlotTag);
	return FoundWidget ? FoundWidget->Get() : nullptr;
}

void UUILayoutManagerSubsystem::PreloadPolicyAssets(UUILayoutPolicy* Policy)
{
	if (!Policy) { return; }

	TArray<FSoftObjectPath> PathsToLoad;

	if (!Policy->LayoutClass.IsNull()) { PathsToLoad.Add(Policy->LayoutClass.ToSoftObjectPath()); }

	for (const FSlotWidgetMapping& Mapping : Policy->SlotMappings)
	{
		if (!Mapping.WidgetClass.IsNull()) { PathsToLoad.Add(Mapping.WidgetClass.ToSoftObjectPath()); }
	}

	if (PathsToLoad.Num() == 0) { return; }

	UE_LOG(LogUILayoutManager, Log, TEXT("PreloadPolicyAssets: Kicking off async preload for %d assets"),
	       PathsToLoad.Num());

	FStreamableManager& SM = UAssetManager::Get().GetStreamableManager();
	PolicyPreloadHandle = SM.RequestAsyncLoad(PathsToLoad, FStreamableDelegate());
}

void UUILayoutManagerSubsystem::ClearLayout()
{
	ActivePolicy = nullptr;

	// Deactivate all slots
	TArray<FGameplayTag> ActiveSlots = GetActiveSlots();
	for (const FGameplayTag& SlotTag : ActiveSlots) { DeactivateSlot(SlotTag); }

	// Remove layout from layer
	if (ActiveLayout && CurrentLayerTag.IsValid())
	{
		UUIManagerSubsystem* UIManager = GetUIManager();
		if (UIManager) { UIManager->ClearLayer(CurrentLayerTag); }
	}

	ActiveLayout = nullptr;
	ActivePolicy = nullptr;
	CurrentLayerTag = FGameplayTag();

	UE_LOG(LogUILayoutManager, Log, TEXT("ClearLayout: Layout cleared"));
}

UUIManagerSubsystem* UUILayoutManagerSubsystem::GetUIManager() const
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!LocalPlayer) { return nullptr; }

	UGameInstance* GameInstance = LocalPlayer->GetGameInstance();
	if (!GameInstance) { return nullptr; }

	return GameInstance->GetSubsystem<UUIManagerSubsystem>();
}
