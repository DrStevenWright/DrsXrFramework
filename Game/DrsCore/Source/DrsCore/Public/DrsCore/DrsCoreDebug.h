// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsConsoleVar.h"

/** DrsCore debug variables. */
namespace Drs::Core::Debug
{
	/** Drs.Core.DebugPointerAim: draws the laser pointer aims, with their shoulder estimates. */
	extern DRSCORE_API FHandConsoleVar DebugPointerAim;

	/** Drs.Core.DebugTeleportAim: draws the teleport beam aims, with their shoulder estimates. */
	extern DRSCORE_API FHandConsoleVar DebugTeleportAim;
}
