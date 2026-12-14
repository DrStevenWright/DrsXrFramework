// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsInput/TrackedHand/DrsTrackedHandKeys.h"

namespace Drs::Input
{
	namespace
	{
		const FName TrackedHandMenuCategory("DrsTrackedHand");

		// NOTE: These key names are serialised into input mapping context assets (and matched against input action
		// IDs), so do not change them lightly.
		FName MakeGestureKeyName(EDrsHand hand, const TCHAR* keyName)
		{
			return FName(*FString::Printf(TEXT("%s_Hand_%s"), (hand == EDrsHand::Left) ? TEXT("Left") : TEXT("Right"), keyName));
		}

		FTrackedHandGestureKeys MakeGestureKeys(EDrsHand hand, const TCHAR* gestureName)
		{
			FTrackedHandGestureKeys keys;
			keys.Axis = FKey(MakeGestureKeyName(hand, *FString::Printf(TEXT("%s_Axis"), gestureName)));
			keys.Press = FKey(MakeGestureKeyName(hand, *FString::Printf(TEXT("%s_Press"), gestureName)));
			keys.Ready = FKey(MakeGestureKeyName(hand, *FString::Printf(TEXT("%s_Ready"), gestureName)));
			return keys;
		}

		void AddGestureKey(EDrsHand hand, const FKey& key, const TCHAR* displayName, const uint32 flags)
		{
			// EKeys::AddKey ensures on a key that is already registered, which would happen if the module were reloaded.
			if (!EKeys::GetKeyDetails(key).IsValid())
			{
				const FText display = FText::FromString(FString::Printf(TEXT("Tracked Hand (%s) %s"), (hand == EDrsHand::Left) ? TEXT("Left") : TEXT("Right"), displayName));
				EKeys::AddKey(FKeyDetails(key, display, flags, TrackedHandMenuCategory));
			}
		}

		void AddGestureKeys(EDrsHand hand, const FTrackedHandGestureKeys& keys, const TCHAR* displayName)
		{
			constexpr uint32 buttonFlags = FKeyDetails::GamepadKey;
			constexpr uint32 axis1DFlags = FKeyDetails::GamepadKey | FKeyDetails::Axis1D;

			AddGestureKey(hand, keys.Axis, *FString::Printf(TEXT("%s Axis"), displayName), axis1DFlags);
			AddGestureKey(hand, keys.Press, *FString::Printf(TEXT("%s Press"), displayName), buttonFlags);
			AddGestureKey(hand, keys.Ready, *FString::Printf(TEXT("%s Ready"), displayName), buttonFlags);
		}

		void RegisterTrackedHand(EDrsHand hand)
		{
			constexpr uint32 buttonFlags = FKeyDetails::GamepadKey;
			const FTrackedHandKeys& keys = GetTrackedHandKeysForHand(hand);

			// Analogue gestures
			AddGestureKeys(hand, keys.Pinch, TEXT("Pinch"));
			AddGestureKeys(hand, keys.AimActivate, TEXT("Aim Activate"));
			AddGestureKeys(hand, keys.Grasp, TEXT("Grasp"));

			// Microgestures
			AddGestureKey(hand, keys.SwipeLeft, TEXT("Swipe Left"), buttonFlags);
			AddGestureKey(hand, keys.SwipeRight, TEXT("Swipe Right"), buttonFlags);
			AddGestureKey(hand, keys.SwipeForward, TEXT("Swipe Forward"), buttonFlags);
			AddGestureKey(hand, keys.SwipeBackward, TEXT("Swipe Backward"), buttonFlags);
			AddGestureKey(hand, keys.ThumbTap, TEXT("Thumb Tap"), buttonFlags);
		}
	}

	FTrackedHandKeys::FTrackedHandKeys(EDrsHand hand)
		: Pinch(MakeGestureKeys(hand, TEXT("Pinch")))
		, AimActivate(MakeGestureKeys(hand, TEXT("AimActivate")))
		, Grasp(MakeGestureKeys(hand, TEXT("Grasp")))
		, SwipeLeft(MakeGestureKeyName(hand, TEXT("SwipeLeft")))
		, SwipeRight(MakeGestureKeyName(hand, TEXT("SwipeRight")))
		, SwipeForward(MakeGestureKeyName(hand, TEXT("SwipeForward")))
		, SwipeBackward(MakeGestureKeyName(hand, TEXT("SwipeBackward")))
		, ThumbTap(MakeGestureKeyName(hand, TEXT("ThumbTap")))
	{
	}

	const FTrackedHandKeys& GetTrackedHandKeysForHand(EDrsHand hand)
	{
		static const FTrackedHandKeys leftKeys(EDrsHand::Left);
		static const FTrackedHandKeys rightKeys(EDrsHand::Right);
		return (hand == EDrsHand::Left) ? leftKeys : rightKeys;
	}

	void RegisterTrackedHandKeys()
	{
		EKeys::AddMenuCategoryDisplayInfo(TrackedHandMenuCategory, INVTEXT("DRS Tracked Hand"), TEXT("GraphEditor.PadEvent_16x"));
		RegisterTrackedHand(EDrsHand::Left);
		RegisterTrackedHand(EDrsHand::Right);
	}

	void UnregisterTrackedHandKeys()
	{
		EKeys::RemoveKeysWithCategory(TrackedHandMenuCategory);
	}
}
