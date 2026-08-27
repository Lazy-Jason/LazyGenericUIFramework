// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "UILayerSettings.generated.h"

class UUILayerDefinition;

/**
 * Project-wide UI Layer configuration settings
 *
 * Configure in Project Settings > Plugins > Lazy Generic UI Framework
 *
 * This settings class manages all UI layer definitions for your project.
 * Layers are automatically initialized when the UI Manager subsystem starts.
 *
 * Usage:
 * 1. Create UILayerDefinition data assets for each layer
 * 2. Add them to the UILayers array in project settings
 * 3. Optionally set a DefaultLayerTag
 * 4. Layers will be auto-sorted by ZOrder if enabled
 */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="UI Layer Settings"))
class LAZYGENERICUIFRAMEWORK_API UUILayerSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UUILayerSettings();

	/**
	 * All UI layers available in the game
	 * These will be automatically initialized when the UI Manager subsystem starts
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Layers", meta = (AllowedClasses = "/Script/LazyGenericUIFramework.UILayerDefinition"))
	TArray<TSoftObjectPtr<UUILayerDefinition>> UILayers;

	/**
	 * Whether to automatically sort layers by ZOrder on initialization
	 * Recommended: true
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Layers")
	bool bAutoSortLayersByZOrder = true;

	/**
	 * Default layer to use if no layer is specified
	 */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Layers", meta = (Categories = "UI.Layer"))
	FGameplayTag DefaultLayerTag;

	//~ Begin UDeveloperSettings Interface
#if WITH_EDITOR
	virtual FText GetSectionDescription() const override;
#endif
	//~ End UDeveloperSettings Interface

	/**
	 * Get the layer definition for a specific tag
	 * @param LayerTag The gameplay tag identifying the layer
	 * @return The layer definition, or nullptr if not found
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	UUILayerDefinition* GetLayerDefinition(FGameplayTag LayerTag) const;

	/**
	 * Get all layer definitions, optionally sorted by ZOrder
	 * @param bSortByZOrder Whether to sort the results by ZOrder
	 * @return Array of all layer definitions
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	TArray<UUILayerDefinition*> GetAllLayerDefinitions(bool bSortByZOrder = true) const;

	/**
	 * Check if a layer tag exists in the configuration
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsLayerValid(FGameplayTag LayerTag) const;

	/**
	 * Get the singleton instance of UI Layer Settings
	 */
	UFUNCTION(BlueprintPure, Category = "UI", meta = (DisplayName = "Get UI Layer Settings"))
	static UUILayerSettings* Get();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
