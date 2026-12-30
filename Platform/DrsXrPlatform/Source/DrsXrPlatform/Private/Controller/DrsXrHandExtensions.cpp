// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "Controller/DrsXrHandExtensions.h"

#include "DrsBase/DrsLog.h"
#include "DrsXrPlatform/DrsXrMode.h"
#include "DrsXrPlatform/DrsXrPlatform.h"
#include "DrsXrPlatform/DrsXrPlatformSettings.h"
#include "Engine/Engine.h"
#include "Features/IModularFeatures.h"
#include "IHandTracker.h"
#include "Interfaces/IPluginManager.h"
#include "IOpenXRHMDModule.h"
#include "IXRTrackingSystem.h"
#include "OpenXRCore.h"

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrHandExtensions, Log, All);

// XR_META_simultaneous_hands_and_controllers, which the engine's OpenXR header doesn't declare. The name and the
// structs below follow the OpenXR registry. The structs have DRS-branded names so they can't clash with MetaXR's copy.
#define XR_META_SIMULTANEOUS_HANDS_AND_CONTROLLERS_EXTENSION_NAME "XR_META_simultaneous_hands_and_controllers"

namespace
{
	/** XrSystemSimultaneousHandsAndControllersPropertiesMETA. */
	struct FXrSystemSimultaneousHandsAndControllersProperties
	{
		XrStructureType type = static_cast<XrStructureType>(1000532001);
		void* next = nullptr;
		XrBool32 supportsSimultaneousHandsAndControllers = XR_FALSE;
	};

	/** XrSimultaneousHandsAndControllersTrackingResumeInfoMETA. */
	struct FXrSimultaneousHandsAndControllersResumeInfo
	{
		XrStructureType type = static_cast<XrStructureType>(1000532002);
		const void* next = nullptr;
	};

	/** PFN_xrResumeSimultaneousHandsAndControllersTrackingMETA. */
	using FResumeSimultaneousHandsAndControllersFunction = XrResult(XRAPI_PTR*)(XrSession session, const FXrSimultaneousHandsAndControllersResumeInfo* resumeInfo);
	FResumeSimultaneousHandsAndControllersFunction ResumeSimultaneousHandsAndControllers = nullptr;
}


namespace Drs::XrPlatform
{
	FXrHandExtensions::FXrHandExtensions()
	{
		// At PostConfigInit, only -noHMD is known.
		if (!Drs::XrPlatform::IsXrDisabledByCommandLine())
		{
			RegisterOpenXRExtensionModularFeature();
		}
	}

	FXrHandExtensions::~FXrHandExtensions()
	{
		IModularFeatures::Get().UnregisterModularFeature(GetModularFeatureName(), this);
	}

	//------------------------------------------------------------------
	// State
	//------------------------------------------------------------------

	bool FXrHandExtensions::IsHandTrackingAvailable() const
	{
		if (!HandTrackingAvailable.IsSet())
		{
			HandTrackingAvailable = DetermineHandTrackingAvailability();
		}

		return HandTrackingAvailable.Get(false);
	}

	//------------------------------------------------------------------
	// OpenXR callbacks
	//------------------------------------------------------------------

	bool FXrHandExtensions::GetOptionalExtensions(TArray<const ANSICHAR*>& outExtensions)
	{
		outExtensions.Add(XR_EXT_HAND_INTERACTION_EXTENSION_NAME);
		outExtensions.Add(XR_FB_HAND_TRACKING_AIM_EXTENSION_NAME);
		outExtensions.Add(XR_META_SIMULTANEOUS_HANDS_AND_CONTROLLERS_EXTENSION_NAME);
		outExtensions.Add(XR_META_HAND_TRACKING_MICROGESTURES_EXTENSION_NAME);

		return true;
	}

	void FXrHandExtensions::PostCreateInstance(XrInstance inInstance)
	{
		const IOpenXRHMDModule& openXr = IOpenXRHMDModule::Get();

		// The aim state comes with the hand joints (XR_EXT_hand_tracking, which the engine's OpenXRHandTracking requests).
		bIsAimEnabled =
			openXr.IsExtensionEnabled(XR_FB_HAND_TRACKING_AIM_EXTENSION_NAME)
			&& openXr.IsExtensionEnabled(XR_EXT_HAND_TRACKING_EXTENSION_NAME)
			&& XR_ENSURE(xrGetInstanceProcAddr(inInstance, "xrCreateHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction*>(&CreateHandTracker)))
			&& XR_ENSURE(xrGetInstanceProcAddr(inInstance, "xrDestroyHandTrackerEXT", reinterpret_cast<PFN_xrVoidFunction*>(&DestroyHandTracker)))
			&& XR_ENSURE(xrGetInstanceProcAddr(inInstance, "xrLocateHandJointsEXT", reinterpret_cast<PFN_xrVoidFunction*>(&LocateHandJoints)));

		DRS_LOG(LogDrsXrHandExtensions, Log, "OpenXR hand aim extension (XR_FB_hand_tracking_aim) enabled: %s.", *LexToString(bIsAimEnabled));
		
		bIsSimultaneousHandsAndControllersEnabled = openXr.IsExtensionEnabled(XR_META_SIMULTANEOUS_HANDS_AND_CONTROLLERS_EXTENSION_NAME)
			&& XR_ENSURE(xrGetInstanceProcAddr(inInstance, "xrResumeSimultaneousHandsAndControllersTrackingMETA", reinterpret_cast<PFN_xrVoidFunction*>(&ResumeSimultaneousHandsAndControllers)));

		DRS_LOG(LogDrsXrHandExtensions, Log, "Simultaneous hands and controllers extension (XR_META_simultaneous_hands_and_controllers) enabled: %s.", *LexToString(bIsSimultaneousHandsAndControllersEnabled));

		DRS_LOG(LogDrsXrHandExtensions, Log, "OpenXR hand interaction profile (XR_EXT_hand_interaction) enabled: %s.", *LexToString(openXr.IsExtensionEnabled(XR_EXT_HAND_INTERACTION_EXTENSION_NAME)));
		
		HandGestures.OnInstanceCreated(inInstance);
	}

	bool FXrHandExtensions::UsesHandInteraction() const
	{
		return IOpenXRHMDModule::Get().IsExtensionEnabled(XR_EXT_HAND_INTERACTION_EXTENSION_NAME)
			&& UDrsXrPlatformSettings::ParseHandTrackingSupport() != EDrsXrHandTrackingSupport::ControllersOnly;
	}

	const void* FXrHandExtensions::OnCreateSession(XrInstance inInstance, XrSystemId inSystem, const void* inNext)
	{
		// An enabled extension doesn't mean the device supports it, so check the system properties too.
		XrSystemHandTrackingPropertiesEXT handTrackingProperties = { XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT };
		
		FXrSystemSimultaneousHandsAndControllersProperties simultaneousProperties;
		if (bIsSimultaneousHandsAndControllersEnabled)
		{
			handTrackingProperties.next = &simultaneousProperties;
		}

		XrSystemProperties systemProperties = { XR_TYPE_SYSTEM_PROPERTIES, &handTrackingProperties };
		const bool hasProperties = XR_ENSURE(xrGetSystemProperties(inInstance, inSystem, &systemProperties));
		bIsHandTrackingSupported = hasProperties && handTrackingProperties.supportsHandTracking == XR_TRUE;
		bSimultaneousHandsAndControllersSupported = hasProperties && bIsSimultaneousHandsAndControllersEnabled && simultaneousProperties.supportsSimultaneousHandsAndControllers == XR_TRUE;

		return inNext;
	}

	void FXrHandExtensions::PostCreateSession(XrSession inSession)
	{
		Session = inSession;

		// The runtime gives the aim state only to a call to xrLocateHandJointsEXT that asks for it. The engine's
		// OpenXRHandTracking plugin doesn't ask, and (as of UE 5.8) lets no other plugin add to its call or use its hand
		// trackers. So the hand extensions plugin creates its own, and locates them in UpdateDeviceLocations.
		if (bIsAimEnabled && bIsHandTrackingSupported)
		{
			const XrHandEXT hands[] = { XR_HAND_LEFT_EXT, XR_HAND_RIGHT_EXT };
			for (int32 handIndex = 0; handIndex < 2; ++handIndex)
			{
				XrHandTrackerCreateInfoEXT createInfo = { XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT };
				createInfo.hand = hands[handIndex];
				createInfo.handJointSet = XR_HAND_JOINT_SET_DEFAULT_EXT;
				if (!XR_ENSURE(CreateHandTracker(Session, &createInfo, &HandAimTrackers[handIndex])))
				{
					DestroyHandAimTrackers();
					break;
				}
			}
		}
	}

	void FXrHandExtensions::OnDestroySession(XrSession inSession)
	{
		HandGestures.DestroyActions();
		DestroyHandAimTrackers();
		Session = XR_NULL_HANDLE;
		MixedControllerModesEnabled.Reset();
		HandTrackingAvailable.Reset(); // The next session may be on another device (e.g. VR Preview in the editor).
		OnSessionDestroyed.Broadcast();
	}

	void FXrHandExtensions::OnEvent(XrSession inSession, const XrEventDataBaseHeader* inHeader)
	{
		if (inHeader->type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
		{
			// SYNCHRONIZED is the first point where the mixed modes OpenXR function can succeed.
			// FOCUSED gives a second chance if that fails.
			const XrSessionState state = reinterpret_cast<const XrEventDataSessionStateChanged&>(*inHeader).state;
			if (state == XR_SESSION_STATE_SYNCHRONIZED || state == XR_SESSION_STATE_FOCUSED)
			{
				EnableMixedControllerModes();
			}

			// Actions are synced only while focused, so release the gestures rather than leave them held.
			if (state != XR_SESSION_STATE_FOCUSED)
			{
				HandGestures.ReleaseAll();
			}
		}
		else if (inHeader->type == XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED)
		{
			// Only sent for profiles the app suggested bindings for.
			OnInteractionProfilesChanged.Broadcast();
		}
	}

	void FXrHandExtensions::UpdateDeviceLocations(XrSession inSession, XrTime displayTime, XrSpace trackingSpace)
	{
		if (HandAimTrackers[0] == XR_NULL_HANDLE)
		{
			return;
		}

		// The hand aim, located in tracking space with the joints.
		for (int32 handIndex = 0; handIndex < 2; ++handIndex)
		{
			XrHandTrackingAimStateFB aimState = { XR_TYPE_HAND_TRACKING_AIM_STATE_FB };
			XrHandJointLocationsEXT jointLocations = { XR_TYPE_HAND_JOINT_LOCATIONS_EXT, &aimState };
			jointLocations.jointCount = XR_HAND_JOINT_COUNT_EXT;
			jointLocations.jointLocations = JointLocations;

			XrHandJointsLocateInfoEXT locateInfo = { XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT };
			locateInfo.baseSpace = trackingSpace;
			locateInfo.time = displayTime;

			const bool isLocated = XR_SUCCEEDED(LocateHandJoints(HandAimTrackers[handIndex], &locateInfo, &jointLocations));
			bIsAimValid[handIndex] = isLocated && jointLocations.isActive && (aimState.status & XR_HAND_TRACKING_AIM_VALID_BIT_FB);
			if (bIsAimValid[handIndex])
			{
				AimPoses[handIndex] = aimState.aimPose;
			}
		}
	}

	void FXrHandExtensions::AttachActionSets(TSet<XrActionSet>& outActionSets)
	{
		// Called once per session, before OnActionSetAttach.
		if (UsesHandInteraction())
		{
			const XrActionSet actionSet = HandGestures.CreateActions();
			if (actionSet != XR_NULL_HANDLE)
			{
				outActionSets.Add(actionSet);
			}
		}
	}

	const void* FXrHandExtensions::OnActionSetAttach(XrSessionActionSetsAttachInfo inAttachInfo, const void* inNext)
	{
		// Guaranteed to run after all other plugins' AttachActionSets, meaning that bindings suggested here take precedence
		// over those from vendor plugins.
		HandGestures.SuggestBindings();

		return inNext;
	}

	void FXrHandExtensions::GetActiveActionSetsForSync(TArray<XrActiveActionSet>& outActiveSets)
	{
		if (HandGestures.GetActionSet() != XR_NULL_HANDLE)
		{
			outActiveSets.Add({ HandGestures.GetActionSet(), XR_NULL_PATH });
		}
	}

	void FXrHandExtensions::PostSyncActions(XrSession inSession)
	{
		HandGestures.Update(inSession);
	}

	//------------------------------------------------------------------
	// Mixed controller modes
	//------------------------------------------------------------------

	void FXrHandExtensions::EnableMixedControllerModes()
	{
		if (MixedControllerModesEnabled.IsSet())
		{
			return;
		}

		if (!(IsHandTrackingAvailable() && bSimultaneousHandsAndControllersSupported && Session != XR_NULL_HANDLE))
		{
			DRS_LOG(LogDrsXrHandExtensions, Log, "Mixed controller modes not supported.");
			MixedControllerModesEnabled = false;

			return;
		}

		// A vendor plugin may pause simultaneous hands and controllers when a session is created (MetaXR does, and nothing
		// else resumes it), so this runs even then. Resuming twice is harmless.
		const FXrSimultaneousHandsAndControllersResumeInfo resumeInfo;
		if (XR_SUCCEEDED(ResumeSimultaneousHandsAndControllers(Session, &resumeInfo)))
		{
			DRS_LOG(LogDrsXrHandExtensions, Log, "Mixed controller modes enabled.");
			MixedControllerModesEnabled = true;
		}
		else
		{
			// Left unset, so it is retried when the session is focused. Meanwhile, both hands share one mode.
			DRS_LOG(LogDrsXrHandExtensions, Warning, "Failed to enable mixed controller modes.");
		}
	}

	//------------------------------------------------------------------
	// Hand tracking
	//------------------------------------------------------------------

	bool FXrHandExtensions::HasTrackedHandAimPose() const
	{
		// The generic OpenXR aim pose is unusable for tracked hands (at the time of writing), so only the runtime's
		// hand aim (XR_FB_hand_tracking_aim) counts.
		return IsHandTrackingAvailable() && HandAimTrackers[0] != XR_NULL_HANDLE;
	}

	bool FXrHandExtensions::GetTrackedHandAimPose(EDrsHand hand, FTransform& outWorldTransform) const
	{
		const int32 handIndex = (hand == EDrsHand::Left) ? 0 : 1;
		const IXRTrackingSystem* trackingSystem = GEngine ? GEngine->XRSystem.Get() : nullptr;
		if (trackingSystem == nullptr || !bIsAimValid[handIndex])
		{
			return false;
		}

		outWorldTransform = ToFTransform(AimPoses[handIndex], trackingSystem->GetWorldToMetersScale()) * trackingSystem->GetTrackingToWorldTransform();

		return true;
	}

	TOptional<bool> FXrHandExtensions::DetermineHandTrackingAvailability() const
	{
		if (UDrsXrPlatformSettings::ParseHandTrackingSupport() == EDrsXrHandTrackingSupport::ControllersOnly)
		{
			DRS_LOG(LogDrsXrHandExtensions, Log, "Hand tracking not available: the project supports controllers only (XR Platform settings).");
			return false;
		}

		const TSharedPtr<IPlugin> handTrackingPlugin = IPluginManager::Get().FindPlugin(TEXT("OpenXRHandTracking"));
		if (!(handTrackingPlugin.IsValid() && handTrackingPlugin->IsEnabled()))
		{
			DRS_LOG(LogDrsXrHandExtensions, Log, "Hand tracking not available: the OpenXRHandTracking plugin is not enabled.");
			return false;
		}

		const TOptional<bool> isSupported = IsHandTrackingSupportedForDevice();
		if (!isSupported.IsSet())
		{
			return {}; // Not known until the OpenXR session exists. Ask again on the next call.
		}

		if (!isSupported.GetValue())
		{
			DRS_LOG(LogDrsXrHandExtensions, Log, "Hand tracking not available: the OpenXR runtime or device does not support it.");
			return false;
		}

		DRS_LOG(LogDrsXrHandExtensions, Log, "Hand tracking available.");

		return true;
	}

	TOptional<bool> FXrHandExtensions::IsHandTrackingSupportedForDevice() const
	{
		if (Session == XR_NULL_HANDLE)
		{
			return {};
		}

		// The engine's OpenXRHandTracking plugin needs XR_EXT_hand_tracking.
		if (IOpenXRHMDModule::Get().IsExtensionEnabled(XR_EXT_HAND_TRACKING_EXTENSION_NAME))
		{
			if (const IHandTracker* handTracker = GetEngineHandTracker())
			{
				return handTracker->IsHandTrackingStateValid();
			}
		}

		return false;
	}

	const IHandTracker* FXrHandExtensions::GetEngineHandTracker() const
	{
		if (EngineHandTracker == nullptr)
		{
			static const FName openXrHandTrackerName(TEXT("OpenXRHandTracking"));
			for (const IHandTracker* handTracker : IModularFeatures::Get().GetModularFeatureImplementations<IHandTracker>(IHandTracker::GetModularFeatureName()))
			{
				if (handTracker && handTracker->GetHandTrackerDeviceTypeName() == openXrHandTrackerName)
				{
					EngineHandTracker = handTracker;
					break;
				}
			}
		}

		return EngineHandTracker;
	}

	void FXrHandExtensions::DestroyHandAimTrackers()
	{
		for (int32 handIndex = 0; handIndex < 2; ++handIndex)
		{
			if (HandAimTrackers[handIndex] != XR_NULL_HANDLE)
			{
				DestroyHandTracker(HandAimTrackers[handIndex]);
				HandAimTrackers[handIndex] = XR_NULL_HANDLE;
			}

			bIsAimValid[handIndex] = false;
		}
	}
}
