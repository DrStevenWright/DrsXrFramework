// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"
#include "DrsBase/DrsHand.h"

#include "DrsAimPoseComponent.generated.h"

class UDrsAimPoseConfig;
class UDrsXrManagerComponent;

/**
 * A component defining the source and forward direction of an aimable ray (e.g. laser pointer, teleport beam).
 * Aim behaviour is procedural and therefore works consistently across different controller types and for tracked hands.
 * The aim origin is defined by the hand mesh's aim socket, as named by its joint lookup, and the aim direction is a blend
 * of the socket's forward axis and the shoulder-to-socket direction.
 * Prerequisite: DRS Aim Pose components should be attached (directly or indirectly) to an appropriate DRS Hand Mesh component,
 * in a pawn class that also contains a DRS XR Manager component.
 * Prerequisite: DRS Aim Pose components should be supplied with an appropriate AimPoseConfig object.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsAimPoseComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsAimPoseComponent();
	
	// ## Engine overrides ##
	virtual void BeginPlay() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;
	
	//---------------------------------
	// Accessors
	//---------------------------------
	
	UFUNCTION(BlueprintCallable, Category = "DRS|Aim")
	EDrsHand GetHand() const { return Hand; }
	void SetHand(EDrsHand hand); // Configuration only.
	
	void SetDrawDebug(bool isDrawn) { bDrawDebug = isDrawn; }

protected:
	//---------------------------------
	// Properties
	//---------------------------------
	
	// The hand being aimed from.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim")
	EDrsHand Hand = EDrsHand::Left;

	// Current config describing the aim behaviour of this component. (If null, the config's class defaults will be used.)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim")
	TObjectPtr<UDrsAimPoseConfig> Config;

private:
	//---------------------------------
	// Internal
	//---------------------------------
	
	const UDrsAimPoseConfig* GetConfig() const;
	void UpdateAim(float deltaTime);
	FVector FilterDirection(const FVector& direction, float deltaTime);
	void UpdateDebugDraw(const FVector& origin, const FVector& shoulder, const FVector& shoulderRay, const FVector& handForward) const;

	// Handle to the owner's XR manager.
	TWeakObjectPtr<const UDrsXrManagerComponent> XrManager;

	// The smoothed aim direction and its speed, relative to the tracking origin. Unset until the filter has a sample.
	TOptional<FVector> FilteredDirection;
	FVector FilteredDirectionSpeed = FVector::ZeroVector;
	bool bDrawDebug = false;
};
