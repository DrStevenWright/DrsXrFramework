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
 */
UCLASS(Config = Engine, DefaultConfig, DisplayName = "XR Platform")
class DRSXRPLATFORM_API UDrsXrPlatformSettings : public UDeveloperSettings
{
	GENERATED_BODY()

	// Keep Config = Engine: DrsXrPlatform_UPL.xml reads these settings, and UPL can read only the engine's standard config
	// files.

public:
	UDrsXrPlatformSettings()
	{
		// Project Settings > DRS > XR Platform.
		CategoryName = TEXT("DRS");
	}

	/**
	 * Parses HandTrackingSupport from the config text rather than from this settings object, so it is safe to call at
	 * the 'EarliestPossible' loading phase. Read the setting with this function, rather than with GetDefault. OpenXR
	 * calls the extension plugins before UObjects can be created, where GetDefault would crash.
	 */
	static EDrsXrHandTrackingSupport ParseHandTrackingSupport();

	/** Whether the project supports tracked hands, physical controllers, or both. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Tracking")
	EDrsXrHandTrackingSupport HandTrackingSupport = EDrsXrHandTrackingSupport::ControllersAndHands;

	/** Tracking frequency for hand-tracking. Higher responsiveness comes at the cost of performance. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Tracking")
	EDrsXrHandTrackingFrequency HandTrackingFrequency = EDrsXrHandTrackingFrequency::High;

	/** The axis value (0 to 1) above which a tracked-hand gesture (e.g. pinch) counts as pressed. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Gestures", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GesturePressThreshold = 0.9f;

	/** The value (0 to 1) below which a pressed gesture is released. Set it lower than 'Gesture Press Threshold', so that a
	 * value hovering around one threshold doesn't press and release repeatedly. */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Gestures", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GestureReleaseThreshold = 0.7f;

	/** Whether the project uses passthrough. */
	UPROPERTY(Config, EditAnywhere, Category = "Passthrough")
	bool bEnablePassthrough = true;
};
