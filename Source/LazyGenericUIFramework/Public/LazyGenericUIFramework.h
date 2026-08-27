// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * Lazy Generic UI Framework Module
 *
 * A comprehensive, Lyra-inspired UI framework featuring:
 * - Layer-based UI stacking with CommonUI integration
 * - Policy-driven, data-driven configuration
 * - Extensible layout system with slot-based widget injection
 * - Gameplay tag-based identification
 * - Clean separation of concerns
 *
 * Key Components:
 * - Layer System: UUILayerDefinition, UUIManagerSubsystem
 * - Policy System: UUILayoutPolicy, FSlotWidgetMapping
 * - Layout System: UUILayoutWidget, UUIExtensionPointWidget, UUILayoutManagerSubsystem
 */
class FLazyGenericUIFrameworkModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
