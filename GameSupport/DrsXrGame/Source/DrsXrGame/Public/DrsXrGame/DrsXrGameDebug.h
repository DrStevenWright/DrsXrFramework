// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsConsoleVar.h"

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
	/**
	 * Drs.XrGame.TranslucencyFeaturesSupported: allows device profiles to enable translucency features only on platforms
	 * that can afford the performance cost.
	 */
	extern DRSXRGAME_API TConsoleVar<bool> TranslucencyFeaturesSupported;
}
