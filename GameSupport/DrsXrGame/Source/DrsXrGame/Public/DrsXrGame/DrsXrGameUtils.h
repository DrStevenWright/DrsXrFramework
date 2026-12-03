// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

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
}
