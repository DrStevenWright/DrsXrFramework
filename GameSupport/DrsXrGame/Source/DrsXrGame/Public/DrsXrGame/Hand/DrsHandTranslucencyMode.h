// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsHandTranslucencyMode.generated.h"

/**
 * Whether hands can be translucent on this device, and whether they start translucent by default.
 */
UENUM(BlueprintType)
enum class EDrsHandTranslucencyMode : uint8
{
	/** Hands stay opaque and pay nothing for translucency. */
	OpaqueOnly,

	/** Hands start opaque and can switch to translucent. */
	OpaqueByDefault,

	/** Hands start translucent and can switch to opaque. */
	TranslucentByDefault,
};
