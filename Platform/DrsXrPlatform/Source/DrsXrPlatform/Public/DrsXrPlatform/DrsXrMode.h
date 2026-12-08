// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/Patterns/DrsBadge.h"

class FDrsXrPlatformModule;

/**
 * XR mode defines whether a session runs in XR, meaning that a headset is connected and the user intends to use it.
 * The decision is driven by DrsXrPlatformModule and the result exposed by via DrsXrPlatformLibrary.
 * XR mode is local-only (i.e. not replicated).
 */
namespace Drs::XrPlatform
{
	/** Whether the current session runs in XR. */
	DRSXRPLATFORM_API bool IsXrMode();
	
	/** Sets the XR mode for a session that is starting. Only FDrsXrPlatformModule can call and only on the game thread. */
	void SetXrModeForSession(TBadge<FDrsXrPlatformModule>);

	/** Clears the XR mode when a PIE session ends. Only FDrsXrPlatformModule can call it. */
	void ResetXrMode(TBadge<FDrsXrPlatformModule>);
	
	/** Whether -noHMD was supplied as a command-line argument, meaning that this run does not and will not use XR.
	 *  Safe to call at any time, including at startup. */
	DRSXRPLATFORM_API bool IsXrDisabledByCommandLine();
}
