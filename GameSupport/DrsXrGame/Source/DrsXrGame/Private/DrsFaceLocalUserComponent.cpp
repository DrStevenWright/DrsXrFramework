// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/DrsFaceLocalUserComponent.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "DrsXrGame/XrComponents/DrsXrManagerComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsFaceLocalUserComponent)

UDrsFaceLocalUserComponent::UDrsFaceLocalUserComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(false);
}

void UDrsFaceLocalUserComponent::BeginPlay()
{
	Super::BeginPlay();

	bLocalSpaceRotation &= (GetAttachParent() != nullptr);
	InitialRotation = bLocalSpaceRotation ? GetRelativeRotation().Quaternion() : GetComponentQuat();

	// Enable ticking if needed.
	SetRotationEnabled(bRotationEnabled);
}

void UDrsFaceLocalUserComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	// No point rotating if there is nothing to rotate.
	if (GetAttachChildren().IsEmpty())
	{
		return;
	}
	
	FVector userLocation;
	if (!GetLocalUserLocation(userLocation))
	{
		return;
	}

	// The direction to the user becomes the X axis: in world space, or relative to the parent.
	FVector xAxis = (userLocation - GetComponentLocation()).GetSafeNormal();
	if (bLocalSpaceRotation)
	{
		const USceneComponent* parent = GetAttachParent();
		if (parent == nullptr)
		{
			return;
		}
		xAxis = parent->GetComponentQuat().UnrotateVector(xAxis);
	}

	// The factors and limits are relative to the rotation when play began.
	xAxis = InitialRotation.RotateVector(ApplyLimits(InitialRotation.UnrotateVector(xAxis)));

	// It turns about the up axis and doesn't roll, so Y stays level. Straight above or below the user, it keeps its rotation.
	const FVector yAxis = FVector::UpVector ^ xAxis;
	if (yAxis.IsNearlyZero())
	{
		return;
	}

	const FQuat faceRotation = FRotationMatrix::MakeFromXY(xAxis, yAxis).ToQuat();
	if (bLocalSpaceRotation)
	{
		SetRelativeRotation(faceRotation);
	}
	else
	{
		SetWorldRotation(faceRotation);
	}
}

void UDrsFaceLocalUserComponent::SetRotationEnabled(bool enabled)
{
	bRotationEnabled = enabled;

	if (HasBegunPlay())
	{
		const APawn* pawn = Cast<APawn>(GetOwner());
		const bool ownerIsLocalPawn = pawn != nullptr && pawn->IsLocallyControlled();
		SetComponentTickEnabled(enabled && !IsNetMode(NM_DedicatedServer) && (bAllowLocalPawnOwner || !ownerIsLocalPawn));
	}
}

void UDrsFaceLocalUserComponent::SetYawFactor(float yawFactor)
{
	YawFactor = FMath::Clamp(yawFactor, 0.0f, 1.0f);
}

void UDrsFaceLocalUserComponent::SetMinYawAngle(float minYawAngle)
{
	MinYawAngle = FMath::Clamp(minYawAngle, -180.0f, 0.0f);
}

void UDrsFaceLocalUserComponent::SetMaxYawAngle(float maxYawAngle)
{
	MaxYawAngle = FMath::Clamp(maxYawAngle, 0.0f, 180.0f);
}

void UDrsFaceLocalUserComponent::SetPitchFactor(float pitchFactor)
{
	PitchFactor = FMath::Clamp(pitchFactor, 0.0f, 1.0f);
}

void UDrsFaceLocalUserComponent::SetMinPitchAngle(float minPitchAngle)
{
	MinPitchAngle = FMath::Clamp(minPitchAngle, -90.0f, 0.0f);
}

void UDrsFaceLocalUserComponent::SetMaxPitchAngle(float maxPitchAngle)
{
	MaxPitchAngle = FMath::Clamp(maxPitchAngle, 0.0f, 90.0f);
}

void UDrsFaceLocalUserComponent::ResetRotation()
{
	if (bLocalSpaceRotation)
	{
		SetRelativeRotation(InitialRotation);
	}
	else
	{
		SetWorldRotation(InitialRotation);
	}
}

bool UDrsFaceLocalUserComponent::GetLocalUserLocation(FVector& location)
{
	if (!LocalXrManager.IsValid())
	{
		LocalXrManager = UDrsXrManagerComponent::GetLocalXrManager(this);
	}

	if (const UDrsXrManagerComponent* manager = LocalXrManager.Get())
	{
		if (const UCameraComponent* camera = manager->GetCamera())
		{
			location = camera->GetComponentLocation();
			return true;
		}
	}
	
	const UWorld* world = GetWorld();
	const APlayerController* controller = world ? world->GetFirstPlayerController() : nullptr;
	if (const APlayerCameraManager* cameraManager = controller ? controller->PlayerCameraManager : nullptr)
	{
		location = cameraManager->GetCameraLocation();
		return true;
	}

	return false;
}

FVector UDrsFaceLocalUserComponent::ApplyLimits(const FVector& direction) const
{
	const float yaw = FMath::RadiansToDegrees(FMath::Atan2(direction.Y, direction.X));
	const float pitch = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(direction.Z, -1.0f, 1.0f)));

	const float limitedYaw = FMath::Clamp(yaw * YawFactor, MinYawAngle, MaxYawAngle);
	const float limitedPitch = FMath::Clamp(pitch * PitchFactor, MinPitchAngle, MaxPitchAngle);
	
	return FRotator(limitedPitch, limitedYaw, 0.0f).Vector();
}
