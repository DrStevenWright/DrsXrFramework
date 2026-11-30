// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsMotionControllerSensorMode.generated.h"

/** Whether a motion controller's touch sensor, such as on the trigger or under the thumb, is supported and can be trusted. */
UENUM(BlueprintType)
enum class EDrsMotionControllerSensorMode : uint8
{
	/** Treat the sensor as missing until it sends its first touch. */
	Detect,

	/** The sensor works. */
	Supported,

	/** Ignore the sensor's inputs. */
	Unsupported
};
