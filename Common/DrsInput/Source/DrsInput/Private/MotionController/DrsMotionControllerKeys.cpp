// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsInput/MotionController/DrsMotionControllerKeys.h"

namespace Drs::Input
{
	namespace
	{
		const FName MenuCategory("DrsMotionController");

		// NOTE: These key names are serialised into input mapping context assets (and matched against input action
		// IDs), so do not change them lightly.
		FMotionInputKey MakeControllerKey(EDrsHand hand, const char* keyName, const char* displayName)
		{
			const bool isLeft = (hand == EDrsHand::Left);
			const FString sideName = FString::Printf(TEXT("%hs_%hs"), isLeft ? "Left" : "Right", keyName);
			const FString display = FString::Printf(TEXT("Motion Controller (%s) %hs"), isLeft ? TEXT("Left") : TEXT("Right"), displayName);
			return FMotionInputKey(FName(*sideName), display);
		}

		void AddControllerKey(const FMotionInputKey& key, const uint32 flags)
		{
			// EKeys::AddKey ensures on a key that is already registered, which would happen if the module were reloaded.
			if (!EKeys::GetKeyDetails(key.InputKey).IsValid())
			{
				EKeys::AddKey(FKeyDetails(key.InputKey, FText::FromString(key.DisplayName), flags, MenuCategory));
			}
		}

		void RegisterControllerHand(const FMotionControllerHandKeys& keys)
		{
			constexpr uint32 buttonFlags = FKeyDetails::GamepadKey;
			constexpr uint32 axis1DFlags = FKeyDetails::GamepadKey | FKeyDetails::Axis1D;
			constexpr uint32 axis2DFlags = FKeyDetails::GamepadKey | FKeyDetails::Axis2D;

			AddControllerKey(keys.Menu, buttonFlags);
			AddControllerKey(keys.Grip, buttonFlags);
			AddControllerKey(keys.GripAxis, axis1DFlags);
			AddControllerKey(keys.Trigger, buttonFlags);
			AddControllerKey(keys.TriggerTouch, buttonFlags);
			AddControllerKey(keys.TriggerAxis, axis1DFlags);
			AddControllerKey(keys.Button1, buttonFlags);
			AddControllerKey(keys.Button1Touch, buttonFlags);
			AddControllerKey(keys.Button2, buttonFlags);
			AddControllerKey(keys.Button2Touch, buttonFlags);
			AddControllerKey(keys.Thumb, buttonFlags);
			AddControllerKey(keys.ThumbTouch, buttonFlags);

			// The X and Y keys must be added before the 2D key that pairs them.
			AddControllerKey(keys.ThumbstickX, axis1DFlags);
			AddControllerKey(keys.ThumbstickY, axis1DFlags);
			EKeys::AddPairedKey(
				FKeyDetails(keys.Thumbstick2D.InputKey, FText::FromString(keys.Thumbstick2D.DisplayName), axis2DFlags, MenuCategory),
				keys.ThumbstickX.InputKey,
				keys.ThumbstickY.InputKey);
		}
	}

	FMotionControllerHandKeys::FMotionControllerHandKeys(EDrsHand hand)
		: Menu(MakeControllerKey(hand, "Menu_Press", "Menu Button"))
		, Grip(MakeControllerKey(hand, "Grip_Press", "Grip Button"))
		, GripAxis(MakeControllerKey(hand, "Grip_Axis", "Grip Axis"))
		, Trigger(MakeControllerKey(hand, "Trigger_Press", "Trigger Button"))
		, TriggerTouch(MakeControllerKey(hand, "Trigger_Touch", "Trigger Touch"))
		, TriggerAxis(MakeControllerKey(hand, "Trigger_Axis", "Trigger Axis"))
		, Button1(MakeControllerKey(hand, "Button1_Press", "Face Button 1"))
		, Button1Touch(MakeControllerKey(hand, "Button1_Touch", "Face Button 1 Touch"))
		, Button2(MakeControllerKey(hand, "Button2_Press", "Face Button 2"))
		, Button2Touch(MakeControllerKey(hand, "Button2_Touch", "Face Button 2 Touch"))
		, Thumb(MakeControllerKey(hand, "Thumb_Press", "Thumbstick Button"))
		, ThumbTouch(MakeControllerKey(hand, "Thumb_Touch", "Thumbstick Touch"))
		, ThumbstickX(MakeControllerKey(hand, "Thumbstick_X", "Thumbstick X"))
		, ThumbstickY(MakeControllerKey(hand, "Thumbstick_Y", "Thumbstick Y"))
		, Thumbstick2D(MakeControllerKey(hand, "Thumbstick_2D", "Thumbstick 2D"))
	{
	}

	const FMotionControllerHandKeys& GetMotionControllerKeysForHand(EDrsHand hand)
	{
		static const FMotionControllerHandKeys leftKeys(EDrsHand::Left);
		static const FMotionControllerHandKeys rightKeys(EDrsHand::Right);
		return (hand == EDrsHand::Left) ? leftKeys : rightKeys;
	}

	void RegisterMotionControllerKeys()
	{
		EKeys::AddMenuCategoryDisplayInfo(MenuCategory, INVTEXT("DRS Motion Controller"), TEXT("GraphEditor.PadEvent_16x"));
		RegisterControllerHand(GetMotionControllerKeysForHand(EDrsHand::Left));
		RegisterControllerHand(GetMotionControllerKeysForHand(EDrsHand::Right));
	}

	void UnregisterMotionControllerKeys()
	{
		EKeys::RemoveKeysWithCategory(MenuCategory);
	}
}
