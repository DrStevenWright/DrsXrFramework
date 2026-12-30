// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Hand/DrsHandJointLookup.h"

#include "AnimationRuntime.h"
#include "Components/SkinnedMeshComponent.h"
#include "DrsBase/DrsLog.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkeletalMeshSocket.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsHandJointLookup)

DEFINE_LOG_CATEGORY_STATIC(LogDrsHandJointLookup, Log, All);

UDrsHandJointLookup::UDrsHandJointLookup()
{
	// Every joint has an entry, so the Details panel lists them all and only the names need filling in.
	JointNames.Reserve(Drs::Hand::HandJointCount);
	for (int32 index = 0; index < Drs::Hand::HandJointCount; ++index)
	{
		JointNames.Add(static_cast<EDrsHandJoint>(index), NAME_None);
	}
}

FName UDrsHandJointLookup::GetJointName(EDrsHandJoint joint) const
{
	const FName* name = JointNames.Find(joint);
	return name ? *name : NAME_None;
}

EDrsHandJoint UDrsHandJointLookup::FindJoint(FName name) const
{
	if (!name.IsNone())
	{
		for (const TPair<EDrsHandJoint, FName>& pair : JointNames)
		{
			if (pair.Value == name)
			{
				return pair.Key;
			}
		}
	}

	return EDrsHandJoint::Invalid;
}

TOptional<FTransform> UDrsHandJointLookup::FindJointTransform(EDrsHandJoint joint, const USkinnedMeshComponent& handMesh) const
{
	const FName name = GetJointName(joint);
	if (name.IsNone())
	{
		return {};
	}

	const int32 boneIndex = handMesh.GetBoneIndex(name);
	if (boneIndex != INDEX_NONE)
	{
		return handMesh.GetBoneTransform(boneIndex);
	}

	if (handMesh.DoesSocketExist(name))
	{
		return handMesh.GetSocketTransform(name);
	}

	DRS_LOG_ONCE(LogDrsHandJointLookup, Warning, "%s names '%s' for joint %s, but %s has no such bone or socket.",
		*GetName(), *name.ToString(), *Drs::EnumToString(joint), *handMesh.GetName());
	return {};
}


TOptional<FTransform> UDrsHandJointLookup::FindRestJointTransform(EDrsHandJoint joint, const USkeletalMesh& mesh) const
{
	const FName name = GetJointName(joint);
	if (name.IsNone())
	{
		return {};
	}

	const FReferenceSkeleton& skeleton = mesh.GetRefSkeleton();
	const int32 boneIndex = skeleton.FindBoneIndex(name);
	if (boneIndex != INDEX_NONE)
	{
		return FAnimationRuntime::GetComponentSpaceTransformRefPose(skeleton, boneIndex);
	}

	if (const USkeletalMeshSocket* socket = mesh.FindSocket(name))
	{
		const int32 socketBoneIndex = skeleton.FindBoneIndex(socket->BoneName);
		if (socketBoneIndex != INDEX_NONE)
		{
			return socket->GetSocketLocalTransform() * FAnimationRuntime::GetComponentSpaceTransformRefPose(skeleton, socketBoneIndex);
		}
	}

	DRS_LOG_ONCE(LogDrsHandJointLookup, Warning, "Could not find bone or socket named '%s' for joint '%s' in mesh '%s', as expected by lookup '%s'.",
		*name.ToString(), *Drs::EnumToString(joint), *mesh.GetName(), *GetName());
	
	return {};
}

FTransform UDrsHandJointLookup::GetJointTransform(EDrsHandJoint joint, const USkinnedMeshComponent& handMesh) const
{
	for (EDrsHandJoint current = joint; current != EDrsHandJoint::Invalid; current = Drs::Hand::GetParentHandJoint(current))
	{
		if (TOptional<FTransform> transform = FindJointTransform(current, handMesh))
		{
			return transform.GetValue();
		}
	}

	return handMesh.GetComponentTransform();
}

FTransform UDrsHandJointLookup::GetLocalJointTransform(EDrsHandJoint joint, const USkinnedMeshComponent& handMesh) const
{
	const EDrsHandJoint parent = Drs::Hand::GetParentHandJoint(joint);
	const FTransform parentTransform = (parent == EDrsHandJoint::Invalid) ? handMesh.GetComponentTransform() : GetJointTransform(parent, handMesh);
	return GetJointTransform(joint, handMesh).GetRelativeTransform(parentTransform);
}

FTransform UDrsHandJointLookup::GetRestJointTransform(EDrsHandJoint joint, const USkeletalMesh& mesh) const
{
	for (EDrsHandJoint current = joint; current != EDrsHandJoint::Invalid; current = Drs::Hand::GetParentHandJoint(current))
	{
		if (TOptional<FTransform> transform = FindRestJointTransform(current, mesh))
		{
			return transform.GetValue();
		}
	}

	return FTransform::Identity;
}

#if WITH_EDITOR
EDataValidationResult UDrsHandJointLookup::IsDataValid(FDataValidationContext& context) const
{
	EDataValidationResult result = Super::IsDataValid(context);

	const USkeletalMesh* mesh = Mesh.LoadSynchronous();
	if (!mesh)
	{
		return result;
	}

	for (const TPair<EDrsHandJoint, FName>& pair : JointNames)
	{
		const bool isBone = mesh->GetRefSkeleton().FindBoneIndex(pair.Value) != INDEX_NONE;
		if (!pair.Value.IsNone() && !isBone && !mesh->FindSocket(pair.Value))
		{
			context.AddError(FText::Format(INVTEXT("Joint {0} is '{1}', which is neither a bone nor a socket of {2}."),
				FText::FromString(Drs::EnumToString(pair.Key)), FText::FromName(pair.Value), FText::FromString(mesh->GetName())));
			result = EDataValidationResult::Invalid;
		}
	}

	return result;
}
#endif
