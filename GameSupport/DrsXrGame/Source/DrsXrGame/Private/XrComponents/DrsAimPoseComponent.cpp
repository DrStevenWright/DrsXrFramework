// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsAimPoseComponent.h"

#include "DrawDebugHelpers.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrGame/DrsXrGame.h"
#include "DrsXrGame/Hand/DrsHandJoint.h"
#include "DrsXrGame/XrComponents/DrsAimPoseConfig.h"
#include "DrsXrGame/XrComponents/DrsBodyComponent.h"
#include "DrsXrGame/XrComponents/DrsHandMeshComponent.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsAimPoseComponent)

namespace
{
	// The smoothing factor of a low-pass filter with a given cutoff and time step.
	float GetSmoothingAlpha(float cutoff, float deltaTime)
	{
		const float timeConstant = 1.0f / (UE_TWO_PI * FMath::Max(cutoff, UE_KINDA_SMALL_NUMBER));
		return 1.0f / (1.0f + timeConstant / deltaTime);
	}

	// A rotation whose X axis is the given direction, with roll defined by the hinted up direction.
	FQuat MakeAimRotation(const FVector& direction, const FVector& upHint)
	{
		return FRotationMatrix::MakeFromXZ(direction, upHint).ToQuat();
	}
}

UDrsAimPoseComponent::UDrsAimPoseComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	// After the motion controllers and hands have moved this frame.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UDrsAimPoseComponent::BeginPlay()
{
	Super::BeginPlay();

	XrManager = UDrsXrManagerComponent::FindXrManager(this);
	
	// Body ticks first so that aim pose components poll an up-to-date shoulder location. Without a body the manager isn't
	// configured, which it logs itself.
	if (UDrsBodyComponent* body = XrManager.IsValid() ? XrManager->GetBody() : nullptr)
	{
		AddTickPrerequisiteComponent(body);
	}
}

void UDrsAimPoseComponent::SetHand(EDrsHand hand)
{
	if (HasBegunPlay())
	{
		DRS_LOG(LogDrsXrGame, Error, "UDrsAimPoseComponent: Hand cannot be changed after BeginPlay.");
		return;
	}

	Hand = hand;
}

void UDrsAimPoseComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);
	UpdateAim(deltaTime);
}

const UDrsAimPoseConfig* UDrsAimPoseComponent::GetConfig() const
{
	return Config ? Config.Get() : GetDefault<UDrsAimPoseConfig>();
}

void UDrsAimPoseComponent::UpdateAim(float deltaTime)
{
	// The manager has all of its components or none.
	const UDrsXrManagerComponent* xrManager = XrManager.Get();
	const UDrsHandMeshComponent* handMesh = xrManager ? xrManager->GetHandMesh(Hand) : nullptr;
	if (!handMesh)
	{
		return;
	}
	
	FVector shoulder;
	if (!xrManager->GetBody()->GetShoulderLocation(Hand, shoulder))
	{
		return;
	}

	const UDrsAimPoseConfig& config = *GetConfig();
	const FTransform aimSocket = handMesh->GetJointTransform(EDrsHandJoint::AimSocket);
	const FVector origin = aimSocket.GetLocation();

	// Shoulder to aim socket ray direction.
	const FVector handForward = aimSocket.GetUnitAxis(EAxis::X);
	const FVector handUp = aimSocket.GetUnitAxis(EAxis::Z);
	const FVector shoulderRay = (origin - shoulder).GetSafeNormal(UE_SMALL_NUMBER, handForward);

	// Blend between aim socket and shoulder ray directions.
	const bool isHandTracking = handMesh->IsHandTracking();
	const float weight = isHandTracking ? config.TrackedHandWeight : config.ControllerWeight;
	const FQuat blendedRotation = FQuat::Slerp(MakeAimRotation(shoulderRay, handUp), aimSocket.GetRotation(), FMath::Clamp(weight, 0.0f, 1.0f));
	FVector direction = blendedRotation.GetForwardVector();
	
	// Apply optional smoothing.
	const bool shouldSmooth = (config.Smoothing == EDrsAimSmoothing::Always) || (config.Smoothing == EDrsAimSmoothing::TrackedHandsOnly && isHandTracking);
	if (shouldSmooth)
	{
		// Filtered relative to the tracking origin, so that the pawn turning (such as a snap turn) isn't smoothed.
		const FTransform trackingSpace = xrManager->GetTrackingOrigin()->GetComponentTransform();
		direction = trackingSpace.TransformVectorNoScale(FilterDirection(trackingSpace.InverseTransformVectorNoScale(direction), deltaTime));
	}
	else
	{
		bHasFilteredDirection = false;
	}

	// Update aim component transform.
	SetWorldLocationAndRotation(origin, MakeAimRotation(direction, blendedRotation.GetUpVector()));

	// Debug draw the aim position and direction.
	if (!handMesh->IsHandHidden())
	{
		UpdateDebugDraw(origin, shoulder, shoulderRay, handForward);
	}
}

FVector UDrsAimPoseComponent::FilterDirection(const FVector& direction, float deltaTime)
{
	if (!bHasFilteredDirection || deltaTime <= 0.0f)
	{
		FilteredDirection = direction;
		FilteredDirectionSpeed = FVector::ZeroVector;
		bHasFilteredDirection = true;
		return direction;
	}

	// A One Euro filter: the cutoff rises with the aim's speed, so it smooths jitter while stationary, without too much
	// lag in fast movement.
	const UDrsAimPoseConfig& config = *GetConfig();
	
	const FVector speed = (direction - FilteredDirection) / deltaTime;
	FilteredDirectionSpeed = FMath::Lerp(FilteredDirectionSpeed, speed, GetSmoothingAlpha(config.SpeedCutoff, deltaTime));

	const float cutoff = config.MinCutoff + config.Beta * FilteredDirectionSpeed.Size();
	FilteredDirection = FMath::Lerp(FilteredDirection, direction, GetSmoothingAlpha(cutoff, deltaTime)).GetSafeNormal(UE_SMALL_NUMBER, direction);
	
	return FilteredDirection;
}

void UDrsAimPoseComponent::UpdateDebugDraw(const FVector& origin, const FVector& shoulder, const FVector& shoulderRay, const FVector& handForward) const
{
	const UWorld* world = GetWorld();
	if (!bDrawDebug || !world)
	{
		return;
	}

	constexpr float aimRayDebugLength = 500.0f;
	constexpr float aimAxesDebugLength = 5.0f;
	DrawDebugLine(world, origin, origin + GetForwardVector() * aimRayDebugLength, FColor::Cyan, false, -1.0f, 0, 0.3f);
	DrawDebugCoordinateSystem(world, origin, GetComponentRotation(), aimAxesDebugLength, false, -1.0f, 0, 0.2f);

	// The two directions that are blended.
	constexpr float directionDebugLength = 30.0f;
	DrawDebugLine(world, shoulder, origin, FColor(128, 128, 128), false, -1.0f, 0, 0.1f);
	DrawDebugLine(world, origin, origin + shoulderRay * directionDebugLength, FColor::Green, false, -1.0f, 0, 0.2f);
	DrawDebugLine(world, origin, origin + handForward * directionDebugLength, FColor::Magenta, false, -1.0f, 0, 0.2f);
}
