// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Containers/StaticArray.h"

class UDrsHandJointLookup;
struct FDrsTrackedHandPoseBlend;
struct FReferenceSkeleton;

/**
 * Helpers for posing a hand mesh from a tracked joints, including optional smoothing of the joints.
 * Arrays of joint locations and rotations are indexed by EHandKeypoint.
 */
namespace Drs::XrGame::TrackedHand
{
	/** Identifies individual fingers. */
	enum class EFinger : uint8
	{
		Thumb,
		Index,
		Middle,
		Ring,
		Little,
	};
	inline constexpr int32 EFingerCount = static_cast<int32>(EFinger::Little) + 1;

	
	/** Represents an individual hand mesh bone that will follow a tracked joint, */
	struct FBone
	{
		/** The tracked joint the bone follows, as an EHandKeypoint index. */
		int32 Joint = INDEX_NONE;

		/** The bone's index in the mesh's reference skeleton. */
		int32 BoneIndex = INDEX_NONE;

		/** The bone's local axis that points to the next joint, which is stretched to fit the joint's length. (INDEX_NONE for bones that aren't stretched.) */
		int32 LengthAxis = INDEX_NONE;

		/** The distance to the next joint in the rest pose. */
		float RestLength = 0.0f;
	};

	
	/*
	 * A collection of bones that follow tracked hand joints and finger length info measured once from a reference pose.
	 * This encapsulates what the posing code needs to know about the hand mesh and how it relates to the tracking data.
	 */
	struct FRestShape
	{
		TArray<FBone> Bones;           // Ordered with parents first.
		float RestFingerLength = 0.0f; // Total finger length at rest (0 if the mesh is missing a measured joint).
		float RestPalmLength = 0.0f;

		bool IsEmpty() const { return Bones.IsEmpty(); }
	};

	
	/** A tracked hand's pose as applied to the mesh's bones. */
	struct FPose
	{
		/** The mesh bone index of each tracked bone, parents first. */
		TArray<int32> BoneIndices;

		/** Each tracked bone's transform relative to the component, in the same order. */
		TArray<FTransform> BoneTransforms;
		
		/** The metacarpal and proximal bone indices, used to keep the knuckles in place for unstretched hands. */
		TArray<TPair<int32, int32>> PalmBones;
		
		/**
		 * Specifies whether to apply only the tracked rotations, keeping the mesh's own bone lengths and thickness.
		 * This is used by hand pose capture tools (Drs.XrGame.HandPoseCapture), to preview a hand pose exactly as it
		 * will be recorded.
		 */
		bool bIsUnstretched = false;
	};
	
	
	/** The smoothing state of a tracked hand, kept between frames. */
	struct FBlendState
	{
		/** Each finger joint's smoothed rotation relative to its parent. */
		TArray<FQuat> LocalRotations;

		/** The smoothed wrist joint, relative to the tracking space. */
		FTransform TrackingSpaceRoot;

		bool bIsPoseInitialized = false;
		bool bIsRootInitialized = false;

		void Reset() { bIsPoseInitialized = false; bIsRootInitialized = false; }
	};
	
	/** Finds the bones that follow the tracked joints, as named by the joint lookup, and measures them at rest. */
	DRSXRGAME_API FRestShape BuildRestShape(const FReferenceSkeleton& skeleton, const UDrsHandJointLookup& joints);

	/**
	 * Returns the metacarpal and proximal bone indices of each finger, which is needed to hold the metacarpals at
	 * rest on unstretched hands. This excludes the thumb, whose metacarpal genuinely moves.
	 */
	DRSXRGAME_API TArray<TPair<int32, int32>> FindPalmBones(const FRestShape& shape);
	
	/**
	 * Smooths jitter in tracked joints. This applies to each finger joint's rotation relative to its parent, then to the
	 * whole hand's movement relative to the tracking space (so that a moving pawn doesn't make the hand trail behind).
	 */
	DRSXRGAME_API void BlendPose(const FDrsTrackedHandPoseBlend& blend, FBlendState& state, const FTransform& trackingSpace, TArray<FQuat>& inOutJointRotations, TArray<FVector>& inOutJointLocations, float deltaTime);

	/** Scales hand joints about the wrist. */
	DRSXRGAME_API void ScaleAboutWrist(TArray<FVector>& inOutJointLocations, float scale);

	/** Calculates a finger's length, from its proximal joint to its tip. */
	DRSXRGAME_API float GetFingerLength(TArrayView<const FVector> jointLocations, EFinger finger);

	/** Calculates every finger's length (see GetFingerLength), indexed by EFinger. */
	DRSXRGAME_API TStaticArray<float, EFingerCount> GetFingerLengths(TArrayView<const FVector> jointLocations);

	/** Calculates the total of all finger lengths (excluding the thumb). */
	DRSXRGAME_API float GetTotalFingerLength(TArrayView<const FVector> jointLocations);

	/** Calculates the palm's length, from the wrist joint to the middle finger's proximal joint. */
	DRSXRGAME_API float GetPalmLength(TArrayView<const FVector> jointLocations);

	/** Uses finger lengths to estimate how much thicker the tracked hand is than the mesh at rest. Returns a value between 0.5 and 2. */
	DRSXRGAME_API float GetThicknessScale(const FRestShape& shape, TArrayView<const FVector> jointLocations);

	/**
	 * Calculate's a bone's per-axis scale. Along its length axis, the bone is scaled to span the distance between one
	 * tracked joint and the next. The other axes take the thickness scale. All three axes take the thickness scale on
	 * bones that aren't stretched.
	 */
	DRSXRGAME_API FVector GetBoneScale(const FBone& bone, TArrayView<const FVector> jointLocations, float thicknessScale);
	
	/**
	 * To prevent the hand mesh's length being overly skewed by runtime differences in the wrist placement, this
	 * function moves the wrist joint along the line to the middle finger's proximal joint in such a way that preserves
	 * the palm proportions.
	 */
	DRSXRGAME_API void FitWristToKnuckles(const FRestShape& shape, TArray<FVector>& inOutJointLocations, float thicknessScale);
}
