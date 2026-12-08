// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

class UDrsHandJointLookup;
struct FReferenceSkeleton;

/** Helper functions for DrsXrGame. */
namespace Drs::XrGame
{
	//---------------------------------------------
	// Hand mirroring: The pawn's hands are separate meshes whose axes match (X along the fingers, Z out the back of the
	// hand), so a transform relative to one hand is mapped to the other hand by reflecting across the XZ plane.
	//---------------------------------------------

	inline FVector MirrorHandRelativeLocation(const FVector& location)
	{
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
	 * A hand mesh's transform relative to its motion controller, which follows the palm pose, that puts the mesh's palm
	 * socket (its rest transform relative to the mesh) on the palm pose, moved by an offset in the palm pose's axes.
	 */
	inline FTransform GetPalmSocketControllerTransform(const FTransform& restPalmSocket, const FTransform& palmSocketOffset)
	{
		return restPalmSocket.Inverse() * palmSocketOffset;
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
