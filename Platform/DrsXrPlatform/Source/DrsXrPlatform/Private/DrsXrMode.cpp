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

namespace Drs::XrPlatform
{
	namespace
	{
		// -1 until it is set at the start of a session, then 0 or 1. Written on the game thread only.
		std::atomic<int8> XrModeState{ -1 };
	}

	void Private::SetXrModeForSession()
	{
		// A headset is connected and the user intends to use it. In the editor, that is a VR Preview session (which needs a
		// connected headset). Outside it, the app started with a headset (OpenXR has a system for it) and without -noHMD.
		bool isXrMode = !IsXrDisabledByCommandLine() && GEngine && UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayConnected();
#if WITH_EDITOR
		isXrMode = isXrMode && (!GIsEditor || (GEditor && GEditor->IsVRPreviewActive()));
#endif
		XrModeState.store(isXrMode ? 1 : 0);
		DRS_LOG(LogDrsXrPlatform, Log, "XR mode for this session: %s.", *LexToString(isXrMode));
	}

	void Private::ResetXrMode()
	{
		XrModeState.store(-1);
	}

	bool IsXrDisabledByCommandLine()
	{
		static const bool isDisabled = FParse::Param(FCommandLine::Get(), TEXT("noHMD"));
		return isDisabled;
	}

	bool IsXrMode()
	{
		const int8 state = XrModeState.load();

		// Outside a session the editor is not in XR, and commandlets never are. A game asks too early if it asks before
		// PostEngineInit: use IsXrDisabledByCommandLine there.
		ensureMsgf(state >= 0 || GIsEditor || IsRunningCommandlet() || IsRunningDedicatedServer(), TEXT("IsXrMode was called before the session started."));
		return state > 0;
	}
}
