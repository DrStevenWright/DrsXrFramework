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
 * It gets its hand mesh and the body estimate from the XR manager on its owner, by its hand. It should be attached to that
 * hand mesh and supplied with an appropriate AimPoseConfig object.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsAimPoseComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsAimPoseComponent();
	
	virtual void BeginPlay() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	/** Assigns this aim to a specific hand during setup (e.g. owning pawn's constructor). The hand can't change once play has begun. */
	void SetHand(EDrsHand hand);

	UFUNCTION(BlueprintCallable, Category = "DRS|Aim")
	EDrsHand GetHand() const { return Hand; }

	/** Toggles debug drawing of this aim's transform, and the directions it blends. */
	void SetDrawDebug(bool isDrawn) { bDrawDebug = isDrawn; }
	
protected:
	/** The hand whose hand mesh this aims from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim")
	EDrsHand Hand = EDrsHand::Left;

	/** Current config describing the aim behaviour of this component. If null, the config's class defaults will be used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Aim")
	TObjectPtr<UDrsAimPoseConfig> Config;

private:
	const UDrsAimPoseConfig* GetConfig() const;
	void UpdateAim(float deltaTime);
	FVector FilterDirection(const FVector& direction, float deltaTime);
	void UpdateDebugDraw(const FVector& origin, const FVector& shoulder, const FVector& shoulderRay, const FVector& handForward) const;

	// Handle to the owner's XR manager.
	TWeakObjectPtr<const UDrsXrManagerComponent> XrManager;

	// The smoothed aim direction and its speed, relative to the tracking origin.
	FVector FilteredDirection = FVector::ZeroVector;
	FVector FilteredDirectionSpeed = FVector::ZeroVector;
	bool bHasFilteredDirection = false;
	bool bDrawDebug = false;
};
