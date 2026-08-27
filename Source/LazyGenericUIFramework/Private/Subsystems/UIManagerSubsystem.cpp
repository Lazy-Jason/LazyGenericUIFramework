// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "Subsystems/UIManagerSubsystem.h"
#include "LazyGenericUIFrameworkLog.h"
#include "HAL/IConsoleManager.h"
#include "Settings/UILayerSettings.h"
#include "Widgets/UIHudBase.h"
#include "UI/UILayerDefinition.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Widgets/ULazyActivatableWidget.h"
#include "CommonActivatableWidget.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/ISlotDataReceiver.h"

// ... existing code ...

static TAutoConsoleVariable<int32> CVarLazyUIShowDebug(
	TEXT("LazyUI.ShowDebug"),
	0,
	TEXT("Toggles UI Debug Overlay and Verbose Logging.\n")
		TEXT("0: Disabled\n")
			TEXT("1: Enabled"),
	ECVF_Default);

void UUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UE_LOG(LogUIManager, Log, TEXT("UI Manager Subsystem initialized"));
	bIsInitialized = true;

	// Initialize Ticker
	// We don't need to do anything here as FTickableGameObject handles registration
}

void UUIManagerSubsystem::Deinitialize()
{
	UE_LOG(LogUIManager, Log, TEXT("UI Manager Subsystem deinitialized"));
	bIsInitialized = false;
	Super::Deinitialize();
}

void UUIManagerSubsystem::Tick(float DeltaTime)
{
	// Debug overlay when CVAR is enabled
	if (!GEngine)
	{
		return;
	}

	int32 Key = 5000; // Use high key range to avoid conflicts

	GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Cyan,
		TEXT("========== LazyUI Debug =========="));

	// Show registered layers count
	GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::White,
		FString::Printf(TEXT("Registered Layers: %d"), RegisteredLayers.Num()));

	// Find highest active layer (layer with active widget that isn't a stub)
	FGameplayTag			  HighestActiveLayer;
	int32					  HighestZOrder = -1;
	UCommonActivatableWidget* HighestActiveWidget = nullptr;

	// Also collect ALL active layers for display
	TArray<FString> ActiveLayerInfo;

	if (const UUILayerSettings* Settings = UUILayerSettings::Get())
	{
		for (const auto& Pair : RegisteredLayers)
		{
			if (UCommonActivatableWidgetStack* Stack = Pair.Value)
			{
				UCommonActivatableWidget* ActiveWidget = Stack->GetActiveWidget();
				if (ActiveWidget)
				{
					const UUILayerDefinition* LayerDef = Settings->GetLayerDefinition(Pair.Key);
					int32					  ZOrder = LayerDef ? LayerDef->ZOrder : -1;

					FString WidgetName = ActiveWidget->GetName();

					// Add to active layer info for display
					ActiveLayerInfo.Add(FString::Printf(TEXT("  %s (Z:%d) -> %s"),
						*Pair.Key.ToString(), ZOrder, *WidgetName));

					// Track highest ZOrder active layer
					if (ZOrder > HighestZOrder)
					{
						HighestZOrder = ZOrder;
						HighestActiveLayer = Pair.Key;
						HighestActiveWidget = ActiveWidget;
					}
				}
			}
		}
	}

	// Display all active layers
	GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::White,
		FString::Printf(TEXT("Active Layers: %d"), ActiveLayerInfo.Num()));
	for (const FString& Info : ActiveLayerInfo)
	{
		GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Silver, Info);
	}

	// Display highest active layer info (non-stub)
	if (HighestActiveLayer.IsValid())
	{
		const UUILayerDefinition* LayerDef = GetLayerDefinition(HighestActiveLayer);
		const TCHAR*			  ModeStr = TEXT("???");
		if (LayerDef)
		{
			switch (LayerDef->InputMode)
			{
				case ECommonInputMode::Menu:
					ModeStr = TEXT("MENU");
					break;
				case ECommonInputMode::Game:
					ModeStr = TEXT("GAME");
					break;
				case ECommonInputMode::All:
					ModeStr = TEXT("GAME+MENU");
					break;
			}
		}

		GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Yellow,
			FString::Printf(
				TEXT("*** CONTROLLING: %s (Z:%d) ***"), *HighestActiveLayer.ToString(),
				HighestZOrder));
		GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Yellow,
			FString::Printf(TEXT("Widget: %s"), *HighestActiveWidget->GetName()));
		GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Green,
			FString::Printf(TEXT("Layer InputMode: %s"), ModeStr));
		GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Green,
			FString::Printf(
				TEXT("Show Cursor: %s"),
				LayerDef && LayerDef->bShowMouseCursor ? TEXT("YES") : TEXT("NO")));
	}
	else
	{
		GEngine->AddOnScreenDebugMessage(Key++, 0.f, FColor::Red,
			TEXT("No active layer with real widgets"));
	}
}

bool UUIManagerSubsystem::IsTickable() const
{
	// Only tick if we have something to do (like debug info)
	return CVarLazyUIShowDebug.GetValueOnGameThread() > 0;
}

TStatId UUIManagerSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UUIManagerSubsystem, STATGROUP_Tickables);
}

void UUIManagerSubsystem::ToggleUIDebug(bool bEnable)
{
	CVarLazyUIShowDebug.AsVariable()->Set(bEnable ? 1 : 0);
	UE_LOG(LogUIManager, Log, TEXT("UI Debug Info: %s"), bEnable ? TEXT("ENABLED") : TEXT("DISABLED"));
}

void UUIManagerSubsystem::InitializeLayers()
{
	UE_LOG(LogUIManager, Log, TEXT("InitializeLayers: Started"));

	// Check if already initialized?
	// No, allow re-init logic if verified correctly.

	// We delegate the actual layer creation to the HUD because the HUD owns the widgets.
	// But we can trigger the HUD to do it if it hasn't already.
	if (GameHud)
	{
		GameHud->InitializeLayers();
	}
	else
	{
		// This might happen if called before HUD is registered.
		// RegisterGameHud will call InitializeLayers on the HUD.
		UE_LOG(LogUIManager, Warning,
			TEXT("InitializeLayers: No GameHUD registered yet. Layers will be initialized when HUD registers."));
	}

	UE_LOG(LogUIManager, Log, TEXT("InitializeLayers: Initialization complete"));
}

void UUIManagerSubsystem::RegisterGameHud(UUIHudBase* InGameHud)
{
	if (!IsValid(InGameHud))
	{
		return;
	}

	GameHud = InGameHud;
	UE_LOG(LogUIManager, Log, TEXT("RegisterGameHud: Game HUD registered"));

	// Bind to HUD delegates if needed
	GameHud->OnLayersInitializedDelegate.AddDynamic(this, &UUIManagerSubsystem::OnLayersReady_Internal);
}

// Helper for delegate binding
void UUIManagerSubsystem::OnLayersReady_Internal()
{
	UE_LOG(LogUIManager, Log,
		TEXT("OnLayersReady_Internal: HUD confirms layers are initialized. Broadcasting OnLayersReady."));
	bLayersReady = true;
	OnLayersReady.Broadcast();
}

void UUIManagerSubsystem::UnregisterGameHud()
{
	if (GameHud)
	{
		GameHud->OnLayersInitializedDelegate.RemoveAll(this);
		GameHud = nullptr;
		UE_LOG(LogUIManager, Log, TEXT("UnregisterGameHud: Game HUD unregistered"));
	}

	// Also clear layers since they are owned by HUD
	RegisteredLayers.Empty();
	bLayersReady = false;
}

void UUIManagerSubsystem::RegisterLayer(FGameplayTag LayerTag, UCommonActivatableWidgetStack* Stack)
{
	if (!LayerTag.IsValid() || !Stack)
	{
		return;
	}

	RegisteredLayers.Add(LayerTag, Stack);
	UE_LOG(LogUIManager, Log, TEXT("RegisterLayer: Registered layer '%s'"), *LayerTag.ToString());

	// Check if all layers are ready
	// We can count expected layers vs registered layers
	if (const UUILayerSettings* Settings = UUILayerSettings::Get())
	{
		int32 ExpectedCount = Settings->GetAllLayerDefinitions().Num();
		if (RegisteredLayers.Num() >= ExpectedCount)
		{
			if (!bLayersReady)
			{
				bLayersReady = true;
				UE_LOG(LogUIManager, Log, TEXT("RegisterLayer: All layers ready! Broadcasting OnLayersReady event"));
				OnLayersReady.Broadcast();
			}
		}
	}
}

void UUIManagerSubsystem::UnregisterLayer(FGameplayTag LayerTag)
{
	if (RegisteredLayers.Remove(LayerTag) > 0)
	{
		UE_LOG(LogUIManager, Log, TEXT("UnregisterLayer: Unregistered layer '%s'"), *LayerTag.ToString());
	}
}

UCommonActivatableWidgetStack* UUIManagerSubsystem::GetLayer(FGameplayTag LayerTag) const
{
	if (const TObjectPtr<UCommonActivatableWidgetStack>* FoundStack = RegisteredLayers.Find(LayerTag))
	{
		return FoundStack->Get();
	}
	return nullptr;
}

UUILayerDefinition* UUIManagerSubsystem::GetLayerDefinition(FGameplayTag LayerTag) const
{
	if (const UUILayerSettings* Settings = UUILayerSettings::Get())
	{
		return Settings->GetLayerDefinition(LayerTag);
	}
	return nullptr;
}

bool UUIManagerSubsystem::IsLayerRegistered(FGameplayTag LayerTag) const
{
	return RegisteredLayers.Contains(LayerTag);
}

FGameplayTag UUIManagerSubsystem::GetLayerTagForStack(const UCommonActivatableWidgetStack* Stack) const
{
	if (!Stack)
	{
		return FGameplayTag::EmptyTag;
	}

	for (const auto& Pair : RegisteredLayers)
	{
		if (Pair.Value == Stack)
		{
			return Pair.Key;
		}
	}

	return FGameplayTag::EmptyTag;
}

UCommonActivatableWidget* UUIManagerSubsystem::PushWidgetToLayer(FGameplayTag LayerTag,
	TSubclassOf<UCommonActivatableWidget>									  WidgetClass,
	UObject*																  ContextData,
	bool																	  bSuspendInputUntilComplete)
{
	UCommonActivatableWidgetStack* Stack = GetLayer(LayerTag);
	if (!Stack)
	{
		UE_LOG(LogUIManager, Error, TEXT("PushWidgetToLayer: Layer '%s' not found!"), *LayerTag.ToString());
		return nullptr;
	}

	if (!WidgetClass)
	{
		UE_LOG(LogUIManager, Error, TEXT("PushWidgetToLayer: Invalid widget class!"));
		return nullptr;
	}

	// Convert simplified signature to CommonUI's expected signature if needed,
	// or use AddWidget directly. UCommonActivatableWidgetStack::AddWidget takes a subclass.
	UCommonActivatableWidget* Widget = Stack->AddWidget(WidgetClass);

	if (Widget)
	{
		// Set the owning layer tag so GetDesiredInputConfig works correctly
		if (ULazyActivatableWidget* LazyWidget = Cast<ULazyActivatableWidget>(Widget))
		{
			LazyWidget->SetOwningLayerTag(LayerTag);
			UE_LOG(LogUIManager, Log, TEXT("PushWidgetToLayer: Set OwningLayerTag '%s' on widget '%s'"),
				*LayerTag.ToString(), *Widget->GetName());
		}

		// If the widget implements ISlotDataReceiver and we have context data, inject it
		if (ContextData && Widget->Implements<USlotDataReceiver>())
		{
			ISlotDataReceiver::Execute_OnSlotActivatedWithData(Widget, ContextData);
			UE_LOG(LogUIManager, Log, TEXT("PushWidgetToLayer: Injected context data into widget '%s'"), *Widget->GetName());
		}

		UE_LOG(LogUIManager, Log, TEXT("PushWidgetToLayer: Pushed widget '%s' to layer '%s'"),
			*Widget->GetName(), *LayerTag.ToString());

		OnWidgetPushedToLayer.Broadcast(LayerTag, Widget, Stack);

		// Refresh input config - this layer may now be highest priority
		RefreshActiveLayerConfig();
	}

	return Widget;
}

void UUIManagerSubsystem::PushWidgetInstanceToLayer(FGameplayTag LayerTag, UCommonActivatableWidget* Widget,
	bool bSuspendInputUntilComplete)
{
	// Stacks typically create the widget themselves. Pushing an existing instance is tricky with ActivatableWidgetStack.
	// CommonActivatableWidgetContainerBase::AddWidget usually takes a class.
	// If we really need to push an instance, we might need to modify the stack or use a specific method if available.
	// For standard CommonUI Stacks, pushing an instance is not the standard flow (they manage lifetime).

	// However, if the widget is not parented, we might be able to add it?
	// UCommonActivatableWidgetStack inherits from UCommonActivatableWidgetContainerBase.
	// Looking at the API, it prefers AddWidget handling creation.

	UE_LOG(LogUIManager, Warning,
		TEXT(
			"PushWidgetInstanceToLayer: Not fully supported by standard Stacks. Prefer using PushWidgetToLayer with class."));
}

bool UUIManagerSubsystem::PopWidgetFromLayer(FGameplayTag LayerTag)
{
	UCommonActivatableWidgetStack* Stack = GetLayer(LayerTag);
	if (!Stack)
	{
		return false;
	}

	UCommonActivatableWidget* ActiveWidget = Stack->GetActiveWidget();
	if (ActiveWidget)
	{
		ActiveWidget->DeactivateWidget();
		// Stack should handle removal/destruction if configured to do so
		UE_LOG(LogUIManager, Log, TEXT("PopWidgetFromLayer: Popped widget '%s' from layer '%s'"),
			*ActiveWidget->GetName(), *LayerTag.ToString());

		// Refresh input config - pass the popped layer to exclude it (timing: GetActiveWidget still returns it)
		RefreshActiveLayerConfig(LayerTag);
		return true;
	}

	return false;
}

void UUIManagerSubsystem::ClearLayer(FGameplayTag LayerTag)
{
	UCommonActivatableWidgetStack* Stack = GetLayer(LayerTag);
	if (Stack)
	{
		Stack->ClearWidgets();
		UE_LOG(LogUIManager, Log, TEXT("ClearLayer: Cleared layer '%s'"), *LayerTag.ToString());
		OnLayerCleared.Broadcast(LayerTag, Stack);
	}
}

void UUIManagerSubsystem::ClearAllLayers()
{
	for (auto& Pair : RegisteredLayers)
	{
		if (UCommonActivatableWidgetStack* Stack = Pair.Value)
		{
			Stack->ClearWidgets();
		}
	}
	UE_LOG(LogUIManager, Log, TEXT("ClearAllLayers: All layers cleared"));
}

TArray<FGameplayTag> UUIManagerSubsystem::GetAllLayerTags() const
{
	TArray<FGameplayTag> Tags;
	RegisteredLayers.GetKeys(Tags);
	return Tags;
}

UCommonActivatableWidget* UUIManagerSubsystem::FindWidgetInLayers(
	TSubclassOf<UCommonActivatableWidget> WidgetClass) const
{
	for (const auto& Pair : RegisteredLayers)
	{
		if (UCommonActivatableWidgetStack* Stack = Pair.Value)
		{
			// Iterate children of stack?
			// Check Active Widget first
			UCommonActivatableWidget* ActiveWidget = Stack->GetActiveWidget();
			if (ActiveWidget && ActiveWidget->IsA(WidgetClass))
			{
				return ActiveWidget;
			}

			// Deep search logic implies iterating GetAllWidgets() if available
			// For now, checking active is the primary use case
		}
	}
	return nullptr;
}

UCommonActivatableWidget* UUIManagerSubsystem::FindWidgetInLayer(FGameplayTag LayerTag,
	TSubclassOf<UCommonActivatableWidget>									  WidgetClass)
	const
{
	if (UCommonActivatableWidgetStack* Stack = GetLayer(LayerTag))
	{
		UCommonActivatableWidget* ActiveWidget = Stack->GetActiveWidget();
		if (ActiveWidget && ActiveWidget->IsA(WidgetClass))
		{
			return ActiveWidget;
		}
	}
	return nullptr;
}

ULocalPlayer* UUIManagerSubsystem::GetLocalPlayer() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetFirstGamePlayer();
	}
	return nullptr;
}

void UUIManagerSubsystem::RefreshActiveLayerConfig(FGameplayTag ExcludeLayer)
{
	const UUILayerSettings* Settings = UUILayerSettings::Get();
	if (!Settings)
	{
		return;
	}

	UE_LOG(LogUIManager, Log, TEXT("[RefreshActiveLayerConfig] Checking %d registered layers (Excluding: %s)"),
		RegisteredLayers.Num(),
		ExcludeLayer.IsValid() ? *ExcludeLayer.ToString() : TEXT("NONE"));

	// Find highest ZOrder active layer
	FGameplayTag HighestActiveLayer;
	int32		 HighestZOrder = -1;

	for (const auto& Pair : RegisteredLayers)
	{
		// Skip the excluded layer (used when popping - GetActiveWidget still returns it due to timing)
		if (Pair.Key == ExcludeLayer)
		{
			UE_LOG(LogUIManager, Log, TEXT("  Layer %s: SKIPPED (excluded)"), *Pair.Key.ToString());
			continue;
		}

		if (UCommonActivatableWidgetStack* Stack = Pair.Value)
		{
			UCommonActivatableWidget* ActiveWidget = Stack->GetActiveWidget();

			// Debug: Log what each stack reports
			UE_LOG(LogUIManager, Log, TEXT("  Layer %s: GetActiveWidget() = %s"),
				*Pair.Key.ToString(),
				ActiveWidget ? *ActiveWidget->GetName() : TEXT("nullptr"));

			if (ActiveWidget)
			{
				if (const UUILayerDefinition* LayerDef = Settings->GetLayerDefinition(Pair.Key))
				{
					if (LayerDef->ZOrder > HighestZOrder)
					{
						HighestZOrder = LayerDef->ZOrder;
						HighestActiveLayer = Pair.Key;
					}
				}
			}
		}
	}

	UE_LOG(LogUIManager, Log, TEXT("[RefreshActiveLayerConfig] Highest: %s (Z:%d), Current: %s"),
		HighestActiveLayer.IsValid() ? *HighestActiveLayer.ToString() : TEXT("NONE"),
		HighestZOrder,
		CurrentControllingLayer.IsValid() ? *CurrentControllingLayer.ToString() : TEXT("NONE"));

	// Only apply if controlling layer changed
	if (HighestActiveLayer != CurrentControllingLayer)
	{
		CurrentControllingLayer = HighestActiveLayer;

		if (HighestActiveLayer.IsValid())
		{
			if (const UUILayerDefinition* LayerDef = Settings->GetLayerDefinition(HighestActiveLayer))
			{
				ApplyLayerConfig(LayerDef);
			}
		}
		else
		{
			// No active layers - apply game defaults (no cursor, game input)
			if (ULocalPlayer* LP = GetLocalPlayer())
			{
				if (APlayerController* PC = LP->GetPlayerController(GetWorld()))
				{
					PC->bShowMouseCursor = false;
					UE_LOG(LogUIManager, Log, TEXT("[LayerConfig] No active layers - cursor hidden"));
				}
			}
		}
	}
}

void UUIManagerSubsystem::ApplyLayerConfig(const UUILayerDefinition* LayerDef)
{
	if (!LayerDef)
	{
		return;
	}

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (APlayerController* PC = LP->GetPlayerController(GetWorld()))
		{
			PC->bShowMouseCursor = LayerDef->bShowMouseCursor;

			UE_LOG(LogUIManager, Log, TEXT("[LayerConfig] Applied %s (Z:%d): Cursor=%s"),
				*LayerDef->LayerTag.ToString(),
				LayerDef->ZOrder,
				LayerDef->bShowMouseCursor ? TEXT("SHOW") : TEXT("HIDE"));
		}
	}
}
