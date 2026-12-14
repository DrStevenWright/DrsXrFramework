// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Controller/DrsXrHandGestures.h"
#include "DrsBase/DrsHand.h"
#include "IOpenXRExtensionPlugin.h"
#include <openxr/openxr.h>

class IHandTracker;

namespace Drs::XrPlatform
{
	/**
	 * Adds support for OpenXR extensions for tracked hands that the engine doesn't already use (only where hand-tracking
	 * is available and the current runtime enables the extension in question.)
	 * FXrControllerTracker builds the controller state upon it, through its API and delegates.
	 * Owned by FDrsXrPlatformModule and registered as an OpenXR extension plugin.
	 * Supported OpenXR extensions:
	 * - XR_EXT_hand_interaction: the tracked-hand interaction profile and its gestures
	 * - XR_META_hand_tracking_microgestures: adds Meta's microgestures to the tracked-hand interaction profile.
	 * - XR_FB_hand_tracking_aim: the runtime's stabilised aim pose for tracked hands.
	 * - XR_META_simultaneous_hands_and_controllers: allows one hand to use a controller while the other is tracked.
	 */
	class FXrHandExtensions : public IOpenXRExtensionPlugin
	{
	public:
		FXrHandExtensions();
		virtual ~FXrHandExtensions() override;

		bool HasSession() const { return Session != XR_NULL_HANDLE; }
		bool IsHandTrackingAvailable() const;
		bool AreMixedControllerModesEnabled() const { return MixedControllerModesEnabled.Get(false); }
		bool HasTrackedHandAimPose() const;
		bool GetTrackedHandAimPose(EDrsHand hand, FTransform& outWorldTransform) const;

		/** The engine's OpenXR hand tracker (from the OpenXRHandTracking plugin), or null without one. */
		const IHandTracker* GetEngineHandTracker() const;

		/** Broadcast when the runtime reports new interaction profiles, while UHeadMountedDisplayFunctionLibrary has them. */
		FSimpleMulticastDelegate OnInteractionProfilesChanged;

		/** Broadcast when the OpenXR session is destroyed, after this has reset its own state. */
		FSimpleMulticastDelegate OnSessionDestroyed;

		// IOpenXRExtensionPlugin
		virtual FString GetDisplayName() override { return TEXT("DrsXrHandExtensions"); }
		virtual bool GetOptionalExtensions(TArray<const ANSICHAR*>& outExtensions) override;
		virtual void PostCreateInstance(XrInstance inInstance) override;
		virtual const void* OnCreateSession(XrInstance inInstance, XrSystemId inSystem, const void* inNext) override;
		virtual void PostCreateSession(XrSession inSession) override;
		virtual void OnDestroySession(XrSession inSession) override;
		virtual void OnEvent(XrSession inSession, const XrEventDataBaseHeader* inHeader) override;
		virtual void UpdateDeviceLocations(XrSession inSession, XrTime displayTime, XrSpace trackingSpace) override;
		virtual void AttachActionSets(TSet<XrActionSet>& outActionSets) override;
		virtual const void* OnActionSetAttach(XrSessionActionSetsAttachInfo inAttachInfo, const void* inNext) override;
		virtual void GetActiveActionSetsForSync(TArray<XrActiveActionSet>& outActiveSets) override;
		virtual void PostSyncActions(XrSession inSession) override;

	private:
		TOptional<bool> DetermineHandTrackingAvailability() const;
		TOptional<bool> IsHandTrackingSupportedForDevice() const; // Unset until the OpenXR session exists.
		bool UsesHandInteraction() const;
		void EnableMixedControllerModes();
		void DestroyHandAimTrackers();

		XrSession Session = XR_NULL_HANDLE;
		mutable TOptional<bool> HandTrackingAvailable; // Unset until known for the current session.
		bool bIsHandTrackingSupported = false; // From the system properties, for the aim hand trackers.
		mutable const IHandTracker* EngineHandTracker = nullptr;

		// Hand interaction profile (XR_EXT_hand_interaction) and its gestures.
		FXrHandGestures HandGestures;

		// Hand aim (XR_FB_hand_tracking_aim). The trackers exist only while it is usable. Index 0 is left, 1 is right.
		bool bIsAimEnabled = false;
		XrHandTrackerEXT HandAimTrackers[2] = { XR_NULL_HANDLE, XR_NULL_HANDLE };
		bool bIsAimValid[2] = { false, false };
		XrPosef AimPoses[2] = {};
		XrHandJointLocationEXT JointLocations[XR_HAND_JOINT_COUNT_EXT] = {}; // Scratch space; only the aim state is kept.
		PFN_xrCreateHandTrackerEXT CreateHandTracker = nullptr;
		PFN_xrDestroyHandTrackerEXT DestroyHandTracker = nullptr;
		PFN_xrLocateHandJointsEXT LocateHandJoints = nullptr;

		// Simultaneous hands and controllers (XR_META_simultaneous_hands_and_controllers).
		bool bIsSimultaneousHandsAndControllersEnabled = false;
		bool bSimultaneousHandsAndControllersSupported = false;
		TOptional<bool> MixedControllerModesEnabled; // Unset until decided for the session (also after a failed attempt, which is retried).
	};
}
