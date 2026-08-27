// Copyright (c) 2026 Job Omondiale. Licensed under the BSD 3-Clause License.

#include "LazyGenericUIFramework.h"

#define LOCTEXT_NAMESPACE "FLazyGenericUIFrameworkModule"

void FLazyGenericUIFrameworkModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FLazyGenericUIFrameworkModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FLazyGenericUIFrameworkModule, LazyGenericUIFramework)
