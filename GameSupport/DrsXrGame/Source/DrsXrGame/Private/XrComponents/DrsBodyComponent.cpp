// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsBodyComponent.h"

#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "DrsXrGame/XrComponents/DrsXrMotionControllerComponent.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsBodyComponent)

UDrsBodyComponent::UDrsBodyComponent()
{
	// Tick is used to update the position of the body and shoulders.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UDrsBodyComponent::BeginPlay()
{
	Super::BeginPlay();

	XrManager = UDrsXrManagerComponent::FindXrManager(this);
}

void UDrsBodyComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	UpdateEstimate();
	
	if (DebugHands != EDrsHandMask::None)
	{
		UpdateDebug();
	}
}

bool UDrsBodyComponent::GetShoulderLocation(EDrsHand hand, FVector& outLocation) const
{
	if (bHasEstimate)
	{
		const float side = (hand == EDrsHand::Left) ? -1.0f : 1.0f;
		outLocation = GetComponentLocation() + (GetRightVector() * side * ShoulderOffset.Y);
		return true;
	}
	
	return false;
}

FVector UDrsBodyComponent::GetUpDirection() const
{
	return GetOwner() ? GetOwner()->GetActorUpVector() : FVector::UpVector;
}

FVector UDrsBodyComponent::GetBodyForward(const FTransform& head, const FVector& up)
{
	// The head's forward direction in the horizontal plane.
	FVector headForward = FVector::VectorPlaneProject(head.GetUnitAxis(EAxis::X), up);
	if (!headForward.Normalize())
	{
		// Looking straight up or down: the top of the head then points backwards or forwards respectively.
		const float topToForward = FVector::DotProduct(head.GetUnitAxis(EAxis::X), up) >= 0.0f ? -1.0f : 1.0f;
		headForward = FVector::VectorPlaneProject(topToForward * head.GetUnitAxis(EAxis::Z), up).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	}

	switch (BodyDirection)
	{
		case EDrsBodyDirection::HeadYawWithDeadZone:
		{
			// The body turns only once the head has turned past the dead zone, then stays at its edge. Kept relative to the
			// tracking origin, so that the pawn turning (such as a snap turn) turns the body with it.
			const USceneComponent* trackingOrigin = XrManager.IsValid() ? XrManager->GetTrackingOrigin() : nullptr;
			const FTransform trackingSpace = trackingOrigin ? trackingOrigin->GetComponentTransform() : FTransform::Identity;
			const FVector localHeadForward = trackingSpace.InverseTransformVectorNoScale(headForward);
			const FVector localUp = trackingSpace.InverseTransformVectorNoScale(up);
			if (DeadZoneForward.IsNearlyZero())
			{
				DeadZoneForward = localHeadForward;
			}

			const float deadZone = FMath::DegreesToRadians(FMath::Max(BodyDeadZone, 0.0f));
			const float angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(DeadZoneForward, localHeadForward), -1.0f, 1.0f));
			if (angle > deadZone)
			{
				const float turnDirection = FMath::Sign(FVector::DotProduct(FVector::CrossProduct(DeadZoneForward, localHeadForward), localUp));
				DeadZoneForward = localHeadForward.RotateAngleAxisRad(-turnDirection * deadZone, localUp);
			}

			return trackingSpace.TransformVectorNoScale(DeadZoneForward);
		}

		case EDrsBodyDirection::TowardsHands:
		{
			// Body is faced towards the middle of the hands. Stateless, and turning the head alone doesn't move it. One
			// hand alone is a poor guide, so both must be tracked. Tracking decides, not visibility: a hand that game
			// code has hidden still shows where the user is facing.
			FVector handsCentre = FVector::ZeroVector;
			for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
			{
				const UDrsXrMotionControllerComponent* controller = XrManager.IsValid() ? XrManager->GetMotionController(hand) : nullptr;
				if (!controller || !controller->IsTracked())
				{
					return headForward;
				}

				handsCentre += controller->GetComponentLocation() * 0.5;
			}

			return FVector::VectorPlaneProject(handsCentre - head.GetLocation(), up).GetSafeNormal(UE_SMALL_NUMBER, headForward);
		}

		default:
			return headForward;
	}
}

void UDrsBodyComponent::UpdateEstimate()
{
	const UCameraComponent* camera = XrManager.IsValid() ? XrManager->GetCamera() : nullptr;
	bHasEstimate = (camera != nullptr);
	if (!camera)
	{
		return;
	}

	// Keep this stateless, so that remote pawns can compute the same shoulders, and so the same aims, from the replicated
	// head and hand transforms. The dead-zone body direction is the exception, kept for comparison.
	const FTransform head = camera->GetComponentTransform();
	const FVector up = GetUpDirection();
	const FVector forward = GetBodyForward(head, up);
	const FVector centre = head.GetLocation() + forward * ShoulderOffset.X + up * ShoulderOffset.Z;
	SetWorldLocationAndRotation(centre, FRotationMatrix::MakeFromXZ(forward, up).ToQuat());
}

void UDrsBodyComponent::UpdateDebug() const
{
	const UWorld* world = GetWorld();
	if (!world || !XrManager.IsValid() || DebugHands == EDrsHandMask::None)
	{
		return;
	}

	for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
	{
		const UDrsHandMeshComponent* handMesh = XrManager->GetHandMesh(hand);
		FVector shoulder;
		if (Drs::Contains(DebugHands, hand) && handMesh && handMesh->IsVisible() && GetShoulderLocation(hand, shoulder))
		{
			constexpr float forwardDebugLength = 30.0f;
			DrawDebugSphere(world, shoulder, 3.0f, 8, FColor::White, false, -1.0f, 0, 0.2f);
			DrawDebugLine(world, shoulder, shoulder + GetForwardVector() * forwardDebugLength, FColor::Yellow, false, -1.0f, 0, 0.2f);
		}
	}
}
