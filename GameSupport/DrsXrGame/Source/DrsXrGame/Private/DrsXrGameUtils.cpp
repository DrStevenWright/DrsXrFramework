// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsXrGameUtils.h"

#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "DrsXrGame/Hand/DrsHandJointLookup.h"
#include "HeadMountedDisplayTypes.h"
#include "ReferenceSkeleton.h"

namespace Drs::XrGame
{
	TArray<FTransform> MirrorHandLocalPose(const FReferenceSkeleton& source, const UDrsHandJointLookup& sourceJoints, TArrayView<const FTransform> sourcePose,
		const FReferenceSkeleton& target, const UDrsHandJointLookup& targetJoints)
	{
		TArray<FTransform> targetPose = target.GetRefBonePose();
		TBitArray<> isSet(false, targetPose.Num());

		// Joints come parents first. A joint a mesh lacks names its parent's bone, which is already set, so it is skipped.
		for (int32 joint = 0; joint < EHandKeypointCount; ++joint)
		{
			const EDrsHandJoint handJoint = ToHandJoint(static_cast<EHandKeypoint>(joint));
			const int32 sourceIndex = source.FindBoneIndex(sourceJoints.GetJointName(handJoint));
			const int32 targetIndex = target.FindBoneIndex(targetJoints.GetJointName(handJoint));
			if (sourceIndex == INDEX_NONE || targetIndex == INDEX_NONE || !sourcePose.IsValidIndex(sourceIndex) || isSet[targetIndex])
			{
				continue;
			}

			targetPose[targetIndex].SetRotation(MirrorHandRelativeRotation(sourcePose[sourceIndex].GetRotation()).GetNormalized());
			isSet[targetIndex] = true;
		}

		return targetPose;
	}
}
