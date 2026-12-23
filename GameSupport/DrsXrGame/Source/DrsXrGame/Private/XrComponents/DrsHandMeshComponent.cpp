// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"

#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/AnimSequence.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "DrsBase/DrsDebug.h"
#include "DrsBase/DrsLog.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "DrsPlayerUtils/DrsUserName.h"
#include "DrsXrGame/DrsCullingMeshComponent.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/DrsXrGameDebug.h"
#include "DrsXrGame/DrsXrGameSettings.h"
#include "DrsXrGame/DrsXrGameUtils.h"
#include "DrsXrGame/Hand/DrsHandAnimInstance.h"
#include "DrsXrGame/Hand/DrsHandJointLookup.h"
#include "DrsXrGame/Hand/DrsHandTranslucencyMode.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "DrsXrPlatform/DrsXrPlatformLibrary.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "HeadMountedDisplayTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MotionControllerComponent.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "PSOPrecache.h"
#include "UObject/ConstructorHelpers.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsHandMeshComponent)

namespace
{
	const FName ColourParameterName(TEXT("Color"));
	const FName FadeParameterName(TEXT("Fade"));

	// The hand's bodies are resized only when its size has changed by this much (relative) for BodyResizeDelay seconds.
	// Changing a body's shape rebuilds it and drops its contacts, so resizing every frame would stop tracked hands pushing.
	constexpr float BodyScaleTolerance = 0.05f;
	constexpr float BodyResizeDelay = 0.5f;
	constexpr float MaxBodyResizeStep = 0.1f;

	// The engine's basic cylinder and sphere are 100 cm across (and the cylinder 100 cm tall, along Z), centred.
	constexpr float BasicShapeSize = 100.0f;
}

UDrsHandMeshComponent::UDrsHandMeshComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// Tracked hands are posed from the tracked joints; controller hands by the Anim Blueprint set where the hand is used.
	AnimationMode = EAnimationMode::AnimationBlueprint;
	AnimClass = UDrsHandAnimInstance::StaticClass();

	// The physics asset's bodies are kinematic and follow the posed bones, so they push simulated objects. The hands
	// ignore the static world and pawns, and stay out of visibility and camera traces (such as the laser pointers).
	// The responses are set here so that a host project needs no collision profile.
	BodyInstance.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics, false);
	BodyInstance.SetObjectType(ECC_WorldDynamic);
	BodyInstance.SetResponseToAllChannels(ECR_Block);
	BodyInstance.SetResponseToChannel(ECC_WorldStatic, ECR_Ignore);
	BodyInstance.SetResponseToChannel(ECC_Pawn, ECR_Ignore);
	BodyInstance.SetResponseToChannel(ECC_Visibility, ECR_Ignore);
	BodyInstance.SetResponseToChannel(ECC_Camera, ECR_Ignore);
	BodyInstance.SetInstanceNotifyRBCollision(false);
	SetGenerateOverlapEvents(true); // Allow touch detection.
	CanCharacterStepUpOn = ECB_No;
	CastShadow = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> cylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> sphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	CollisionViewCylinderMesh = cylinderMesh.Object;
	CollisionViewSphereMesh = sphereMesh.Object;
}

void UDrsHandMeshComponent::SetHand(EDrsHand hand)
{
	if (HasBegunPlay())
	{
		DRS_LOG(LogDrsXrGame, Error, "UDrsHandMeshComponent: Hand cannot be changed after BeginPlay.");
		return;
	}

	Hand = hand;
	
	FixedPose = nullptr;
}

void UDrsHandMeshComponent::OnRegister()
{
	// In play, an untracked hand starts hidden, and so without collision, until its controller is tracked. Doing this
	// before registering means its physics bodies are never created at the pawn's origin, only once the hand is in place.
	if (const UWorld* world = GetWorld(); world->IsGameWorld())
	{
		const UMotionControllerComponent* controller = Cast<UMotionControllerComponent>(GetAttachParent());
		const bool isTracked = controller && controller->IsTracked();
		
		if (!isTracked && bHideWhenUntracked)
		{
			HideHand(true, Drs::XrGame::HandHideReason::Untracked);
		}
	}

	// The translucency with no votes follows the device's mode. It is a default rather than a vote, so that nothing can
	// withdraw it and so that it is never replicated: each machine's copy of the hand starts as its own device's mode says.
	TranslucentVotes.SetDefaultResult(Drs::XrGame::GetHandTranslucencyMode() == EDrsHandTranslucencyMode::TranslucentByDefault);

	Super::OnRegister();
}

void UDrsHandMeshComponent::BeginPlay()
{
	Super::BeginPlay();

	if (IsHandCollisionEnabled())
	{
		WarnAboutScaledBodies();
	}

	// Read the motion controller's tracking and pose from the same frame.
	if (USceneComponent* parent = GetAttachParent())
	{
		AddTickPrerequisiteComponent(parent);
	}

	if (TranslucentVotes.GetVoteResult())
	{
		LogIfTranslucencyUnavailable();
	}

	SetUpMaterials();

	// Only the local player's hands collide, so a remote hand doesn't push objects or set off triggers on this machine.
	// (If physics objects are ever replicated, the server's copy of a client's hands may need to collide too.)
	if (APawn* pawn = Cast<APawn>(GetOwner()))
	{
		pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UDrsHandMeshComponent::HandlePawnControllerChanged);
	}

	UpdateIsRemote();
}

void UDrsHandMeshComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	if (APawn* pawn = Cast<APawn>(GetOwner()))
	{
		pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UDrsHandMeshComponent::HandlePawnControllerChanged);
	}

	// The culling mesh belongs to the owner, so it would outlive a hand destroyed on its own.
	if (CullingMesh)
	{
		CullingMesh->DestroyComponent();
		CullingMesh = nullptr;
	}

	// So are the collision view's shapes.
	for (TObjectPtr<UInstancedStaticMeshComponent>* part : { &CollisionViewCylinders, &CollisionViewSpheres })
	{
		if (*part)
		{
			(*part)->DestroyComponent();
			*part = nullptr;
		}
	}

	Super::EndPlay(endPlayReason);
}

void UDrsHandMeshComponent::SetUpMaterials()
{
	if (IsNetMode(NM_DedicatedServer))
	{
		return;
	}

	// Both instances are made now and kept, so switching modes keeps the colour and fade, and costs only a material swap.
	// The translucent one isn't made with the OpaqueOnly hand translucency mode.
	if (UMaterialInterface* ownMaterial = GetMaterial(0))
	{
		OpaqueMaterialInstance = UMaterialInstanceDynamic::Create(ownMaterial, this);
	}

	SetUpTranslucentMaterial();
	UpdateMaterial();
}

void UDrsHandMeshComponent::SetUpTranslucentMaterial()
{
	if (!TranslucentMaterial || TranslucentMaterialInstance || Drs::XrGame::GetHandTranslucencyMode() == EDrsHandTranslucencyMode::OpaqueOnly || IsNetMode(NM_DedicatedServer))
	{
		return;
	}

	TranslucentMaterialInstance = UMaterialInstanceDynamic::Create(TranslucentMaterial, this);

	// The culling mesh is made now too, hidden in game until the hand is translucent, so that switching doesn't create
	// a component mid-play. It keeps the mesh's own material: it is only drawn into custom depth, which the translucent
	// material compares against to hide the hand's inside surfaces (see UpdateCullingMeshHidden).
	// Named after this hand, since both hands' culling meshes share an owner, and NewObject with a name already in use
	// would reuse the other hand's component instead of creating one.
	const FName name = MakeUniqueObjectName(GetOwner(), UDrsCullingMeshComponent::StaticClass(), *FString::Printf(TEXT("%s_CullingMesh"), *GetName()));
	CullingMesh = NewObject<UDrsCullingMeshComponent>(GetOwner(), name);
	CullingMesh->SetupAttachment(this);
	CullingMesh->SetHiddenInGame(true);
	CullingMesh->RegisterComponent();
}

void UDrsHandMeshComponent::SetSkeletalMesh(USkeletalMesh* newMesh, bool reinitPose)
{
	Super::SetSkeletalMesh(newMesh, reinitPose);

	// The culling mesh is a copy of this mesh, so it follows a change. The rest shape follows on its own (UpdateRestShape).
	if (CullingMesh)
	{
		CullingMesh->SetCullingTarget(this);
	}
}

void UDrsHandMeshComponent::CollectPSOPrecacheData(const FPSOPrecacheParams& basePrecachePSOParams, FMaterialInterfacePSOPrecacheParamsList& outParams)
{
	Super::CollectPSOPrecacheData(basePrecachePSOParams, outParams);

	// Precache the material the hand isn't showing as well, like the one in slot 0, so that switching between opaque
	// and translucent shouldn't stall on creating pipeline states. (Precaching is asynchronous, so a switch straight after
	// loading can still wait for it.)
	UMaterialInterface* slotMaterial = GetMaterial(0);
	const FMaterialInterfacePSOPrecacheParams* slotParams = outParams.FindByPredicate([slotMaterial](const FMaterialInterfacePSOPrecacheParams& params)
	{
		return params.MaterialInterface == slotMaterial;
	});

	if (!slotParams)
	{
		return;
	}

	const FMaterialInterfacePSOPrecacheParams slotParamsCopy = *slotParams;
	// With the OpaqueOnly hand translucency mode, the translucent material isn't precached: the device won't use it.
	const bool canBeTranslucent = Drs::XrGame::GetHandTranslucencyMode() != EDrsHandTranslucencyMode::OpaqueOnly && TranslucentMaterial;
	UMaterialInterface* translucentMaterial = canBeTranslucent ? TranslucentMaterial.Get() : nullptr;
	for (UMaterialInterface* material : { translucentMaterial, OpaqueMaterialInstance ? OpaqueMaterialInstance->Parent.Get() : nullptr })
	{
		if (material && material != slotMaterial)
		{
			FMaterialInterfacePSOPrecacheParams params = slotParamsCopy;
			params.MaterialInterface = material;
			AddMaterialInterfacePSOPrecacheParamsToList(params, outParams);
		}
	}

	// The culling mesh's custom depth pass too, so that it is requested with the hand rather than when the culling mesh
	// is made at BeginPlay. The culling mesh draws this mesh, with the mesh's own material, only into custom depth (see
	// UDrsCullingMeshComponent).
	if (canBeTranslucent)
	{
		const USkeletalMesh* mesh = GetSkeletalMeshAsset();
		UMaterialInterface* meshMaterial = mesh && mesh->GetMaterials().IsValidIndex(0) ? mesh->GetMaterials()[0].MaterialInterface.Get() : nullptr;
		FMaterialInterfacePSOPrecacheParams params = slotParamsCopy;
		params.MaterialInterface = meshMaterial ? meshMaterial : slotMaterial;
		params.PSOPrecacheParams.bRenderInMainPass = false;
		params.PSOPrecacheParams.bRenderInDepthPass = false;
		params.PSOPrecacheParams.bCastShadow = false;
		params.PSOPrecacheParams.bRenderCustomDepth = true;
		AddMaterialInterfacePSOPrecacheParamsToList(params, outParams);
	}
}

#if WITH_EDITOR
EDataValidationResult UDrsHandMeshComponent::IsDataValid(FDataValidationContext& context) const
{
	EDataValidationResult result = Super::IsDataValid(context);
	const auto addError = [&context, &result, this](const FString& message)
	{
		context.AddError(FText::FromString(FString::Printf(TEXT("%s: %s"), *GetName(), *message)));
		result = EDataValidationResult::Invalid;
	};

	// The hand's assets are set where it is used, and must all be for the same mesh.
	const USkeletalMesh* mesh = GetSkeletalMeshAsset();
	if (!mesh)
	{
		addError(TEXT("no skeletal mesh is set."));
		return result;
	}

	if (!JointLookup)
	{
		addError(TEXT("no joint lookup is set."));
	}
	else
	{
		for (int32 index = 0; index < Drs::XrGame::HandJointCount; ++index)
		{
			const FName name = JointLookup->GetJointName(static_cast<EDrsHandJoint>(index));
			if (!name.IsNone() && mesh->GetRefSkeleton().FindBoneIndex(name) == INDEX_NONE && !mesh->FindSocket(name))
			{
				addError(FString::Printf(TEXT("joint lookup %s names '%s', which is neither a bone nor a socket of %s."), *JointLookup->GetName(), *name.ToString(), *mesh->GetName()));
			}
		}
	}

	// The anim class poses tracked hands in C++, and controller hands with its graph.
	const UClass* animClass = AnimClass.Get();
	if (!animClass || !animClass->IsChildOf<UDrsHandAnimInstance>())
	{
		addError(TEXT("its anim class isn't based on UDrsHandAnimInstance, so a tracked hand doesn't follow the user's hand."));
	}
	else if (animClass == UDrsHandAnimInstance::StaticClass())
	{
		context.AddWarning(FText::FromString(FString::Printf(TEXT("%s: its anim class has no anim graph, so a hand holding a controller shows its rest pose."), *GetName())));
	}
	else if (const UAnimBlueprintGeneratedClass* animBlueprintClass = Cast<UAnimBlueprintGeneratedClass>(animClass))
	{
		const USkeleton* skeleton = animBlueprintClass->GetTargetSkeleton();
		if (skeleton && skeleton != mesh->GetSkeleton())
		{
			addError(FString::Printf(TEXT("its Anim Blueprint %s is for another skeleton than %s."), *animClass->GetName(), *mesh->GetName()));
		}
	}

	return result;
}
#endif

void UDrsHandMeshComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	// Before the animation update in Super, which writes this pose to the bones.
	UpdateTrackedPose(deltaTime);
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	UpdateHiding();
	UpdateFade(deltaTime);
	UpdateBodyScale(deltaTime);
	UpdateReturn(deltaTime);
	UpdateColourTransition(deltaTime);
	DrawDebugJoints();
}

//----------------------------------------------------------------------------------------------------------------------
// Tracked posing

void UDrsHandMeshComponent::UpdateRestShape()
{
	const USkeletalMesh* mesh = GetSkeletalMeshAsset();
	if (mesh == RestShapeMesh.Get() && JointLookup == RestShapeJointLookup.Get())
	{
		return;
	}

	RestShapeMesh = mesh;
	RestShapeJointLookup = JointLookup;
	RestShape = Drs::XrGame::TrackedHand::FRestShape();
	BlendState.Reset();
	bHasTrackedPose = false;

	if (mesh && JointLookup)
	{
		RestShape = Drs::XrGame::TrackedHand::BuildRestShape(mesh->GetRefSkeleton(), *JointLookup);
	}
}

void UDrsHandMeshComponent::UpdateTrackedPose(float deltaTime)
{
	if (!bIsHandTracking)
	{
		// Controller mode has its own pose, and tracking restarts from fresh data.
		BlendState.Reset();
		bHasTrackedPose = false;
		TrackedThicknessScale = 1.0f;
		return;
	}

	UpdateRestShape();
	if (RestShape.IsEmpty())
	{
		bHasTrackedPose = false;
		return;
	}

	// While the hand isn't tracked, keep the last pose rather than jumping back to the rest pose. The hand is hidden then.
	const UMotionControllerComponent* controller = Cast<UMotionControllerComponent>(GetAttachParent());
	TArray<FVector> locations;
	TArray<FQuat> rotations;
	TArray<float> radii;
	const bool isTracked = (!controller || controller->IsTracked())
		&& UDrsXrPlatformLibrary::GetHandTrackingData(Hand, locations, rotations, radii)
		&& locations.Num() >= EHandKeypointCount && rotations.Num() >= EHandKeypointCount;

	if (!isTracked)
	{
		BlendState.Reset();
		return;
	}

	// The bones are placed relative to the raw wrist, which is where the motion controller (and so the component) is.
	// That keeps the hand on its controller through the late update. Smoothing moves the joints away from it.
	constexpr int32 wristIndex = static_cast<int32>(EHandKeypoint::Wrist);
	const FTransform rawWrist(rotations[wristIndex], locations[wristIndex]);

	if (TrackedHandConfig.bEnablePoseBlend)
	{
		const USceneComponent* trackingSpace = controller ? controller->GetAttachParent() : nullptr;
		Drs::XrGame::TrackedHand::BlendPose(TrackedHandConfig.PoseBlend, BlendState, trackingSpace ? trackingSpace->GetComponentTransform() : FTransform::Identity, rotations, locations, deltaTime);
	}
	else
	{
		BlendState.Reset();
	}

	if (!TrackedHandConfig.bAutoScale)
	{
		Drs::XrGame::TrackedHand::ScaleAboutWrist(locations, TrackedHandConfig.Scale);
	}

	// Each bone is placed at its joint and scaled to fit the joints, so the mesh takes the size of the tracked hand.
	// While captured, the hand shows unstretched, at the mesh's own size, as the captured pose will look.
	const float thicknessScale = Drs::XrGame::TrackedHand::GetThicknessScale(RestShape, locations);
	TrackedPose.bIsUnstretched = Drs::XrGame::Debug::HandPoseCapture.IsSet(Hand);
	const float widthScale = thicknessScale * FMath::Clamp(TrackedHandThickness, 0.5f, 2.0f);
	TrackedThicknessScale = TrackedPose.bIsUnstretched ? 1.0f : widthScale;
	if (TrackedHandConfig.bFitWristToKnuckles)
	{
		Drs::XrGame::TrackedHand::FitWristToKnuckles(RestShape, locations, thicknessScale);
	}

	if (TrackedPose.bIsUnstretched)
	{
		TrackedPose.PalmBones = Drs::XrGame::TrackedHand::FindPalmBones(RestShape);
	}

	TrackedPose.BoneIndices.Reset(RestShape.Bones.Num());
	TrackedPose.BoneTransforms.Reset(RestShape.Bones.Num());
	for (const Drs::XrGame::TrackedHand::FBone& bone : RestShape.Bones)
	{
		FTransform transform = FTransform(rotations[bone.Joint], locations[bone.Joint]).GetRelativeTransform(rawWrist);
		transform.SetScale3D(Drs::XrGame::TrackedHand::GetBoneScale(bone, locations, widthScale));
		TrackedPose.BoneIndices.Add(bone.BoneIndex);
		TrackedPose.BoneTransforms.Add(transform);
	}

	bHasTrackedPose = true;
}

//----------------------------------------------------------------------------------------------------------------------
// Joints

FTransform UDrsHandMeshComponent::GetJointTransform(EDrsHandJoint joint) const
{
	return JointLookup ? JointLookup->GetJointTransform(joint, *this) : GetComponentTransform();
}

FTransform UDrsHandMeshComponent::GetLocalJointTransform(EDrsHandJoint joint) const
{
	return JointLookup ? JointLookup->GetLocalJointTransform(joint, *this) : FTransform::Identity;
}

FTransform UDrsHandMeshComponent::GetRestJointTransform(EDrsHandJoint joint) const
{
	const USkeletalMesh* mesh = GetSkeletalMeshAsset();
	return JointLookup && mesh ? JointLookup->GetRestJointTransform(joint, *mesh) : FTransform::Identity;
}

FName UDrsHandMeshComponent::GetJointName(EDrsHandJoint joint) const
{
	return JointLookup ? JointLookup->GetJointName(joint) : NAME_None;
}

void UDrsHandMeshComponent::DrawDebugJoints() const
{
#if ENABLE_DRAW_DEBUG
	if (!Drs::XrGame::Debug::DebugHands.IsSet(Hand) || !JointLookup || !IsVisible() || !Drs::CanDebugDraw())
	{
		return;
	}

	const UWorld* world = GetWorld();
	for (int32 index = 0; index < Drs::XrGame::HandJointCount; ++index)
	{
		const EDrsHandJoint joint = static_cast<EDrsHandJoint>(index);
		const bool isSocket = !Drs::XrGame::IsTrackedHandJoint(joint);
		const FTransform transform = GetJointTransform(joint);
		DrawDebugCoordinateSystem(world, transform.GetLocation(), transform.Rotator(), isSocket ? 2.0f : 1.0f, false, -1.0f, SDPG_Foreground, 0.05f);
		if (isSocket)
		{
			// A sphere rather than a point, which doesn't show in a headset.
			DrawDebugSphere(world, transform.GetLocation(), 0.3f, 8, FColor::Yellow, false, -1.0f, SDPG_Foreground, 0.05f);
		}

		const EDrsHandJoint parent = Drs::XrGame::GetParentHandJoint(joint);
		if (parent != EDrsHandJoint::Invalid && !isSocket)
		{
			DrawDebugLine(world, GetJointTransform(parent).GetLocation(), transform.GetLocation(), FColor::White, false, -1.0f, SDPG_Foreground, 0.05f);
		}
	}
#endif
}

//----------------------------------------------------------------------------------------------------------------------
// Controller mode

void UDrsHandMeshComponent::SetControllerMode(Drs::TBadge<UDrsXrManagerComponent>, EDrsXrControllerMode mode)
{
	// Unknown keeps the current mode: the hand shows as a controller hand until a mode is known.
	if (mode == EDrsXrControllerMode::Unknown)
	{
		return;
	}

	const bool isHandTracking = (mode == EDrsXrControllerMode::TrackedHand);
	if (isHandTracking != bIsHandTracking)
	{
		// A fixed pose is for a hand holding a controller, and a switch of mode means it has let go.
		FixedPose = nullptr;
	}

	bIsHandTracking = isHandTracking;

	// The bodies take the new mode's size straight away.
	AppliedBodyScale.Reset();

	// Code that controls the transform keeps it. A return in progress heads for the new default by itself.
	if (!IsHandTransformOverridden())
	{
		SetRelativeTransform(GetDefaultRelativeTransform());
	}
}

void UDrsHandMeshComponent::SetFixedPose(UAnimSequence* pose)
{
	if (pose && bIsHandTracking)
	{
		DRS_LOG(LogDrsXrGame, Verbose, "Ignoring fixed hand pose '%s', due to hand-tracking mode. (User: %s, Hand: %s).", *pose->GetName(), *Drs::GetUserName(this), *Drs::EnumToString(Hand));
		return;
	}

	const USkeletalMesh* mesh = GetSkeletalMeshAsset();
	if (pose && (!mesh || pose->GetSkeleton() != mesh->GetSkeleton()))
	{
		DRS_LOG(LogDrsXrGame, Warning, "Ignoring fixed hand pose '%s', due to incorrect skeleton. (User: %s, Hand: %s).", *pose->GetName(), *Drs::GetUserName(this), *Drs::EnumToString(Hand));
		return;
	}

	FixedPose = pose;
}

void UDrsHandMeshComponent::SetModeRelativeTransforms(const FTransform& controllerTransform, const FTransform& trackedHandTransform)
{
	ControllerRelativeTransform = controllerTransform;
	TrackedHandRelativeTransform = trackedHandTransform;
	if (!IsHandTransformOverridden())
	{
		SetRelativeTransform(GetDefaultRelativeTransform());
	}
}

void UDrsHandMeshComponent::SetControllerRelativeTransform(const FTransform& controllerTransform)
{
	SetModeRelativeTransforms(controllerTransform, TrackedHandRelativeTransform);
}

//----------------------------------------------------------------------------------------------------------------------
// Hiding

void UDrsHandMeshComponent::HideHand(bool hide, FName reason, float fadeTime, bool replicate)
{
	if (replicate)
	{
		if (UDrsXrManagerComponent* xrManager = GetReplicationManager())
		{
			xrManager->ReplicateHandHiddenState({}, Hand, hide, reason, fadeTime);
		}
	}

	if (!HiddenState.SetVoteCast(reason, hide))
	{
		return;
	}

	// Collision follows the votes at once: a hand fading out shouldn't push things.
	UpdateCollision();

	const bool isHidden = HiddenState.IsVoted();
	FadeTarget = GetFadeTarget();
	fadeTime = fadeTime < 0.0f ? DefaultFadeTime : fadeTime;

	// A shown mesh appears at once and fades in; a hidden one stays until it has faded out (see UpdateFade). A fade
	// already under way turns round from where it is.
	if (fadeTime <= 0.0f || !HasBegunPlay())
	{
		FadeRate = 0.0f;
		ApplyFade(FadeTarget);
		SetMeshHidden(isHidden);
	}
	else
	{
		FadeRate = 1.0f / fadeTime;
		if (!isHidden)
		{
			SetMeshHidden(false);
		}
	}

	// Broadcast as the votes change, when the hand stops or starts interacting, rather than when a fade finishes.
	OnHandHiddenChanged.Broadcast(this, isHidden);
}

void UDrsHandMeshComponent::SetMeshHidden(bool hidden)
{
	// Only the hand itself, its culling mesh and the children tagged to follow it: game code decides how its own
	// attachments respond, through OnHandHiddenChanged.
	SetHiddenInGame(hidden);
	UpdateCullingMeshHidden();

	TArray<USceneComponent*> children;
	GetChildrenComponents(true, children);
	for (USceneComponent* child : children)
	{
		if (child && child->ComponentHasTag(Drs::XrGame::HideWithHandTag))
		{
			child->SetHiddenInGame(hidden);
		}
	}
}

void UDrsHandMeshComponent::UpdateCullingMeshHidden()
{
	// Drawn only while the translucent material shows, and hidden with the mesh rather than with the votes, so that a
	// translucent hand's fingers don't show through each other while it fades out.
	if (CullingMesh)
	{
		CullingMesh->SetHiddenInGame(!bShowsTranslucentMaterial || bHiddenInGame);
	}
}

float UDrsHandMeshComponent::GetFadeTarget() const
{
	// A material swap waits until the hand has faded out (see SetHandTranslucent).
	return HiddenState.IsVoted() || IsMaterialSwapPending() ? 0.0f : 1.0f;
}

void UDrsHandMeshComponent::UpdateFade(float deltaTime)
{
	if (Fade != FadeTarget)
	{
		// A zero fade rate means snap to the target value.
		ApplyFade(FadeRate > 0.0f ? FMath::FInterpConstantTo(Fade, FadeTarget, deltaTime, FadeRate) : FadeTarget);
	}

	if (Fade > 0.0f)
	{
		return;
	}

	// Faded out: swap the material and fade back in at the same speed, unless hidden.
	if (IsMaterialSwapPending())
	{
		UpdateMaterial();
		FadeTarget = GetFadeTarget();
	}
	else if (HiddenState.IsVoted() && !bHiddenInGame)
	{
		SetMeshHidden(true);
	}
}

void UDrsHandMeshComponent::ApplyFade(float fade)
{
	Fade = fade;
	if (UMaterialInstanceDynamic* material = GetActiveMaterialInstance())
	{
		material->SetScalarParameterValue(FadeParameterName, Fade);
	}
}

//----------------------------------------------------------------------------------------------------------------------
// Translucency

void UDrsHandMeshComponent::SetHandTranslucent(bool translucent, FName reason, bool replicate)
{
	if (replicate)
	{
		if (UDrsXrManagerComponent* xrManager = GetReplicationManager())
		{
			xrManager->ReplicateHandTranslucency({}, Hand, translucent, reason);
		}
	}

	const bool wasTranslucent = TranslucentVotes.GetVoteResult();
	const bool isTranslucent = TranslucentVotes.CastVote(reason, translucent);
	if (isTranslucent)
	{
		LogIfTranslucencyUnavailable();
	}

	if (isTranslucent != wasTranslucent)
	{
		SwitchMaterial();
	}
}

void UDrsHandMeshComponent::UnsetHandTranslucent(FName reason, bool replicate)
{
	if (replicate)
	{
		if (UDrsXrManagerComponent* xrManager = GetReplicationManager())
		{
			xrManager->ReplicateHandTranslucency({}, Hand, {}, reason);
		}
	}

	if (!TranslucentVotes.WasVoteCast(reason))
	{
		return;
	}

	const bool wasTranslucent = TranslucentVotes.GetVoteResult();
	const bool isTranslucent = TranslucentVotes.WithdrawVote(reason);
	if (isTranslucent)
	{
		LogIfTranslucencyUnavailable();
	}

	if (isTranslucent != wasTranslucent)
	{
		SwitchMaterial();
	}
}

FString UDrsHandMeshComponent::GetHandTranslucentString() const
{
	TArray<FName> reasons;
	TranslucentVotes.GetVoteIds(reasons);
	if (reasons.IsEmpty())
	{
		return TEXT("...");
	}

	// The vote system gives the reasons, not each one's vote, so mark the reason that decides.
	const FName winner = GetReasonForCurrentHandTranslucency();
	return FString::JoinBy(reasons, TEXT(", "), [&winner](const FName& reason)
	{
		return reason == winner ? FString::Printf(TEXT("%s (deciding)"), *reason.ToString()) : reason.ToString();
	});
}

void UDrsHandMeshComponent::LogIfTranslucencyUnavailable() const
{
	if (!TranslucentMaterial)
	{
		DRS_LOG_ONCE(LogDrsXrGame, Warning, "UDrsHandMeshComponent: owner class %s has no TranslucentMaterial, therefore the hand stays opaque.", *GetNameSafe(GetOwner() ? GetOwner()->GetClass() : nullptr));
	}
	else if (Drs::XrGame::GetHandTranslucencyMode() == EDrsHandTranslucencyMode::OpaqueOnly)
	{
		// Expected on devices that can't afford translucency, so not a warning. It tells a project that sees opaque hands why.
		DRS_LOG_ONCE(LogDrsXrGame, Display, "UDrsHandMeshComponent: a hand was asked to be translucent, but %s is OpaqueOnly on this device, therefore the hand stays opaque. Set it in the device profiles of devices that can afford it.", *Drs::XrGame::HandTranslucencyMode.GetName());
	}
}

bool UDrsHandMeshComponent::IsHandTranslucent() const
{
	return TranslucentVotes.GetVoteResult() && TranslucentMaterial && Drs::XrGame::GetHandTranslucencyMode() != EDrsHandTranslucencyMode::OpaqueOnly;
}

void UDrsHandMeshComponent::SwitchMaterial()
{
	// The material is swapped while the hand is faded out, so the switch doesn't jump. A fade-out already under way
	// finishes at its own speed, and a fade-in turns round at its own speed; otherwise the hand fades out over
	// DefaultFadeTime. It fades back in at the same speed (see UpdateFade). Switching back before the swap just carries on
	// as before. Before play, or once the hand has faded out, the swap is immediate.
	if (!HasBegunPlay() || Fade == 0.0f)
	{
		UpdateMaterial();
		FadeTarget = GetFadeTarget();
		return;
	}

	if (Fade == FadeTarget)
	{
		FadeRate = DefaultFadeTime > 0.0f ? 1.0f / DefaultFadeTime : 0.0f;
	}

	FadeTarget = GetFadeTarget();
}

bool UDrsHandMeshComponent::IsMaterialSwapPending() const
{
	// Without both instances (before BeginPlay, on a dedicated server, or with no TranslucentMaterial) nothing is swapped.
	return OpaqueMaterialInstance && TranslucentMaterialInstance && bShowsTranslucentMaterial != IsHandTranslucent();
}

UMaterialInstanceDynamic* UDrsHandMeshComponent::GetActiveMaterialInstance() const
{
	return bShowsTranslucentMaterial ? TranslucentMaterialInstance : OpaqueMaterialInstance;
}

void UDrsHandMeshComponent::UpdateMaterial()
{
	// Before BeginPlay (or on a dedicated server) there are no instances yet; SetUpMaterials calls this once there are.
	const bool isTranslucent = IsHandTranslucent();
	UMaterialInstanceDynamic* material = isTranslucent ? TranslucentMaterialInstance : OpaqueMaterialInstance;
	if (!material)
	{
		return;
	}

	bShowsTranslucentMaterial = isTranslucent;
	UpdateCullingMeshHidden();

	SetMaterial(0, material);
	material->SetScalarParameterValue(FadeParameterName, Fade);

	// Each mode has its own default colour. A colour change under way is finished at once, in the new material.
	ColourVotes.SetDefaultResult(GetDefaultHandColour(isTranslucent));
	const bool wasChangingColour = ColourTransition.IsSet();
	ColourTransition.Reset();
	ApplyColour(ColourVotes.GetVoteResult());

	if (wasChangingColour)
	{
		OnHandColourChanged.Broadcast(this, GetReasonForCurrentHandColour(), true);
	}
}

//----------------------------------------------------------------------------------------------------------------------
// Collision

void UDrsHandMeshComponent::SetCollisionEnabled(ECollisionEnabled::Type newType)
{
	ShownCollision = newType;
	UpdateCollision();
}

void UDrsHandMeshComponent::OnUpdateTransform(EUpdateTransformFlags updateTransformFlags, ETeleportType teleport)
{
	// The bodies follow the hand with kinematic targets, which give them the velocity of the move. A jump further than a
	// real hand moves in one update (the first update from the pawn's origin, tracking returning, the pawn teleporting)
	// would push everything in its path at that speed, so teleport the bodies instead.
	const FVector location = GetComponentLocation();
	if (teleport == ETeleportType::None
		&& (!LastUpdateLocation.IsSet() || FVector::DistSquared(location, LastUpdateLocation.GetValue()) > FMath::Square(MaxHandPhysicsStep)))
	{
		teleport = ETeleportType::TeleportPhysics;
	}

	LastUpdateLocation = location;
	Super::OnUpdateTransform(updateTransformFlags, teleport);
}

void UDrsHandMeshComponent::OnCreatePhysicsState()
{
	Super::OnCreatePhysicsState();

	// New bodies are resized on the next tick.
	AppliedBodyScale.Reset();
}

void UDrsHandMeshComponent::UpdateBodyScale(float deltaTime)
{
	if (Bodies.IsEmpty())
	{
		return;
	}

	// A tracked hand's bodies take its thickness scale (on Meta, every bone length is a fixed multiple of it). A
	// controller hand keeps the mesh's size. The bodies' physics asset skips scale from animation, so this is the only
	// place their size changes.
	const float targetScale = bIsHandTracking ? TrackedThicknessScale : 1.0f;

	if (AppliedBodyScale.IsSet())
	{
		const float change = FMath::Abs(targetScale - AppliedBodyScale.GetValue()) / FMath::Max(AppliedBodyScale.GetValue(), UE_KINDA_SMALL_NUMBER);
		if (change <= BodyScaleTolerance)
		{
			BodyScaleChangeTime = 0.0f;
			return;
		}

		BodyScaleChangeTime += FMath::Min(deltaTime, MaxBodyResizeStep);
		if (BodyScaleChangeTime < BodyResizeDelay)
		{
			return;
		}
	}

	const FVector scale = GetComponentScale() * targetScale;
	for (FBodyInstance* body : Bodies)
	{
		if (body)
		{
			body->UpdateBodyScale(scale);
		}
	}

	AppliedBodyScale = targetScale;
	BodyScaleChangeTime = 0.0f;
}

void UDrsHandMeshComponent::WarnAboutScaledBodies() const
{
	// A body that takes scale from animation is rebuilt every frame a tracked hand's bone scale changes, which drops its
	// contacts, so tracked hands barely push anything.
	const UPhysicsAsset* physicsAsset = GetPhysicsAsset();
	if (!physicsAsset)
	{
		return;
	}

	for (const USkeletalBodySetup* body : physicsAsset->SkeletalBodySetups)
	{
		if (body && !body->bSkipScaleFromAnimation)
		{
			DRS_LOG_ONCE(LogDrsXrGame, Warning, "Physics asset '%s' has bodies without Skip Scale From Animation, so tracked hands won't push objects reliably.", *physicsAsset->GetName());
			return;
		}
	}
}

bool UDrsHandMeshComponent::IsHandCollisionEnabled() const
{
	return !bIsRemote && ShownCollision.Get(BodyInstance.GetCollisionEnabled(false)) != ECollisionEnabled::NoCollision;
}

void UDrsHandMeshComponent::UpdateCollision()
{
	// The first time, take what was set in the Details panel, before hiding first turns collision off.
	if (!ShownCollision.IsSet())
	{
		ShownCollision = BodyInstance.GetCollisionEnabled(false);
	}

	Super::SetCollisionEnabled(HiddenState.IsVoted() || bIsRemote ? ECollisionEnabled::NoCollision : ShownCollision.GetValue());
}

void UDrsHandMeshComponent::UpdateIsRemote()
{
	// A hand without a pawn, such as in an editor preview or a test, is never remote. A pawn not yet possessed counts as
	// remote until its controller arrives, as on a client whose controller hasn't replicated yet.
	const APawn* pawn = Cast<APawn>(GetOwner());
	const bool isRemote = pawn && !Drs::XrGame::IsLocalPlayerPawn(pawn);
	if (isRemote != bIsRemote)
	{
		bIsRemote = isRemote;
		UpdateCollision();
	}
}

void UDrsHandMeshComponent::HandlePawnControllerChanged(APawn* pawn, AController* oldController, AController* newController)
{
	UpdateIsRemote();
}

void UDrsHandMeshComponent::UpdateHiding()
{
	using namespace Drs::XrGame;

	const UMotionControllerComponent* controller = Cast<UMotionControllerComponent>(GetAttachParent());
	HideHand(bHideWhenUntracked && !(controller && controller->IsTracked()), HandHideReason::Untracked);
}

//----------------------------------------------------------------------------------------------------------------------
// Collision view

void UDrsHandMeshComponent::SetShowCollision(bool show)
{
	if (show == bShowCollision || IsNetMode(NM_DedicatedServer))
	{
		return;
	}

	bShowCollision = show;
	if (show)
	{
		SetUpCollisionView();
		UpdateCollisionView();
	}

	for (UInstancedStaticMeshComponent* part : { CollisionViewCylinders.Get(), CollisionViewSpheres.Get() })
	{
		if (part)
		{
			part->SetHiddenInGame(!show);
		}
	}
}

void UDrsHandMeshComponent::SetUpCollisionView()
{
	if (!CollisionViewCylinders)
	{
		CollisionViewCylinders = CreateCollisionViewPart(TEXT("Cylinders"), CollisionViewCylinderMesh);
	}

	if (!CollisionViewSpheres)
	{
		CollisionViewSpheres = CreateCollisionViewPart(TEXT("Spheres"), CollisionViewSphereMesh);
	}
}

UInstancedStaticMeshComponent* UDrsHandMeshComponent::CreateCollisionViewPart(const TCHAR* suffix, UStaticMesh* mesh)
{
	// Like the culling mesh, it belongs to the owner and is named after this hand. It is only drawn: it has no collision
	// of its own, so it doesn't block objects or traces, and it isn't tagged to hide with the hand, which hides only the
	// mesh. Its instances are placed in world space each frame.
	const FName name = MakeUniqueObjectName(GetOwner(), UInstancedStaticMeshComponent::StaticClass(), *FString::Printf(TEXT("%s_Collision%s"), *GetName(), suffix));
	UInstancedStaticMeshComponent* part = NewObject<UInstancedStaticMeshComponent>(GetOwner(), name);
	part->SetupAttachment(this);
	part->SetMobility(EComponentMobility::Movable);
	part->SetStaticMesh(mesh);

	UMaterialInterface* material = UDrsXrGameSettings::Get().HandCollisionRenderMaterial.LoadSynchronous();
	if (material)
	{
		part->SetMaterial(0, material);
	}
	else
	{
		DRS_LOG(LogDrsXrGame, Warning, "UDrsHandMeshComponent: The hand collision render material in the XR Game settings is not set or can't be loaded, so the collision view uses the default material.");
	}

	part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	part->SetCanEverAffectNavigation(false);
	part->SetCastShadow(false);
	part->RegisterComponent();
	return part;
}

void UDrsHandMeshComponent::FinalizeBoneTransform()
{
	Super::FinalizeBoneTransform();

	// The bones are final for this frame here, so the shapes don't trail the fingers by a frame.
	if (bShowCollision)
	{
		UpdateCollisionView();
	}
}

void UDrsHandMeshComponent::UpdateCollisionView()
{
	if (!CollisionViewCylinders || !CollisionViewSpheres)
	{
		return;
	}

	TArray<FTransform> cylinders;
	TArray<FTransform> spheres;

	// The bodies' current size: the scale UpdateBodyScale last gave them.
	const FVector bodyScale = GetComponentScale() * AppliedBodyScale.Get(1.0f);

	for (const FBodyInstance* body : Bodies)
	{
		const UBodySetup* setup = body ? body->GetBodySetup() : nullptr;
		if (!setup || body->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		// The posed bone, where the body's kinematic target is, without its scale: the physics asset skips scale from
		// animation, so a tracked hand's stretched bones don't stretch the bodies.
		FTransform boneTransform = GetBoneTransform(body->InstanceBoneIndex);
		boneTransform.SetScale3D(FVector::OneVector);

		for (const FKSphylElem& capsule : setup->AggGeom.SphylElems)
		{
			if (capsule.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
			{
				continue;
			}

			const FKSphylElem scaled = capsule.GetFinalScaled(bodyScale, FTransform::Identity);
			const FTransform capsuleTransform = scaled.GetTransform() * boneTransform;
			const float diameter = scaled.Radius * 2.0f / BasicShapeSize;
			const FVector halfLength = capsuleTransform.GetUnitAxis(EAxis::Z) * (scaled.Length * 0.5f);

			cylinders.Emplace(capsuleTransform.GetRotation(), capsuleTransform.GetLocation(), FVector(diameter, diameter, scaled.Length / BasicShapeSize));
			spheres.Emplace(capsuleTransform.GetRotation(), capsuleTransform.GetLocation() + halfLength, FVector(diameter));
			spheres.Emplace(capsuleTransform.GetRotation(), capsuleTransform.GetLocation() - halfLength, FVector(diameter));
		}

		for (const FKSphereElem& sphere : setup->AggGeom.SphereElems)
		{
			if (sphere.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
			{
				continue;
			}

			const FKSphereElem scaled = sphere.GetFinalScaled(bodyScale, FTransform::Identity);
			spheres.Emplace(FQuat::Identity, boneTransform.TransformPosition(scaled.Center), FVector(scaled.Radius * 2.0f / BasicShapeSize));
		}
	}

	// Same count: move the instances; otherwise (bodies made, removed or switched off) replace them.
	auto apply = [](UInstancedStaticMeshComponent* part, const TArray<FTransform>& transforms)
	{
		if (part->GetInstanceCount() == transforms.Num())
		{
			part->BatchUpdateInstancesTransforms(0, transforms, true, true, true);
		}
		else
		{
			part->ClearInstances();
			part->AddInstances(transforms, false, true, false);
		}
	};

	apply(CollisionViewCylinders, cylinders);
	apply(CollisionViewSpheres, spheres);
}

//----------------------------------------------------------------------------------------------------------------------
// Transform control

void UDrsHandMeshComponent::RequestControlOfHandTransform(FName reason)
{
	if (ControlState.CastVote(reason))
	{
		ReturnTimeRemaining = 0.0f;
	}
}

void UDrsHandMeshComponent::ReleaseControlOfHandTransform(FName reason, float returnTime)
{
	if (!ControlState.WithdrawVote(reason))
	{
		return;
	}

	if (returnTime < 0.0f)
	{
		returnTime = DefaultReturnTime;
	}

	if (returnTime > 0.0f)
	{
		ReturnStartTransform = GetRelativeTransform();
		ReturnDuration = returnTime;
		ReturnTimeRemaining = returnTime;
	}
	else
	{
		ReturnTimeRemaining = 0.0f;
		SetRelativeTransform(GetDefaultRelativeTransform());
	}
}

void UDrsHandMeshComponent::UpdateReturn(float deltaTime)
{
	if (ReturnTimeRemaining <= 0.0f)
	{
		return;
	}

	ReturnTimeRemaining -= deltaTime;
	if (ReturnTimeRemaining > 0.0f)
	{
		FTransform transform;
		transform.Blend(ReturnStartTransform, GetDefaultRelativeTransform(), 1.0f - ReturnTimeRemaining / ReturnDuration);
		SetRelativeTransform(transform);
	}
	else
	{
		ReturnTimeRemaining = 0.0f;
		SetRelativeTransform(GetDefaultRelativeTransform());
	}
}

FTransform UDrsHandMeshComponent::GetDefaultWorldTransform() const
{
	const USceneComponent* parent = GetAttachParent();
	return parent ? GetDefaultRelativeTransform() * parent->GetComponentTransform() : GetDefaultRelativeTransform();
}

FTransform UDrsHandMeshComponent::GetLocalErrorTransform() const
{
	return GetRelativeTransform().GetRelativeTransform(GetDefaultRelativeTransform());
}

FTransform UDrsHandMeshComponent::GetWorldErrorTransform() const
{
	return GetComponentTransform().GetRelativeTransform(GetDefaultWorldTransform());
}

//----------------------------------------------------------------------------------------------------------------------
// Colour

FLinearColor UDrsHandMeshComponent::GetDefaultHandColour(bool isTranslucent)
{
	// In linear space. Translucent hands are stylised, so they don't depend on a skin tone. The skin tone is chosen for
	// M_Hand's Preintegrated Skin shading, which lights the hand more brightly than Default Lit. Each material's Color
	// parameter defaults to the same value.
	return isTranslucent ? FLinearColor(0.1f, 0.35f, 1.0f) : FLinearColor(0.36f, 0.20f, 0.16f);
}

void UDrsHandMeshComponent::SetHandColour(const FLinearColor& colour, FName reason, float duration, bool replicate)
{
	if (replicate)
	{
		if (UDrsXrManagerComponent* xrManager = GetReplicationManager())
		{
			xrManager->ReplicateHandColour({}, Hand, colour, reason, duration);
		}
	}

	// A vote that doesn't change the result leaves any transition under way alone.
	const FLinearColor previousColour = ColourVotes.GetVoteResult();
	const FLinearColor& newColour = ColourVotes.CastVote(reason, colour);
	if (!newColour.Equals(previousColour))
	{
		ChangeColour(newColour, duration);
	}
}

void UDrsHandMeshComponent::UnsetHandColour(FName reason, float duration, bool replicate)
{
	if (replicate)
	{
		if (UDrsXrManagerComponent* xrManager = GetReplicationManager())
		{
			xrManager->ReplicateHandColour({}, Hand, {}, reason, duration);
		}
	}

	if (ColourVotes.WasVoteCast(reason))
	{
		const FLinearColor previousColour = ColourVotes.GetVoteResult();
		const FLinearColor& newColour = ColourVotes.WithdrawVote(reason);
		if (!newColour.Equals(previousColour))
		{
			ChangeColour(newColour, duration);
		}
	}
}

void UDrsHandMeshComponent::ChangeColour(const FLinearColor& colour, float duration)
{
	const FName reason = GetReasonForCurrentHandColour();

	// Already showing it: stop any transition.
	if (colour.Equals(GetAppliedColour()))
	{
		if (ColourTransition.IsSet())
		{
			ColourTransition.Reset();
			OnHandColourChanged.Broadcast(this, reason, true);
		}

		return;
	}

	// Already heading there.
	if (ColourTransition.IsSet() && ColourTransition->ToColour.Equals(colour) && FMath::IsNearlyEqual(ColourTransition->Duration, duration))
	{
		return;
	}

	if (duration <= 0.0f || !HasBegunPlay())
	{
		ColourTransition.Reset();
		ApplyColour(colour);
		OnHandColourChanged.Broadcast(this, reason, true);
		return;
	}

	ColourTransition = FColourTransition{ GetAppliedColour(), colour, duration, 0.0f };
	OnHandColourChanged.Broadcast(this, reason, false);
}

void UDrsHandMeshComponent::UpdateColourTransition(float deltaTime)
{
	if (!ColourTransition.IsSet())
	{
		return;
	}

	ColourTransition->Alpha = FMath::Min(ColourTransition->Alpha + deltaTime / ColourTransition->Duration, 1.0f);
	ApplyColour(FMath::Lerp(ColourTransition->FromColour, ColourTransition->ToColour, ColourTransition->Alpha));

	if (ColourTransition->Alpha >= 1.0f)
	{
		ColourTransition.Reset();
		OnHandColourChanged.Broadcast(this, GetReasonForCurrentHandColour(), true);
	}
}

void UDrsHandMeshComponent::ApplyColour(const FLinearColor& colour)
{
	AppliedColour = colour;
	if (UMaterialInstanceDynamic* material = GetActiveMaterialInstance())
	{
		material->SetVectorParameterValue(ColourParameterName, colour);
	}
}

FLinearColor UDrsHandMeshComponent::GetAppliedColour() const
{
	return AppliedColour;
}

UDrsXrManagerComponent* UDrsHandMeshComponent::GetReplicationManager()
{
	if (!ReplicationManager.IsValid())
	{
		ReplicationManager = UDrsXrManagerComponent::FindXrManager(this);
	}

	return ReplicationManager.Get();
}
