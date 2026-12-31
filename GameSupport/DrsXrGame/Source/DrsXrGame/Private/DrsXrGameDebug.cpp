// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsXrGameDebug.h"

#include "DrsBase/DrsLog.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/Hand/DrsHandTranslucencyMode.h"

namespace Drs::Debug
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

namespace Drs::Hand
{
	// Read-only, because a hand configures itself (and its parts) for translucency at BeginPlay or else never.
	TConsoleVar<FString> HandTranslucencyMode(TEXT("Drs.XrGame.HandTranslucencyMode"), TEXT("OpaqueByDefault"),
		TEXT("Whether hands can be translucent on this device, and whether they start translucent by default: \"OpaqueOnly\", \"OpaqueByDefault\" or \"TranslucentByDefault\". ")
		TEXT("Translucent hands cost an extra custom depth pass. ")
		TEXT("Set via device profiles only."),
		ECVF_ReadOnly);

	EDrsHandTranslucencyMode GetHandTranslucencyMode()
	{
		// Parsed once and then cached.
		static const EDrsHandTranslucencyMode mode = []
		{
			const FString value = HandTranslucencyMode.Get();
			const UEnum* modeEnum = StaticEnum<EDrsHandTranslucencyMode>();
			for (int32 index = 0; index < modeEnum->NumEnums() - 1; ++index)
			{
				if (value.Equals(modeEnum->GetNameStringByIndex(index), ESearchCase::IgnoreCase))
				{
					return static_cast<EDrsHandTranslucencyMode>(modeEnum->GetValueByIndex(index));
				}
			}

			DRS_LOG(LogDrsXrGame, Warning, "%s is '%s', which isn't a hand translucency mode, therefore hands stay opaque. Use OpaqueOnly, OpaqueByDefault or TranslucentByDefault.", *HandTranslucencyMode.GetName(), *value);
			return EDrsHandTranslucencyMode::OpaqueOnly;
		}();

		return mode;
	}
}
