// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DeveloperSettings.h"

#include "DrsXrArbiterEditorSettings.generated.h"

/** Editor preferences for the DRS XR arbiter. */
UCLASS(Config = EditorSettings, DisplayName = "XR Arbiter")
class DRSXRPLATFORMEDITOR_API UDrsXrArbiterEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDrsXrArbiterEditorSettings()
	{
		// Editor Preferences > DRS > XR Arbiter.
		CategoryName = TEXT("DRS");
	}

	/**
	 * If the XR arbiter selects between several installed vendor XR plugins, this option overrides which plugin loads
	 * in the editor. For example, use this if you need to edit the plugin settings without first connecting hardware of
	 * the corresponding type. 'None' leaves the choice to the project override and the hardware.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "XR Vendor Plugin", DisplayName = "Editor Override", meta = (ConfigRestartRequired = true, GetOptions = "DrsXrArbiter.DrsXrArbiterSettings.GetXrPluginOptions"))
	FName XrArbiterEditorOverride;
};
