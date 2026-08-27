// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "UI/UITaggedWidget.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(UITaggedWidget)

UUITaggedWidget::UUITaggedWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UUITaggedWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!IsDesignTime())
	{
		RegisterTagListener();
		// Set initial visibility based on current tags
		UpdateVisibilityFromTags();
	}
}

void UUITaggedWidget::NativeDestruct()
{
	if (!IsDesignTime())
	{
		UnregisterTagListener();
	}

	Super::NativeDestruct();
}

void UUITaggedWidget::SetVisibility(ESlateVisibility InVisibility)
{
#if WITH_EDITORONLY_DATA
	if (IsDesignTime())
	{
		Super::SetVisibility(InVisibility);
		return;
	}
#endif

	// Remember what the caller requested; even if we're currently being
	// suppressed by a tag we should respect this call when we're done
	bWantsToBeVisible = ConvertSerializedVisibilityToRuntime(InVisibility).IsVisible();
	if (bWantsToBeVisible)
	{
		ShownVisibility = InVisibility;
	}
	else
	{
		HiddenVisibility = InVisibility;
	}

	// Check current tag state and apply appropriate visibility
	UpdateVisibilityFromTags();
}

void UUITaggedWidget::SetOwnerTags(const FGameplayTagContainer& NewTags)
{
	CurrentOwnerTags = NewTags;
	UpdateVisibilityFromTags();
	OnWatchedTagsChanged();
}

void UUITaggedWidget::OnWatchedTagsChanged_Implementation()
{
	// Default implementation just updates visibility
	// Can be overridden in Blueprint for custom behavior
}

void UUITaggedWidget::RegisterTagListener()
{
	if (HiddenByTags.IsEmpty())
	{
		return; // No tags to watch
	}

	// Get the owning player's ASC
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn))
			{
				// Register for any tag change events
				TagChangeDelegateHandle = ASC->RegisterGenericGameplayTagEvent().AddUObject(
					this, &UUITaggedWidget::HandleTagChanged);
			}
		}
	}
}

void UUITaggedWidget::UnregisterTagListener()
{
	if (!TagChangeDelegateHandle.IsValid())
	{
		return;
	}

	// Get the owning player's ASC and unregister
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn))
			{
				ASC->RegisterGenericGameplayTagEvent().Remove(TagChangeDelegateHandle);
			}
		}
	}

	TagChangeDelegateHandle.Reset();
}

void UUITaggedWidget::UpdateVisibilityFromTags()
{
	bool bHasHiddenTags = false;

	// First try to get tags from ASC
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			if (UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn))
			{
				bHasHiddenTags = ASC->HasAnyMatchingGameplayTags(HiddenByTags);
			}
			else
			{
				// No ASC, fall back to manually set tags
				bHasHiddenTags = CurrentOwnerTags.HasAny(HiddenByTags);
			}
		}
	}
	else
	{
		// No owning player, use manually set tags
		bHasHiddenTags = CurrentOwnerTags.HasAny(HiddenByTags);
	}

	// Calculate desired visibility
	const ESlateVisibility DesiredVisibility = (bWantsToBeVisible && !bHasHiddenTags)
		? ShownVisibility
		: HiddenVisibility;

	// Only update if different (avoid unnecessary updates)
	if (GetVisibility() != DesiredVisibility)
	{
		Super::SetVisibility(DesiredVisibility);
	}
}

void UUITaggedWidget::HandleTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	// Check if this tag is one we care about
	if (HiddenByTags.HasTag(Tag))
	{
		UpdateVisibilityFromTags();
		OnWatchedTagsChanged();
	}
}
