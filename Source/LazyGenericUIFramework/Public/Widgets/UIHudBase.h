#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "GameplayTagContainer.h"
#include "UIHudBase.generated.h"

class UUIManagerSubsystem;
class UCommonActivatableWidgetStack;
class UUILayerDefinition;
class UPanelWidget;

/**
 * Base HUD Widget for Lazy Generic UI Framework
 *
 * Manages UI layer stacks and integrates with the UI Manager Subsystem.
 * This is the root widget that contains all UI layers.
 *
 * Key Responsibilities:
 * - Create and manage UI layer stacks
 * - Register layers with UIManagerSubsystem
 * - Provide layer container for stack placement
 * - Apply layer configurations
 *
 * To use in Blueprint:
 * 1. Create a Blueprint based on this class
 * 2. Add a Panel Widget (Overlay, Canvas, etc.) to serve as the layer container
 * 3. Override GetLayerContainer() to return that panel widget
 * 4. The HUD will automatically create and register all layers from settings
 *
 * Example Setup:
 * ```
 * WBP_GameHud (Blueprint)
 * └─ Canvas Panel (Root)
 *    └─ Overlay (LayerContainer)
 *       ├─ Layer Stacks created automatically
 *       ├─ ...
 *       └─ ...
 * ```
 *
 * In Blueprint:
 * ```
 * GetLayerContainer() -> Return Overlay widget reference
 * ```
 */
UCLASS(Abstract, Blueprintable)
class LAZYGENERICUIFRAMEWORK_API UUIHudBase : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	UUIHudBase(const FObjectInitializer& ObjectInitializer);

protected:
	//~ Begin UUserWidget Interface
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	//~ End UUserWidget Interface

public:
	/**
	 * Get the panel widget that will contain all UI layers
	 * Override this in Blueprint to return your container widget
	 * @return The panel widget (Overlay, Canvas, etc.) that will hold layer stacks
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "UI")
	UPanelWidget*		  GetLayerContainer();
	virtual UPanelWidget* GetLayerContainer_Implementation();

	/**
	 * Called after layers have been initialized
	 * Override to perform post-initialization setup
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "UI")
	void		 OnLayersInitialized();
	virtual void OnLayersInitialized_Implementation();

	/**
	 * Initialize all UI layers from settings
	 * Called automatically in NativeConstruct
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void InitializeLayers();

	/**
	 * Get a specific layer stack by tag
	 * @param LayerTag The gameplay tag identifying the layer
	 * @return The widget stack for that layer
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	UCommonActivatableWidgetStack* GetLayer(FGameplayTag LayerTag) const;

	/**
	 * Check if layers have been initialized
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool AreLayersInitialized() const { return bLayersInitialized; }

	/**
	 * Get the UI Manager Subsystem
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	UUIManagerSubsystem* GetUIManager() const;

	/**
	 * Push a widget to a specific layer
	 * Convenience function that forwards to the UI Manager
	 */
	UFUNCTION(BlueprintCallable, Category = "UI", meta = (DeterminesOutputType = "WidgetClass"))
	UCommonActivatableWidget* PushWidgetToLayer(FGameplayTag LayerTag,
		TSubclassOf<UCommonActivatableWidget>				 WidgetClass);

	/**
	 * Clear all widgets from a specific layer
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClearLayer(FGameplayTag LayerTag);

protected:
	/**
	 * Create a widget stack for a layer
	 * Can be overridden to customize stack creation
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "UI")
	UCommonActivatableWidgetStack*		   CreateLayerStack(UUILayerDefinition* LayerDefinition);
	virtual UCommonActivatableWidgetStack* CreateLayerStack_Implementation(UUILayerDefinition* LayerDefinition);

	/**
	 * Configure a layer stack after creation
	 * Override to apply custom settings to layers
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "UI")
	void		 ConfigureLayerStack(UCommonActivatableWidgetStack* Stack, UUILayerDefinition* LayerDefinition);
	virtual void ConfigureLayerStack_Implementation(UCommonActivatableWidgetStack* Stack,
		UUILayerDefinition*														   LayerDefinition);

private:
	/** Map of layer tags to their widget stacks */
	UPROPERTY(Transient)
	TMap<FGameplayTag, TObjectPtr<UCommonActivatableWidgetStack>> Layers;

	/** Whether layers have been initialized */
	bool bLayersInitialized = false;

	/** Cached reference to UI Manager */
	UPROPERTY(Transient)
	TObjectPtr<UUIManagerSubsystem> CachedUIManager;

public:
	/** Delegate fired when layers are initialized */
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLayersInitializedDelegate);
	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnLayersInitializedDelegate OnLayersInitializedDelegate;
};
