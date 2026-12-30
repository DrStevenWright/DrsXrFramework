// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "Controller/DrsXrControllerTracker.h"

#include "Controller/DrsXrHandExtensions.h"
#include "DrsBase/DrsLog.h"
#include "DrsXrPlatform/DrsXrDelegates.h"
#include "DrsXrPlatform/DrsXrPlatform.h"
#include "DrsXrPlatform/DrsXrPlatformLibrary.h"
#include "Features/IModularFeatures.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "IHandTracker.h"
#include "IMotionController.h"
#include "InputCoreTypes.h"

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrControllerTracker, Log, All);

namespace Drs::XrPlatform
{
	FXrControllerTracker::FXrControllerTracker(FXrHandExtensions& handExtensions)
		: HandExtensions(handExtensions)
	{
		InteractionProfilesChangedHandle = HandExtensions.OnInteractionProfilesChanged.AddRaw(this, &FXrControllerTracker::OnInteractionProfilesChanged);
		SessionDestroyedHandle = HandExtensions.OnSessionDestroyed.AddRaw(this, &FXrControllerTracker::OnSessionDestroyed);
	}

	FXrControllerTracker::~FXrControllerTracker()
	{
		HandExtensions.OnInteractionProfilesChanged.Remove(InteractionProfilesChangedHandle);
		HandExtensions.OnSessionDestroyed.Remove(SessionDestroyedHandle);
	}

	//------------------------------------------------------------------
	// State
	//------------------------------------------------------------------

	FDrsXrControllerType FXrControllerTracker::GetControllerType() const
	{
		FDrsXrControllerType controllerType = ControllerType;
		if (!controllerType.IsValid())
		{
			// Until the runtime reports controller profiles, fall back to the HMD device name.
			controllerType.DeviceName = UHeadMountedDisplayFunctionLibrary::GetHMDDeviceName();
		}

		return controllerType;
	}

	void FXrControllerTracker::SetControllerStates(const FDrsXrControllerState& left, const FDrsXrControllerState& right)
	{
		FDrsXrControllerType controllerType = ControllerType;
		controllerType.DeviceName = UHeadMountedDisplayFunctionLibrary::GetHMDDeviceName();
		controllerType.Left = left;
		controllerType.Right = right;

		if (controllerType != ControllerType)
		{
			ControllerType = controllerType;
			DRS_LOG(LogDrsXrControllerTracker, Log, "Controller type: %s.", *ControllerType.ToString());
			XrDelegates::OnControllerTypeChanged.Broadcast(ControllerType);
		}
	}

	//------------------------------------------------------------------
	// Tick and hand extension events
	//------------------------------------------------------------------

	void FXrControllerTracker::Tick(float deltaTime)
	{
		if (!HandExtensions.HasSession())
		{
			return; // Wait for the session.
		}

		if (ControllerMonitor.Update(deltaTime))
		{
			SetControllerStates(ControllerMonitor.GetState(EDrsHand::Left), ControllerMonitor.GetState(EDrsHand::Right));
		}
	}

	void FXrControllerTracker::OnInteractionProfilesChanged()
	{
		// The monitor decides the modes on the next tick.
		FString leftProfile;
		FString rightProfile;
		UHeadMountedDisplayFunctionLibrary::GetCurrentInteractionProfile(EControllerHand::Left, leftProfile);
		UHeadMountedDisplayFunctionLibrary::GetCurrentInteractionProfile(EControllerHand::Right, rightProfile);
		ControllerMonitor.SetProfiles(leftProfile, rightProfile);
	}

	void FXrControllerTracker::OnSessionDestroyed()
	{
		ControllerMonitor.Reset(); // The profiles are reported again once the next session attaches its action sets.
	}

	//------------------------------------------------------------------
	// IXrControllerSource
	//------------------------------------------------------------------

	bool FXrControllerTracker::CanTrackHands() const
	{
		return HandExtensions.IsHandTrackingAvailable();
	}

	bool FXrControllerTracker::AreMixedControllerModesEnabled() const
	{
		return HandExtensions.AreMixedControllerModesEnabled();
	}

	bool FXrControllerTracker::IsTrackedHandJointTracked(EDrsHand hand) const
	{
		const IHandTracker* handTracker = HandExtensions.GetEngineHandTracker();
		if (handTracker == nullptr || !handTracker->IsHandTrackingStateValid())
		{
			return false;
		}

		// Not GetKeypointState(): it returns whether the hand has ever been tracked (the engine keeps returning the last
		// pose), whereas the out parameter here says whether it is tracked this frame (XrHandJointLocationsEXT::isActive).
		bool isTracked = false;
		return handTracker->GetAllKeypointStates(Drs::ToControllerHand(hand), JointPositions, JointRotations, JointRadii, isTracked) && isTracked;
	}

	bool FXrControllerTracker::IsPhysicalControllerGripTracked(EDrsHand hand) const
	{
		const IMotionController* motionController = GetEngineMotionController();
		return motionController && motionController->GetControllerTrackingStatus(0, UDrsXrPlatformLibrary::GetGripSource(hand)) == ETrackingStatus::Tracked;
	}

	const IMotionController* FXrControllerTracker::GetEngineMotionController() const
	{
		if (EngineMotionController == nullptr)
		{
			static const FName openXrMotionControllerName(TEXT("OpenXR"));
			for (const IMotionController* motionController : IModularFeatures::Get().GetModularFeatureImplementations<IMotionController>(IMotionController::GetModularFeatureName()))
			{
				if (motionController && motionController->GetMotionControllerDeviceTypeName() == openXrMotionControllerName)
				{
					EngineMotionController = motionController;
					break;
				}
			}
		}

		return EngineMotionController;
	}
}
