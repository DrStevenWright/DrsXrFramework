// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsXrArbiter/DrsXrArbiterTypes.h"
#include "Engine/DeveloperSettings.h"

#include "DrsXrArbiterSettings.generated.h"

/**
 * Project settings for the XR arbiter, covering selection of the OpenXR runtime (on Windows), and selection of a
 * vendor-specific XR plugin (e.g. MetaXR or PicoOpenXR).
 */
UCLASS(Config = DrsXrPlatform, DefaultConfig, DisplayName = "XR Arbiter")
class DRSXRARBITER_API UDrsXrArbiterSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDrsXrArbiterSettings()
	{
		// Project Settings > DRS > XR Arbiter.
		CategoryName = TEXT("DRS");
	}

	/** The supported OpenXR runtimes, how to find them and how to identify them. */
	UPROPERTY(Config, EditAnywhere, Category = "OpenXR Runtime", meta = (TitleProperty = "Name"))
	TArray<FDrsXrRuntime> Runtimes;

	/**
	 * The priority order in which the runtimes should be considered. The first runtime that is found to be installed
	 * and running on the PC will be selected. If none are selected, then the application will continue with whichever
	 * OpenXR runtime is currently active (if any).
	 */
	UPROPERTY(Config, EditAnywhere, Category = "OpenXR Runtime")
	TArray<FName> RuntimePriority;

	/**
	 * Forces the selection of a specific XR plugin for this project, whatever the hardware. Use it only where the hardware
	 * is known and fixed. Do not use for projects that run on devices from several vendors. 'None' leaves the arbiter to
	 * make the choice based on the current device.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Vendor Plugin", DisplayName = "Project Override", meta = (GetOptions = "GetXrPluginOptions"))
	FName XrArbiterProjectOverride;

	/** The supported vendor XR plugins, and the keywords that identify their hardware. The first vendor that matches the
	 * current device is chosen. */
	UPROPERTY(Config, EditAnywhere, Category = "Vendor Plugin", meta = (TitleProperty = "Id"))
	TArray<FDrsXrVendor> Vendors;

	/** Returns the available XR plugin vendors as an array of strings, for use in XrArbiterProjectOverride property selection. */
	UFUNCTION()
	static TArray<FString> GetXrPluginOptions();

	/** The OpenXR runtimes that settings can name: the runtimes above, and Android for standalone devices. For GetOptions. */
	UFUNCTION()
	static TArray<FString> GetXrRuntimeOptions();
};
