// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPlatform/DrsXrPlatform.h"

#include "Controller/DrsXrControllerTracker.h"
#include "Controller/DrsXrHandExtensions.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrDeviceExtensions.h"
#include "DrsXrPlatform/DrsXrDelegates.h"
#include "DrsXrPlatform/DrsXrMode.h"
#include "Engine/Engine.h"
#include "Features/IModularFeatures.h"
#include "IHeadMountedDisplayModule.h"
#include "IOpenXRExtensionPlugin.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#if WITH_EDITOR
#include "Editor.h"
#endif

using Drs::XrPlatform::FXrHandExtensions;
using Drs::XrPlatform::FXrDeviceExtensions;
using Drs::XrPlatform::FXrControllerTracker;
using Drs::XrPlatform::FXrDelegates;

DEFINE_LOG_CATEGORY(LogDrsXrPlatform);

IMPLEMENT_MODULE(FDrsXrPlatformModule, DrsXrPlatform)

FXrDelegates::FHmdWornStateChanged FXrDelegates::OnHmdWornStateChanged;
FXrDelegates::FSystemMenuStateChanged FXrDelegates::OnSystemMenuStateChanged;
FXrDelegates::FFocusStateChanged FXrDelegates::OnXrFocusStateChanged;
FXrDelegates::FControllerTypeChanged FXrDelegates::OnControllerTypeChanged;

namespace
{
	void UnregisterModularFeatures(const FName name)
	{
		IModularFeatures& modularFeatures = IModularFeatures::Get();
		while (modularFeatures.GetModularFeatureImplementationCount(name) > 0)
		{
			modularFeatures.UnregisterModularFeature(name, modularFeatures.GetModularFeatureImplementation(name, 0));
		}
	}
}

void FDrsXrPlatformModule::StartupModule()
{
#if !UE_SERVER
	// Created before the XR tracking system, so that they register with OpenXRHMD as extension plugins. OpenXR calls
	// them in the order they register.
	if (!IsRunningDedicatedServer() && !IsRunningCommandlet())
	{
		HandExtensions = MakeShared<FXrHandExtensions>();
		DeviceExtensions = MakeShared<FXrDeviceExtensions>();
		ControllerTracker = MakeShared<FXrControllerTracker>(*HandExtensions);
	}
#endif

	FCoreDelegates::GetOnPostEngineInit().AddRaw(this, &FDrsXrPlatformModule::OnPostEngineInit);

#if WITH_EDITOR
	// Each PIE session's XR mode is decided as it begins and before its game instances start.
	if (GIsEditor)
	{
		FEditorDelegates::BeginPIE.AddRaw(this, &FDrsXrPlatformModule::OnBeginPie);
		FEditorDelegates::EndPIE.AddRaw(this, &FDrsXrPlatformModule::OnEndPie);
	}
#endif
}

void FDrsXrPlatformModule::ShutdownModule()
{
	FCoreDelegates::GetOnPostEngineInit().RemoveAll(this);
#if WITH_EDITOR
	FEditorDelegates::BeginPIE.RemoveAll(this);
	FEditorDelegates::EndPIE.RemoveAll(this);
#endif
	ControllerTracker.Reset(); // First, since it holds a reference to the hand extensions.
	DeviceExtensions.Reset();
	HandExtensions.Reset();
}

void FDrsXrPlatformModule::OnPostEngineInit()
{
	// A game has one session, for which the XR mode is decided here, before the first map loads. OnStartGameInstance
	// would be too late, since it fires after that map's BeginPlay. The editor decides each PIE session's mode as it
	// begins and keeps its XR system, so that a headset connected later can still be used for VR Preview.
	if (!GIsEditor && !IsRunningCommandlet())
	{
		Drs::XrPlatform::SetXrModeForSession({});
		
		// A game that starts outside XR mode stays outside it, so we shut its XR system down here (as -noHMD would have).
		// Otherwise, OpenXR would look for a headset on every frame, and could take over one that is connected later.
		// PostEngineInit is broadcast before the PostEngineInit modules load, so OpenXRInput hasn't yet taken a pointer
		// to the XR system.
		if (GEngine && GEngine->XRSystem.IsValid() && !Drs::XrPlatform::IsXrMode())
		{
			DRS_LOG(LogDrsXrPlatform, Log, "Not in XR mode: shutting down the XR system for this run.");
			GEngine->ShutdownHMD();
		}
	}
	
	// If there is no valid XR system (e.g. -noHMD, commandlet, server, OpenXR failure, or ShutdownHMD was called above),
	// then nothing can start XR in this run (including VR Preview), because the engine creates the XR system only at
	// startup. Unregister the OpenXR modular features so that FOpenXRHMDModule's accessors (e.g. GetDeviceSystemName)
	// do not try to create one on every call.
	if (!(GEngine && GEngine->XRSystem.IsValid()))
	{
		UnregisterModularFeatures(IHeadMountedDisplayModule::GetModularFeatureName());
		UnregisterModularFeatures(IOpenXRExtensionPlugin::GetModularFeatureName());
	}
}

#if WITH_EDITOR
void FDrsXrPlatformModule::OnBeginPie(bool isSimulating)
{
	Drs::XrPlatform::SetXrModeForSession({});
}

void FDrsXrPlatformModule::OnEndPie(bool isSimulating)
{
	Drs::XrPlatform::ResetXrMode({});
}
#endif

FDrsXrPlatformModule* FDrsXrPlatformModule::Get()
{
	static const FName moduleName(TEXT("DrsXrPlatform"));
	return FModuleManager::GetModulePtr<FDrsXrPlatformModule>(moduleName);
}
