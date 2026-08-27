// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "UI/UIExtensionPointWidget.h"
#include "UI/UILayoutWidget.h"
#include "LazyGenericUIFrameworkLog.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "UIExtension"

UUIExtensionPointWidget::UUIExtensionPointWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer) { SetVisibility(ESlateVisibility::SelfHitTestInvisible); }

void UUIExtensionPointWidget::SynchronizeProperties()
{
	Super::SynchronizeProperties();

	PRAGMA_DISABLE_DEPRECATION_WARNINGS
	if (EntryBoxType == EDynamicBoxType::Overlay && SpacingPattern.Num() == 0)
	{
		SpacingPattern.Add(FVector2D::ZeroVector);

		UE_LOG(LogUILayout, Verbose,
		       TEXT("UIExtensionPointWidget '%s': Applied Overlay spacing fix to respect alignment settings"),
		       *SlotTag.ToString());
	}
	PRAGMA_ENABLE_DEPRECATION_WARNINGS
}

void UUIExtensionPointWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
}

TSharedRef<SWidget> UUIExtensionPointWidget::RebuildWidget()
{
	// In design mode, show a debug label
	if (IsDesignTime() && bShowDebugLabel)
	{
		auto GetExtensionPointText = [this]()
		{
			return SlotTag.IsValid()
				       ? FText::Format(
					       LOCTEXT("DesignTime_ExtensionPointLabel", "Extension Point\n{0}"),
					       FText::FromName(SlotTag.GetTagName()))
				       : LOCTEXT("DesignTime_ExtensionPointNoTag", "Extension Point\n(No Tag Set)");
		};

		TSharedRef<SOverlay> MessageBox = SNew(SOverlay);

		MessageBox->AddSlot()
		          .Padding(5.0f)
		          .HAlign(HAlign_Center)
		          .VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Justification(ETextJustify::Center)
			.Text_Lambda(GetExtensionPointText)
		];

		return MessageBox;
	}
	else
	{
		// At runtime, use the DynamicEntryBoxBase's built-in widget
		return Super::RebuildWidget();
	}
}

#if WITH_EDITOR
const FText UUIExtensionPointWidget::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Lazy Generic UI Framework");
}
#endif

UUserWidget* UUIExtensionPointWidget::AddExtensionWidgetByClass(TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass) { return nullptr; }

	// Use DynamicEntryBoxBase's built-in CreateEntry method
	// This provides widget pooling and proper lifecycle management
	// Children will automatically use the EntryHorizontalAlignment/EntryVerticalAlignment
	// that we set in the constructor (HAlign_Fill, VAlign_Fill)
	UUserWidget* Widget = CreateEntryInternal(WidgetClass);
	if (!Widget) { return nullptr; }

	// Track the widget in our mapping
	ExtensionMapping.Add(Widget, Widget);

	// Notify
	OnExtensionWidgetAdded(Widget);

	UE_LOG(LogUILayout, Log, TEXT("UIExtensionPointWidget: Added widget '%s' to extension point '%s'"),
	       *WidgetClass->GetName(), *SlotTag.ToString());

	return Widget;
}

UUserWidget* UUIExtensionPointWidget::AddExtensionWidget(UUserWidget* Widget)
{
	if (!Widget)
	{
		UE_LOG(LogUILayout, Error, TEXT("UIExtensionPointWidget: Cannot add null widget to extension point '%s'"),
		       *SlotTag.ToString());
		return nullptr;
	}

	TSubclassOf<UUserWidget> WidgetClass = Widget->GetClass();
	return AddExtensionWidgetByClass(WidgetClass);
}

bool UUIExtensionPointWidget::RemoveExtensionWidget(UUserWidget* Widget)
{
	if (!Widget) { return false; }

	// Check if we're tracking this widget
	if (!ExtensionMapping.Contains(Widget)) { return false; }

	// Use DynamicEntryBoxBase's built-in RemoveEntry method
	RemoveEntryInternal(Widget);

	// Remove from our tracking
	ExtensionMapping.Remove(Widget);

	// Notify
	OnExtensionWidgetRemoved(Widget);

	UE_LOG(LogUILayout, Log, TEXT("UIExtensionPointWidget: Removed widget '%s' from extension point '%s'"),
	       *Widget->GetClass()->GetName(), *SlotTag.ToString());

	return true;
}

void UUIExtensionPointWidget::ClearExtensionWidgets()
{
	// Get all tracked widgets before clearing
	TArray<TObjectPtr<UUserWidget>> WidgetsToRemove;
	ExtensionMapping.GetKeys(WidgetsToRemove);

	// Remove each widget
	for (const TObjectPtr<UUserWidget>& Widget : WidgetsToRemove)
	{
		if (Widget) { RemoveExtensionWidget(Widget.Get()); }
	}

	// Clear the mapping
	ExtensionMapping.Empty();

	UE_LOG(LogUILayout, Log, TEXT("UIExtensionPointWidget: Cleared all widgets from extension point '%s'"),
	       *SlotTag.ToString());
}

TArray<UUserWidget*> UUIExtensionPointWidget::GetExtensionWidgets() const
{
	TArray<UUserWidget*> Result;

	// Convert TObjectPtr keys to raw pointers
	for (const auto& Pair : ExtensionMapping) { if (Pair.Key) { Result.Add(Pair.Key.Get()); } }

	return Result;
}

void UUIExtensionPointWidget::OnExtensionWidgetAdded_Implementation(UUserWidget* Widget)
{
	// Default implementation does nothing
	// Override in Blueprint for custom behavior
}

void UUIExtensionPointWidget::OnExtensionWidgetRemoved_Implementation(UUserWidget* Widget)
{
	// Default implementation does nothing
	// Override in Blueprint for custom behavior
}

#undef LOCTEXT_NAMESPACE
