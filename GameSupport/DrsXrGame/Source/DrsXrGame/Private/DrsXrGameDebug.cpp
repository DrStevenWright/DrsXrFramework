// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsXrGameDebug.h"

namespace Drs::XrGame::Debug
{
	FHandConsoleVar DebugControllers(TEXT("Drs.XrGame.DebugControllers"), EDrsHandMask::None,
		TEXT("Draw the motion controllers and their OpenXR grip, aim and palm poses: Off, Left, Right or Both."));

	FHandConsoleVar DebugHands(TEXT("Drs.XrGame.DebugHands"), EDrsHandMask::None,
		TEXT("Draw the hand joints and the bones between them: Off, Left, Right or Both. The DRS sockets are drawn in yellow."));

	TConsoleVar<int32> DebugAim(TEXT("Drs.XrGame.DebugAim"), 0,
		TEXT("Draw the aim: 0 off, 1 the aim rays, 2 also the estimated shoulders and the two directions that are blended."));

	FHandConsoleVar HandPoseCapture(TEXT("Drs.XrGame.HandPoseCapture"), EDrsHandMask::None,
		TEXT("Hand pose capture: Off, Left, Right or Both. Those tracked hands show as a captured pose looks, following only the joints' rotations ")
		TEXT("on the mesh's own bone lengths and thickness. In play in the editor, the spacebar then captures them as sequences, after a countdown."));
}
