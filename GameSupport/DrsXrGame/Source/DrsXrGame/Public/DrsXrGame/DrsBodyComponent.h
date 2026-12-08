// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Components/SceneComponent.h"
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
 * Component representing an estimate of the user's body: which way it faces and where the shoulders are. This estimate
 * is based on the transforms of the user's head (from the camera component) and the two hands (from their motion controllers).
 * 
 * On each tick, the component positions itself midway between the shoulders, and orients itself to face the body's
 * direction. The body has no visual representation of its own, but could be used to drive the animation of an avatar.
 * 
 * Requirement: The body component should be attached to the camera's parent (i.e. the pawn's tracking origin).
 */
UCLASS(ClassGroup = (DRS), meta = (BlueprintSpawnableComponent))
class DRSXRGAME_API UDrsBodyComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UDrsBodyComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction) override;

	/** Returns a shoulder's estimated location in world space (false if an estimate is not available). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Body")
	bool GetShoulderLocation(EDrsHand hand, FVector& outLocation) const;

	/** Enables debug drawing of one or more shoulders along with the body facing direction. */
	void SetDrawDebug(EDrsHandMask hands) { DebugHands = hands; }

protected:
	/**
	 * Estimated position of the user's right shoulder relative to the camera.
	 * The left shoulder is mirrored, and the body component sits midway between them.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Body", meta = (Units = "cm"))
	FVector ShoulderOffset = FVector(-8.0, 18.0, -20.0);

	/** Body direction estimation type. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Body")
	EDrsBodyDirection BodyDirection = EDrsBodyDirection::HeadYaw;

	/** How far the head can turn before the body's estimated forward direction turns with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DRS|Body", meta = (Units = "deg", ClampMin = "0.0", EditCondition = "BodyDirection == EDrsBodyDirection::HeadYawWithDeadZone", EditConditionHides))
	float BodyDeadZone = 30.0f;

private:
	void UpdateEstimate();
	void UpdateDebug() const;
	FVector GetUpDirection() const;
	FVector GetBodyForward(const FTransform& head, const FVector& up);

	// Handle to the owning pawn's XR manager, which holds the camera and hand meshes.
	TWeakObjectPtr<const UDrsXrManagerComponent> XrManager;

	// The body's direction while it is held by the dead zone, relative to the tracking origin.
	FVector DeadZoneForward = FVector::ZeroVector;
	EDrsHandMask DebugHands = EDrsHandMask::None;
	bool bHasEstimate = false;
};
