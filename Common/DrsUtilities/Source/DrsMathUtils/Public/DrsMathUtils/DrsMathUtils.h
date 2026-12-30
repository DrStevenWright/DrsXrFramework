// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

DRSMATHUTILS_API DECLARE_LOG_CATEGORY_EXTERN(LogDrsMathUtils, Log, All);

/**
 * DRS maths utilities.
 */
namespace Drs::Math
{
	// Keeps only the yaw of a rotation, e.g. to get a level heading from an HMD orientation.
	DRSMATHUTILS_API FQuat ToYawOnly(const FQuat& rotation);
}
