// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "InputCoreTypes.h"

namespace Drs::Input
{
	/** 
	 * Definition of a tracked-hand gesture as a collection of device-agnostic input keys. These include an axis value
	 * (from 0.0 to 1.0), a pressed state, and a ready state (for hover feedback). The XR platform layer raises these
	 * inputs from the OpenXR hand interaction profile. All gameplay input mapping contexts map to these keys instead
	 * of to platform-specific ones.
	 */
	struct DRSINPUT_API FTrackedHandGestureKeys
	{
		FKey Axis;
		FKey Press;
		FKey Ready; // Pressed while the hand is tracked and shaped for the gesture, so its value can be trusted.
	};

	/**
	 * The full set of device-agnostic gesture keys for one hand.
	 * (See FMotionControllerHandKeys for the device-agnostic motion controller keys.)
	 */
	struct DRSINPUT_API FTrackedHandKeys
	{
		explicit FTrackedHandKeys(EDrsHand hand);

		FTrackedHandGestureKeys Pinch;
		FTrackedHandGestureKeys AimActivate;
		FTrackedHandGestureKeys Grasp;

		// Microgestures: each is a press and release in the frame it happens.
		FKey SwipeLeft;
		FKey SwipeRight;
		FKey SwipeForward;
		FKey SwipeBackward;
		FKey ThumbTap;
	};

	/** Gets the keys for a hand. */
	DRSINPUT_API const FTrackedHandKeys& GetTrackedHandKeysForHand(EDrsHand hand);

	/** Registers all of the keys with the engine's key table. Called by the DrsInput module at startup. */
	void RegisterTrackedHandKeys();

	/** Removes the keys again. Called by the DrsInput module at shutdown. */
	void UnregisterTrackedHandKeys();
}
