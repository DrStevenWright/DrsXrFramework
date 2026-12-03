// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsBodyComponent.h"

#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrGame/DrsHandMeshComponent.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/DrsXrManagerComponent.h"
#include "DrsXrGame/DrsXrMotionControllerComponent.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsBodyComponent)

UDrsBodyComponent::UDrsBodyComponent()
{
	// Ticks only to debug draw; estimates are made when asked for.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UDrsBodyComponent::BeginPlay()
{
	Super::BeginPlay();

	const AActor* owner = GetOwner();
	XrManager = owner ? owner->FindComponentByClass<UDrsXrManagerComponent>() : nullptr;
	DRS_CLOG(!XrManager.IsValid(), LogDrsXrGame, Error, "UDrsBodyComponent: owner class %s has no XR manager, therefore the user's body cannot be estimated.", *GetNameSafe(owner ? owner->GetClass() : nullptr));
}

void UDrsBodyComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	// Debug draw the shoulder and body direction.
	const UWorld* world = GetWorld();
	if (world && XrManager.IsValid())
	{
		for (const EDrsHand hand : { EDrsHand::Left, EDrsHand::Right })
		{
			if (Drs::Contains(DebugHands, hand))
			{
				if (const UDrsHandMeshComponent* handMesh = XrManager->GetHandMesh(hand))
				{
					FVector shoulder;
					if (handMesh->IsVisible() && EstimateShoulder(hand, shoulder))
					{
						constexpr float ForwardDebugLength = 30.0f;
						const FVector forward = GetBodyForward(XrManager->GetCamera()->GetComponentTransform(), GetUpDirection());
						DrawDebugSphere(world, shoulder, 3.0f, 8, FColor::White, false, -1.0f, 0, 0.2f);
						DrawDebugLine(world, shoulder, shoulder + forward * ForwardDebugLength, FColor::Yellow, false, -1.0f, 0, 0.2f);
					}
				}
			}
		}
	}
}

bool UDrsBodyComponent::EstimateShoulder(EDrsHand hand, FVector& outLocation)
{
	if (const UCameraComponent* camera = XrManager.IsValid() ? XrManager->GetCamera() : nullptr)
	{
		// Stateless apart from the dead-zone body direction, so that remote pawns can compute the same shoulders from the
		// replicated head and hand transforms.
		const FTransform head = camera->GetComponentTransform();
		const FVector up = GetUpDirection();
		const FVector forward = GetBodyForward(head, up);
		const FVector right = FVector::CrossProduct(up, forward);
		const float side = (hand == EDrsHand::Left) ? -1.0f : 1.0f;

		outLocation = head.GetLocation()
			+ forward * ShoulderOffset.X
			+ right * side * ShoulderOffset.Y
			+ up * ShoulderOffset.Z;
	
		return true;
	}
	
	return false;
}

void UDrsBodyComponent::SetDrawDebug(EDrsHandMask hands)
{
	DebugHands = hands;
	SetComponentTickEnabled(DebugHands != EDrsHandMask::None);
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
		// If forward direction is invalid, fall back to yaw.
		headForward = FVector::VectorPlaneProject(-head.GetUnitAxis(EAxis::Z), up).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	}

	switch (BodyDirection)
	{
		case EDrsBodyDirection::HeadYawWithDeadZone:
		{
			// The body turns only once the head has turned past the dead zone, then stays at its edge.
			if (DeadZoneForward.IsNearlyZero())
			{
				DeadZoneForward = headForward;
			}

			const float deadZone = FMath::DegreesToRadians(FMath::Max(BodyDeadZone, 0.0f));
			const float angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(DeadZoneForward, headForward), -1.0f, 1.0f));
			if (angle > deadZone)
			{
				const float turnDirection = FMath::Sign(FVector::DotProduct(FVector::CrossProduct(DeadZoneForward, headForward), up));
				DeadZoneForward = headForward.RotateAngleAxisRad(-turnDirection * deadZone, up);
			}

			return DeadZoneForward;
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
