// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"

#include "DrsBase/DrsLog.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"
#include "DrsXrGame/Config/DrsMotionControllerConfig.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/DrsXrGameUtils.h"
#include "DrsXrGame/Hand/DrsHandJointLookup.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrMotionControllerComponent.h"
#include "DrsXrPlatform/DrsXrDelegates.h"
#include "DrsXrPlatform/DrsXrPlatformLibrary.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrManagerComponent)

using Drs::XrPlatform::FXrDelegates;

UDrsXrManagerComponent* UDrsXrManagerComponent::LocalXrManager = nullptr;


UDrsXrManagerComponent::UDrsXrManagerComponent()
{
	bWantsInitializeComponent = true;
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UDrsXrManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();
	
	OwningPawn = GetOwner<APawn>();
	
	if (!OwningPawn)
	{
		DRS_CLOG(GetOwner(), LogDrsXrGame, Error, "UDrsXrManagerComponent configuration error: Owner class '%s' is not a pawn.", *GetNameSafe(GetOwner()->GetClass()));
		return;
	}
	
	if (!OwningPawn->Implements<UDrsXrComponentsInterface>())
	{
		DRS_LOG(LogDrsXrGame, Error, "UDrsXrManagerComponent configuration error: Owner class '%s' does not implement IDrsXrComponentsInterface.", *GetNameSafe(OwningPawn->GetClass()));
		return;
	}

	Components = IDrsXrComponentsInterface::Execute_GetXrComponents(OwningPawn);
	
	FString errors;
	if (!Components.Validate(errors))
	{
		DRS_LOG(LogDrsXrGame, Error, "UDrsXrManagerComponent configuration error (%s): %s", *GetNameSafe(OwningPawn->GetClass()), *errors);
		Components = FDrsXrComponents();
		return;
	}
	
	ConfigureHandComponents(EDrsHand::Left, Components.Left);
	ConfigureHandComponents(EDrsHand::Right, Components.Right);
	
	bIsConfigured = true;
}

void UDrsXrManagerComponent::BeginPlay()
{
	// Cache the net mode in case there is a change during certain level transitions.
	CachedNetMode = GetNetMode();
	
	if (bIsConfigured)
	{
		// A pawn spawned during play may be possessed after BeginPlay, and on a client the controller may therefore
		// not have replicated yet, leading to false negatives from the local control checks. Therefore, we wait until
		// the controller is available.
		OwningPawn->ReceiveControllerChangedDelegate.AddDynamic(this, &UDrsXrManagerComponent::HandlePawnControllerChanged);

		// Locally controlled by a player: an AI controller is also local on the server and in standalone play.
		if (OwningPawn->IsLocallyControlled() && OwningPawn->IsPlayerControlled())
		{
			ConfigureLocalXrManager(true);
		}
	}

	// Last, so that the Blueprint BeginPlay event sees the manager fully configured.
	Super::BeginPlay();
}

void UDrsXrManagerComponent::EndPlay(const EEndPlayReason::Type endPlayReason)
{
	if (OwningPawn)
	{
		OwningPawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UDrsXrManagerComponent::HandlePawnControllerChanged);
	}

	ConfigureLocalXrManager(false);
	
	Super::EndPlay(endPlayReason);
}

void UDrsXrManagerComponent::ConfigureHandComponents(EDrsHand hand, const FDrsXrHandComponents& components)
{
	// Cache initial hand mesh offsets as supplied by the pawn.
	PawnHandMeshOffsets[static_cast<int32>(hand)] = components.HandMesh->GetControllerRelativeTransform();
	
	// Attach scene components to the appropriate hand mesh sockets.
	const UDrsHandJointLookup* joints = components.HandMesh->GetJointLookup();
	const auto attach = [&components, joints](USceneComponent* component, EDrsHandJoint joint)
	{
		if (component)
		{
			const FName socket = joints ? joints->GetJointName(joint) : NAME_None;
			component->AttachToComponent(components.HandMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, socket);
		}
	};

	attach(components.Palm, EDrsHandJoint::PalmSocket);
	attach(components.Wrist, EDrsHandJoint::WristSocket);
	attach(components.Fingertip, EDrsHandJoint::IndexTipSocket);
}

void UDrsXrManagerComponent::ConfigureLocalXrManager(bool isLocalPawn)
{
	if (isLocalPawn == bIsLocalPlayerComponent)
	{
		return;
	}
	
	if (isLocalPawn)
	{
		bIsLocalPlayerComponent = true;
		
#if WITH_EDITOR
		// Don't cache static variables in multiplayer PIE mode.
		if (CachedNetMode == NM_Standalone || !GetWorld()->IsPlayInEditor())
#endif
		{
			if (LocalXrManager && LocalXrManager != this)
			{
				DRS_LOG(LogDrsXrGame, Warning, "Caching a local XR manager while one already exists.");
				LocalXrManager->ConfigureLocalXrManager(false); 
			}
			LocalXrManager = this;
		}
		
		FXrDelegates::OnControllerTypeChanged.AddUObject(this, &UDrsXrManagerComponent::HandleControllerTypeChanged);
		FXrDelegates::OnXrFocusStateChanged.AddWeakLambda(this, [this](bool) { UpdateUserIdleState(); });
		
		UpdateControllerType();
		UpdateUserIdleState();
	}
	else
	{
		bIsLocalPlayerComponent = false;
		
		if (LocalXrManager == this)
		{
			LocalXrManager = nullptr;
		}
		
		FXrDelegates::OnControllerTypeChanged.RemoveAll(this);
		FXrDelegates::OnXrFocusStateChanged.RemoveAll(this);

		ResetControllerType();
		ResetUserIdleState();
		
		// Forget the local state, so that a restart sets the hands up afresh and the hands aren't left hidden.
		ControllerType = FDrsXrControllerType();
	}
}

UDrsXrManagerComponent* UDrsXrManagerComponent::FindXrManager(const UActorComponent* component)
{
	if (const AActor* owner = component ? component->GetOwner() : nullptr)
	{
		UDrsXrManagerComponent* xrManager = owner->FindComponentByClass<UDrsXrManagerComponent>();
		DRS_CLOG(!xrManager, LogDrsXrGame, Warning, "%s' owner class '%s' has no XR manager, which is needed to access the other XR components.", *component->GetName(), *GetNameSafe(owner ? owner->GetClass() : nullptr));
		return xrManager;
	}
	
	return nullptr;
}

UDrsXrManagerComponent* UDrsXrManagerComponent::GetLocalXrManager(const UObject* worldContext)
{
	if (LocalXrManager == nullptr)
	{
		if (const APawn* pawn = UGameplayStatics::GetPlayerPawn(worldContext, 0))
		{
			return pawn->FindComponentByClass<UDrsXrManagerComponent>();
		}
	}
	
	return LocalXrManager;
}

USceneComponent* UDrsXrManagerComponent::GetTrackingOrigin() const
{
	return Components.TrackingOrigin;
}

UCameraComponent* UDrsXrManagerComponent::GetCamera() const
{
	return Components.Camera;
}

UDrsBodyComponent* UDrsXrManagerComponent::GetBody() const
{
	return Components.Body;
}

UDrsXrMotionControllerComponent* UDrsXrManagerComponent::GetMotionController(EDrsHand hand) const
{
	return Components.GetHand(hand).MotionController;
}

UDrsHandMeshComponent* UDrsXrManagerComponent::GetHandMesh(EDrsHand hand) const
{
	return Components.GetHand(hand).HandMesh;
}

UDrsMotionControllerInputComponent* UDrsXrManagerComponent::GetMotionInput(EDrsHand hand) const
{
	return Components.GetHand(hand).MotionInput;
}

UDrsAimPoseComponent* UDrsXrManagerComponent::GetPointerAim(EDrsHand hand) const
{
	return Components.GetHand(hand).PointerAim;
}

USceneComponent* UDrsXrManagerComponent::GetPalm(EDrsHand hand) const
{
	return Components.GetHand(hand).Palm;
}

USceneComponent* UDrsXrManagerComponent::GetWrist(EDrsHand hand) const
{
	return Components.GetHand(hand).Wrist;
}

USceneComponent* UDrsXrManagerComponent::GetFingertip(EDrsHand hand) const
{
	return Components.GetHand(hand).Fingertip;
}

FTransform UDrsXrManagerComponent::GetHandJointTransform(EDrsHand hand, EDrsHandJoint joint) const
{
	const UDrsHandMeshComponent* handMesh = Components.GetHand(hand).HandMesh;
	return handMesh ? handMesh->GetJointTransform(joint) : FTransform::Identity;
}

FTransform UDrsXrManagerComponent::GetLocalHandJointTransform(EDrsHand hand, EDrsHandJoint joint) const
{
	const UDrsHandMeshComponent* handMesh = Components.GetHand(hand).HandMesh;
	return handMesh ? handMesh->GetLocalJointTransform(joint) : FTransform::Identity;
}

void UDrsXrManagerComponent::HandlePawnControllerChanged(APawn* pawn, AController* oldController, AController* newController)
{
	if (pawn && pawn->IsLocallyControlled() && pawn->IsPlayerControlled())
	{
		ConfigureLocalXrManager(true);
	}
}

void UDrsXrManagerComponent::HandleControllerTypeChanged(const FDrsXrControllerType& controllerType)
{
	if (!controllerType.IsValid() || controllerType == ControllerType)
	{
		return;
	}
	
	const FDrsXrControllerType previousType = ControllerType;
	ControllerType = controllerType;

	const bool isNewDevice = controllerType.DeviceName != previousType.DeviceName;
	if (isNewDevice)
	{
		ApplyTrackedHandConfig();
	}

	// Only the hands whose controller state has changed are reconfigured.
	for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
	{
		if (isNewDevice || controllerType.GetHand(hand) != previousType.GetHand(hand))
		{
			ApplyMotionControllerConfig(hand);
			SetControllerMode(hand, controllerType.GetHand(hand).Mode);
		}
	}
}

void UDrsXrManagerComponent::ApplyMotionControllerConfig(EDrsHand hand)
{
	const FDrsXrHandComponents& handComponents = Components.GetHand(hand);

	// The motion controller config needs the physical controller's profile. Until it is known, the hand uses the default
	// config (the pawn's transform and detected sensors), rather than keeping a previous controller's.
	bool isMirrored = false;
	const FDrsMotionControllerConfig defaultConfig;
	const FDrsMotionControllerConfig* config = ControllerType.HasPhysicalControllerProfile(hand) ? FindMotionControllerConfig(hand, isMirrored) : nullptr;
	const FDrsMotionControllerConfig& usedConfig = config ? *config : defaultConfig;

	FTransform controllerTransform = PawnHandMeshOffsets[static_cast<int32>(hand)];
	if (usedConfig.HandMeshOffsetMode == EDrsHandMeshOffsetMode::Override)
	{
		const FTransform offset = usedConfig.HandMeshOffset.ToTransform();
		controllerTransform = isMirrored ? Drs::XrGame::MirrorHandRelativeTransform(offset) : offset;
	}
	else if (usedConfig.HandMeshOffsetMode == EDrsHandMeshOffsetMode::PalmSocket)
	{
		// The mesh's own palm socket is mirrored already, so only the config's offset from that socket needs mirroring.
		const FTransform palmRestTransform = handComponents.HandMesh->GetRestJointTransform(EDrsHandJoint::PalmSocket);
		const FTransform palmSocketOffset = usedConfig.PalmSocketOffset.ToTransform();
		const FTransform mirroredPalmSocketOffset = isMirrored ? Drs::XrGame::MirrorHandRelativeTransform(palmSocketOffset) : palmSocketOffset;
		controllerTransform = Drs::XrGame::GetPalmSocketControllerTransform(palmRestTransform, mirroredPalmSocketOffset);
	}

	handComponents.HandMesh->SetControllerRelativeTransform(controllerTransform);
	handComponents.MotionInput->SetTriggerSensorMode(usedConfig.TriggerSensorMode);
	handComponents.MotionInput->SetThumbSensorMode(usedConfig.ThumbSensorMode);
	handComponents.MotionInput->SetButtonSensorMode(usedConfig.ButtonSensorMode);
}

void UDrsXrManagerComponent::ApplyTrackedHandConfig()
{
	constexpr FDrsTrackedHandConfig defaultConfig;
	const FDrsTrackedHandConfig* config = FindTrackedHandConfig();
	const FDrsTrackedHandConfig& usedConfig = config ? *config : defaultConfig;
	
	Components.Left.HandMesh->SetTrackedHandConfig(usedConfig);
	Components.Right.HandMesh->SetTrackedHandConfig(usedConfig);
}

const FDrsMotionControllerConfig* UDrsXrManagerComponent::FindMotionControllerConfig(EDrsHand hand, bool& outIsMirrored) const
{
	outIsMirrored = false;

	const UDrsMotionControllerConfigLookup* lookup = MotionControllerConfigLookup;
	if (!lookup)
	{
		DRS_LOG_ONCE(LogDrsXrGame, Warning, "No motion controller config lookup specified. Default configuration will be kept.");
		return nullptr;
	}

	Drs::XrGame::Config::FMotionControllerQuery query;
	query.DeviceName = ControllerType.DeviceName.ToString();
	query.RuntimeType = UDrsXrPlatformLibrary::GetXrRuntimeType();
	query.InteractionProfile = ControllerType.GetHand(hand).PhysicalControllerProfilePath;
	query.Hand = hand;

	// If an entry could not be found for the specified hand, then find one for the other hand and mirror it.
	const FDrsMotionControllerConfigEntry* entry = lookup->FindEntry(query);
	if (!entry)
	{
		query.Hand = Drs::Opposite(hand);
		entry = lookup->FindEntry(query);
	}

	if (!entry)
	{
		DRS_LOG(LogDrsXrGame, Warning, "No motion controller config entry in '%s' matches device name '%s', runtime '%s' and interaction profile '%s'.",
			*lookup->GetName(), *query.DeviceName, *query.RuntimeType.ToString(), *query.InteractionProfile);
		return nullptr;
	}

	outIsMirrored = entry->Key.GetAuthoredHand() != hand;
	
	DRS_LOG(LogDrsXrGame, Log, "%s motion controller config '%s' for %s hand.",
		outIsMirrored ? TEXT("Mirrored") : TEXT("Selected"), *entry->Description, *Drs::EnumToString(hand));
	
	return &entry->Config;
}

const FDrsTrackedHandConfig* UDrsXrManagerComponent::FindTrackedHandConfig() const
{
	const UDrsTrackedHandConfigLookup* lookup = TrackedHandConfigLookup;
	if (!lookup)
	{
		DRS_LOG_ONCE(LogDrsXrGame, Warning, "No tracked-hand config lookup specified. Default config will be used.");
		return nullptr;
	}

	Drs::XrGame::Config::FLookupQuery query;
	query.DeviceName = ControllerType.DeviceName.ToString();
	query.RuntimeType = UDrsXrPlatformLibrary::GetXrRuntimeType();

	const FDrsTrackedHandConfigEntry* entry = lookup->FindEntry(query);
	if (!entry)
	{
		DRS_LOG(LogDrsXrGame, Warning, "No tracked-hand config entry in '%s' matches device name '%s' and runtime '%s'.", *lookup->GetName(), *query.DeviceName, *query.RuntimeType.ToString());
		return nullptr;
	}

	DRS_LOG(LogDrsXrGame, Log, "Selected tracked hand config '%s'.", *entry->Description);
	return &entry->Config;
}

void UDrsXrManagerComponent::SetControllerMode(EDrsHand hand, EDrsXrControllerMode mode)
{
	EDrsXrControllerMode& currentMode = ControllerModes[static_cast<int32>(hand)];
	if (mode == currentMode)
	{
		return;
	}

	currentMode = mode;

	// Forward control mode to other components.
	const FDrsXrHandComponents& handComponents = Components.GetHand(hand);
	handComponents.MotionController->SetControllerMode({}, mode);
	handComponents.HandMesh->SetControllerMode({}, mode);
	
	if (mode != EDrsXrControllerMode::Unknown)
	{
		handComponents.MotionInput->SetTrackedHand(mode == EDrsXrControllerMode::TrackedHand);
	}

	DRS_LOG(LogDrsXrGame, Log, "%s hand controller mode set to: %s.", *Drs::EnumToString(hand), *Drs::EnumToString(mode));
	
	OnControllerModeChanged.Broadcast(hand, mode);
}

void UDrsXrManagerComponent::UpdateControllerType()
{
	HandleControllerTypeChanged(UDrsXrPlatformLibrary::GetControllerType());
}

void UDrsXrManagerComponent::ResetControllerType()
{
	ControllerType = FDrsXrControllerType();
}

void UDrsXrManagerComponent::SetUserIdleState(bool isIdle)
{
	if (isIdle != bIsUserIdle)
	{
		// Hide hands while the user is idle.
		bIsUserIdle = isIdle;
		Components.Left.HandMesh->HideHand(isIdle, Drs::XrGame::HandHideReason::Idle);
		Components.Right.HandMesh->HideHand(isIdle, Drs::XrGame::HandHideReason::Idle);
		
		DRS_LOG(LogDrsXrGame, Log, "User idle mode: %s.", isIdle ? TEXT("Idle") : TEXT("Active"));
		
		OnUserIdleChanged.Broadcast(isIdle);
	}
}

void UDrsXrManagerComponent::UpdateUserIdleState()
{
	// Losing XR focus covers both the system menu and the headset coming off, since removing it also loses focus.
	const bool isIdle = UDrsXrPlatformLibrary::IsXrMode() && !UDrsXrPlatformLibrary::HasXrFocus();
	SetUserIdleState(isIdle);
}

void UDrsXrManagerComponent::ResetUserIdleState()
{
	SetUserIdleState(false);
}

void UDrsXrManagerComponent::ReplicateHideHand(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, bool hide, FName reason, float fadeTime)
{
	if (OwningPawn->IsLocallyControlled())
	{
		ServerHideHand(hand, hide, reason, fadeTime);
	}
	else
	{
		DRS_LOG(LogDrsXrGame, Warning, "UDrsXrManagerComponent: Invalid call to ReplicateHideHand. Must be called from local pawn.");
	}
}

void UDrsXrManagerComponent::ServerHideHand_Implementation(EDrsHand hand, bool hide, FName reason, float fadeTime)
{
	MulticastHideHand(hand, hide, reason, fadeTime);
}

void UDrsXrManagerComponent::MulticastHideHand_Implementation(EDrsHand hand, bool hide, FName reason, float fadeTime)
{
	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		handMesh->HideHand(hide, reason, fadeTime);
	}
}

void UDrsXrManagerComponent::ReplicateSetHandTranslucent(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, bool translucent, FName reason)
{
	if (OwningPawn->IsLocallyControlled())
	{
		ServerSetHandTranslucent(hand, translucent, reason);
	}
	else
	{
		DRS_LOG(LogDrsXrGame, Warning, "UDrsXrManagerComponent: Invalid call to ReplicateSetHandTranslucent. Must be called from local pawn.");
	}
}

void UDrsXrManagerComponent::ServerSetHandTranslucent_Implementation(EDrsHand hand, bool translucent, FName reason)
{
	MulticastSetHandTranslucent(hand, translucent, reason);
}

void UDrsXrManagerComponent::MulticastSetHandTranslucent_Implementation(EDrsHand hand, bool translucent, FName reason)
{
	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		handMesh->SetHandTranslucent(translucent, reason);
	}
}

void UDrsXrManagerComponent::ReplicateSetHandColour(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, const FLinearColor& colour, FName reason, float duration)
{
	if (OwningPawn->IsLocallyControlled())
	{
		ServerSetHandColour(hand, colour, reason, duration);
	}
	else
	{
		DRS_LOG(LogDrsXrGame, Warning, "UDrsXrManagerComponent: Invalid call to ReplicateSetHandColour. Must be called from local pawn.");
	}
}

void UDrsXrManagerComponent::ServerSetHandColour_Implementation(EDrsHand hand, FLinearColor colour, FName reason, float duration)
{
	MulticastSetHandColour(hand, colour, reason, duration);
}

void UDrsXrManagerComponent::MulticastSetHandColour_Implementation(EDrsHand hand, FLinearColor colour, FName reason, float duration)
{
	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		handMesh->SetHandColour(colour, reason, duration);
	}
}

void UDrsXrManagerComponent::ReplicateUnsetHandColour(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, FName reason, float duration)
{
	if (OwningPawn->IsLocallyControlled())
	{
		ServerUnsetHandColour(hand, reason, duration);
	}
	else
	{
		DRS_LOG(LogDrsXrGame, Warning, "UDrsXrManagerComponent: Invalid call to ReplicateUnsetHandColour. Must be called from local pawn.");
	}
}

void UDrsXrManagerComponent::ServerUnsetHandColour_Implementation(EDrsHand hand, FName reason, float duration)
{
	MulticastUnsetHandColour(hand, reason, duration);
}

void UDrsXrManagerComponent::MulticastUnsetHandColour_Implementation(EDrsHand hand, FName reason, float duration)
{
	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		handMesh->UnsetHandColour(reason, duration);
	}
}
