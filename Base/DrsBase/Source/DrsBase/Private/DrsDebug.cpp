// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsBase/DrsDebug.h"

#include "HAL/IConsoleManager.h"

// The Engine module's default (EngineDefines.h), which DrsBase can't include. A target that sets it keeps its own value.
#ifndef UE_ENABLE_DEBUG_DRAWING
#define UE_ENABLE_DEBUG_DRAWING (!(UE_BUILD_SHIPPING || UE_BUILD_TEST) || WITH_EDITOR)
#endif

namespace Drs
{
	bool CanDebugDraw()
	{
#if UE_ENABLE_DEBUG_DRAWING
		// Cache the console var once registered by the engine. DrsBase has no startup, so this needs to be done lazily.
		static const IConsoleVariable* enableDrawDebugHelpers = nullptr;
		if (!enableDrawDebugHelpers)
		{
			enableDrawDebugHelpers = IConsoleManager::Get().FindConsoleVariable(TEXT("r.EnableDrawDebugHelpers"));
		}
		
		// The engine's DrawDebug functions already do nothing when the console var is off - checking it is useful only
		// for skipping the work of preparing what to draw.
		return enableDrawDebugHelpers ? enableDrawDebugHelpers->GetBool() : true;
#else
		return false;
#endif
	}
}
