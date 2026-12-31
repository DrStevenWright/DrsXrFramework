// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"
#include "DrsBase/DrsHand.h"
#include "DrsBase/Patterns/DrsBadge.h"
#include "DrsXrGame/Config/DrsTrackedHandConfig.h"
#include "DrsXrGame/Hand/DrsHandReplicationData.h"
#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "DrsXrGame/XrComponents/DrsXrComponentsInterface.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"

#include "DrsXrManagerComponent.generated.h"

class AController;
class APawn;
class UCameraComponent;
class UDrsAimPoseComponent;
class UDrsBodyComponent;
class UDrsHandMeshComponent;
class UDrsMotionControllerInputComponent;
class UDrsXrMotionControllerComponent;
class UDrsMotionControllerConfigLookup;
class UDrsTrackedHandConfigLookup;
struct FDrsMotionControllerConfig;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDrsXrControllerModeChanged, EDrsHand, hand, EDrsXrControllerMode, mode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDrsXrUserIdleChanged, bool, isIdle);

/**
 * This component manages and provides access to the various pawn components required for representing the user in XR.
 * The components are supplied by the pawn via IDrsXrComponentsInterface.
 *
 * The manager's chief functionalities include:
 * - Data-driven configuration for specific HMD, controller and runtime types.
 * - Handling controller type changes.
 * - Handling controller mode changes (e.g. hand-tracking).
 * - Detecting, handling and replicating the user's idle state
 * - Relaying XR components' replicated data.
 *
 * Replicated state:
 * - User idle state
 * - Hand mesh hidden states
 * - Hand mesh translucency states
 * - Hand mesh colour states.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsXrManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDrsXrManagerComponent();

	// ## Engine overrides ##
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& outLifetimeProps) const override;
	
	//------------------------------------------------------------------------------------------------------------------
	// Components
	//------------------------------------------------------------------------------------------------------------------
	
	// Finds the XR manager from a given component's owner.
	static UDrsXrManagerComponent* FindXrManager(const UActorComponent* component);
	
	UFUNCTION(BlueprintPure, Category = "DRS|XR Game", meta = (WorldContext = "worldContext"))
	static UDrsXrManagerComponent* GetLocalXrManager(const UObject* worldContext);

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetTrackingOrigin() const { return XrComponents.TrackingOrigin; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UCameraComponent* GetCamera() const { return XrComponents.Camera; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsBodyComponent* GetBody() const { return XrComponents.Body; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsXrMotionControllerComponent* GetMotionController(EDrsHand hand) const { return XrComponents.GetHand(hand).MotionController; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsHandMeshComponent* GetHandMesh(EDrsHand hand) const { return XrComponents.GetHand(hand).HandMesh; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsAimPoseComponent* GetPointerAim(EDrsHand hand) const { return XrComponents.GetHand(hand).PointerAim; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetPalm(EDrsHand hand) const { return XrComponents.GetHand(hand).Palm; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetWrist(EDrsHand hand) const { return XrComponents.GetHand(hand).Wrist; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetFingertip(EDrsHand hand) const { return XrComponents.GetHand(hand).Fingertip; }

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsMotionControllerInputComponent* GetMotionInput(EDrsHand hand) const { return XrComponents.GetHand(hand).MotionInput; }

	//------------------------------------------------------------------------------------------------------------------
	// Accessors
	//------------------------------------------------------------------------------------------------------------------

	// Returns whether a specific hand is driven by physical motion controller or hand-tracking.
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	EDrsXrControllerMode GetControllerMode(EDrsHand hand) const { return ControllerModes[static_cast<int32>(hand)]; }

	// Returns whether a specific hand is driven by hand-tracking.
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	bool IsHandTracking(EDrsHand hand) const { return GetControllerMode(hand) == EDrsXrControllerMode::TrackedHand; }

	// Returns whether either hand is driven by hand-tracking.
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	bool IsAnyHandTracking() const { return IsHandTracking(EDrsHand::Left) || IsHandTracking(EDrsHand::Right); }
	
	// Returns whether this pawn's user is currently idle (e.g. HMD removed, system menu open, headset asleep).
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	bool IsUserIdle() const { return bIsUserIdle; }

	// Returns a specific hand joint transform in world space.
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	FTransform GetHandJointTransform(EDrsHand hand, EDrsHandJoint joint) const;

	// Returns a specific hand joint transform relative to its parent joint.
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	FTransform GetLocalHandJointTransform(EDrsHand hand, EDrsHandJoint joint) const;

	//------------------------------------------------------------------------------------------------------------------
	// Events
	//------------------------------------------------------------------------------------------------------------------
	
	// Broadcast when a hand's controller mode is first known, and when it subsequently changes.
	// When binding to this event, be sure to query the current state via GetControllerMode.
	UPROPERTY(BlueprintAssignable, Category = "DRS|XR Game")
	FDrsXrControllerModeChanged OnControllerModeChanged;

	// Broadcast on every client when this user's idle state changes.
	// When binding to this event, be sure to query the current state via IsUserIdle.
	UPROPERTY(BlueprintAssignable, Category = "DRS|XR Game")
	FDrsXrUserIdleChanged OnUserIdleChanged;

	//------------------------------------------------------------------------------------------------------------------
	// Replication
	//------------------------------------------------------------------------------------------------------------------

	// Replication of hand mesh operations from local to remote clients. An unset TOptional value clears the state.
	void ReplicateHandHiddenState(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, bool hide, FName reason, float fadeTime);
	void ReplicateHandTranslucency(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, const TOptional<bool>& translucent, FName reason);
	void ReplicateHandColour(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, const TOptional<FLinearColor>& colour, FName reason, float duration);

protected:
	//------------------------------------------------------------------------------------------------------------------
	// Properties
	//------------------------------------------------------------------------------------------------------------------
	
	// Custom configuration details for each device's physical controllers.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	TObjectPtr<UDrsMotionControllerConfigLookup> MotionControllerConfigLookup;

	// Custom configuration details for each device's hand-tracking behaviour.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game")
	TObjectPtr<UDrsTrackedHandConfigLookup> TrackedHandConfigLookup;

	// Network heartbeat interval, so that the server knows this user is still active. This handles the case where a user's
	// headset is asleep and the paused application is unable to notify the server of its state. (Other RPCs sent to the
	// server will also act as heartbeats and reset the interval.)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (ClampMin = "0.1", Units = "s"))
	float HeartbeatInterval = 1.0f;

	// Length of time between received network heartbeats after which the server considers a user to be idle.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|XR Game", meta = (ClampMin = "0.5", Units = "s"))
	float HeartbeatTimeout = 5.0f;

private:
	//------------------------------------------------------------------------------------------------------------------
	// Internal
	//------------------------------------------------------------------------------------------------------------------
	void ConfigureHandComponents(EDrsHand hand, const FDrsXrHandComponents& components);
	void ConfigureLocalXrManager(bool isLocalPawn);
	UFUNCTION()
	void HandlePawnControllerChanged(APawn* pawn, AController* oldController, AController* newController);
	
	//--------------------------
	// Controller
	//--------------------------
	void HandleControllerTypeChanged(const FDrsXrControllerType& controllerType);
	void InitialiseControllerType();
	void ResetControllerType();
	void SetControllerMode(EDrsHand hand, EDrsXrControllerMode mode);
	
	const FDrsMotionControllerConfig* FindMotionControllerConfig(EDrsHand hand, bool& outIsMirrored) const;
	void ApplyMotionControllerConfig(EDrsHand hand);
	
	const FDrsTrackedHandConfig* FindTrackedHandConfig() const;
	void ApplyTrackedHandConfig();
	
	//--------------------------
	// Idle mode
	//--------------------------
	void InitialiseUserIdleState();
	void ResetUserIdleState();
	void SetUserIdleState(bool isIdle);
	void ReceiveUserIdleState(bool isIdle);
	void ApplyUserIdleState();
	void ApplyPendingUserIdleState();
	
	UFUNCTION(Server, Reliable)
	void ServerSetUserIdleState(bool isIdle);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetUserIdleState(bool isIdle);

	UFUNCTION()
	void OnRep_UserIdleState();
	
	//--------------------------
	// Heartbeat
	//--------------------------
	void UpdateHeartbeat();
	void OnHeartbeatSent();
	void OnHeartbeatReceived();
	
	UFUNCTION(Server, Unreliable)
	void ServerHeartbeat();
	
	//--------------------------
	// Hands
	//--------------------------
	UFUNCTION(Server, Reliable)
	void ServerHideHand(EDrsHand hand, bool hide, FName reason, float fadeTime);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastHideHand(EDrsHand hand, bool hide, FName reason, float fadeTime);

	UFUNCTION(Server, Reliable)
	void ServerSetHandTranslucency(EDrsHand hand, const TOptional<bool>& translucent, FName reason);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetHandTranslucency(EDrsHand hand, const TOptional<bool>& translucent, FName reason);

	UFUNCTION(Server, Reliable)
	void ServerSetHandColour(EDrsHand hand, const TOptional<FLinearColor>& colour, FName reason, float duration);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetHandColour(EDrsHand hand, const TOptional<FLinearColor>& colour, FName reason, float duration);
	
	UFUNCTION()
	void OnRep_HandReplicationData();
	
	void ApplyHandReplicationData();
	void ApplyPendingHandReplicationData();
	FDrsHandReplicationData& GetHandReplicationData(EDrsHand hand) { return HandReplicationData[static_cast<int32>(hand)]; }
	
	// Cached handle to local user's XR manager for fast access.
	static UDrsXrManagerComponent* LocalXrManager;
	
	// Cached handle to the pawn owning this component.
	UPROPERTY(Transient)
	TObjectPtr<APawn> OwningPawn = nullptr;
	
	// Cached handles to the XR-related pawn components that this component manages.
	UPROPERTY(Transient)
	FDrsXrComponents XrComponents;
	
	// Flags
	bool bIsConfigured = false;
	bool bIsLocalXrManager = false; // Does this component belong to the local XR user's pawn?
	
	// Controller state
	FDrsXrControllerType ControllerType;
	EDrsXrControllerMode ControllerModes[2] = { EDrsXrControllerMode::Unknown, EDrsXrControllerMode::Unknown };
	
	// Idle state
	UPROPERTY(ReplicatedUsing = OnRep_UserIdleState)
	bool bIsUserIdle = false;
	bool bIsUserIdleStatePending = false;
	bool bIsUserReportedIdle = false; // Idle state as received by the server, excludes idle state due to heartbeat timeout.
	double LastHeartbeatSentTime = 0.0;
	double LastHeartbeatReceivedTime = 0.0;
	
	// Hand data (hide state, translucency, colour) for replication to late-joining clients.
	UPROPERTY(ReplicatedUsing = OnRep_HandReplicationData)
	FDrsHandReplicationData HandReplicationData[2];
	
	// Cached state
	ENetMode CachedNetMode = NM_Standalone;
	FTransform PawnHandMeshOffsets[2]; // Default hand mesh transforms relative to the motion controller.
};
