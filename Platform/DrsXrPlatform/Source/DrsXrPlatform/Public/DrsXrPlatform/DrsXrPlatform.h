// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Modules/ModuleInterface.h"

DRSXRPLATFORM_API DECLARE_LOG_CATEGORY_EXTERN(LogDrsXrPlatform, Log, All);

namespace Drs::XrPlatform
{
	class FXrControllerExtensions;
	class FXrDeviceExtensions;
}

/**
 * Owns the XR device and hand/controller states, through two OpenXR extension plugins, and manages the XR mode as each
 * session starts. Loads at PostConfigInit, so that the plugins register before OpenXR creates its instance.
 * Use UDrsXrPlatformLibrary wrappers rather than direct access to this class.
 */
class DRSXRPLATFORM_API FDrsXrPlatformModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	/** The device state, or null on servers and in commandlets. */
	Drs::XrPlatform::FXrDeviceExtensions* GetDeviceExtensions() const { return DeviceExtensions.Get(); }

	/** The hands and controllers, or null on servers and in commandlets. */
	Drs::XrPlatform::FXrControllerExtensions* GetControllerExtensions() const { return ControllerExtensions.Get(); }

	static FDrsXrPlatformModule* Get();

private:
	void OnPostEngineInit();
#if WITH_EDITOR
	void OnBeginPie(bool isSimulating);
	void OnEndPie(bool isSimulating);
#endif

	TSharedPtr<Drs::XrPlatform::FXrControllerExtensions> ControllerExtensions;
	TSharedPtr<Drs::XrPlatform::FXrDeviceExtensions> DeviceExtensions;
};
