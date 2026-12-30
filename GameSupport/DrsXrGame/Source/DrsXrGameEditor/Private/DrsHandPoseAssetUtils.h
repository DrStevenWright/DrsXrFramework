// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"

class UAnimSequence;
class USkeletalMesh;

/** Hand pose capture and the work on hand pose assets. */
DECLARE_LOG_CATEGORY_EXTERN(LogDrsHandPose, Log, All);

/** Utils for working with hand pose animation sequence assets. */
namespace Drs::HandPose 
{
	/**
	 * Finds the first free asset name in a folder (a long package path, such as /DrsXrGame/Hands/Poses) built from the
	 * supplied 'baseName' argument, appended with a number (e.g. baseName_001). Returns false if none is free.
	 */
	bool FindFreePoseName(const FString& folder, const FString& baseName, FString& outPackageName, FString& outAssetName);

	/**
	 * Saves a supplied local hand pose (a local transform for each of the mesh's bones) as a new one-frame sequence for
	 * the supplied mesh's skeleton, under the given package and asset names. Returns the saved sequence, or null on failure.
	 */
	UAnimSequence* SavePoseSequence(USkeletalMesh& mesh, TArrayView<const FTransform> localPose, const FString& packageName, const FString& assetName);

	/**
	 * Returns which DRS hand a given animation sequence describes a pose for. Determined by comparing the skeletal mesh
	 * against those referenced in the DRS hand joint lookups.
	 */
	TOptional<EDrsHand> FindHandForSequence(const UAnimSequence& sequence);

	/**
	 * For a given hand pose animation sequence, this mirrors the hand pose onto the opposite hand and saves it as a new
	 * animation sequence asset. Any Left/Right references or _L/_R markers in the name will be swapped. One will be added
	 * if none exist. Returns the saved animation sequence, or null on failure.
	 */
	UAnimSequence* MirrorHandPoseSequence(const UAnimSequence& source);
}
