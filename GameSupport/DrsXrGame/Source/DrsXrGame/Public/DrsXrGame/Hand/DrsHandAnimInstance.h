// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "DrsXrGame/Hand/DrsTrackedHandPose.h"

#include "DrsHandAnimInstance.generated.h"

class UAnimSequence;
class UDrsHandMeshComponent;
class UDrsMotionControllerInputComponent;


/** What a hand's index finger is doing on the controller's trigger. */
UENUM(BlueprintType)
enum class EDrsIndexFingerState : uint8
{
	/** Resting on the trigger. */
	Resting,
	
	/** Curled round the trigger, pulling it. */
	Curled,
	
	/** Lifted off the trigger and pointing. */
	Pointing,
};


namespace Drs::Hand
{
	/**
	 * Proxy object passed around during animation tree update in lieu of a UAnimInstance. This custom proxy either:
	 * - Writes a tracked hand pose on the animation worker thread.
	 * - Exposes controller state and leaves posing to the anim graph.
	 */
	struct FHandAnimInstanceProxy : public FAnimInstanceProxy
	{
		using FAnimInstanceProxy::FAnimInstanceProxy;

	protected:
		virtual void Initialize(UAnimInstance* animInstance) override;
		virtual void PreUpdate(UAnimInstance* animInstance, float deltaSeconds) override;
		virtual bool Evaluate(FPoseContext& output) override;

	private:
		// The hand mesh being posed, if it is one. It owns the anim instance, so it outlives this.
		const UDrsHandMeshComponent* HandMesh = nullptr;

		// Whether the hand should be posed from tracked hand data or from exposed controller data.
		bool bIsHandTracking = false;

		// A copy of the tracked hand pose, taken on the game thread.
		bool bHasTrackedPose = false;
		TrackedHand::FPose TrackedPose;
	};
}


/**
 * Poses a DRS hand mesh. For a tracked hand, it writes the pose derived from the OpenXR joints. For a controller,
 * it turns the controller's inputs into a description of what the hand is doing. An Anim Blueprint based on this class
 * then chooses and blends the poses from the properties below, along with any fixed pose, otherwise a rest pose is shown.
 */
UCLASS(Blueprintable, Transient)
class DRSXRGAME_API UDrsHandAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeBeginPlay() override;
	virtual void NativeUpdateAnimation(float deltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* proxy) override;

	/** Whether the hand is tracked, in which case this class poses it and the anim graph isn't used. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "DRS|Hand")
	bool bIsHandTracking = false;

	/** Whether the thumb is raised: off the thumbstick and the face buttons, and not pressing the menu button. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "DRS|Hand")
	bool bIsThumbRaised = false;

	/** What the index finger is doing on the trigger. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "DRS|Hand")
	EDrsIndexFingerState IndexFingerState = EDrsIndexFingerState::Resting;
	
	/** How far the trigger is pulled before the index finger counts as curled. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float IndexCurledThreshold = 0.2f;

	/** How far the middle, ring and little fingers curl round the grip, from 0 (open) to 1 (closed). */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "DRS|Hand")
	float GripCurl = 0.0f;
	
	/** Without a trusted trigger sensor, how far the grip is squeezed, with the trigger released, before the index finger counts as pointing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GripCurledThreshold = 0.5f;

	/** The hand mesh's fixed pose, kept while it blends out after the hand mesh clears it. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "DRS|Hand")
	TObjectPtr<UAnimSequence> FixedPose;

	/** How much of the fixed pose shows, blending in and out over 'Fixed Pose Blend Time'. */
	UPROPERTY(BlueprintReadOnly, Transient, Category = "DRS|Hand")
	float FixedPoseAlpha = 0.0f;
	
	/** How long the fixed pose takes to blend in or out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DRS|Hand", meta = (ClampMin = "0.0", Units = "s"))
	float FixedPoseBlendTime = 0.1f;

private:
	// Turns the controller's inputs into the hand's state, and reads the fixed pose, for the anim graph, on the game thread.
	void UpdateControllerState(float deltaSeconds);

	// The hand mesh being posed, if it is one. It owns this anim instance, so it outlives it.
	const UDrsHandMeshComponent* HandMesh = nullptr;

	// The hand's motion input, from the XR manager on the owner.
	TWeakObjectPtr<const UDrsMotionControllerInputComponent> MotionInput;
};
