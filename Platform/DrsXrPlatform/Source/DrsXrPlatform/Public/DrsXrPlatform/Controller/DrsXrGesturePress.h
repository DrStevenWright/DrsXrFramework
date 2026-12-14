// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

namespace Drs::XrPlatform
{
	/**
	 * Turns a gesture's value axis value (0 to 1) into a press. Uses hysteresis to avoid flickering.
	 */
	struct FXrGesturePress
	{
		bool bIsPressed = false;

		/** Updates the press from a new value, and returns whether it changed. */
		bool Update(float value, float pressThreshold, float releaseThreshold)
		{
			const bool wasPressed = bIsPressed;
			bIsPressed = (value >= (bIsPressed ? releaseThreshold : pressThreshold));
			return bIsPressed != wasPressed;
		}
	};
}
