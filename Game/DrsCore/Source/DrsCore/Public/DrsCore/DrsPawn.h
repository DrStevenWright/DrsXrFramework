// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "DrsXrGame/XrComponents/DrsXrComponentsInterface.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"
#include "GameFramework/Pawn.h"

#include "DrsPawn.generated.h"

class UCameraComponent;
class UDrsAimPoseComponent;
class UDrsHandMeshComponent;
class UDrsInputMappingContext;
class UDrsEnhancedInputComponent;
class UDrsMotionControllerInputComponent;
class UDrsPlaceholderLaserComponent;
class UDrsBodyComponent;
class UDrsXrManagerComponent;
class UDrsXrMotionControllerComponent;
class UInputComponent;

/** Base class for XR pawns. */
UCLASS()
class DRSCORE_API ADrsPawn : public APawn, public IDrsXrComponentsInterface
{
	GENERATED_BODY()

public:
	ADrsPawn();

protected:
	// ## Engine overrides ##
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type endPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* playerInputComponent) override;
	virtual void UnPossessed() override;
	
	// ## IDrsXrComponentsInterface ##
	virtual FDrsXrComponents GetXrComponents_Implementation() const override;

	//------------------------------------------------------------------------------------------------------------------
	// XR components
	//------------------------------------------------------------------------------------------------------------------
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsXrManagerComponent> XrManager;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> TrackingOrigin;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsBodyComponent> Body;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UCameraComponent> Camera;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsXrMotionControllerComponent> LeftController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsXrMotionControllerComponent> RightController;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsHandMeshComponent> LeftHand;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsHandMeshComponent> RightHand;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> LeftPalm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> RightPalm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> LeftWrist;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> RightWrist;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> LeftFingertip;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<USceneComponent> RightFingertip;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsAimPoseComponent> LeftPointerAim;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsAimPoseComponent> RightPointerAim;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsPlaceholderLaserComponent> LeftPointerLaser;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsPlaceholderLaserComponent> RightPointerLaser;

	//------------------------------------------------------------------------------------------------------------------
	// Locomotion components
	//------------------------------------------------------------------------------------------------------------------
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsAimPoseComponent> LeftTeleportAim;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsAimPoseComponent> RightTeleportAim;

	//------------------------------------------------------------------------------------------------------------------
	// Input components
	//------------------------------------------------------------------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsMotionControllerInputComponent> LeftMotionInput;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<UDrsMotionControllerInputComponent> RightMotionInput;

	//------------------------------------------------------------------------------------------------------------------
	// Properties
	//------------------------------------------------------------------------------------------------------------------
	// TO DO: the pawn class should hold no properties - it should reduce to a collection of components.
	
	/**
	 * Maps each platform's physical motion controller inputs to the input actions that the motion input components forward
	 * as device-agnostic keys.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<const UDrsInputMappingContext> MotionControllerContext;

	/**
	 * The general (always active) controls.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DRS|Pawn")
	TObjectPtr<const UDrsInputMappingContext> GeneralControlsContext;

private:
	void AddInputContexts();
	void RemoveInputContexts();
	void BindGeneralControls(UDrsEnhancedInputComponent* input);
	void HandleLaserHold(EDrsHand hand, bool isHeld);
	void HandleLaserToggle(EDrsHand hand);
	void HandleQuit();
	
	void UpdateAimDebug();
	void HandleAimDebugChanged(EDrsHandMask hands);
	
	UFUNCTION()
	void HandleControllerModeChanged(EDrsHand hand, EDrsXrControllerMode mode);
	
	UDrsPlaceholderLaserComponent* GetPointerLaser(EDrsHand hand) const;
	
	bool bMotionControllerContextAdded = false;
	bool bGeneralControlsContextAdded = false;
};
