// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsInput/TrackedHand/DrsTrackedHandKeys.h"
#include "DrsXrPlatform/Controller/DrsXrGesturePress.h"
#include <openxr/openxr.h>

namespace Drs::XrPlatform
{
	/**
	 * The tracked-hand gestures of the OpenXR hand interaction profile (XR_EXT_hand_interaction), including microgestures
	 * where the runtime enables them, raised as device-agnostic tracked-hand input keys (Drs::Input::FTrackedHandKeys).
	 * FXrHandExtensions owns it and calls it from its OpenXR callbacks.
	 *
	 * Only one suggestion per interaction profile is effective (the last one). The DRS framework uses OnActionSetAttach
	 * to ensure its suggestion overrides any from competing XR vendor plugins. The suggestion is what enables the runtime
	 * to report the hand interaction profile, which FXrControllerMonitor needs in order to distinguish from physical
	 * motion controllers.
	 */
	class FXrHandGestures
	{
	public:
		XrActionSet GetActionSet() const { return ActionSet; }
		
		/** Records the instance and whether the microgestures extension is enabled. Call from PostCreateInstance. */
		void OnInstanceCreated(XrInstance instance);

		/** Creates the action set and actions for a new session, and returns the set to attach (null on failure). */
		XrActionSet CreateActions();

		/** Suggests the profile's bindings. Call after every plugin's AttachActionSets, before the sets are attached. */
		void SuggestBindings();

		/** Reads the actions after xrSyncActions, and raises their key events. */
		void Update(XrSession session);

		/** Releases every pressed key and sends 0 for every axis, so nothing stays held. */
		void ReleaseAll();

		/** Releases everything and destroys the actions. Call when the session ends. */
		void DestroyActions();
	
	private:
		/** A gesture (pinch, aim activate or grasp) with an axis value and a ready flag. Index 0 is left, 1 is right. */
		struct FGesture
		{
			const char* PathName;
			Drs::Input::FTrackedHandGestureKeys Drs::Input::FTrackedHandKeys::* Keys;
			XrAction ValueAction = XR_NULL_HANDLE;
			XrAction ReadyAction = XR_NULL_HANDLE;
			float SentValue[2] = { 0.0f, 0.0f };
			FXrGesturePress Press[2];
			bool bIsReady[2] = { false, false };
		};

		/** A microgesture: a boolean that fires once, raised as a press and release. */
		struct FMicrogesture
		{
			const char* PathName;
			FKey Drs::Input::FTrackedHandKeys::* Key;
			XrAction Action = XR_NULL_HANDLE;
		};

		/** Which bindings to suggest, from the most to the fewest. */
		enum class EBindings : uint8
		{
			WithMicrogestures,
			Gestures,
			PinchOnly,
		};

		bool SuggestBindings(EBindings bindingSet) const;
		void UpdateGesture(XrSession session, FGesture& gesture, int32 handIndex);
		void UpdateMicrogesture(XrSession session, const FMicrogesture& microgesture, int32 handIndex) const;
		void ReleaseGesture(FGesture& gesture, int32 handIndex);

		XrInstance Instance = XR_NULL_HANDLE;
		bool bAreMicrogesturesEnabled = false;
		XrActionSet ActionSet = XR_NULL_HANDLE; // Created per session, and destroyed with it.
		XrPath HandPaths[2] = { XR_NULL_PATH, XR_NULL_PATH };
		float PressThreshold = 0.9f;
		float ReleaseThreshold = 0.7f;

		FGesture Gestures[3] = {
			{ "pinch_ext", &Drs::Input::FTrackedHandKeys::Pinch },
			{ "aim_activate_ext", &Drs::Input::FTrackedHandKeys::AimActivate },
			{ "grasp_ext", &Drs::Input::FTrackedHandKeys::Grasp },
		};

		FMicrogesture Microgestures[5] = {
			{ "swipe_left_meta", &Drs::Input::FTrackedHandKeys::SwipeLeft },
			{ "swipe_right_meta", &Drs::Input::FTrackedHandKeys::SwipeRight },
			{ "swipe_forward_meta", &Drs::Input::FTrackedHandKeys::SwipeForward },
			{ "swipe_backward_meta", &Drs::Input::FTrackedHandKeys::SwipeBackward },
			{ "tap_thumb_meta", &Drs::Input::FTrackedHandKeys::ThumbTap },
		};
	};
}
