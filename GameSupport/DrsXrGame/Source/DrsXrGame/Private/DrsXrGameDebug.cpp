// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsXrGameDebug.h"

namespace Drs::XrGame::Debug
{
	FHandConsoleVar DebugControllers(TEXT("Drs.XrGame.DebugControllers"), EDrsHandMask::None,
		TEXT("Draw the motion controller transforms along with their OpenXR grip, aim and palm poses: Off, Left, Right or Both."));

	FHandConsoleVar DebugHands(TEXT("Drs.XrGame.DebugHands"), EDrsHandMask::None,
		TEXT("Draw the hand mesh joints, bones and sockets: Off, Left, Right or Both."));

	FHandConsoleVar HandPoseCapture(TEXT("Drs.XrGame.HandPoseCapture"), EDrsHandMask::None,
		TEXT("Hand pose capture tool: Off, Left, Right or Both. ")
		TEXT("For use in hand-tracking mode to capture the hand's pose as an anim sequence asset. ")
		TEXT("During capture mode, the tracked-hand pose will be modified in order to preview how the resulting animated pose will look. ")
		TEXT("Once enabled in PIE, press the space key to start the capture countdown."));
}

namespace Drs::XrGame
{
	TConsoleVar<bool> TranslucencyFeaturesSupported(TEXT("Drs.XrGame.TranslucencyFeaturesSupported"), false,
		TEXT("Specifies whether the device can afford translucency features which cost an extra render pass (e.g. translucent hands). ")
		TEXT("Off by default - enable via device profiles."));
}
