// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsXrPlatform/Controller/DrsXrControllerMonitor.h"
#include "Tickable.h"

class IMotionController;

namespace Drs::XrPlatform
{
	class FXrHandExtensions;

	/**
	 * The state of the hands and controllers, including each hand's controller mode.
	 * Broadcasts Drs::XrDelegates::OnControllerTypeChanged.
	 * Built upon FXrHandExtensions and owned by FDrsXrPlatformModule.
	 */
	class FXrControllerTracker : public FTickableGameObject, public IXrControllerSource
	{
	public:
		explicit FXrControllerTracker(FXrHandExtensions& handExtensions);
		virtual ~FXrControllerTracker() override;

		FDrsXrControllerType GetControllerType() const;
		bool IsControllerPresent(EDrsHandMask hands) const { return ControllerMonitor.IsControllerPresent(hands); }
		bool IsPhysicalControllerActive(EDrsHandMask hands) const { return ControllerMonitor.IsPhysicalControllerActive(hands); }
		bool IsHandTrackingActive(EDrsHandMask hands) const { return ControllerMonitor.IsHandTracked(hands); }

		// FTickableGameObject
		virtual void Tick(float deltaTime) override;
		virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(FXrControllerTracker, STATGROUP_Tickables); }
		virtual bool IsAllowedToTick() const override { return !UE_SERVER; }

		// IXrControllerSource
		virtual bool CanTrackHands() const override;
		virtual bool AreMixedControllerModesEnabled() const override;
		virtual bool IsTrackedHandJointTracked(EDrsHand hand) const override;
		virtual bool IsPhysicalControllerGripTracked(EDrsHand hand) const override;

	private:
		void OnInteractionProfilesChanged();
		void OnSessionDestroyed();

		/** Updates the controller type, and broadcasts Drs::XrDelegates::OnControllerTypeChanged when it changes. */
		void SetControllerStates(const FDrsXrControllerState& left, const FDrsXrControllerState& right);

		const IMotionController* GetEngineMotionController() const;

		FXrHandExtensions& HandExtensions;
		FDelegateHandle InteractionProfilesChangedHandle;
		FDelegateHandle SessionDestroyedHandle;
		FDrsXrControllerType ControllerType;
		FXrControllerMonitor ControllerMonitor{ *this };

		// Cached for the per-frame joint queries.
		mutable const IMotionController* EngineMotionController = nullptr;
		mutable TArray<FVector> JointPositions;
		mutable TArray<FQuat> JointRotations;
		mutable TArray<float> JointRadii;
	};
}
