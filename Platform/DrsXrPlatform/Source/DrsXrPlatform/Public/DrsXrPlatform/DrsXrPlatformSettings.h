// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DeveloperSettings.h"

#include "DrsXrPlatformSettings.generated.h"

/** Which input modes the project supports. */
UENUM()
enum class EDrsXrHandTrackingSupport : uint8
{
	/** Physical controllers only. */
	ControllersOnly,
	/** Physical controllers and tracked hands. */
	ControllersAndHands,
	/** Tracked hands only. */
	HandsOnly,
};

/** How often hands are tracked. */
UENUM()
enum class EDrsXrHandTrackingFrequency : uint8
{
	Low,
	High,
};


/**
 * Project settings for the XR platform on every device, and for how Android packages declare its features.
 * Config = Engine because DrsXrPlatform_UPL.xml reads these settings and UPL can only read the fixed config hierarchies.
 */
UCLASS(Config = Engine, DefaultConfig, DisplayName = "XR Platform")
class DRSXRPLATFORM_API UDrsXrPlatformSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDrsXrPlatformSettings()
	{
		// Project Settings > DRS > XR Platform.
		CategoryName = TEXT("DRS");
	}

	/** Parse HandTrackingSupport from the config text rather than this settings object. (Safe to call at "Earliest Possible" phase.) */
	static EDrsXrHandTrackingSupport ParseHandTrackingSupport();

	/** Whether the project supports tracked hands, physical controllers, or both. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Tracking")
	EDrsXrHandTrackingSupport HandTrackingSupport = EDrsXrHandTrackingSupport::ControllersAndHands;

	/** Tracking frequency for hand-tracking. Higher responsiveness comes at the cost of performance. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Tracking")
	EDrsXrHandTrackingFrequency HandTrackingFrequency = EDrsXrHandTrackingFrequency::High;

	/** Whether the project uses passthrough. */
	UPROPERTY(Config, EditAnywhere, Category = "Passthrough")
	bool bEnablePassthrough = true;
};
