// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPlatform/DrsXrPlatform.h"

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

using Drs::XrPlatform::FXrDelegates;
using Drs::XrPlatform::FXrDeviceExtensions;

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
	// Created before the XR tracking system, so that it (and the extensions it owns) register with OpenXRHMD as
	// extension plugins.
	if (!IsRunningDedicatedServer() && !IsRunningCommandlet())
	{
		DeviceExtensions = MakeShared<FXrDeviceExtensions>();
	}
#endif

	FCoreDelegates::GetOnPostEngineInit().AddRaw(this, &FDrsXrPlatformModule::OnPostEngineInit);

#if WITH_EDITOR
	// Each PIE session's XR mode, decided as it begins (its request already says whether it is a VR Preview) and before
	// its game instances start.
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
	DeviceExtensions.Reset();
}

void FDrsXrPlatformModule::OnPostEngineInit()
{
	// A game has one session, decided here, before the first map loads (OnStartGameInstance would be too late, as it fires
	// after that map's BeginPlay). The editor decides each PIE session's mode as it begins, and keeps its XR system, so
	// that a headset connected later can still be used for VR Preview.
	if (!GIsEditor && !IsRunningCommandlet())
	{
		Drs::XrPlatform::Private::SetXrModeForSession();

		// A game that starts outside XR mode stays outside it, so shut its XR system down, as -noHMD would have: otherwise
		// OpenXR polls for a headset every frame, and could take one over that connects later. PostEngineInit is broadcast
		// before the PostEngineInit modules load, so OpenXRInput hasn't yet taken a pointer to the XR system.
		if (GEngine && GEngine->XRSystem.IsValid() && !Drs::XrPlatform::IsXrMode())
		{
			DRS_LOG(LogDrsXrPlatform, Log, "Not in XR mode: shutting down the XR system for this run.");
			GEngine->ShutdownHMD();
		}
	}

	// Without an XR system (-noHMD, a commandlet or server, OpenXR couldn't create an instance, or shut down above),
	// nothing can start XR in this run, VR Preview included, since the engine creates the XR system only at startup. So
	// unregister the OpenXR modular features: without an instance, FOpenXRHMDModule's accessors (GetDeviceSystemName
	// and others) try to create one on every call.
	if (!(GEngine && GEngine->XRSystem.IsValid()))
	{
		UnregisterModularFeatures(IHeadMountedDisplayModule::GetModularFeatureName());
		UnregisterModularFeatures(IOpenXRExtensionPlugin::GetModularFeatureName());
	}
}

#if WITH_EDITOR
void FDrsXrPlatformModule::OnBeginPie(bool isSimulating)
{
	Drs::XrPlatform::Private::SetXrModeForSession();
}

void FDrsXrPlatformModule::OnEndPie(bool isSimulating)
{
	Drs::XrPlatform::Private::ResetXrMode();
}
#endif

FDrsXrPlatformModule* FDrsXrPlatformModule::Get()
{
	static const FName moduleName(TEXT("DrsXrPlatform"));
	return FModuleManager::GetModulePtr<FDrsXrPlatformModule>(moduleName);
}
