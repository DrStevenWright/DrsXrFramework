// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrGame/XrComponents/DrsXrMotionControllerComponent.h"

#include "DrawDebugHelpers.h"
#include "DrsBase/DrsLog.h"
#include "DrsBase/Utils/DrsEnumToString.h"
#include "DrsXrGame/DrsXrGameDebug.h"
#include "DrsXrPlatform/DrsXrPlatformLibrary.h"
#include "GameFramework/Pawn.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsXrMotionControllerComponent)

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrMotionController, Log, All);

UDrsXrMotionControllerComponent::UDrsXrMotionControllerComponent()
{
	SetCastShadow(false);
	UpdateMotionSource();
}

void UDrsXrMotionControllerComponent::SetHand(EDrsHand hand)
{
	if (HasBegunPlay())
	{
		DRS_LOG(LogDrsXrMotionController, Error, "Hand cannot be changed after BeginPlay.");
		return;
	}

	Hand = hand;
	UpdateMotionSource();
}

void UDrsXrMotionControllerComponent::OnRegister()
{
	// The hand may have been set in the details panel since construction.
	UpdateMotionSource();
	Super::OnRegister();
}

void UDrsXrMotionControllerComponent::SetControllerMode(Drs::TBadge<UDrsXrManagerComponent>, EDrsXrControllerMode mode)
{
	// 'Unknown' keeps the physical controller's pose, which is what the hand shows until a mode is known.
	if (mode != EDrsXrControllerMode::Unknown && mode != ControllerMode)
	{
		ControllerMode = mode;
		UpdateMotionSource();
	}
}

void UDrsXrMotionControllerComponent::UpdateMotionSource()
{
	SetTrackingMotionSource(UDrsXrPlatformLibrary::GetMotionControllerSource(Hand, IsHandTracking()));
}

void UDrsXrMotionControllerComponent::TickComponent(float deltaTime, ELevelTick tickType, FActorComponentTickFunction* thisTickFunction)
{
	Super::TickComponent(deltaTime, tickType, thisTickFunction);

	const APawn* pawn = Cast<APawn>(GetOwner());
	if (pawn && pawn->IsLocallyControlled())
	{
		UpdateFocus();
		UpdateTrackingStatus();
		DrawDebug();
	}
}

void UDrsXrMotionControllerComponent::UpdateFocus()
{
	// Tracking can become unstable while the app is out of focus, so hold the last focused transform until focus returns.
	// Late update would still move the controller on the render thread, so it is turned off while frozen.
	if (!UDrsXrPlatformLibrary::IsXrMode())
	{
		return;
	}

	const bool hasFocus = UDrsXrPlatformLibrary::HasXrFocus();
	if (hasFocus)
	{
		LastFocusedRelativeTransform = GetRelativeTransform();
	}
	else if (LastFocusedRelativeTransform.IsSet())
	{
		SetRelativeTransform(LastFocusedRelativeTransform.GetValue());
	}

	const bool shouldFreeze = !hasFocus && LastFocusedRelativeTransform.IsSet();
	if (shouldFreeze != bIsFrozen)
	{
		bIsFrozen = shouldFreeze;
		bDisableLowLatencyUpdate = shouldFreeze;
	}
}

void UDrsXrMotionControllerComponent::UpdateTrackingStatus()
{
	// A tracked hand is never inertial, but the status can stick when switching from a controller to a hand.
	if (IsHandTracking() && CurrentTrackingStatus == ETrackingStatus::InertialOnly)
	{
		DRS_LOG(LogDrsXrMotionController, Verbose, "Cancelling the inertial tracking status of the tracked %s hand.", *Drs::EnumToString(Hand));
		CurrentTrackingStatus = ETrackingStatus::NotTracked;
	}
}

void UDrsXrMotionControllerComponent::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	if (!Drs::Debug::DebugControllers.IsSet(Hand))
	{
		return;
	}

	const UWorld* world = GetWorld();
	DrawDebugCoordinateSystem(world, GetComponentLocation(), GetComponentRotation(), 10.0f, false, -1.0f, 0, 0.2f);

	// The OpenXR poses: grip (blue), aim (green), palm (magenta), palm normal (purple), as OpenXR defines it.
	const auto drawPose = [world](const FTransform& pose, const FColor& colour)
	{
		constexpr float arrowLength = 15.0f;
		DrawDebugCrosshairs(world, pose.GetLocation(), pose.Rotator(), 5.0f, colour);
		DrawDebugDirectionalArrow(world, pose.GetLocation(), pose.GetLocation() + pose.GetUnitAxis(EAxis::X) * arrowLength, 5.0f, colour);
	};

	FTransform pose;
	if (UDrsXrPlatformLibrary::GetGripPose(Hand, pose))
	{
		drawPose(pose, FColor::Blue);
	}

	if (UDrsXrPlatformLibrary::GetAimPose(Hand, pose))
	{
		drawPose(pose, FColor::Green);
	}

	if (UDrsXrPlatformLibrary::GetPalmPose(Hand, pose))
	{
		drawPose(pose, FColor::Magenta);
		DrawDebugDirectionalArrow(world, pose.GetLocation(), pose.GetLocation() + pose.GetUnitAxis(EAxis::Y) * 15.0f, 5.0f, FColor::Purple);
	}
#endif
}
