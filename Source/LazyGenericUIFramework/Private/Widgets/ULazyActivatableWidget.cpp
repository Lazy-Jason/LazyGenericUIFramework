#include "Widgets/ULazyActivatableWidget.h"
#include "Widgets/ULazyLayerStack.h"
#include "Settings/UILayerSettings.h"
#include "UI/UILayerDefinition.h"
#include "Subsystems/UIManagerSubsystem.h"
#include "Engine/GameInstance.h"
#include "LazyGenericUIFrameworkLog.h"

TOptional<FUIInputConfig> ULazyActivatableWidget::GetDesiredInputConfig() const
{
	// Resolve which layer this widget belongs to
	FGameplayTag ResolvedLayerTag = ResolveOwningLayer();

	if (!ResolvedLayerTag.IsValid())
	{
		UE_LOG(LogUIManager, Warning, TEXT("[LazyInput] %s could not determine Layer - no input config"), *GetName());
		return TOptional<FUIInputConfig>(); // Return empty - let parent widget control input
	}

	// Get input config from layer definition
	if (const UUILayerSettings* Settings = UUILayerSettings::Get())
	{
		if (const UUILayerDefinition* LayerDef = Settings->GetLayerDefinition(ResolvedLayerTag))
		{
			// Construct config with: InputMode, CaptueMode, HideCursorDuringCapture
			// Note: bHideCursorDuringCapture = !bShowMouseCursor
			return FUIInputConfig(LayerDef->InputMode, LayerDef->MouseCaptureMode, !LayerDef->bShowMouseCursor);
		}
	}

	return TOptional<FUIInputConfig>();
}

FGameplayTag ULazyActivatableWidget::ResolveOwningLayer() const
{
	// 1. Already cached
	if (OwningLayerTag.IsValid())
	{
		return OwningLayerTag;
	}

	// 2. Inherit from parent in hierarchy (for slot widgets inside layouts)
	FGameplayTag InheritedTag = FindLayerTagInParentHierarchy();
	if (InheritedTag.IsValid())
	{
		const_cast<ULazyActivatableWidget*>(this)->OwningLayerTag = InheritedTag;
		return InheritedTag;
	}

	// 3. Search stacks (for widgets pushed directly)
	FGameplayTag StackTag = FindLayerTagViaStackSearch();
	if (StackTag.IsValid())
	{
		const_cast<ULazyActivatableWidget*>(this)->OwningLayerTag = StackTag;
		return StackTag;
	}

	return FGameplayTag();
}

FGameplayTag ULazyActivatableWidget::FindLayerTagInParentHierarchy() const
{
	const UWidget* CurrentWidget = this;

	while (CurrentWidget)
	{
		// 1. Check if potential parent is a LazyActivatable with valid layer
		if (const ULazyActivatableWidget* ParentLazy = Cast<ULazyActivatableWidget>(CurrentWidget))
		{
			// Skip self on first check (unless we are checking after a hierarchy jump)
			if (ParentLazy != this && ParentLazy->OwningLayerTag.IsValid())
			{
				return ParentLazy->OwningLayerTag;
			}
		}

		// 2. Try to go up the layout hierarchy
		if (UWidget* LayoutParent = CurrentWidget->GetParent())
		{
			CurrentWidget = LayoutParent;
		}
		else
		{
			// 3. If no layout parent, we might be at the root of a UserWidget tree.
			// Try to cross the boundary to the owning UUserWidget.
			UObject* Outer = CurrentWidget->GetOuter();

			// If Outer is a WidgetTree, the Outer of that is the UserWidget
			if (Outer && Outer->IsA<UWidgetTree>())
			{
				Outer = Outer->GetOuter();
			}

			// If we found a Widget (which UserWidget is), continue from there
			if (UWidget* OwningWidget = Cast<UWidget>(Outer))
			{
				CurrentWidget = OwningWidget;
			}
			else
			{
				// End of the line
				break;
			}
		}
	}
	return FGameplayTag();
}

FGameplayTag ULazyActivatableWidget::FindLayerTagViaStackSearch() const
{
	const UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return FGameplayTag();
	}

	const UUIManagerSubsystem* UIManager = GI->GetSubsystem<UUIManagerSubsystem>();
	if (!UIManager)
	{
		return FGameplayTag();
	}

	for (const FGameplayTag& LayerTag : UIManager->GetAllLayerTags())
	{
		if (UCommonActivatableWidgetStack* Stack = UIManager->GetLayer(LayerTag))
		{
			if (Stack->GetActiveWidget() == this)
			{
				return LayerTag;
			}
		}
	}

	return FGameplayTag();
}

void ULazyActivatableWidget::NativeOnActivated()
{
	Super::NativeOnActivated();

	auto Config = GetDesiredInputConfig();
	if (Config.IsSet())
	{
		const TCHAR* ModeStr = TEXT("Unknown");
		switch (Config.GetValue().GetInputMode())
		{
			case ECommonInputMode::Menu:
				ModeStr = TEXT("MENU");
				break;
			case ECommonInputMode::Game:
				ModeStr = TEXT("GAME");
				break;
			case ECommonInputMode::All:
				ModeStr = TEXT("GAME_AND_MENU");
				break;
		}

		UE_LOG(LogUIManager, Warning, TEXT("[LazyInput] %s ACTIVATED -> InputMode: %s"),
			*GetName(), ModeStr);
	}
}

void ULazyActivatableWidget::NativeOnDeactivated()
{
	UE_LOG(LogUIManager, Warning, TEXT("[LazyInput] %s DEACTIVATED"), *GetName());
	Super::NativeOnDeactivated();
}
