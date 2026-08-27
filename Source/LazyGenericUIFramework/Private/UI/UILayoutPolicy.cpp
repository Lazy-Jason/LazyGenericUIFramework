// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "UI/UILayoutPolicy.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogUILayoutPolicy, Log, All);

UUILayoutPolicy::UUILayoutPolicy()
{
	PolicyName = FText::FromString(TEXT("Unnamed Policy"));
}

bool UUILayoutPolicy::FindSlotMapping(FGameplayTag SlotTag, FSlotWidgetMapping& OutMapping) const
{
	if (!SlotTag.IsValid())
	{
		return false;
	}

	for (const FSlotWidgetMapping& Mapping : SlotMappings)
	{
		if (Mapping.SlotTag == SlotTag)
		{
			OutMapping = Mapping;
			return true;
		}
	}

	return false;
}

TArray<FGameplayTag> UUILayoutPolicy::GetAllSlotTags() const
{
	TArray<FGameplayTag> SlotTags;
	SlotTags.Reserve(SlotMappings.Num());

	for (const FSlotWidgetMapping& Mapping : SlotMappings)
	{
		if (Mapping.SlotTag.IsValid())
		{
			SlotTags.Add(Mapping.SlotTag);
		}
	}

	return SlotTags;
}

TArray<FGameplayTag> UUILayoutPolicy::GetAutoActivateSlots() const
{
	TArray<FGameplayTag> AutoSlots;

	for (const FSlotWidgetMapping& Mapping : SlotMappings)
	{
		if (Mapping.bAutoActivate && Mapping.SlotTag.IsValid())
		{
			AutoSlots.Add(Mapping.SlotTag);
		}
	}

	return AutoSlots;
}

#if WITH_EDITOR
EDataValidationResult UUILayoutPolicy::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = EDataValidationResult::Valid;

	// Validate layout class
	if (LayoutClass.IsNull())
	{
		Context.AddError(FText::FromString(TEXT("Layout class is not set. Please assign a layout widget class.")));
		Result = EDataValidationResult::Invalid;
	}

	// Check for duplicate slot tags
	TSet<FGameplayTag> SeenTags;
	for (const FSlotWidgetMapping& Mapping : SlotMappings)
	{
		if (!Mapping.SlotTag.IsValid())
		{
			Context.AddWarning(FText::FromString(TEXT("Found slot mapping with invalid slot tag.")));
			if (Result == EDataValidationResult::Valid)
			{
				Result = EDataValidationResult::NotValidated;
			}
			continue;
		}

		if (SeenTags.Contains(Mapping.SlotTag))
		{
			Context.AddWarning(FText::FromString(FString::Printf(
				TEXT("Duplicate slot tag found: %s. Only the first will be used."),
				*Mapping.SlotTag.ToString())));
			if (Result == EDataValidationResult::Valid)
			{
				Result = EDataValidationResult::NotValidated;
			}
		}
		SeenTags.Add(Mapping.SlotTag);

		if (Mapping.WidgetClass.IsNull())
		{
			Context.AddWarning(FText::FromString(FString::Printf(
				TEXT("Slot mapping for '%s' has no widget class assigned."),
				*Mapping.SlotTag.ToString())));
			if (Result == EDataValidationResult::Valid)
			{
				Result = EDataValidationResult::NotValidated;
			}
		}
	}

	// Warn about empty name
	if (PolicyName.IsEmpty())
	{
		Context.AddWarning(FText::FromString(TEXT("Policy name is empty. Consider adding a descriptive name.")));
		if (Result == EDataValidationResult::Valid)
		{
			Result = EDataValidationResult::NotValidated;
		}
	}

	return Result;
}
#endif
