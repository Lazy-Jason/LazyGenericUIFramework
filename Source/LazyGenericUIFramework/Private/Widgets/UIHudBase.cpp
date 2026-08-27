// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "Widgets/UIHudBase.h"
#include "Subsystems/UIManagerSubsystem.h"
#include "UI/UILayerDefinition.h"
#include "Settings/UILayerSettings.h"
#include "LazyGenericUIFrameworkLog.h"
#include "CommonActivatableWidget.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Components/PanelWidget.h"
#include "Components/OverlaySlot.h"
#include "Components/CanvasPanelSlot.h"
#include "Engine/GameInstance.h"
#include "Widgets/ULazyLayerStack.h"

UUIHudBase::UUIHudBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bLayersInitialized = false;
}

void UUIHudBase::NativeConstruct()
{
	Super::NativeConstruct();

	UE_LOG(LogUIManager, Log, TEXT("GameHud: NativeConstruct"));

	// Get UI Manager
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		CachedUIManager = GameInstance->GetSubsystem<UUIManagerSubsystem>();
		if (CachedUIManager)
		{
			// Register this HUD with the subsystem
			CachedUIManager->RegisterGameHud(this);

			// Initialize layers
			InitializeLayers();
		}
		else
		{
			UE_LOG(LogUIManager, Error, TEXT("GameHud: Failed to get UI Manager Subsystem"));
		}
	}
}

void UUIHudBase::NativeDestruct()
{
	UE_LOG(LogUIManager, Log, TEXT("GameHud: NativeDestruct"));

	// Unregister from UI Manager
	if (CachedUIManager)
	{
		CachedUIManager->UnregisterGameHud();
		CachedUIManager = nullptr;
	}

	// Clear layers
	Layers.Empty();
	bLayersInitialized = false;

	Super::NativeDestruct();
}

UPanelWidget* UUIHudBase::GetLayerContainer_Implementation()
{
	// Default implementation returns nullptr
	// This MUST be overridden in Blueprint to return the actual container widget
	UE_LOG(LogUIManager, Warning, TEXT("GetLayerContainer: Not implemented! Override this in Blueprint to return your layer container widget."));
	return nullptr;
}

void UUIHudBase::OnLayersInitialized_Implementation()
{
	// Default implementation does nothing
	// Override in Blueprint for post-initialization logic
	UE_LOG(LogUIManager, Verbose, TEXT("OnLayersInitialized: Called (default implementation)"));
}

void UUIHudBase::InitializeLayers()
{
	if (bLayersInitialized)
	{
		UE_LOG(LogUIManager, Warning, TEXT("InitializeLayers: Already initialized"));
		return;
	}

	// Get the layer container
	UPanelWidget* Container = GetLayerContainer();
	if (!Container)
	{
		UE_LOG(LogUIManager, Error, TEXT("InitializeLayers: No layer container provided. Override GetLayerContainer() in Blueprint!"));
		return;
	}

	// Get layer settings
	const UUILayerSettings* Settings = UUILayerSettings::Get();
	if (!Settings)
	{
		UE_LOG(LogUIManager, Error, TEXT("InitializeLayers: Failed to get UI Layer Settings"));
		return;
	}

	// Get all layer definitions sorted by ZOrder
	TArray<UUILayerDefinition*> LayerDefinitions = Settings->GetAllLayerDefinitions(true);
	if (LayerDefinitions.Num() == 0)
	{
		UE_LOG(LogUIManager, Warning, TEXT("InitializeLayers: No layers defined in settings"));
		bLayersInitialized = true; // Mark as initialized anyway
		OnLayersInitialized();
		return;
	}

	UE_LOG(LogUIManager, Log, TEXT("InitializeLayers: Creating %d layers"), LayerDefinitions.Num());

	// Create and register each layer
	for (UUILayerDefinition* LayerDef : LayerDefinitions)
	{
		if (!LayerDef || !LayerDef->LayerTag.IsValid())
		{
			UE_LOG(LogUIManager, Warning, TEXT("InitializeLayers: Skipping invalid layer definition"));
			continue;
		}

		// Create the widget stack
		UCommonActivatableWidgetStack* Stack = CreateLayerStack(LayerDef);
		if (!Stack)
		{
			UE_LOG(LogUIManager, Error, TEXT("InitializeLayers: Failed to create stack for layer '%s'"),
				*LayerDef->LayerTag.ToString());
			continue;
		}

		// Configure the stack
		ConfigureLayerStack(Stack, LayerDef);

		// Add to container
		UPanelSlot* NewSlot = Container->AddChild(Stack);

		// Set ZOrder based on layer definition
		if (UOverlaySlot* OverlaySlot = Cast<UOverlaySlot>(NewSlot))
		{
			OverlaySlot->SetVerticalAlignment(VAlign_Fill);
			OverlaySlot->SetHorizontalAlignment(HAlign_Fill);
			// Note: UOverlaySlot doesn't support ZOrder in UE5
			// Layers are stacked in the order they're added
			UE_LOG(LogUIManager, Verbose, TEXT("InitializeLayers: Added to overlay (no ZOrder support)"));
		}
		else if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(NewSlot))
		{
			CanvasSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			CanvasSlot->SetOffsets(FMargin(0.0f, 0.0f, 0.0f, 0.0f));
			CanvasSlot->SetZOrder(LayerDef->ZOrder);
		}

		// Store locally
		Layers.Add(LayerDef->LayerTag, Stack);

		// Register with UI Manager
		if (CachedUIManager)
		{
			CachedUIManager->RegisterLayer(LayerDef->LayerTag, Stack);
		}

		UE_LOG(LogUIManager, Log, TEXT("InitializeLayers: Created layer '%s' (ZOrder: %d)"),
			*LayerDef->LayerTag.ToString(), LayerDef->ZOrder);
	}

	bLayersInitialized = true;
	UE_LOG(LogUIManager, Log, TEXT("InitializeLayers: Initialization complete"));

	// Notify that layers are ready
	OnLayersInitialized();
}

UCommonActivatableWidgetStack* UUIHudBase::GetLayer(FGameplayTag LayerTag) const
{
	if (!LayerTag.IsValid())
	{
		UE_LOG(LogUIManager, Warning, TEXT("GetLayer: Invalid layer tag"));
		return nullptr;
	}

	const TObjectPtr<UCommonActivatableWidgetStack>* FoundStack = Layers.Find(LayerTag);
	if (FoundStack && FoundStack->Get())
	{
		return FoundStack->Get();
	}

	// Try to get from UI Manager as fallback
	if (CachedUIManager)
	{
		return CachedUIManager->GetLayer(LayerTag);
	}

	return nullptr;
}

UUIManagerSubsystem* UUIHudBase::GetUIManager() const
{
	if (CachedUIManager)
	{
		return CachedUIManager;
	}

	// Try to get it if not cached
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		return GameInstance->GetSubsystem<UUIManagerSubsystem>();
	}

	return nullptr;
}

UCommonActivatableWidget* UUIHudBase::PushWidgetToLayer(FGameplayTag LayerTag, TSubclassOf<UCommonActivatableWidget> WidgetClass)
{
	UUIManagerSubsystem* UIManager = GetUIManager();
	if (!UIManager)
	{
		UE_LOG(LogUIManager, Error, TEXT("PushWidgetToLayer: No UI Manager available"));
		return nullptr;
	}

	return UIManager->PushWidgetToLayer(LayerTag, WidgetClass);
}

void UUIHudBase::ClearLayer(FGameplayTag LayerTag)
{
	UUIManagerSubsystem* UIManager = GetUIManager();
	if (!UIManager)
	{
		UE_LOG(LogUIManager, Error, TEXT("ClearLayer: No UI Manager available"));
		return;
	}

	UIManager->ClearLayer(LayerTag);
}

UCommonActivatableWidgetStack* UUIHudBase::CreateLayerStack_Implementation(UUILayerDefinition* LayerDefinition)
{
	if (!IsValid(LayerDefinition))
		return nullptr;

	// Use custom stack class if provided, otherwise use default ULazyLayerStack
	TSubclassOf<UCommonActivatableWidgetStack> StackClass;
	if (LayerDefinition->CustomStackClass)
	{
		StackClass = LayerDefinition->CustomStackClass;
		UE_LOG(LogUIManager, Log, TEXT("CreateLayerStack: Using custom stack class '%s' for layer '%s'"),
			*StackClass->GetName(), *LayerDefinition->LayerTag.ToString());
	}
	else
	{
		StackClass = ULazyLayerStack::StaticClass();
	}

	// Create the widget stack
	UCommonActivatableWidgetStack* Stack = WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(StackClass);
	if (!IsValid(Stack))
	{
		UE_LOG(LogUIManager, Error, TEXT("CreateLayerStack: Failed to create widget stack for layer '%s'"),
			*LayerDefinition->LayerTag.ToString());
		return nullptr;
	}

	// If it is our custom stack, set the layer tag
	if (ULazyLayerStack* LazyStack = Cast<ULazyLayerStack>(Stack))
	{
		LazyStack->LayerTag = LayerDefinition->LayerTag;
	}

	return Stack;
}

void UUIHudBase::ConfigureLayerStack_Implementation(UCommonActivatableWidgetStack* Stack, UUILayerDefinition* LayerDefinition)
{
	if (!Stack || !LayerDefinition)
		return;

	// Set transition duration
	Stack->SetTransitionDuration(0.3);

	// Note: RootContentWidgetClass is a design-time property (EditAnywhere, private)
	// It cannot be set programmatically. If needed, create Blueprint subclasses of
	// UCommonActivatableWidgetStack with RootContentWidgetClass pre-configured,
	// then reference those Blueprint classes in UILayerDefinition.
	//
	// For now, we rely on widgets implementing GetDesiredInputConfig() properly.
	// The action router will query the active widget for its input configuration.

	UE_LOG(LogUIManager, Verbose, TEXT("ConfigureLayerStack: Configured stack for layer '%s'"),
		*LayerDefinition->LayerTag.ToString());
}
