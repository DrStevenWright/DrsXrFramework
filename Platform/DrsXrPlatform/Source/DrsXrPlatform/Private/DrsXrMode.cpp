// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPlatform/DrsXrMode.h"

#include "DrsBase/DrsLog.h"
#include "DrsXrPlatform/DrsXrPlatform.h"
#include "Engine/Engine.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#if WITH_EDITOR
#include "Editor.h"
#endif

#include <atomic>

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrMode, Log, All);

namespace Drs::XrPlatform
{
	namespace
	{
		// -1 until it is set at the start of a session, then 0 or 1. Written on the game thread only.
		std::atomic<int8> XrModeState{ -1 };
	}

	bool IsXrMode()
	{
		/**
		 * Whether the current session runs in XR.
		 * - In the editor, that is a VR Preview session (which needs a connected headset). It is decided as each PIE
		 *   session begins and is false outside PIE.
		 * - Outside the editor, it is decided once at PostEngineInit, if the app started with a headset connected and
		 *   without -noHMD.
		 * - A game that starts outside XR never enters it (its XR system is shut down), and a headset that connects later
		 *   will not change it.
		 * - Always false in commandlets and on dedicated servers.
		 * - If queried before PostEngineInit this returns false and fires an ensure.
		 * - Code that runs at startup uses IsXrDisabledByCommandLine.
		 * - Thread-safe.
		 */
		const int8 state = XrModeState.load();
		ensureMsgf(state >= 0 || GIsEditor || IsRunningCommandlet() || IsRunningDedicatedServer(), TEXT("IsXrMode was called before the session started."));
		return state > 0;
	}
	
	void SetXrModeForSession(TBadge<FDrsXrPlatformModule>)
	{
		// XR mode means that a headset is connected and the user intends to use it.
		bool isXrMode = !IsXrDisabledByCommandLine() && GEngine && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayConnected();
#if WITH_EDITOR
		if (GIsEditor)
		{
			isXrMode &= (GEditor && GEditor->IsVRPreviewActive());
		}
#endif
		XrModeState.store(isXrMode ? 1 : 0);
		DRS_LOG(LogDrsXrMode, Log, "XR mode for this session: %s.", *LexToString(isXrMode));
	}

	void ResetXrMode(TBadge<FDrsXrPlatformModule>)
	{
		XrModeState.store(-1);
	}

	bool IsXrDisabledByCommandLine()
	{
		static const bool isDisabled = FParse::Param(FCommandLine::Get(), TEXT("noHMD"));
		return isDisabled;
	}
}
