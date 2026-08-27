# pragma once

#include "CommonInputTypeEnum.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Tickable.h"
#include "UIManagerSubsystem.generated.h"

class UUILayerDefinition;
class UCommonActivatableWidget;
class UCommonActivatableWidgetStack;
class UUIHudBase;

/**
 * Delegate broadcast when a widget is pushed to a layer
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnWidgetPushedToLayer, FGameplayTag, LayerTag,
                                               UCommonActivatableWidget*, Widget, UCommonActivatableWidgetStack*,
                                               Stack);

/**
 * Delegate broadcast when a layer is cleared
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnLayerCleared, FGameplayTag, LayerTag, UCommonActivatableWidgetStack*,
                                             Stack);

/**
 * Delegate broadcast when all layers have been initialized and are ready to use
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLayersReady);

/**
 * Global UI Manager Subsystem
 *
 * Manages all UI layers across the game at the GameInstance level.
 * This is the central hub for UI layer management and widget operations.
 *
 * Responsibilities:
 * - Layer registration and management
 * - Widget pushing/removal from layers
 * - Layer readiness tracking
 * - Broadcasting UI events
 * - UI Debugging Tools (Console Command: LazyUI.ShowDebug)
 *
 * Usage:
 * ```cpp
 * UUIManagerSubsystem* UIManager = GetGameInstance()->GetSubsystem<UUIManagerSubsystem>();
 * UIManager->PushWidgetToLayer(
 *     FGameplayTag::RequestGameplayTag("UI.Layer.Menu"),
 *     UMyMenuWidget::StaticClass()
 * );
 * ```
 *
 * Accessible from anywhere via:
 * - UGameInstance::GetSubsystem<UUIManagerSubsystem>()
 */
UCLASS()
class LAZYGENERICUIFRAMEWORK_API UUIManagerSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	//~ Begin FTickableGameObject Interface
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual TStatId GetStatId() const override;
	//~ End FTickableGameObject Interface

	/**
	 * Toggle the UI Debug Overlay (Keyboard/Mouse Input Mode, Router State)
	 * Console Command:  [0/1]
	 */
	UFUNCTION(Exec)
	void ToggleUIDebug(bool bEnable);

	//~ Begin USubsystem Interface
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~ End USubsystem Interface

	/**
	 * Initialize all layers from settings
	 * Called automatically on subsystem initialization, but can be called manually to reinitialize
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void InitializeLayers();

	/**
	 * Check if layers are ready to use
	 * Returns true once the HUD has registered and initialized all layers
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool AreLayersReady() const { return bLayersReady; }

	/**
	 * Register the main game HUD widget
	 * Should be called by the HUD when it's created
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RegisterGameHud(UUIHudBase* InGameHud);

	/**
	 * Unregister the game HUD
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void UnregisterGameHud();

	/**
	 * Get the registered game HUD
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	UUIHudBase* GetGameHud() const { return GameHud; }

	/**
	 * Register a layer stack with a specific tag
	 * Called by GameHud when layers are created
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void RegisterLayer(FGameplayTag LayerTag, UCommonActivatableWidgetStack* Stack);

	/**
	 * Unregister a layer
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void UnregisterLayer(FGameplayTag LayerTag);

	/**
	 * Get a layer stack by its tag
	 * @param LayerTag The gameplay tag identifying the layer
	 * @return The widget stack, or nullptr if not found
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	UCommonActivatableWidgetStack* GetLayer(FGameplayTag LayerTag) const;

	/**
	 * Get the layer definition for a tag
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	UUILayerDefinition* GetLayerDefinition(FGameplayTag LayerTag) const;

	/**
	 * Check if a layer exists and is registered
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsLayerRegistered(FGameplayTag LayerTag) const;

	/**
	 * Find the Layer Tag associated with a specific Stack instance.
	 * Useful for resolving context from a widget knowing only its parent stack.
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	FGameplayTag GetLayerTagForStack(const UCommonActivatableWidgetStack* Stack) const;

	/**
	 * Push a widget to a specific layer
	 * @param LayerTag The layer to push to
	 * @param WidgetClass The widget class to instantiate and push
	 * @param ContextData Optional context data to pass to the widget (widget must implement ISlotDataReceiver)
	 * @param bSuspendInputUntilComplete Whether to suspend input until the widget is fully activated
	 * @return The created widget instance
	 */
	UFUNCTION(BlueprintCallable, Category = "UI", meta = (DeterminesOutputType = "WidgetClass"))
	UCommonActivatableWidget* PushWidgetToLayer(FGameplayTag LayerTag,
	                                            TSubclassOf<UCommonActivatableWidget> WidgetClass,
	                                            UObject* ContextData = nullptr,
	                                            bool bSuspendInputUntilComplete = true);

	/**
	 * Push a widget instance to a specific layer
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void PushWidgetInstanceToLayer(FGameplayTag LayerTag, UCommonActivatableWidget* Widget,
	                               bool bSuspendInputUntilComplete = true);

	/**
	 * Pop (remove) the top-most widget from a specific layer
	 * @param LayerTag The layer to pop from
	 * @return True if a widget was popped, false if the layer was empty or not found
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	bool PopWidgetFromLayer(FGameplayTag LayerTag);

	/**
	 * Remove all widgets from a specific layer
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClearLayer(FGameplayTag LayerTag);

	/**
	 * Remove all widgets from all layers
	 */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void ClearAllLayers();

	/**
	 * Get all registered layer tags
	 */
	UFUNCTION(BlueprintPure, Category = "UI")
	TArray<FGameplayTag> GetAllLayerTags() const;

	/**
	 * Find a widget of a specific class in any layer
	 */
	UFUNCTION(BlueprintPure, Category = "UI", meta = (DeterminesOutputType = "WidgetClass"))
	UCommonActivatableWidget* FindWidgetInLayers(TSubclassOf<UCommonActivatableWidget> WidgetClass) const;

	/**
	 * Find a widget of a specific class in a specific layer
	 */
	UFUNCTION(BlueprintPure, Category = "UI", meta = (DeterminesOutputType = "WidgetClass"))
	UCommonActivatableWidget* FindWidgetInLayer(FGameplayTag LayerTag,
	                                            TSubclassOf<UCommonActivatableWidget> WidgetClass) const;

	/**
	 * Refresh which layer is controlling input configuration.
	 * Finds the highest ZOrder layer with an active widget
	 * and applies its input settings (cursor, input mode, etc.)
	 *
	 * @param ExcludeLayer Optional layer to exclude from consideration (used when popping)
	 */
	void RefreshActiveLayerConfig(FGameplayTag ExcludeLayer = FGameplayTag());

	// Delegates

	/** Called when a widget is pushed to a layer */
	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnWidgetPushedToLayer OnWidgetPushedToLayer;

	/** Called when a layer is cleared */
	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnLayerCleared OnLayerCleared;

	/** Called when all layers are initialized and ready to use */
	UPROPERTY(BlueprintAssignable, Category = "UI")
	FOnLayersReady OnLayersReady;

protected:
	/**
	 * Get the local player for UI operations
	 */
	class ULocalPlayer* GetLocalPlayer() const;

	/** Internal handler for when HUD layers are initialized */
	UFUNCTION()
	void OnLayersReady_Internal();

private:
	/** Map of layer tags to their widget stacks */
	UPROPERTY()
	TMap<FGameplayTag, TObjectPtr<UCommonActivatableWidgetStack>> RegisteredLayers;

	/** Reference to the main game HUD */
	UPROPERTY()
	TObjectPtr<UUIHudBase> GameHud;

	/** Whether the subsystem has been initialized */
	bool bIsInitialized = false;

	/** Whether layers are fully initialized and ready to use */
	bool bLayersReady = false;

	/** Whether to show debug info */
	bool bShowDebugInfo = false;

	/** Currently controlling layer (highest ZOrder active) */
	UPROPERTY()
	FGameplayTag CurrentControllingLayer;

	/** Apply the input configuration from a layer definition */
	void ApplyLayerConfig(const UUILayerDefinition* LayerDef);
};
