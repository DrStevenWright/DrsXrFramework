// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Modules/ModuleInterface.h"

DRSXRPLATFORM_API DECLARE_LOG_CATEGORY_EXTERN(LogDrsXrPlatform, Log, All);

namespace Drs::XrPlatform
{
	class FXrControllerTracker;
	class FXrDeviceExtensions;
	class FXrHandExtensions;
}

/**
 * Owns XR device and hand/controller states, through OpenXR extension plugins, and manages the XR mode as each session
 * starts. Loads at PostConfigInit, so that the plugins register before OpenXR creates its instance.
 * Use UDrsXrPlatformLibrary wrappers rather than direct access to this class.
 */
class DRSXRPLATFORM_API FDrsXrPlatformModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	
	/** The OpenXR hand-tracking extensions (null on servers and in commandlets). */
    Drs::XrPlatform::FXrHandExtensions* GetHandExtensions() const { return HandExtensions.Get(); }
    	
	/** The OpenXR device state extensions (null on servers and in commandlets). */
	Drs::XrPlatform::FXrDeviceExtensions* GetDeviceExtensions() const { return DeviceExtensions.Get(); }
	
	/** The hand and controller states (null on servers and in commandlets). */
	Drs::XrPlatform::FXrControllerTracker* GetControllerTracker() const { return ControllerTracker.Get(); }

	static FDrsXrPlatformModule* Get();

private:
	void OnPostEngineInit();
#if WITH_EDITOR
	void OnBeginPie(bool isSimulating);
	void OnEndPie(bool isSimulating);
#endif
	
	TSharedPtr<Drs::XrPlatform::FXrHandExtensions> HandExtensions;
	TSharedPtr<Drs::XrPlatform::FXrDeviceExtensions> DeviceExtensions;
	TSharedPtr<Drs::XrPlatform::FXrControllerTracker> ControllerTracker;
};
