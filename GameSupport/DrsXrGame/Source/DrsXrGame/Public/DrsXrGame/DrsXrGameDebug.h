// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsConsoleVar.h"

enum class EDrsHandTranslucencyMode : uint8;

/** DrsXrGame's debug variables. */
namespace Drs::XrGame::Debug
{
	/** Drs.XrGame.DebugControllers: draws the motion controller transforms along with their OpenXR grip, aim and palm poses. */
	extern DRSXRGAME_API FHandConsoleVar DebugControllers;

	/** Drs.XrGame.DebugHands: draws the hand mesh joints, bones and sockets. */
	extern DRSXRGAME_API FHandConsoleVar DebugHands;

	/** Drs.XrGame.HandPoseCapture: enables a PIE tool for capturing and saving tracked-hand poses as anim sequences. */
	extern DRSXRGAME_API FHandConsoleVar HandPoseCapture;
}

/** DrsXrGame's feature variables. */
namespace Drs::XrGame
{
	/** The hand translucency mode on this device. Set by device profiles. Read-only at runtime. */
	extern DRSXRGAME_API TConsoleVar<FString> HandTranslucencyMode;

	/** The hand translucency mode on this device. An unrecognised value counts as OpaqueOnly, with a warning. */
	DRSXRGAME_API EDrsHandTranslucencyMode GetHandTranslucencyMode();
}
