// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "DrsXrPlatform/Controller/DrsXrControllerType.h"

namespace Drs::XrPlatform
{
	/** Platform-agnostic interface for querying hand-tracking capabilities and state. */
	class IXrControllerSource
	{
	public:
		virtual ~IXrControllerSource() = default;

		/** Whether the device and runtime can track hands at all. */
		virtual bool CanTrackHands() const = 0;

		/** Whether a tracked hand's joints are tracked this frame. */
		virtual bool IsTrackedHandJointTracked(EDrsHand hand) const = 0;

		/** Whether the hand's physical controller grip pose is tracked this frame. */
		virtual bool IsPhysicalControllerGripTracked(EDrsHand hand) const = 0;

		/** Whether mixed controller modes are enabled for this session, so the hands may be in different modes. */
		virtual bool AreMixedControllerModesEnabled() const = 0;
	};

	
	/**
	 * Decides each hand's controller mode from its interaction profile. When a hand has no profile (e.g. because the
	 * runtime lacks XR_EXT_hand_interaction, or the controller is not powered on yet), joint tracking decides this mode
	 * instead. Unless mixed controller modes are enabled, both hands share one mode (i.e. any physical controller profile means
	 * physical controllers for both hands).
	 */
	class DRSXRPLATFORM_API FXrControllerMonitor
	{
	public:
		explicit FXrControllerMonitor(const IXrControllerSource& source) : Source(source) {}

		const FDrsXrControllerState& GetState(EDrsHand hand) const { return (hand == EDrsHand::Left) ? LeftState : RightState; }
		
		/** Called whenever the interaction profiles change (XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED). */
		void SetProfiles(const FString& leftProfile, const FString& rightProfile);

		/** Called every frame. Returns whether a hand's mode or physical controller profile changed since the last call. */
		bool Update(float deltaTime);

		/** Called when the OpenXR session is destroyed. */
		void Reset();
		
		/**
		 * Whether every hand in the given mask has a controller (whether an active physical controller or a tracked hand
		 * that has been 'seen'). False for None.
		 */
		bool IsControllerPresent(EDrsHandMask hands) const;

		/** Whether every hand in the given mask is in tracked-hand mode. False for None. */
		bool IsHandTracked(EDrsHandMask hands) const;

		/**
		 * Whether every hand in the given mask is driven by a physical controller (i.e. it has a physical controller
		 * profile and its grip pose has been tracked since the profile appeared). It turns inactive once the profile has
		 * been gone for some delay specified by PhysicalControllerInactiveDelay. Note: this doesn't indicate whether the
		 * controller is powered on/off. For example, a controller put down for hand tracking turns inactive while still
		 * powered on. False for None.
		 */
		bool IsPhysicalControllerActive(EDrsHandMask hands) const;

		/** How long a hand may lack a physical controller profile before its controller counts as inactive (seconds).
		 * Covers the empty profile case that can be reported while switching between controller and tracked hand. */
		static constexpr float PhysicalControllerInactiveDelay = 0.75f;

	private:
		struct FControllerPresence
		{
			bool bTrackedHandSeen = false; // Since the hand entered tracked-hand mode.
			bool bPhysicalControllerActive = false;
			float TimeWithoutPhysicalControllerProfile = 0.0f; // Since the controller was active.
		};

		void SetProfile(FDrsXrControllerState& state, EDrsXrControllerMode& profileMode, const TCHAR* handName, const FString& profile);
		EDrsXrControllerMode GetProfileMode(EDrsHand hand) const { return (hand == EDrsHand::Left) ? LeftProfileMode : RightProfileMode; }
		void UpdatePresence(const FDrsXrControllerState& state, FControllerPresence& presence, EDrsHand hand, const TCHAR* handName, float deltaTime);
		const FControllerPresence& GetPresence(EDrsHand hand) const { return (hand == EDrsHand::Left) ? LeftPresence : RightPresence; }
		TOptional<EDrsXrControllerMode> GetCandidateMode(EDrsHand hand) const;

		const IXrControllerSource& Source;
		FDrsXrControllerState LeftState;
		FDrsXrControllerState RightState;

		// The mode that each hand's current interaction profile indicates, which acts as input to the final decided Mode.
		// The two can differ (when the profile is Unknown, or when the hands share one mode).
		EDrsXrControllerMode LeftProfileMode = EDrsXrControllerMode::Unknown;
		EDrsXrControllerMode RightProfileMode = EDrsXrControllerMode::Unknown;

		FControllerPresence LeftPresence;
		FControllerPresence RightPresence;
		bool bPhysicalControllerProfileChanged = false;
	};
}
