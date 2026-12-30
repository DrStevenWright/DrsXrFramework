// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "Controller/DrsXrHandGestures.h"

#include "DrsBase/DrsLog.h"
#include "DrsXrPlatform/DrsXrPlatform.h"
#include "DrsXrPlatform/DrsXrPlatformSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericApplicationMessageHandler.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "IOpenXRHMDModule.h"
#include "OpenXRCore.h"

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrHandGestures, Log, All);

namespace
{
	XrPath ToPath(XrInstance instance, const FString& pathString)
	{
		XrPath path = XR_NULL_PATH;
		XR_ENSURE(xrStringToPath(instance, TCHAR_TO_ANSI(*pathString), &path));
		return path;
	}

	/** Creates an action with both hands as subaction paths. */
	XrAction CreateHandAction(XrActionSet actionSet, XrActionType type, const FString& name, const XrPath (&handPaths)[2])
	{
		XrActionCreateInfo actionInfo = { XR_TYPE_ACTION_CREATE_INFO };
		actionInfo.actionType = type;
		actionInfo.countSubactionPaths = UE_ARRAY_COUNT(handPaths);
		actionInfo.subactionPaths = handPaths;
		FCStringAnsi::Strncpy(actionInfo.actionName, TCHAR_TO_ANSI(*name), XR_MAX_ACTION_NAME_SIZE);
		FCStringAnsi::Strncpy(actionInfo.localizedActionName, TCHAR_TO_ANSI(*name), XR_MAX_LOCALIZED_ACTION_NAME_SIZE);

		XrAction action = XR_NULL_HANDLE;
		XR_ENSURE(xrCreateAction(actionSet, &actionInfo, &action));
		return action;
	}

	/** The application's message handler, which the engine sends its controller events to. */
	TSharedPtr<FGenericApplicationMessageHandler> GetMessageHandler()
	{
		if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetPlatformApplication().IsValid())
		{
			return nullptr;
		}

		return FSlateApplication::Get().GetPlatformApplication()->GetMessageHandler();
	}

	void SendButton(FGenericApplicationMessageHandler& handler, const FKey& key, bool isPressed)
	{
		const IPlatformInputDeviceMapper& deviceMapper = IPlatformInputDeviceMapper::Get();
		if (isPressed)
		{
			handler.OnControllerButtonPressed(key.GetFName(), deviceMapper.GetPrimaryPlatformUser(), deviceMapper.GetDefaultInputDevice(), false);
		}
		else
		{
			handler.OnControllerButtonReleased(key.GetFName(), deviceMapper.GetPrimaryPlatformUser(), deviceMapper.GetDefaultInputDevice(), false);
		}
	}

	void SendAxis(FGenericApplicationMessageHandler& handler, const FKey& key, float value)
	{
		const IPlatformInputDeviceMapper& deviceMapper = IPlatformInputDeviceMapper::Get();
		handler.OnControllerAnalog(key.GetFName(), deviceMapper.GetPrimaryPlatformUser(), deviceMapper.GetDefaultInputDevice(), value);
	}

	const Drs::Input::FTrackedHandKeys& GetKeys(int32 handIndex)
	{
		return Drs::Input::GetTrackedHandKeysForHand((handIndex == 0) ? EDrsHand::Left : EDrsHand::Right);
	}
}


namespace Drs::XrPlatform
{
	void FXrHandGestures::OnInstanceCreated(XrInstance instance)
	{
		Instance = instance;
		ActionSet = XR_NULL_HANDLE; // Any earlier set went with the earlier instance.
		bAreMicrogesturesEnabled = IOpenXRHMDModule::Get().IsExtensionEnabled(XR_META_HAND_TRACKING_MICROGESTURES_EXTENSION_NAME);
		DRS_LOG(LogDrsXrHandGestures, Log, "OpenXR microgestures extension (XR_META_hand_tracking_microgestures) enabled: %s.", *LexToString(bAreMicrogesturesEnabled));
	}

	XrActionSet FXrHandGestures::CreateActions()
	{
		DestroyActions();

		// Read here rather than each frame. Release must not be above press, or a press would never be released.
		const UDrsXrPlatformSettings* settings = GetDefault<UDrsXrPlatformSettings>();
		PressThreshold = settings->GesturePressThreshold;
		ReleaseThreshold = FMath::Min(settings->GestureReleaseThreshold, PressThreshold);

		XrActionSetCreateInfo actionSetInfo = { XR_TYPE_ACTION_SET_CREATE_INFO };
		FCStringAnsi::Strncpy(actionSetInfo.actionSetName, "drshandinteraction", XR_MAX_ACTION_SET_NAME_SIZE);
		FCStringAnsi::Strncpy(actionSetInfo.localizedActionSetName, "DRS Hand Interaction", XR_MAX_LOCALIZED_ACTION_SET_NAME_SIZE);
		if (!XR_ENSURE(xrCreateActionSet(Instance, &actionSetInfo, &ActionSet)))
		{
			ActionSet = XR_NULL_HANDLE;
			return XR_NULL_HANDLE;
		}

		HandPaths[0] = ToPath(Instance, TEXT("/user/hand/left"));
		HandPaths[1] = ToPath(Instance, TEXT("/user/hand/right"));

		for (FGesture& gesture : Gestures)
		{
			gesture.ValueAction = CreateHandAction(ActionSet, XR_ACTION_TYPE_FLOAT_INPUT, FString::Printf(TEXT("%hs_value"), gesture.PathName), HandPaths);
			gesture.ReadyAction = CreateHandAction(ActionSet, XR_ACTION_TYPE_BOOLEAN_INPUT, FString::Printf(TEXT("%hs_ready"), gesture.PathName), HandPaths);
		}

		if (bAreMicrogesturesEnabled)
		{
			for (FMicrogesture& microgesture : Microgestures)
			{
				microgesture.Action = CreateHandAction(ActionSet, XR_ACTION_TYPE_BOOLEAN_INPUT, ANSI_TO_TCHAR(microgesture.PathName), HandPaths);
			}
		}

		return ActionSet;
	}

	void FXrHandGestures::SuggestBindings()
	{
		if (ActionSet == XR_NULL_HANDLE)
		{
			return;
		}

		// A runtime rejects the whole suggestion if it doesn't support one of its paths, and then never reports the
		// profile. So fall back, first without the microgestures, then to the pinch value, which every runtime with the
		// profile supports.
		if (bAreMicrogesturesEnabled && SuggestBindings(EBindings::WithMicrogestures))
		{
			DRS_LOG(LogDrsXrHandGestures, Log, "Suggested hand interaction bindings (XR_EXT_hand_interaction), with microgestures.");
		}
		else if (SuggestBindings(EBindings::Gestures))
		{
			DRS_LOG(LogDrsXrHandGestures, Log, "Suggested hand interaction bindings (XR_EXT_hand_interaction)%s.", bAreMicrogesturesEnabled ? TEXT(", but the runtime rejected the microgestures") : TEXT(""));
		}
		else if (SuggestBindings(EBindings::PinchOnly))
		{
			DRS_LOG(LogDrsXrHandGestures, Warning, "The runtime rejected the full hand interaction bindings, so only the pinch value is bound.");
		}
		else
		{
			DRS_LOG(LogDrsXrHandGestures, Warning, "The runtime rejected the hand interaction bindings, so tracked hands may be seen through their joints only.");
		}
	}

	bool FXrHandGestures::SuggestBindings(EBindings bindingSet) const
	{
		const bool pinchOnly = (bindingSet == EBindings::PinchOnly);

		TArray<XrActionSuggestedBinding> bindings;
		for (int32 handIndex = 0; handIndex < 2; ++handIndex)
		{
			const TCHAR* handPath = (handIndex == 0) ? TEXT("/user/hand/left/input") : TEXT("/user/hand/right/input");
			for (const FGesture& gesture : Gestures)
			{
				bindings.Add({ gesture.ValueAction, ToPath(Instance, FString::Printf(TEXT("%s/%hs/value"), handPath, gesture.PathName)) });
				
				if (pinchOnly)
				{
					break; // Pinch is first.
				}

				bindings.Add({ gesture.ReadyAction, ToPath(Instance, FString::Printf(TEXT("%s/%hs/ready_ext"), handPath, gesture.PathName)) });
			}

			if (bindingSet == EBindings::WithMicrogestures)
			{
				for (const FMicrogesture& microgesture : Microgestures)
				{
					bindings.Add({ microgesture.Action, ToPath(Instance, FString::Printf(TEXT("%s/%hs/click"), handPath, microgesture.PathName)) });
				}
			}
		}

		XrInteractionProfileSuggestedBinding suggestedBindings = { XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING };
		suggestedBindings.interactionProfile = ToPath(Instance, TEXT("/interaction_profiles/ext/hand_interaction_ext"));
		suggestedBindings.countSuggestedBindings = bindings.Num();
		suggestedBindings.suggestedBindings = bindings.GetData();

		return XR_SUCCEEDED(xrSuggestInteractionProfileBindings(Instance, &suggestedBindings));
	}

	void FXrHandGestures::Update(XrSession session)
	{
		if (ActionSet == XR_NULL_HANDLE)
		{
			return;
		}

		for (int32 handIndex = 0; handIndex < 2; ++handIndex)
		{
			for (FGesture& gesture : Gestures)
			{
				UpdateGesture(session, gesture, handIndex);
			}

			if (bAreMicrogesturesEnabled)
			{
				for (const FMicrogesture& microgesture : Microgestures)
				{
					UpdateMicrogesture(session, microgesture, handIndex);
				}
			}
		}
	}

	void FXrHandGestures::UpdateGesture(XrSession session, FGesture& gesture, int32 handIndex)
	{
		const TSharedPtr<FGenericApplicationMessageHandler> handler = GetMessageHandler();
		if (!handler.IsValid())
		{
			return;
		}

		const Drs::Input::FTrackedHandGestureKeys& keys = GetKeys(handIndex).*gesture.Keys;

		XrActionStateGetInfo getInfo = { XR_TYPE_ACTION_STATE_GET_INFO };
		getInfo.subactionPath = HandPaths[handIndex];

		// The value and its press. An inactive action (no tracked hand, or a controller in it) releases everything.
		getInfo.action = gesture.ValueAction;
		XrActionStateFloat valueState = { XR_TYPE_ACTION_STATE_FLOAT };
		if (!XR_SUCCEEDED(xrGetActionStateFloat(session, &getInfo, &valueState)) || !valueState.isActive)
		{
			ReleaseGesture(gesture, handIndex);
			return;
		}

		if (valueState.currentState != gesture.SentValue[handIndex])
		{
			gesture.SentValue[handIndex] = valueState.currentState;
			SendAxis(*handler, keys.Axis, valueState.currentState);
		}

		if (gesture.Press[handIndex].Update(valueState.currentState, PressThreshold, ReleaseThreshold))
		{
			SendButton(*handler, keys.Press, gesture.Press[handIndex].bIsPressed);
		}

		// The ready flag. Unbound (the pinch-only fallback) reads as inactive, so it stays released.
		getInfo.action = gesture.ReadyAction;
		XrActionStateBoolean readyState = { XR_TYPE_ACTION_STATE_BOOLEAN };
		const bool isReady = XR_SUCCEEDED(xrGetActionStateBoolean(session, &getInfo, &readyState)) && readyState.isActive && readyState.currentState;
		if (isReady != gesture.bIsReady[handIndex])
		{
			gesture.bIsReady[handIndex] = isReady;
			SendButton(*handler, keys.Ready, isReady);
		}
	}

	void FXrHandGestures::UpdateMicrogesture(XrSession session, const FMicrogesture& microgesture, int32 handIndex) const
	{
		XrActionStateGetInfo getInfo = { XR_TYPE_ACTION_STATE_GET_INFO };
		getInfo.action = microgesture.Action;
		getInfo.subactionPath = HandPaths[handIndex];

		XrActionStateBoolean state = { XR_TYPE_ACTION_STATE_BOOLEAN };
		const bool hasFired = XR_SUCCEEDED(xrGetActionStateBoolean(session, &getInfo, &state)) && state.isActive && state.changedSinceLastSync && state.currentState;
		if (!hasFired)
		{
			return;
		}

		if (const TSharedPtr<FGenericApplicationMessageHandler> handler = GetMessageHandler())
		{
			const FKey& key = GetKeys(handIndex).*microgesture.Key;
			SendButton(*handler, key, true);
			SendButton(*handler, key, false);
		}
	}

	void FXrHandGestures::ReleaseAll()
	{
		for (int32 handIndex = 0; handIndex < 2; ++handIndex)
		{
			for (FGesture& gesture : Gestures)
			{
				ReleaseGesture(gesture, handIndex);
			}
		}
	}

	void FXrHandGestures::ReleaseGesture(FGesture& gesture, int32 handIndex)
	{
		const bool hasHeldInput = gesture.SentValue[handIndex] != 0.0f || gesture.Press[handIndex].bIsPressed || gesture.bIsReady[handIndex];
		const TSharedPtr<FGenericApplicationMessageHandler> handler = hasHeldInput ? GetMessageHandler() : nullptr;
		const Drs::Input::FTrackedHandGestureKeys& keys = GetKeys(handIndex).*gesture.Keys;

		if (gesture.SentValue[handIndex] != 0.0f)
		{
			gesture.SentValue[handIndex] = 0.0f;
			if (handler.IsValid())
			{
				SendAxis(*handler, keys.Axis, 0.0f);
			}
		}

		if (gesture.Press[handIndex].bIsPressed)
		{
			gesture.Press[handIndex].bIsPressed = false;
			if (handler.IsValid())
			{
				SendButton(*handler, keys.Press, false);
			}
		}

		if (gesture.bIsReady[handIndex])
		{
			gesture.bIsReady[handIndex] = false;
			if (handler.IsValid())
			{
				SendButton(*handler, keys.Ready, false);
			}
		}
	}

	void FXrHandGestures::DestroyActions()
	{
		ReleaseAll();

		// Destroying the set destroys its actions.
		if (ActionSet != XR_NULL_HANDLE)
		{
			xrDestroyActionSet(ActionSet);
			ActionSet = XR_NULL_HANDLE;
		}

		for (FGesture& gesture : Gestures)
		{
			gesture.ValueAction = XR_NULL_HANDLE;
			gesture.ReadyAction = XR_NULL_HANDLE;
		}

		for (FMicrogesture& microgesture : Microgestures)
		{
			microgesture.Action = XR_NULL_HANDLE;
		}
	}
}
