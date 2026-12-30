// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"

#include "DrsBase/DrsLog.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "DrsInput/MotionController/DrsMotionControllerInputComponent.h"
#include "DrsPlayerUtils/DrsPlayerUtils.h"
#include "DrsXrGame/Config/DrsMotionControllerConfig.h"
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
#include "Net/UnrealNetwork.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrManagerComponent)

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrManager, Log, All);

UDrsXrManagerComponent* UDrsXrManagerComponent::LocalXrManager = nullptr;


UDrsXrManagerComponent::UDrsXrManagerComponent()
{
	bWantsInitializeComponent = true;
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UDrsXrManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();
	
	OwningPawn = GetOwner<APawn>();
	
	if (!OwningPawn)
	{
		DRS_CLOG(GetOwner(), LogDrsXrManager, Error, "Configuration error: owner class '%s' is not a pawn.", *GetNameSafe(GetOwner()->GetClass()));
		return;
	}
	
	if (!OwningPawn->Implements<UDrsXrComponentsInterface>())
	{
		DRS_LOG(LogDrsXrManager, Error, "Configuration error: owner class '%s' does not implement IDrsXrComponentsInterface.", *GetNameSafe(OwningPawn->GetClass()));
		return;
	}

	XrComponents = IDrsXrComponentsInterface::Execute_GetXrComponents(OwningPawn);
	
	FString errors;
	if (!XrComponents.Validate(errors))
	{
		DRS_LOG(LogDrsXrManager, Error, "Configuration error (%s): %s", *GetNameSafe(OwningPawn->GetClass()), *errors);
		XrComponents = FDrsXrComponents();
		return;
	}
	
	ConfigureHandComponents(EDrsHand::Left, XrComponents.Left);
	ConfigureHandComponents(EDrsHand::Right, XrComponents.Right);
	
	bIsConfigured = true;
}

void UDrsXrManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_CONDITION(UDrsXrManagerComponent, HandReplicationData, COND_InitialOnly);
	DOREPLIFETIME_CONDITION(UDrsXrManagerComponent, bIsUserIdle, COND_InitialOnly);
}

void UDrsXrManagerComponent::BeginPlay()
{
	// Cache the net mode in case there is a change during certain level transitions.
	CachedNetMode = GetNetMode();
	
	if (bIsConfigured)
	{
		// A pawn spawned during play may be possessed after BeginPlay. On a client, the controller may therefore
		// not have replicated yet, leading to false negatives from the 'is locally controlled' checks. Therefore,
		// we must wait until the controller is available.
		OwningPawn->ReceiveControllerChangedDelegate.AddDynamic(this, &UDrsXrManagerComponent::HandlePawnControllerChanged);

		// Initialise the user's idle/heartbeat state on the server.
		if (GetOwner()->HasAuthority())
		{
			bIsUserReportedIdle = false;
			OnHeartbeatReceived(); // Treating BeginPlay as a heartbeat.
		}

		// Configure the XR manager of the local XR user's pawn.
		if (Drs::XrGame::IsLocalPlayerPawn(OwningPawn))
		{
			ConfigureLocalXrManager(true);
		}

		// Apply any pending replication data that was received before BeginPlay.
		ApplyPendingHandReplicationData();
		ApplyPendingUserIdleState();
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

void UDrsXrManagerComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);
	UpdateHeartbeat();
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
	if (isLocalPawn == bIsLocalXrManager)
	{
		return;
	}
	
	if (isLocalPawn)
	{
		bIsLocalXrManager = true;
		
#if WITH_EDITOR
		// Don't cache static variables in multiplayer PIE mode.
		if (CachedNetMode == NM_Standalone || !GetWorld()->IsPlayInEditor())
#endif
		{
			if (LocalXrManager && LocalXrManager != this)
			{
				DRS_LOG(LogDrsXrManager, Warning, "Caching a local XR manager for user '%s' while one already exists for user '%s'.", *Drs::Player::GetUserName(this), *Drs::Player::GetUserName(LocalXrManager));
				LocalXrManager->ConfigureLocalXrManager(false); 
			}
			LocalXrManager = this;
		}
		
		Drs::XrDelegates::OnControllerTypeChanged.AddUObject(this, &UDrsXrManagerComponent::HandleControllerTypeChanged);
		Drs::XrDelegates::OnXrFocusStateChanged.AddWeakLambda(this, [this](bool hasFocus) { SetUserIdleState(!hasFocus); });
		
		InitialiseControllerType();
		InitialiseUserIdleState();
	}
	else
	{
		bIsLocalXrManager = false;
		
		if (LocalXrManager == this)
		{
			LocalXrManager = nullptr;
		}
		
		Drs::XrDelegates::OnControllerTypeChanged.RemoveAll(this);
		Drs::XrDelegates::OnXrFocusStateChanged.RemoveAll(this);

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
		DRS_CLOG(!xrManager, LogDrsXrManager, Warning, "'%s': owner class '%s' has no XR manager, which is needed to access the other XR components.", *component->GetName(), *GetNameSafe(owner ? owner->GetClass() : nullptr));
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

FTransform UDrsXrManagerComponent::GetHandJointTransform(EDrsHand hand, EDrsHandJoint joint) const
{
	const UDrsHandMeshComponent* handMesh = XrComponents.GetHand(hand).HandMesh;
	return handMesh ? handMesh->GetJointTransform(joint) : FTransform::Identity;
}

FTransform UDrsXrManagerComponent::GetLocalHandJointTransform(EDrsHand hand, EDrsHandJoint joint) const
{
	const UDrsHandMeshComponent* handMesh = XrComponents.GetHand(hand).HandMesh;
	return handMesh ? handMesh->GetLocalJointTransform(joint) : FTransform::Identity;
}

void UDrsXrManagerComponent::HandlePawnControllerChanged(APawn* pawn, AController* oldController, AController* newController)
{
	DRS_LOG(LogDrsXrManager, Verbose, "The controller changed from '%s' to '%s' for user '%s'.", *GetNameSafe(oldController), *GetNameSafe(newController), *Drs::Player::GetUserName(this));

	// Reset the user's idle state, as seen from the server.
	if (GetOwner()->HasAuthority())
	{
		bIsUserReportedIdle = false;
		OnHeartbeatReceived();
	}

	// If locally controlled by a player, then configure this component for the local XR user. If already configured
	// (e.g. the user has repossessed a pawn they previously left), then restore or re-send the idle state.
	if (Drs::XrGame::IsLocalPlayerPawn(pawn))
	{
		if (!bIsLocalXrManager)
		{
			ConfigureLocalXrManager(true);
		}
		else if (GetOwner()->HasAuthority())
		{
			// For a listen server or standalone session, refresh the idle state by querying the headset state.
			InitialiseUserIdleState();
		}
		else
		{
			// For a client, the current idle state is still accurate, so resend it to the server.
			ServerSetUserIdleState(bIsUserIdle);
			OnHeartbeatSent();
		}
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

void UDrsXrManagerComponent::InitialiseControllerType()
{
	HandleControllerTypeChanged(UDrsXrPlatformLibrary::GetControllerType());
}

void UDrsXrManagerComponent::ResetControllerType()
{
	ControllerType = FDrsXrControllerType();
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
	const FDrsXrHandComponents& handComponents = XrComponents.GetHand(hand);
	handComponents.MotionController->SetControllerMode({}, mode);
	handComponents.HandMesh->SetControllerMode({}, mode);
	
	if (mode != EDrsXrControllerMode::Unknown)
	{
		handComponents.MotionInput->SetTrackedHand(mode == EDrsXrControllerMode::TrackedHand);
	}

	DRS_LOG(LogDrsXrManager, Log, "%s hand controller mode set to: %s.", *Drs::EnumToString(hand), *Drs::EnumToString(mode));
	
	OnControllerModeChanged.Broadcast(hand, mode);
}

const FDrsMotionControllerConfig* UDrsXrManagerComponent::FindMotionControllerConfig(EDrsHand hand, bool& outIsMirrored) const
{
	outIsMirrored = false;

	const UDrsMotionControllerConfigLookup* lookup = MotionControllerConfigLookup;
	if (!lookup)
	{
		DRS_LOG_ONCE(LogDrsXrManager, Warning, "No motion controller config lookup specified. Default configuration will be kept.");
		return nullptr;
	}

	FDrsMotionControllerConfigKey::FQuery query;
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
		DRS_LOG(LogDrsXrManager, Warning, "No motion controller config entry in '%s' matches device name '%s', runtime '%s' and interaction profile '%s'.",
			*lookup->GetName(), *query.DeviceName, *query.RuntimeType.ToString(), *query.InteractionProfile);
		return nullptr;
	}

	outIsMirrored = entry->Key.GetAuthoredHand() != hand;
	
	DRS_LOG(LogDrsXrManager, Log, "%s motion controller config '%s' for %s hand.",
		outIsMirrored ? TEXT("Mirrored") : TEXT("Selected"), *entry->Description, *Drs::EnumToString(hand));
	
	return &entry->Config;
}

void UDrsXrManagerComponent::ApplyMotionControllerConfig(EDrsHand hand)
{
	const FDrsXrHandComponents& handComponents = XrComponents.GetHand(hand);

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
		controllerTransform = palmRestTransform.Inverse() * mirroredPalmSocketOffset;
	}

	handComponents.HandMesh->SetControllerRelativeTransform(controllerTransform);
	handComponents.MotionInput->SetTriggerSensorMode(usedConfig.TriggerSensorMode);
	handComponents.MotionInput->SetThumbSensorMode(usedConfig.ThumbSensorMode);
	handComponents.MotionInput->SetButtonSensorMode(usedConfig.ButtonSensorMode);
}

const FDrsTrackedHandConfig* UDrsXrManagerComponent::FindTrackedHandConfig() const
{
	const UDrsTrackedHandConfigLookup* lookup = TrackedHandConfigLookup;
	if (!lookup)
	{
		DRS_LOG_ONCE(LogDrsXrManager, Warning, "No tracked-hand config lookup specified. Default config will be used.");
		return nullptr;
	}

	FDrsTrackedHandConfigKey::FQuery query;
	query.DeviceName = ControllerType.DeviceName.ToString();
	query.RuntimeType = UDrsXrPlatformLibrary::GetXrRuntimeType();

	const FDrsTrackedHandConfigEntry* entry = lookup->FindEntry(query);
	if (!entry)
	{
		DRS_LOG(LogDrsXrManager, Warning, "No tracked-hand config entry in '%s' matches device name '%s' and runtime '%s'.", *lookup->GetName(), *query.DeviceName, *query.RuntimeType.ToString());
		return nullptr;
	}

	DRS_LOG(LogDrsXrManager, Log, "Selected tracked hand config '%s'.", *entry->Description);
	return &entry->Config;
}

void UDrsXrManagerComponent::ApplyTrackedHandConfig()
{
	constexpr FDrsTrackedHandConfig defaultConfig;
	const FDrsTrackedHandConfig* config = FindTrackedHandConfig();
	const FDrsTrackedHandConfig& usedConfig = config ? *config : defaultConfig;
	
	XrComponents.Left.HandMesh->SetTrackedHandConfig(usedConfig);
	XrComponents.Right.HandMesh->SetTrackedHandConfig(usedConfig);
}

void UDrsXrManagerComponent::InitialiseUserIdleState()
{
	const bool isIdle = UDrsXrPlatformLibrary::IsXrMode() && !UDrsXrPlatformLibrary::HasXrFocus();
	SetUserIdleState(isIdle);
}

void UDrsXrManagerComponent::ResetUserIdleState()
{
	SetUserIdleState(false);
}

void UDrsXrManagerComponent::SetUserIdleState(bool isIdle)
{
	if (isIdle != bIsUserIdle)
	{
		bIsUserIdle = isIdle;
		ApplyUserIdleState();
		
		if (GetOwner()->HasAuthority())
		{
			MulticastSetUserIdleState(isIdle);
		}
		else if (bIsLocalXrManager && OwningPawn->IsLocallyControlled()) // Only local XR user needs an idle state.
		{
			ServerSetUserIdleState(isIdle);
			OnHeartbeatSent();
		}
	}
}

void UDrsXrManagerComponent::ReceiveUserIdleState(bool isIdle)
{
	if (HasBegunPlay())
	{
		SetUserIdleState(isIdle);
	}
	else
	{
		bIsUserIdle = isIdle;
		bIsUserIdleStatePending = true;
	}
}

void UDrsXrManagerComponent::ApplyUserIdleState()
{
	bIsUserIdleStatePending = false;
	
	DRS_LOG(LogDrsXrManager, Log, "User '%s' flagged as %s.", *Drs::Player::GetUserName(this), bIsUserIdle ? TEXT("idle") : TEXT("active"));

	// Hide hands while the user is idle.
	if (bIsConfigured)
	{
		XrComponents.Left.HandMesh->HideHand(bIsUserIdle, Drs::HandHideReason::Idle);
		XrComponents.Right.HandMesh->HideHand(bIsUserIdle, Drs::HandHideReason::Idle);
	}

	// Notify of idle state change.
	OnUserIdleChanged.Broadcast(bIsUserIdle);
}

void UDrsXrManagerComponent::ApplyPendingUserIdleState()
{
	if (bIsUserIdleStatePending)
	{
		ApplyUserIdleState();
	}
}

void UDrsXrManagerComponent::ServerSetUserIdleState_Implementation(bool isIdle)
{
	// Applied by OnHeartbeatReceived, which also keeps it whenever the heartbeat resumes.
	bIsUserReportedIdle = isIdle;
	OnHeartbeatReceived(); // This will update the idle state to the value stored in bIsUserReportedIdle.
}

void UDrsXrManagerComponent::MulticastSetUserIdleState_Implementation(bool isIdle)
{
	// The local user already has the latest idle state.
	if (!bIsLocalXrManager)
	{
		ReceiveUserIdleState(isIdle);
	}
}

void UDrsXrManagerComponent::OnRep_UserIdleState()
{
	// The local user already has the latest idle state.
	if (!bIsLocalXrManager)
	{
		if (HasBegunPlay())
		{
			// bIsUserIdle already set via replication, so call ApplyUserIdleState() directly.
			ApplyUserIdleState();
		}
		else
		{
			bIsUserIdleStatePending = true;
		}
	}
}

void UDrsXrManagerComponent::UpdateHeartbeat()
{
	const double now = GetWorld()->GetRealTimeSeconds();

	// A client sends a heartbeat to the server if it has sent nothing for some interval.
	// Not needed on listen servers or standalone.
	if (bIsLocalXrManager && CachedNetMode == NM_Client && OwningPawn->IsLocallyControlled())
	{
		if (now - LastHeartbeatSentTime >= HeartbeatInterval)
		{
			ServerHeartbeat();
			OnHeartbeatSent();
		}
	}
	
	// The server monitors heartbeats received from remote clients. If none have been received for some timeout interval
	// then the user is considered to be idle.
	else if (GetOwner()->HasAuthority() && Drs::XrGame::IsRemotePlayerPawn(OwningPawn))
	{
		if (!bIsUserIdle && (now - LastHeartbeatReceivedTime) > HeartbeatTimeout)
		{
			DRS_LOG(LogDrsXrManager, Log, "No heartbeat received for %.1fs. User '%s' flagged as idle.", HeartbeatTimeout, *Drs::Player::GetUserName(this));
			SetUserIdleState(true);
		}
	}
}

void UDrsXrManagerComponent::OnHeartbeatSent()
{
	LastHeartbeatSentTime = GetWorld()->GetRealTimeSeconds();
}

void UDrsXrManagerComponent::OnHeartbeatReceived()
{
	// Once any heartbeat is received from a client, its idle state reverts to its last reported value.
	if (GetOwner()->HasAuthority() && !Drs::XrGame::IsLocalPlayerPawn(OwningPawn))
	{
		LastHeartbeatReceivedTime = GetWorld()->GetRealTimeSeconds();
		SetUserIdleState(bIsUserReportedIdle);
	}
}

void UDrsXrManagerComponent::ServerHeartbeat_Implementation()
{
	OnHeartbeatReceived();
}

void UDrsXrManagerComponent::ReplicateHandHiddenState(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, bool hide, FName reason, float fadeTime)
{
	// Forward hand hide request to the server.
	if (OwningPawn->IsLocallyControlled())
	{
		ServerHideHand(hand, hide, reason, fadeTime);
		OnHeartbeatSent();
	}
	else
	{
		DRS_LOG(LogDrsXrManager, Warning, "Invalid call to ReplicateHandHiddenState for remote user '%s'.", *Drs::Player::GetUserName(this));
	}
}

void UDrsXrManagerComponent::ServerHideHand_Implementation(EDrsHand hand, bool hide, FName reason, float fadeTime)
{
	// This RPC counts as a heartbeat.
	OnHeartbeatReceived();
	
	// Update replicated state for late-joiners.
	if (hide)
	{
		GetHandReplicationData(hand).HiddenState.AddUnique(reason);
	}
	else
	{
		GetHandReplicationData(hand).HiddenState.Remove(reason);
	}

	// Forward hide hand request to remote clients.
	MulticastHideHand(hand, hide, reason, fadeTime);
}

void UDrsXrManagerComponent::MulticastHideHand_Implementation(EDrsHand hand, bool hide, FName reason, float fadeTime)
{
	// Pending replicated state must be applied before this RPC to ensure correct order.
	ApplyPendingHandReplicationData();

	// Apply the hand hide request.
	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		handMesh->HideHand(hide, reason, fadeTime);
	}
}

void UDrsXrManagerComponent::ReplicateHandTranslucency(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, const TOptional<bool>& translucent, FName reason)
{
	// Forward hand translucency request to the server.
	if (OwningPawn->IsLocallyControlled())
	{
		ServerSetHandTranslucency(hand, translucent, reason);
		OnHeartbeatSent();
	}
	else
	{
		DRS_LOG(LogDrsXrManager, Warning, "Invalid call to ReplicateHandTranslucency for remote user '%s'.", *Drs::Player::GetUserName(this));
	}
}

void UDrsXrManagerComponent::ServerSetHandTranslucency_Implementation(EDrsHand hand, const TOptional<bool>& translucent, FName reason)
{
	// This RPC counts as a heartbeat.
	OnHeartbeatReceived();

	// Update replicated state for late-joiners.
	TArray<FDrsHandTranslucencyEntry>& state = GetHandReplicationData(hand).TranslucencyState;
	const int32 index = state.IndexOfByPredicate([reason](const FDrsHandTranslucencyEntry& e) { return e.Reason == reason; });
	
	if (!translucent)
	{
		if (index != INDEX_NONE)
		{
			state.RemoveAt(index);
		}
	}
	else if (index != INDEX_NONE)
	{
		state[index].bTranslucent = *translucent;
	}
	else
	{
		FDrsHandTranslucencyEntry& newEntry = state.AddDefaulted_GetRef();
		newEntry.Reason = reason;
		newEntry.bTranslucent = *translucent;
	}

	// Forward hide hand request to remote clients.
	MulticastSetHandTranslucency(hand, translucent, reason);
}

void UDrsXrManagerComponent::MulticastSetHandTranslucency_Implementation(EDrsHand hand, const TOptional<bool>& translucent, FName reason)
{
	// Pending replicated state must be applied before this RPC to ensure correct order.
	ApplyPendingHandReplicationData();

	// Apply the hand translucency request.
	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		if (translucent)
		{
			handMesh->SetHandTranslucent(*translucent, reason);
		}
		else
		{
			handMesh->UnsetHandTranslucent(reason);
		}
	}
}

void UDrsXrManagerComponent::ReplicateHandColour(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, const TOptional<FLinearColor>& colour, FName reason, float duration)
{
	if (OwningPawn->IsLocallyControlled())
	{
		ServerSetHandColour(hand, colour, reason, duration);
		OnHeartbeatSent();
	}
	else
	{
		DRS_LOG(LogDrsXrManager, Warning, "Invalid call to ReplicateHandColour for remote user '%s'.", *Drs::Player::GetUserName(this));
	}
}

void UDrsXrManagerComponent::ServerSetHandColour_Implementation(EDrsHand hand, const TOptional<FLinearColor>& colour, FName reason, float duration)
{
	// This RPC counts as a heartbeat.
	OnHeartbeatReceived();

	// A changed entry keeps its place, as in the hand's vote system.
	TArray<FDrsHandColourEntry>& state = GetHandReplicationData(hand).ColourState;
	const int32 index = state.IndexOfByPredicate([reason](const FDrsHandColourEntry& e) { return e.Reason == reason; });
	if (!colour)
	{
		if (index != INDEX_NONE)
		{
			state.RemoveAt(index);
		}
	}
	else if (index != INDEX_NONE)
	{
		state[index].Colour = *colour;
	}
	else
	{
		FDrsHandColourEntry& newEntry = state.AddDefaulted_GetRef();
		newEntry.Reason = reason;
		newEntry.Colour = *colour;
	}

	MulticastSetHandColour(hand, colour, reason, duration);
}

void UDrsXrManagerComponent::MulticastSetHandColour_Implementation(EDrsHand hand, const TOptional<FLinearColor>& colour, FName reason, float duration)
{
	// Replicated requests must be applied in the same order.
	// Ensure any pending replicated state is applied before this RPC.
	ApplyPendingHandReplicationData();

	UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
	if (handMesh && !OwningPawn->IsLocallyControlled())
	{
		if (colour)
		{
			handMesh->SetHandColour(*colour, reason, duration);
		}
		else
		{
			handMesh->UnsetHandColour(reason, duration);
		}
	}
}

void UDrsXrManagerComponent::OnRep_HandReplicationData()
{
	// Defer application until BeginPlay or the first RPC is received.
	if (HasBegunPlay())
	{
		ApplyHandReplicationData();
	}
}

void UDrsXrManagerComponent::ApplyHandReplicationData()
{
	for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
	{
		FDrsHandReplicationData& data = GetHandReplicationData(hand);
		if (data.IsEmpty())
		{
			continue;
		}

		// As with the multicasts, the machine controlling the pawn already has its own hand states. Changes made
		// before this player joined show at once, without fades or colour transitions.
		UDrsHandMeshComponent* handMesh = GetHandMesh(hand);
		if (handMesh && OwningPawn && !OwningPawn->IsLocallyControlled())
		{
			DRS_LOG(LogDrsXrManager, Verbose, "Applying the replicated %s hand state of user '%s': %d hidden, %d translucency and %d colour entries.",
				*Drs::EnumToString(hand), *Drs::Player::GetUserName(this), data.HiddenState.Num(), data.TranslucencyState.Num(), data.ColourState.Num());

			for (const FName& reason : data.HiddenState)
			{
				handMesh->HideHand(true, reason, 0.0f);
			}

			for (const FDrsHandTranslucencyEntry& entry : data.TranslucencyState)
			{
				handMesh->SetHandTranslucent(entry.bTranslucent, entry.Reason);
			}

			for (const FDrsHandColourEntry& entry : data.ColourState)
			{
				handMesh->SetHandColour(entry.Colour, entry.Reason, 0.0f);
			}
		}

		// The initial state replicates only once, so there is nothing more to keep.
		data.Reset();
	}
}

void UDrsXrManagerComponent::ApplyPendingHandReplicationData()
{
	// Applies the hand replication data on a client, if any is waiting. Every multicast that changes a hand calls this
	// first, since it can arrive before that data has been applied: an RPC in the packet that brings the pawn runs before
	// the packet's OnReps, and changes keep arriving while a joining client waits for its world to begin play.
	if (!GetOwner()->HasAuthority())
	{
		ApplyHandReplicationData();
	}
}
