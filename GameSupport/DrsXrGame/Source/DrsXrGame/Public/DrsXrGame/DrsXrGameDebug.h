// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsConsoleVar.h"

/** DrsXrGame's console variables, all in one place. Each reads cheaply enough to check every frame on the game thread. */
namespace Drs::XrGame::Debug
{
	/** Drs.XrGame.DebugControllers: draws the motion controllers and their OpenXR grip, aim and palm poses. */
	extern DRSXRGAME_API FHandConsoleVar DebugControllers;

	/** Drs.XrGame.DebugHands: draws the hand joints and the bones between them. */
	extern DRSXRGAME_API FHandConsoleVar DebugHands;

	/** Drs.XrGame.DebugAim: draws the aim, at level 1 the rays, and at 2 also the shoulders and the blended directions. */
	extern DRSXRGAME_API TConsoleVar<int32> DebugAim;

	/**
	 * Drs.XrGame.HandPoseCapture: the hands that hand pose capture is on for. Those tracked hands show unstretched, as a
	 * captured pose looks: only the joints' rotations, on the mesh's own bone lengths and thickness. The capture itself
	 * is an editor tool (DrsXrGameEditor).
	 */
	extern DRSXRGAME_API FHandConsoleVar HandPoseCapture;
}
