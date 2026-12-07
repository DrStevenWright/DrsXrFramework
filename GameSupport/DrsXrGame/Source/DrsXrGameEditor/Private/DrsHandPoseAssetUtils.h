// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"

class UAnimSequence;
class USkeletalMesh;

/** Utils for working with hand pose animation sequence assets. */
namespace Drs::XrGame::Editor
{
	/**
	 * Saves a pose as a new one-frame sequence for the mesh's skeleton, in folder (a long package path, such as
	 * /DrsXrGame/Hands/Poses), named baseName with the first free number (baseName_001). localPose holds a local
	 * transform for each of the mesh's bones. Returns the saved sequence, or null on failure.
	 */
	UAnimSequence* CreateHandPoseSequence(USkeletalMesh& mesh, TArrayView<const FTransform> localPose, const FString& folder, const FString& baseName);

	/**
	 * Which DRS hand a given animation sequence describes a pose for. Determined by comparing the skeletal mesh against
	 * those referenced in the DRS hand joint lookups.
	 */
	TOptional<EDrsHand> FindHandForSequence(const UAnimSequence& sequence);

	/**
	 * For a given hand pose animation sequence, this mirrors the hand pose onto the opposite hand and saves it as a new
	 * animation sequence asset. The name swaps an _L or _R marker, or adds one.
	 * Returns the saved animation sequence, or null on failure.
	 */
	UAnimSequence* MirrorHandPoseSequence(const UAnimSequence& source);
}
