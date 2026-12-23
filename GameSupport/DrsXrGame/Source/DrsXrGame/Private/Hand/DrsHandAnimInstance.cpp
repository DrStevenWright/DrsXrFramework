// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/Hand/DrsHandAnimInstance.h"

#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "BonePose.h"
#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsHandAnimInstance)

//----------------------------------------------------------------------------------------------------------------------
// Proxy
//----------------------------------------------------------------------------------------------------------------------

void Drs::XrGame::FHandAnimInstanceProxy::Initialize(UAnimInstance* animInstance)
{
	FAnimInstanceProxy::Initialize(animInstance);
	HandMesh = Cast<UDrsHandMeshComponent>(animInstance->GetSkelMeshComponent());
}

void Drs::XrGame::FHandAnimInstanceProxy::PreUpdate(UAnimInstance* animInstance, float deltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(animInstance, deltaSeconds);

	// The hand mesh works out the tracked pose on the game thread, so the worker thread never touches engine XR state.
	bIsHandTracking = false;
	bHasTrackedPose = false;
	
	if (HandMesh && HandMesh->IsHandTracking())
	{
		bIsHandTracking = true;
		if (const Drs::XrGame::TrackedHand::FPose* pose = HandMesh->GetTrackedPose())
		{
			TrackedPose = *pose;
			bHasTrackedPose = true;
		}
	}
}

bool Drs::XrGame::FHandAnimInstanceProxy::Evaluate(FPoseContext& output)
{
	// Yield to the anim graph.
	if (!bIsHandTracking)
	{
		return false;
	}

	// Reset pose
	output.ResetToRefPose();
	
	if (!bHasTrackedPose)
	{
		return true;
	}

	const FBoneContainer& bones = output.Pose.GetBoneContainer();
	
	// The tracked bones are set in component space, parents first, and the rest keep their rest pose.
	TArray<FBoneTransform> boneTransforms;
	boneTransforms.Reserve(TrackedPose.BoneIndices.Num());
	
	for (int32 index = 0; index < TrackedPose.BoneIndices.Num(); ++index)
	{
		const FCompactPoseBoneIndex compactIndex = bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(TrackedPose.BoneIndices[index]));
		if (compactIndex != INDEX_NONE)
		{
			boneTransforms.Emplace(compactIndex, TrackedPose.BoneTransforms[index]);
		}
	}

	FCSPose<FCompactPose> componentPose;
	componentPose.InitPose(output.Pose);
	componentPose.SafeSetCSBoneTransforms(boneTransforms);
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(componentPose), output.Pose);

	if (TrackedPose.bIsUnstretched) // Special case for pose capture.
	{
		// Each tracked bone keeps its rest location and scale, so that the fingers keep the mesh's own lengths.
		// A bone's local rotation doesn't depend on its parent's scale, so the rotations stand.
		for (const FBoneTransform& boneTransform : boneTransforms)
		{
			const FTransform& rest = bones.GetRefPoseTransform(boneTransform.BoneIndex);
			FTransform& local = output.Pose[boneTransform.BoneIndex];
			local.SetTranslation(rest.GetTranslation());
			local.SetScale3D(rest.GetScale3D());
		}

		// The fingers' metacarpals keep their rest rotations, otherwise knuckles would land beside where the mesh puts
		// them. The runtime's metacarpal joints start elsewhere than the mesh's defaults. Meta's metacarpals also fan out
		// less. Little is lost, since Meta's palm doesn't move with the fingers. Each proximal bone keeps its tracked
		// rotation relative to the wrist, so the finger still points where the tracked one does.
		for (const TPair<int32, int32>& palmBone : TrackedPose.PalmBones)
		{
			const FCompactPoseBoneIndex metacarpal = bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(palmBone.Key));
			const FCompactPoseBoneIndex proximal = bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(palmBone.Value));
			if (metacarpal == INDEX_NONE || proximal == INDEX_NONE || bones.GetParentBoneIndex(proximal) != metacarpal)
			{
				continue;
			}

			const FQuat restRotation = bones.GetRefPoseTransform(metacarpal).GetRotation();
			const FQuat trackedRotation = output.Pose[metacarpal].GetRotation();
			FTransform& proximalLocal = output.Pose[proximal];
			proximalLocal.SetRotation((restRotation.Inverse() * trackedRotation * proximalLocal.GetRotation()).GetNormalized());
			output.Pose[metacarpal].SetRotation(restRotation);
		}
	}

	return true;
}

//----------------------------------------------------------------------------------------------------------------------
// Anim instance
//----------------------------------------------------------------------------------------------------------------------

void UDrsHandAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	HandMesh = Cast<UDrsHandMeshComponent>(GetSkelMeshComponent());
}

void UDrsHandAnimInstance::NativeBeginPlay()
{
	Super::NativeBeginPlay();

	// Cache a handle to motion controller input component. Without one, the hand rests on the controller.
	if (const UDrsXrManagerComponent* xrManager = UDrsXrManagerComponent::FindXrManager(HandMesh))
	{
		MotionInput = xrManager->GetMotionInput(HandMesh->GetHand());
	}
}

void UDrsHandAnimInstance::NativeUpdateAnimation(float deltaSeconds)
{
	Super::NativeUpdateAnimation(deltaSeconds);
	UpdateControllerState(deltaSeconds);
}

void UDrsHandAnimInstance::UpdateControllerState(float deltaSeconds)
{
	const UDrsMotionControllerInputComponent* input = MotionInput.Get();
	bIsHandTracking = HandMesh && HandMesh->IsHandTracking();

	if (input)
	{
		// The thumb is raised while it touches nothing it could rest on, and isn't pressing the menu button.
		bIsThumbRaised = !input->IsThumbTouched() && !input->IsButton1Touched() && !input->IsButton2Touched() && !input->IsMenuPressed();

		// The index finger curls as it pulls the trigger. It points once lifted off the trigger; without a trusted sensor,
		// that is taken from squeezing the grip with the trigger released, since the hand would otherwise rest on it.
		const float trigger = input->GetTriggerAxis();
		const bool isLifted = input->HasTriggerSensor()
			? !input->IsTriggerTouched()
			: (input->GetGripAxis() > GripCurledThreshold && trigger <= 0.0f);
		IndexFingerState = (trigger > IndexCurledThreshold)
			? EDrsIndexFingerState::Curled
			: isLifted ? EDrsIndexFingerState::Pointing
			: EDrsIndexFingerState::Resting;

		GripCurl = input->GetGripAxis();
	}
	else
	{
		// Without a controller input, the hand rests on the trigger and thumbstick.
		bIsThumbRaised = false;
		IndexFingerState = EDrsIndexFingerState::Resting;
		GripCurl = 0.0f;
	}

	// A tracked hand never shows a fixed pose, not even while one blends out.
	if (!HandMesh || bIsHandTracking)
	{
		FixedPose = nullptr;
		FixedPoseAlpha = 0.0f;
		return;
	}

	// Otherwise, blend in/out of the fixed pose.
	UAnimSequence* requested = HandMesh->GetFixedPose();
	if (requested)
	{
		FixedPose = requested;
	}

	const float target = requested ? 1.0f : 0.0f;
	FixedPoseAlpha = (FixedPoseBlendTime > 0.0f) ? FMath::FInterpConstantTo(FixedPoseAlpha, target, deltaSeconds, 1.0f / FixedPoseBlendTime) : target;
	
	if (FixedPoseAlpha <= 0.0f)
	{
		FixedPose = nullptr;
	}
}

FAnimInstanceProxy* UDrsHandAnimInstance::CreateAnimInstanceProxy()
{
	return new Drs::XrGame::FHandAnimInstanceProxy(this);
}

void UDrsHandAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* proxy)
{
	delete proxy;
}
