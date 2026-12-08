// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Hand/DrsTrackedHandPose.h"

#include "AnimationRuntime.h"
#include "DrsXrGame/Config/DrsTrackedHandConfig.h"
#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "DrsXrGame/Hand/DrsHandJointLookup.h"
#include "HeadMountedDisplayTypes.h"
#include "ReferenceSkeleton.h"

namespace
{
	using Drs::XrGame::TrackedHand::EFinger;

	constexpr float MinBoneScale = 0.5f;
	constexpr float MaxBoneScale = 2.0f;
	constexpr int32 WristIndex = static_cast<int32>(EHandKeypoint::Wrist);
	constexpr int32 FirstFingerJoint = static_cast<int32>(EHandKeypoint::ThumbMetacarpal);

	// Each finger's proximal and tip joints, indexed by EFinger. A finger's joints between them are consecutive.
	constexpr EHandKeypoint FingerJoints[Drs::XrGame::TrackedHand::EFingerCount][2] = {
		{ EHandKeypoint::ThumbProximal, EHandKeypoint::ThumbTip },
		{ EHandKeypoint::IndexProximal, EHandKeypoint::IndexTip },
		{ EHandKeypoint::MiddleProximal, EHandKeypoint::MiddleTip },
		{ EHandKeypoint::RingProximal, EHandKeypoint::RingTip },
		{ EHandKeypoint::LittleProximal, EHandKeypoint::LittleTip },
	};

	// The fingers GetTotalFingerLength measures (see there for why the thumb is left out).
	constexpr EFinger SizingFingers[] =
	{
		EFinger::Index,
		EFinger::Middle,
		EFinger::Ring,
		EFinger::Little
	};
	
	// The metacarpals inside the palm. The thumb is excluded because its metacarpal moves separately from the palm
	// (for our purposes).
	constexpr EHandKeypoint PalmMetacarpals[] = {
		EHandKeypoint::IndexMetacarpal,
		EHandKeypoint::MiddleMetacarpal,
		EHandKeypoint::RingMetacarpal,
		EHandKeypoint::LittleMetacarpal,
	};

	// Returns the index of a finger joint's parent. A parent always comes before its children, except for metacarpals.
	int32 GetParentJoint(int32 joint)
	{
		switch (static_cast<EHandKeypoint>(joint))
		{
		case EHandKeypoint::ThumbMetacarpal:
		case EHandKeypoint::IndexMetacarpal:
		case EHandKeypoint::MiddleMetacarpal:
		case EHandKeypoint::RingMetacarpal:
		case EHandKeypoint::LittleMetacarpal:
			return WristIndex;

		default:
			return joint - 1;
		}
	}

	// Returns whether a bone is stretched to the next joint (i.e. every finger bone but the tip).
	bool IsLengthScaled(int32 joint)
	{
		switch (static_cast<EHandKeypoint>(joint))
		{
		case EHandKeypoint::Palm:
		case EHandKeypoint::Wrist:
		case EHandKeypoint::ThumbTip:
		case EHandKeypoint::IndexTip:
		case EHandKeypoint::MiddleTip:
		case EHandKeypoint::RingTip:
		case EHandKeypoint::LittleTip:
			return false;

		default:
			return true;
		}
	}

	int32 GetProximalJoint(EFinger finger)
	{
		return static_cast<int32>(FingerJoints[static_cast<int32>(finger)][0]);
	}
	
	int32 GetTipJoint(EFinger finger)
	{
		return static_cast<int32>(FingerJoints[static_cast<int32>(finger)][1]);
	}
	
	void BlendJointRotations(const FDrsTrackedHandPoseBlend& blend, Drs::XrGame::TrackedHand::FBlendState& state, TArray<FQuat>& inOutJointRotations, TArray<FVector>& inOutJointLocations, float deltaTime)
	{
		const float maxError = FMath::Max(blend.PoseBlendMaxError, 0.1f);

		// Each joint relative to its parent in the raw data, taken before any joint is overwritten below.
		TArray<FQuat, TInlineAllocator<EHandKeypointCount>> rawLocalRotations;
		TArray<FVector, TInlineAllocator<EHandKeypointCount>> rawLocalOffsets;
		rawLocalRotations.Init(FQuat::Identity, EHandKeypointCount);
		rawLocalOffsets.Init(FVector::ZeroVector, EHandKeypointCount);
		
		for (int32 joint = FirstFingerJoint; joint < EHandKeypointCount; ++joint)
		{
			const int32 parent = GetParentJoint(joint);
			const FQuat inverseParentRotation = inOutJointRotations[parent].Inverse();
			rawLocalRotations[joint] = inverseParentRotation * inOutJointRotations[joint];
			rawLocalOffsets[joint] = inverseParentRotation.RotateVector(inOutJointLocations[joint] - inOutJointLocations[parent]);
		}

		if (!state.bIsPoseInitialised)
		{
			state.LocalRotations = rawLocalRotations;
			state.bIsPoseInitialised = true;
			return;
		}

		for (int32 joint = FirstFingerJoint; joint < EHandKeypointCount; ++joint)
		{
			float alpha = deltaTime * blend.PoseBlendSpeed;
			if (blend.PoseBlendGainFactor > 0.0f)
			{
				// Catch up faster the further the joint lags behind.
				const float error = FMath::RadiansToDegrees(rawLocalRotations[joint].AngularDistance(state.LocalRotations[joint]));
				alpha += deltaTime * blend.PoseBlendGainFactor * FMath::Square(error / maxError);
			}

			state.LocalRotations[joint] = FQuat::Slerp(state.LocalRotations[joint], rawLocalRotations[joint], FMath::Clamp(alpha, 0.0f, 1.0f));
		}

		// Rebuilt parents first, so that each joint keeps its offset from its smoothed parent and the bones stay joined.
		for (int32 joint = FirstFingerJoint; joint < EHandKeypointCount; ++joint)
		{
			const int32 parent = GetParentJoint(joint);
			inOutJointLocations[joint] = inOutJointLocations[parent] + inOutJointRotations[parent].RotateVector(rawLocalOffsets[joint]);
			inOutJointRotations[joint] = inOutJointRotations[parent] * state.LocalRotations[joint];
		}
	}

	void BlendRoot(float blendSpeed, Drs::XrGame::TrackedHand::FBlendState& state, const FTransform& trackingSpace, TArray<FQuat>& inOutJointRotations, TArray<FVector>& inOutJointLocations, float deltaTime)
	{
		const FTransform rawWrist(inOutJointRotations[WristIndex], inOutJointLocations[WristIndex]);
		const FTransform rawRoot = rawWrist.GetRelativeTransform(trackingSpace);
		if (!state.bIsRootInitialised)
		{
			state.TrackingSpaceRoot = rawRoot;
			state.bIsRootInitialised = true;
			return;
		}

		FTransform& blendedRoot = state.TrackingSpaceRoot;
		blendedRoot.SetLocation(FMath::VInterpTo(blendedRoot.GetLocation(), rawRoot.GetLocation(), deltaTime, blendSpeed));
		blendedRoot.SetRotation(FQuat::Slerp(blendedRoot.GetRotation(), rawRoot.GetRotation(), FMath::Clamp(deltaTime * blendSpeed, 0.0f, 1.0f)));

		// The whole hand moves rigidly with the wrist, so that the joints stay together.
		const FTransform rawToBlended = rawWrist.Inverse() * (blendedRoot * trackingSpace);
		for (int32 joint = 0; joint < EHandKeypointCount; ++joint)
		{
			const FTransform transform = FTransform(inOutJointRotations[joint], inOutJointLocations[joint]) * rawToBlended;
			inOutJointRotations[joint] = transform.GetRotation();
			inOutJointLocations[joint] = transform.GetLocation();
		}
	}
}

namespace Drs::XrGame::TrackedHand
{
	FRestShape BuildRestShape(const FReferenceSkeleton& skeleton, const UDrsHandJointLookup& joints)
	{
		FRestShape shape;
		TMap<int32, FTransform> restTransforms;

		for (int32 joint = 0; joint < EHandKeypointCount; ++joint)
		{
			const FName boneName = joints.GetJointName(ToHandJoint(static_cast<EHandKeypoint>(joint)));
			const int32 boneIndex = skeleton.FindBoneIndex(boneName);
			if (boneIndex != INDEX_NONE)
			{
				FBone& bone = shape.Bones.AddDefaulted_GetRef();
				bone.Joint = joint;
				bone.BoneIndex = boneIndex;
				restTransforms.Add(joint, FAnimationRuntime::GetComponentSpaceTransformRefPose(skeleton, boneIndex));
			}
		}

		for (FBone& bone : shape.Bones)
		{
			const FTransform* rest = restTransforms.Find(bone.Joint);
			const FTransform* next = restTransforms.Find(bone.Joint + 1);
			if (IsLengthScaled(bone.Joint) && rest && next)
			{
				// The bone's local axis closest to the direction of the next joint.
				const FVector direction = rest->InverseTransformVectorNoScale(next->GetLocation() - rest->GetLocation()).GetAbs();
				bone.LengthAxis = (direction.X >= direction.Y && direction.X >= direction.Z) ? 0 : (direction.Y >= direction.Z ? 1 : 2);
				bone.RestLength = direction.Size();
			}
		}

		// The fingers' length at rest, only if the mesh has every joint it measures, so that a missing joint can't give a
		// wrong length. Without it, the thickness scale stays at 1.
		TArray<FVector> restLocations;
		restLocations.Init(FVector::ZeroVector, EHandKeypointCount);
		for (const TPair<int32, FTransform>& rest : restTransforms)
		{
			restLocations[rest.Key] = rest.Value.GetLocation();
		}

		bool hasSizingJoints = true;
		for (const EFinger finger : SizingFingers)
		{
			for (int32 joint = GetProximalJoint(finger); joint <= GetTipJoint(finger); ++joint)
			{
				hasSizingJoints &= restTransforms.Contains(joint);
			}
		}

		shape.RestFingerLength = hasSizingJoints ? GetTotalFingerLength(restLocations) : 0.0f;

		const FTransform* restWrist = restTransforms.Find(WristIndex);
		const FTransform* restMiddleProximal = restTransforms.Find(static_cast<int32>(EHandKeypoint::MiddleProximal));
		shape.RestPalmLength = (restWrist && restMiddleProximal) ? FVector::Dist(restWrist->GetLocation(), restMiddleProximal->GetLocation()) : 0.0f;

		// Parents first, so that each bone's parent is placed before it.
		shape.Bones.Sort([](const FBone& a, const FBone& b) { return a.BoneIndex < b.BoneIndex; });
		return shape;
	}

	TArray<TPair<int32, int32>> FindPalmBones(const FRestShape& shape)
	{
		TArray<TPair<int32, int32>> palmBones;
		for (const EHandKeypoint metacarpal : PalmMetacarpals)
		{
			const int32 joint = static_cast<int32>(metacarpal);
			const FBone* metacarpalBone = shape.Bones.FindByPredicate([joint](const FBone& bone) { return bone.Joint == joint; });
			const FBone* proximalBone = shape.Bones.FindByPredicate([joint](const FBone& bone) { return bone.Joint == joint + 1; });
			
			if (metacarpalBone && proximalBone)
			{
				palmBones.Emplace(metacarpalBone->BoneIndex, proximalBone->BoneIndex);
			}
		}

		return palmBones;
	}

	void BlendPose(const FDrsTrackedHandPoseBlend& blend, FBlendState& state, const FTransform& trackingSpace, TArray<FQuat>& inOutJointRotations, TArray<FVector>& inOutJointLocations, float deltaTime)
	{
		const bool hasJoints = inOutJointRotations.Num() >= EHandKeypointCount && inOutJointLocations.Num() >= EHandKeypointCount;

		// The fingers are smoothed relative to the raw wrist first, then the whole hand follows the smoothed wrist.
		if (hasJoints && blend.PoseBlendSpeed > 0.0f)
		{
			BlendJointRotations(blend, state, inOutJointRotations, inOutJointLocations, deltaTime);
		}
		else
		{
			state.bIsPoseInitialised = false;
		}

		if (hasJoints && blend.RootBlendSpeed > 0.0f)
		{
			BlendRoot(blend.RootBlendSpeed, state, trackingSpace, inOutJointRotations, inOutJointLocations, deltaTime);
		}
		else
		{
			state.bIsRootInitialised = false;
		}
	}

	void ScaleAboutWrist(TArray<FVector>& inOutJointLocations, float scale)
	{
		if (scale == 1.0f || !inOutJointLocations.IsValidIndex(WristIndex))
		{
			return;
		}

		const FVector wrist = inOutJointLocations[WristIndex];
		for (FVector& location : inOutJointLocations)
		{
			location = wrist + (location - wrist) * scale;
		}
	}

	float GetFingerLength(TArrayView<const FVector> jointLocations, EFinger finger)
	{
		const int32 tip = GetTipJoint(finger);
		if (!jointLocations.IsValidIndex(tip))
		{
			return 0.0f;
		}

		float length = 0.0f;
		for (int32 joint = GetProximalJoint(finger); joint < tip; ++joint)
		{
			length += FVector::Dist(jointLocations[joint], jointLocations[joint + 1]);
		}
		return length;
	}

	TStaticArray<float, EFingerCount> GetFingerLengths(TArrayView<const FVector> jointLocations)
	{
		TStaticArray<float, EFingerCount> lengths;
		for (int32 finger = 0; finger < EFingerCount; ++finger)
		{
			lengths[finger] = GetFingerLength(jointLocations, static_cast<EFinger>(finger));
		}
		return lengths;
	}

	float GetTotalFingerLength(TArrayView<const FVector> jointLocations)
	{
		const TStaticArray<float, EFingerCount> lengths = GetFingerLengths(jointLocations);
		float total = 0.0f;
		for (const EFinger finger : SizingFingers)
		{
			total += lengths[static_cast<int32>(finger)];
		}
		return total;
	}

	float GetPalmLength(TArrayView<const FVector> jointLocations)
	{
		constexpr int32 middleProximal = static_cast<int32>(EHandKeypoint::MiddleProximal);
		if (jointLocations.IsValidIndex(WristIndex) && jointLocations.IsValidIndex(middleProximal))
		{
			return FVector::Dist(jointLocations[WristIndex], jointLocations[middleProximal]);
		}
		return 0.0f;
	}

	float GetThicknessScale(const FRestShape& shape, TArrayView<const FVector> jointLocations)
	{
		// The fingers alone, because runtimes place the wrist differently.
		const float fingerLength = GetTotalFingerLength(jointLocations);
		if (shape.RestFingerLength > UE_KINDA_SMALL_NUMBER && fingerLength > UE_KINDA_SMALL_NUMBER)
		{
			return FMath::Clamp(fingerLength / shape.RestFingerLength, MinBoneScale, MaxBoneScale);
		}
		return 1.0f;
	}

	FVector GetBoneScale(const FBone& bone, TArrayView<const FVector> jointLocations, float thicknessScale)
	{
		FVector scale(thicknessScale);
		const int32 start = bone.Joint;
		const int32 end = bone.Joint + 1;
		
		if (bone.LengthAxis != INDEX_NONE && bone.RestLength > UE_KINDA_SMALL_NUMBER && jointLocations.IsValidIndex(start) && jointLocations.IsValidIndex(end))
		{
			scale[bone.LengthAxis] = FMath::Clamp(FVector::Dist(jointLocations[start], jointLocations[end]) / bone.RestLength, MinBoneScale, MaxBoneScale);
		}

		return scale;
	}
	
	void FitWristToKnuckles(const FRestShape& shape, TArray<FVector>& inOutJointLocations, float thicknessScale)
	{
		constexpr int32 middleProximal = static_cast<int32>(EHandKeypoint::MiddleProximal);
		if (shape.RestPalmLength <= UE_KINDA_SMALL_NUMBER || !inOutJointLocations.IsValidIndex(WristIndex) || !inOutJointLocations.IsValidIndex(middleProximal))
		{
			return;
		}

		const FVector knuckle = inOutJointLocations[middleProximal];
		const FVector towardsWrist = (inOutJointLocations[WristIndex] - knuckle).GetSafeNormal();
		if (!towardsWrist.IsZero())
		{
			inOutJointLocations[WristIndex] = knuckle + towardsWrist * (shape.RestPalmLength * thicknessScale);
		}
	}
}
