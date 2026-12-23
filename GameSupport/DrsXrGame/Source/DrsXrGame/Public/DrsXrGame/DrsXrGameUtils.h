// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

class APawn;
class UDrsHandJointLookup;
struct FReferenceSkeleton;

/**
 * Helper functions for DrsXrGame.
 */
namespace Drs::XrGame
{
	//---------------------------------------------
	// Pawn control
	//---------------------------------------------

	/**
	 * Whether a player on this machine controls the pawn. (An AI controller is also local on the server and in standalone play.)
	 */
	DRSXRGAME_API bool IsLocalPlayerPawn(const APawn* pawn);

	/**
	 * Whether a player on another machine controls the pawn.
	 */
	DRSXRGAME_API bool IsRemotePlayerPawn(const APawn* pawn);

	//---------------------------------------------
	// Hand mirroring
	//---------------------------------------------
	// These mirror the data, so that a hand mesh never needs a negative scale, which breaks its physics bodies, flips
	// the axes of everything attached to it, and complicates writing tracked joints.

	inline FVector MirrorHandRelativeLocation(const FVector& location)
	{
		// A transform relative to one hand is mapped to the other hand by reflecting across the XZ plane
		// (where Y is the palm direction).
		return FVector(location.X, -location.Y, location.Z);
	}

	inline FQuat MirrorHandRelativeRotation(const FQuat& rotation)
	{
		// The reflection reverses rotations about X and Z, and keeps those about Y.
		return FQuat(-rotation.X, rotation.Y, -rotation.Z, rotation.W);
	}

	inline FRotator MirrorHandRelativeRotation(const FRotator& rotation)
	{
		return FRotator(rotation.Pitch, -rotation.Yaw, -rotation.Roll);
	}
	
	inline FTransform MirrorHandRelativeTransform(const FTransform& transform)
	{
		// Mirrors the location and rotation, and keeps the scale. 
		return FTransform(MirrorHandRelativeRotation(transform.GetRotation()), MirrorHandRelativeLocation(transform.GetLocation()), transform.GetScale3D());
	}

	/**
	 * Mirrors one hand mesh's pose onto the other hand's mesh. Poses are local bone transforms, in each skeleton's bone
	 * order. Each target bone that follows a tracked joint, as its joint lookup names it, takes the matching source bone's
	 * rotation, mirrored, and keeps its own rest location and scale. Other target bones keep their rest pose.
	 */
	DRSXRGAME_API TArray<FTransform> MirrorHandLocalPose(
		const FReferenceSkeleton& source, const UDrsHandJointLookup& sourceJoints, TArrayView<const FTransform> sourcePose,
		const FReferenceSkeleton& target, const UDrsHandJointLookup& targetJoints);
}
