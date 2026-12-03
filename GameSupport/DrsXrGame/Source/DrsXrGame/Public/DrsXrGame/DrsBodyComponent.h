// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"
#include "DrsBase/DrsHand.h"

#include "DrsBodyComponent.generated.h"

class UDrsXrManagerComponent;


/** Which way the body is estimated to face, which is used to guess the positions of the user's shoulders. */
UENUM(BlueprintType)
enum class EDrsBodyDirection : uint8
{
	/** The way the head faces. Turning the head alone moves the shoulders. */
	HeadYaw,

	/** The way the head faces, but only once the head has turned past some dead zone. Remote pawns (for example) may
	 * need less sensitive behaviour. */
	HeadYawWithDeadZone,

	/** Towards the hands, so turning the head alone doesn't turn the body. The way the head faces unless both hands are
	 * tracked. */
	TowardsHands
};


/**
 * Component representing an estimate of the user's body: which way it faces and where its shoulders are. This estimate is
 * based on the transforms of the user's head (from the camera component) and the two hands (from their motion controllers).
 * It has no collision or visual representation of its own.
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsBodyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDrsBodyComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	/** Estimates a shoulder's location in world space. Returns false if tan estimate cannot be supplied. */
	bool EstimateShoulder(EDrsHand hand, FVector& outLocation);

	/** Enables debug drawing of one or more shoulders along with the body facing direction. */
	void SetDrawDebug(EDrsHandMask hands);

protected:
	/** Estimated position of the user's right shoulder relative to the camera. (The left shoulder is mirrored.) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Body", meta = (Units = "cm"))
	FVector ShoulderOffset = FVector(-8.0, 18.0, -20.0);

	/** Body direction estimation type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Body")
	EDrsBodyDirection BodyDirection = EDrsBodyDirection::HeadYaw;

	/** How far the head can turn before the body's estimated forward direction turns with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Body", meta = (Units = "deg", ClampMin = "0.0", EditCondition = "BodyDirection == EDrsBodyDirection::HeadYawWithDeadZone", EditConditionHides))
	float BodyDeadZone = 30.0f;

private:
	FVector GetUpDirection() const;
	FVector GetBodyForward(const FTransform& head, const FVector& up);

	// Handle to the owning pawn's XR manager, which holds the camera and hand meshes.
	TWeakObjectPtr<const UDrsXrManagerComponent> XrManager;

	// The body's direction while it is held by the dead zone.
	FVector DeadZoneForward = FVector::ZeroVector;

	EDrsHandMask DebugHands = EDrsHandMask::None;
};
