// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsHandJoint.generated.h"

enum class EHandKeypoint : uint8;

/**
 * DRS hand joints and sockets. These include equivalents to the standard hand joints used by OpenXR, followed by custom
 * sockets used by the DRS framework. All hand meshes used by the DRS framework require these custom sockets added to them.
 * Their positioning should be as consistent as possible between each skeleton.
 */
UENUM(BlueprintType)
enum class EDrsHandJoint : uint8
{
	Palm,
	Wrist,
	ThumbMetacarpal,
	ThumbProximal,
	ThumbDistal,
	ThumbTip,
	IndexMetacarpal,
	IndexProximal,
	IndexIntermediate,
	IndexDistal,
	IndexTip,
	MiddleMetacarpal,
	MiddleProximal,
	MiddleIntermediate,
	MiddleDistal,
	MiddleTip,
	RingMetacarpal,
	RingProximal,
	RingIntermediate,
	RingDistal,
	RingTip,
	LittleMetacarpal,
	LittleProximal,
	LittleIntermediate,
	LittleDistal,
	LittleTip,
	
	WristSocket UMETA(DisplayName = "Wrist (DRS)"),
	PalmSocket UMETA(DisplayName = "Palm (DRS)"),
	IndexTipSocket UMETA(DisplayName = "Index Tip (DRS)"),
	
	/** Where aimable beams start from. For stability, it moves with the wrist only rather than being affected by the fingers. */
	AimSocket UMETA(DisplayName = "Aim (DRS)"),

	Count UMETA(Hidden),
	Invalid = Count UMETA(Hidden)
};


namespace Drs::XrGame
{
	constexpr int32 HandJointCount = static_cast<int32>(EDrsHandJoint::Count);

	/** The number of tracked joints per hand (i.e. excluding custom DRS sockets). */
	constexpr int32 TrackedHandJointCount = static_cast<int32>(EDrsHandJoint::LittleTip) + 1;

	/** The parent of a given DRS hand joint. Invalid for the root joint (wrist). */
	DRSXRGAME_API EDrsHandJoint GetParentHandJoint(EDrsHandJoint joint);

	/** Whether a joint is one of the tracked joints rather than a custom DRS socket. */
	constexpr bool IsTrackedHandJoint(EDrsHandJoint joint) { return static_cast<int32>(joint) < TrackedHandJointCount; }

	/** The corresponding DRS hand joint for an engine hand keypoint. */
	DRSXRGAME_API EDrsHandJoint ToHandJoint(EHandKeypoint keypoint);

	/** The corresponding engine hand keypoint for a DRS hand joint. Unset for the custom DRS sockets. */
	DRSXRGAME_API TOptional<EHandKeypoint> ToHandKeypoint(EDrsHandJoint joint);
}
