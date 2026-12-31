// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"

#include "DrsFaceLocalUserComponent.generated.h"

class UDrsXrManagerComponent;

/**
 * A component that automatically turns itself and its children to face the local user's camera (within allowed limits).
 * - By default, rotates around the Z axis (yaw) to point the X axis at the local camera.
 * - 'Pitch Factor' optionally tilts it around the Y axis.
 * - For stability, rotation around the X axis (roll) is not supported.
 * - Cosmetic only. Cannot apply on dedicated server (where there is no local user) and cannot be replicated to other
 *   clients (which have a different local user).
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsFaceLocalUserComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsFaceLocalUserComponent();

	// ## Engine overrides ##
	virtual void BeginPlay() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	//------------------------------
	// Accessors
	//------------------------------
	
	UFUNCTION(BlueprintSetter)
	void SetRotationEnabled(bool enabled);

	UFUNCTION(BlueprintSetter)
	void SetYawFactor(float yawFactor);

	UFUNCTION(BlueprintSetter)
	void SetMinYawAngle(float minYawAngle);

	UFUNCTION(BlueprintSetter)
	void SetMaxYawAngle(float maxYawAngle);

	UFUNCTION(BlueprintSetter)
	void SetPitchFactor(float pitchFactor);

	UFUNCTION(BlueprintSetter)
	void SetMinPitchAngle(float minPitchAngle);

	UFUNCTION(BlueprintSetter)
	void SetMaxPitchAngle(float maxPitchAngle);
	
	UFUNCTION(BlueprintCallable, Category = "DRS|Face User")
	void ResetRotation();

protected:
	//------------------------------
	// Properties
	//------------------------------
	
	// Specified whether the turning is enabled. While disabled, it keeps its current rotation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetRotationEnabled, Category = "DRS|Face User")
	bool bRotationEnabled = true;

	// Specifies whether the turning should be performed in world space or in the local space of this component's parent.
	// Use the latter if this component is attached to a movable object or part.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Face User")
	bool bLocalSpaceRotation = false;

	// Specifies whether turning is allowed while owned by the local user's pawn.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Face User")
	bool bAllowLocalPawnOwner = false;

	// How far this component turns towards the user about the up (Z) axis, from 0 (not at all) to 1 (fully).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetYawFactor, Category = "DRS|Face User", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float YawFactor = 1.0f;

	// The lower yaw limit (in degrees), relative to its initial rotation.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetMinYawAngle, Category = "DRS|Face User", meta = (Units = degrees, ClampMin = "-180.0", ClampMax = "0.0"))
	float MinYawAngle = -180.0f;

	// The upper yaw limit (in degrees), relative to its initial rotation.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetMaxYawAngle, Category = "DRS|Face User", meta = (Units = degrees, ClampMin = "0.0", ClampMax = "180.0"))
	float MaxYawAngle = 180.0f;

	// How far this component tilts towards the user about the right (Y) axis, from 0 (not at all) to 1 (fully).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetPitchFactor, Category = "DRS|Face User", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PitchFactor = 0.0f;

	// The lower pitch limit (in degrees), relative to its initial rotation.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetMinPitchAngle, Category = "DRS|Face User", meta = (Units = degrees, ClampMin = "-90.0", ClampMax = "0.0"))
	float MinPitchAngle = -90.0f;

	// The upper pitch limit (in degrees), relative to its initial rotation.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetMaxPitchAngle, Category = "DRS|Face User", meta = (Units = degrees, ClampMin = "0.0", ClampMax = "90.0"))
	float MaxPitchAngle = 90.0f;

private:
	bool GetLocalUserLocation(FVector& location);
	FVector ApplyLimits(const FVector& direction) const;

	TWeakObjectPtr<UDrsXrManagerComponent> LocalXrManager;

	// Cache of initial rotation when play began, in world space or local space depending on bLocalSpaceRotation.
	FQuat InitialRotation = FQuat::Identity;
};
