// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsCore/DrsCoreDebug.h"

namespace Drs::Core::Debug
{
	FHandConsoleVar DebugPointerAim(TEXT("Drs.Core.DebugPointerAim"), EDrsHandMask::None,
		TEXT("Draw the laser pointer aims and their shoulder estimates: Off, Left, Right or Both."));

	FHandConsoleVar DebugTeleportAim(TEXT("Drs.Core.DebugTeleportAim"), EDrsHandMask::None,
		TEXT("Draw the teleport beam aims and their shoulder estimates: Off, Left, Right or Both."));
}
