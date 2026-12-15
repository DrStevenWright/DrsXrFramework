// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"
#include "DrsBase/DrsHand.h"
#include "DrsBase/Patterns/DrsBadge.h"
#include "DrsXrGame/Config/DrsTrackedHandConfig.h"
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
 * The manager's chief functionalities include:
 * - Data-driven configuration for specific HMD, controller and runtime types.
 * - Handling controller type changes.
 * - Handling controller mode changes (e.g. hand-tracking).
 * - Detecting and handling the user going idle.
 * - Relaying replication requests via RPC.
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
	
	//------------------------------------------------------------------------------------------------------------------
	// Components
	//------------------------------------------------------------------------------------------------------------------
	
	/** Finds the XR manager from a given component's owner. */
	static UDrsXrManagerComponent* FindXrManager(const UActorComponent* component);
	
	UFUNCTION(BlueprintPure, Category = "DRS|XR Game", meta = (WorldContext = "worldContext"))
	static UDrsXrManagerComponent* GetLocalXrManager(const UObject* worldContext);

	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetTrackingOrigin() const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UCameraComponent* GetCamera() const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsBodyComponent* GetBody() const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsXrMotionControllerComponent* GetMotionController(EDrsHand hand) const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsHandMeshComponent* GetHandMesh(EDrsHand hand) const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsAimPoseComponent* GetPointerAim(EDrsHand hand) const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetPalm(EDrsHand hand) const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetWrist(EDrsHand hand) const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	USceneComponent* GetFingertip(EDrsHand hand) const;
	
	UFUNCTION(BlueprintCallable, Category = "DRS|XR Game")
	UDrsMotionControllerInputComponent* GetMotionInput(EDrsHand hand) const;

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
	
	// Returns whether the local user is currently idle (e.g. HMD removed, system menu open...)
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
	// When binding in Blueprint, be sure to query the current state via GetControllerMode.
	UPROPERTY(BlueprintAssignable, Category = "DRS|XR Game")
	FDrsXrControllerModeChanged OnControllerModeChanged;

	// Broadcast when the user becomes idle, and when they wake again.
	// When binding in Blueprint, be sure to query the current state via IsUserIdle.
	UPROPERTY(BlueprintAssignable, Category = "DRS|XR Game")
	FDrsXrUserIdleChanged OnUserIdleChanged;

	//------------------------------------------------------------------------------------------------------------------
	// Replication
	//------------------------------------------------------------------------------------------------------------------

	// Replication of hand mesh operations from local to remote clients.
	void ReplicateHideHand(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, bool hide, FName reason, float fadeTime);
	void ReplicateSetHandTranslucent(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, bool translucent, FName reason);
	void ReplicateSetHandColour(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, const FLinearColor& colour, FName reason, float duration);
	void ReplicateUnsetHandColour(Drs::TBadge<UDrsHandMeshComponent>, EDrsHand hand, FName reason, float duration);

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

private:
	//------------------------------------------------------------------------------------------------------------------
	// Internal
	//------------------------------------------------------------------------------------------------------------------
	void ConfigureHandComponents(EDrsHand hand, const FDrsXrHandComponents& components);
	void ConfigureLocalXrManager(bool isLocalPawn);
	
	UFUNCTION()
	void HandlePawnControllerChanged(APawn* pawn, AController* oldController, AController* newController);
	void HandleControllerTypeChanged(const FDrsXrControllerType& controllerType);
	
	void ApplyMotionControllerConfig(EDrsHand hand);
	void ApplyTrackedHandConfig();
	const FDrsMotionControllerConfig* FindMotionControllerConfig(EDrsHand hand, bool& outIsMirrored) const;
	const FDrsTrackedHandConfig* FindTrackedHandConfig() const;
	
	void SetControllerMode(EDrsHand hand, EDrsXrControllerMode mode);
	void UpdateControllerType();
	void ResetControllerType();
	
	void SetUserIdleState(bool isIdle);
	void UpdateUserIdleState();
	void ResetUserIdleState();
	
	UFUNCTION(Server, Reliable)
	void ServerHideHand(EDrsHand hand, bool hide, FName reason, float fadeTime);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastHideHand(EDrsHand hand, bool hide, FName reason, float fadeTime);

	UFUNCTION(Server, Reliable)
	void ServerSetHandTranslucent(EDrsHand hand, bool translucent, FName reason);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetHandTranslucent(EDrsHand hand, bool translucent, FName reason);

	UFUNCTION(Server, Reliable)
	void ServerSetHandColour(EDrsHand hand, FLinearColor colour, FName reason, float duration);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSetHandColour(EDrsHand hand, FLinearColor colour, FName reason, float duration);

	UFUNCTION(Server, Reliable)
	void ServerUnsetHandColour(EDrsHand hand, FName reason, float duration);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastUnsetHandColour(EDrsHand hand, FName reason, float duration);

	// Cached handle to local user's XR manager for fast access.
	static UDrsXrManagerComponent* LocalXrManager;
	
	UPROPERTY(Transient)
	FDrsXrComponents Components;

	UPROPERTY(Transient)
	TObjectPtr<APawn> OwningPawn = nullptr;
	
	// The hand transforms relative to a physical controller that the pawn set, used when a config doesn't override them.
	FTransform PawnHandMeshOffsets[2];

	ENetMode CachedNetMode = NM_Standalone;
	
	FDrsXrControllerType ControllerType;
	EDrsXrControllerMode ControllerModes[2] = { EDrsXrControllerMode::Unknown, EDrsXrControllerMode::Unknown };
	bool bIsConfigured = false;
	bool bIsLocalPlayerComponent = false;
	bool bIsUserIdle = false;
};
