// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Hand/DrsHandJoint.h"

#include "HeadMountedDisplayTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsHandJoint)

// The tracked joints are cast to and from the engine's keypoints, so they must stay in the same order.
static_assert(static_cast<int32>(EDrsHandJoint::Palm) == static_cast<int32>(EHandKeypoint::Palm));
static_assert(static_cast<int32>(EDrsHandJoint::Wrist) == static_cast<int32>(EHandKeypoint::Wrist));
static_assert(static_cast<int32>(EDrsHandJoint::ThumbTip) == static_cast<int32>(EHandKeypoint::ThumbTip));
static_assert(static_cast<int32>(EDrsHandJoint::IndexMetacarpal) == static_cast<int32>(EHandKeypoint::IndexMetacarpal));
static_assert(static_cast<int32>(EDrsHandJoint::IndexTip) == static_cast<int32>(EHandKeypoint::IndexTip));
static_assert(static_cast<int32>(EDrsHandJoint::MiddleMetacarpal) == static_cast<int32>(EHandKeypoint::MiddleMetacarpal));
static_assert(static_cast<int32>(EDrsHandJoint::MiddleTip) == static_cast<int32>(EHandKeypoint::MiddleTip));
static_assert(static_cast<int32>(EDrsHandJoint::RingMetacarpal) == static_cast<int32>(EHandKeypoint::RingMetacarpal));
static_assert(static_cast<int32>(EDrsHandJoint::RingTip) == static_cast<int32>(EHandKeypoint::RingTip));
static_assert(static_cast<int32>(EDrsHandJoint::LittleMetacarpal) == static_cast<int32>(EHandKeypoint::LittleMetacarpal));
static_assert(static_cast<int32>(EDrsHandJoint::LittleTip) == static_cast<int32>(EHandKeypoint::LittleTip));
static_assert(Drs::XrGame::TrackedHandJointCount == EHandKeypointCount);

namespace Drs::XrGame
{
	EDrsHandJoint GetParentHandJoint(EDrsHandJoint joint)
	{
		switch (joint)
		{
		case EDrsHandJoint::Wrist:
			return EDrsHandJoint::Invalid;

		case EDrsHandJoint::Palm:
		case EDrsHandJoint::ThumbMetacarpal:
		case EDrsHandJoint::IndexMetacarpal:
		case EDrsHandJoint::MiddleMetacarpal:
		case EDrsHandJoint::RingMetacarpal:
		case EDrsHandJoint::LittleMetacarpal:
		case EDrsHandJoint::WristSocket:
		case EDrsHandJoint::AimSocket:
			return EDrsHandJoint::Wrist;

		case EDrsHandJoint::PalmSocket:
			return EDrsHandJoint::Palm;

		case EDrsHandJoint::IndexTipSocket:
			return EDrsHandJoint::IndexTip;

		case EDrsHandJoint::Count:
			return EDrsHandJoint::Invalid;

		default:
			// The other finger joints hang from the joint before them.
			return static_cast<EDrsHandJoint>(static_cast<int32>(joint) - 1);
		}
	}

	EDrsHandJoint ToHandJoint(EHandKeypoint keypoint)
	{
		return static_cast<EDrsHandJoint>(keypoint);
	}

	TOptional<EHandKeypoint> ToHandKeypoint(EDrsHandJoint joint)
	{
		return IsTrackedHandJoint(joint) ? static_cast<EHandKeypoint>(joint) : TOptional<EHandKeypoint>();
	}
}
