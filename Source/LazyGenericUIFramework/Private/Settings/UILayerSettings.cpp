// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "Settings/UILayerSettings.h"
#include "UI/UILayerDefinition.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogUILayerSettings, Log, All);

UUILayerSettings::UUILayerSettings()
{
	CategoryName = TEXT("Lazy Generics");
	SectionName = TEXT("UI Layer Settings");
	bAutoSortLayersByZOrder = true;
}

#if WITH_EDITOR
FText UUILayerSettings::GetSectionDescription() const
{
	return FText::FromString(TEXT("Configure UI layers and their behavior for the Lazy Generic UI Framework"));
}
#endif

UUILayerDefinition* UUILayerSettings::GetLayerDefinition(FGameplayTag LayerTag) const
{
	if (!LayerTag.IsValid())
	{
		UE_LOG(LogUILayerSettings, Warning, TEXT("GetLayerDefinition: Invalid layer tag"));
		return nullptr;
	}

	for (const TSoftObjectPtr<UUILayerDefinition>& LayerPtr : UILayers)
	{
		if (UUILayerDefinition* Layer = LayerPtr.LoadSynchronous())
		{
			if (Layer->LayerTag == LayerTag)
			{
				return Layer;
			}
		}
	}

	UE_LOG(LogUILayerSettings, Warning, TEXT("GetLayerDefinition: Layer not found for tag '%s'"), *LayerTag.ToString());
	return nullptr;
}

TArray<UUILayerDefinition*> UUILayerSettings::GetAllLayerDefinitions(bool bSortByZOrder) const
{
	TArray<UUILayerDefinition*> LoadedLayers;
	LoadedLayers.Reserve(UILayers.Num());

	for (const TSoftObjectPtr<UUILayerDefinition>& LayerPtr : UILayers)
	{
		// Check if the soft pointer is valid
		if (LayerPtr.IsNull())
		{
			UE_LOG(LogUILayerSettings, Warning, TEXT("GetAllLayerDefinitions: Null layer pointer in UILayers array"));
			continue;
		}

		// Log the asset path we're trying to load
		FSoftObjectPath AssetPath = LayerPtr.ToSoftObjectPath();
		UE_LOG(LogUILayerSettings, Verbose, TEXT("GetAllLayerDefinitions: Loading layer from path: %s"), *AssetPath.ToString());

		// Try to load the asset
		UUILayerDefinition* Layer = LayerPtr.LoadSynchronous();
		if (Layer)
		{
			LoadedLayers.Add(Layer);
			UE_LOG(LogUILayerSettings, Verbose, TEXT("GetAllLayerDefinitions: Successfully loaded layer '%s'"), *Layer->LayerTag.ToString());
		}
		else
		{
			UE_LOG(LogUILayerSettings, Error, TEXT("GetAllLayerDefinitions: Failed to load layer from path: %s"), *AssetPath.ToString());
		}
	}

	UE_LOG(LogUILayerSettings, Log, TEXT("GetAllLayerDefinitions: Loaded %d out of %d layers"), LoadedLayers.Num(), UILayers.Num());

	if (bSortByZOrder)
	{
		LoadedLayers.Sort([](const UUILayerDefinition& A, const UUILayerDefinition& B)
		{
			return A.ZOrder < B.ZOrder;
		});
	}

	return LoadedLayers;
}

bool UUILayerSettings::IsLayerValid(FGameplayTag LayerTag) const
{
	return GetLayerDefinition(LayerTag) != nullptr;
}

UUILayerSettings* UUILayerSettings::Get()
{
	return GetMutableDefault<UUILayerSettings>();
}

#if WITH_EDITOR
EDataValidationResult UUILayerSettings::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	// Check for duplicate layer tags
	TSet<FGameplayTag> SeenTags;
	for (const TSoftObjectPtr<UUILayerDefinition>& LayerPtr : UILayers)
	{
		if (UUILayerDefinition* Layer = LayerPtr.LoadSynchronous())
		{
			if (SeenTags.Contains(Layer->LayerTag))
			{
				Context.AddError(FText::FromString(FString::Printf(
					TEXT("Duplicate layer tag found: %s"), *Layer->LayerTag.ToString())));
				Result = EDataValidationResult::Invalid;
			}
			SeenTags.Add(Layer->LayerTag);
		}
		else if (!LayerPtr.IsNull())
		{
			Context.AddWarning(FText::FromString(TEXT("Failed to load one or more layer definitions")));
			if (Result == EDataValidationResult::Valid)
			{
				Result = EDataValidationResult::NotValidated;
			}
		}
	}

	// Validate default layer exists if set
	if (DefaultLayerTag.IsValid() && !IsLayerValid(DefaultLayerTag))
	{
		Context.AddError(FText::FromString(FString::Printf(
			TEXT("Default layer tag '%s' does not exist in UILayers array"),
			*DefaultLayerTag.ToString())));
		Result = EDataValidationResult::Invalid;
	}

	return Result;
}

void UUILayerSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();

	// Auto-sort if the setting is enabled and layers were modified
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UUILayerSettings, UILayers) && bAutoSortLayersByZOrder)
	{
		// Sort the soft pointers by their loaded ZOrder
		UILayers.Sort([](const TSoftObjectPtr<UUILayerDefinition>& A, const TSoftObjectPtr<UUILayerDefinition>& B)
		{
			UUILayerDefinition* LayerA = A.LoadSynchronous();
			UUILayerDefinition* LayerB = B.LoadSynchronous();

			if (LayerA && LayerB)
			{
				return LayerA->ZOrder < LayerB->ZOrder;
			}

			return false;
		});

		UE_LOG(LogUILayerSettings, Log, TEXT("UI Layers automatically sorted by ZOrder"));
	}
}
#endif
