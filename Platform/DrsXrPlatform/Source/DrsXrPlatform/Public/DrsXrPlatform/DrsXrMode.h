// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

/**
 * The XR mode: whether a session runs in XR, meaning a headset is connected and the user intends to use it. Local-only:
 * no replicated state. FDrsXrPlatformModule sets it as each session starts; UDrsXrPlatformLibrary::IsXrMode exposes it.
 */
namespace Drs::XrPlatform
{
	/** Whether -noHMD was given, so nothing in this run uses XR. Safe at any time, including at startup. */
	DRSXRPLATFORM_API bool IsXrDisabledByCommandLine();

	/**
	 * Whether the current session runs in XR. In the editor, that is a VR Preview session (which needs a connected
	 * headset); it is decided as each PIE session begins and is false outside PIE. Outside the editor, it is decided once
	 * at PostEngineInit, before the first map loads: the app started with a headset connected and without -noHMD. A game
	 * that starts outside XR never enters it (its XR system is shut down), and a headset that connects or disconnects later
	 * doesn't change it. Always false in commandlets and on dedicated servers. A game that asks before PostEngineInit gets
	 * false and an ensure, so code that runs at startup uses IsXrDisabledByCommandLine. Thread-safe.
	 */
	DRSXRPLATFORM_API bool IsXrMode();

	/** Setting the XR mode. Only FDrsXrPlatformModule calls these; they aren't exported, so other modules can't. */
	namespace Private
	{
		/** Sets the XR mode for the session that is starting, before any of its BeginPlay. Game thread only. */
		void SetXrModeForSession();

		/** Forgets the XR mode when a PIE session ends. */
		void ResetXrMode();
	}
}
