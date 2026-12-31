// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPlatform/Controller/DrsXrControllerMonitor.h"

#include "DrsBase/DrsLog.h"
#include "DrsXrPlatform/DrsXrPlatform.h"

DEFINE_LOG_CATEGORY_STATIC(LogDrsXrControllerMonitor, Log, All);

namespace Drs::XrPlatform
{
	namespace
	{
		FString ToString(EDrsXrControllerMode mode)
		{
			return StaticEnum<EDrsXrControllerMode>()->GetNameStringByValue(static_cast<int64>(mode));
		}

		/** Whether a predicate holds for every hand in the mask. False for 'None', which names no hand to query. */
		template <typename PredicateType>
		bool IsTrueForAllHands(EDrsHandMask hands, PredicateType predicate)
		{
			if (hands == EDrsHandMask::None)
			{
				return false;
			}

			return (!Drs::Contains(hands, EDrsHand::Left) || predicate(EDrsHand::Left)) && (!Drs::Contains(hands, EDrsHand::Right) || predicate(EDrsHand::Right));
		}
	}

	void FXrControllerMonitor::SetProfiles(const FString& leftProfile, const FString& rightProfile)
	{
		SetProfile(LeftState, LeftProfileMode, TEXT("Left"), leftProfile);
		SetProfile(RightState, RightProfileMode, TEXT("Right"), rightProfile);
	}

	void FXrControllerMonitor::SetProfile(FDrsXrControllerState& state, EDrsXrControllerMode& profileMode, const TCHAR* handName, const FString& profile)
	{
		if (state.ProfilePath == profile)
		{
			return;
		}

		profileMode = Drs::XrInteractionProfiles::DetermineControllerMode(profile);
		DRS_LOG(LogDrsXrControllerMonitor, Log, "%s interaction profile: '%s' -> '%s' (%s).", handName, *state.ProfilePath, *profile, *ToString(profileMode));
		state.ProfilePath = profile;

		if (profileMode == EDrsXrControllerMode::PhysicalController && profile != state.PhysicalControllerProfilePath)
		{
			state.PhysicalControllerProfilePath = profile;
			bPhysicalControllerProfileChanged = true;
		}
	}

	bool FXrControllerMonitor::Update(float deltaTime)
	{
		const TOptional<EDrsXrControllerMode> leftCandidate = GetCandidateMode(EDrsHand::Left);
		const TOptional<EDrsXrControllerMode> rightCandidate = GetCandidateMode(EDrsHand::Right);

		EDrsXrControllerMode leftMode;
		EDrsXrControllerMode rightMode;

		if (Source.AreMixedControllerModesEnabled())
		{
			// Each hand takes its own candidate mode, or keeps its current one.
			leftMode = leftCandidate.Get(LeftState.Mode);
			rightMode = rightCandidate.Get(RightState.Mode);
		}
		else
		{
			// One mode for both hands. A physical controller on either hand wins.
			auto isEitherHand = [&leftCandidate, &rightCandidate](EDrsXrControllerMode candidate)
			{
				return (leftCandidate.IsSet() && leftCandidate.GetValue() == candidate) || (rightCandidate.IsSet() && rightCandidate.GetValue() == candidate);
			};

			EDrsXrControllerMode mode = LeftState.Mode;
			if (isEitherHand(EDrsXrControllerMode::PhysicalController))
			{
				mode = EDrsXrControllerMode::PhysicalController;
			}
			else if (isEitherHand(EDrsXrControllerMode::TrackedHand))
			{
				mode = EDrsXrControllerMode::TrackedHand;
			}

			leftMode = mode;
			rightMode = mode;
		}

		auto setMode = [](FDrsXrControllerState& state, EDrsXrControllerMode mode, const TCHAR* handName)
		{
			if (mode == state.Mode)
			{
				return false;
			}

			DRS_LOG(LogDrsXrControllerMonitor, Log, "%s controller mode: %s (interaction profile: '%s').", handName, *ToString(mode), *state.ProfilePath);
			state.Mode = mode;

			return true;
		};

		const bool hasLeftModeChanged = setMode(LeftState, leftMode, TEXT("Left"));
		const bool hasRightModeChanged = setMode(RightState, rightMode, TEXT("Right"));

		UpdatePresence(LeftState, LeftPresence, EDrsHand::Left, TEXT("Left"), deltaTime);
		UpdatePresence(RightState, RightPresence, EDrsHand::Right, TEXT("Right"), deltaTime);

		const bool hasChanged = hasLeftModeChanged || hasRightModeChanged || bPhysicalControllerProfileChanged;
		bPhysicalControllerProfileChanged = false;

		return hasChanged;
	}

	void FXrControllerMonitor::UpdatePresence(const FDrsXrControllerState& state, FControllerPresence& presence, EDrsHand hand, const TCHAR* handName, float deltaTime)
	{
		// Physical controllers turn active once their grip is tracked, and inactive after a while without their profile.
		if (GetProfileMode(hand) == EDrsXrControllerMode::PhysicalController)
		{
			presence.TimeWithoutPhysicalControllerProfile = 0.0f;
			if (!presence.bPhysicalControllerActive && Source.IsPhysicalControllerGripTracked(hand))
			{
				DRS_LOG(LogDrsXrControllerMonitor, Log, "%s physical controller active.", handName);
				presence.bPhysicalControllerActive = true;
			}
		}
		else if (presence.bPhysicalControllerActive)
		{
			presence.TimeWithoutPhysicalControllerProfile += deltaTime;
			if (presence.TimeWithoutPhysicalControllerProfile >= PhysicalControllerInactiveDelay)
			{
				DRS_LOG(LogDrsXrControllerMonitor, Log, "%s physical controller inactive (controller profile: '%s', current profile: '%s').", handName, *state.PhysicalControllerProfilePath, *state.ProfilePath);
				presence.bPhysicalControllerActive = false;
				presence.TimeWithoutPhysicalControllerProfile = 0.0f;
			}
		}

		// A tracked hand counts as present once its joints have been tracked in tracked-hand mode.
		if (state.Mode != EDrsXrControllerMode::TrackedHand)
		{
			presence.bTrackedHandSeen = false;
		}
		else if (!presence.bTrackedHandSeen && Source.IsTrackedHandJointTracked(hand))
		{
			DRS_LOG(LogDrsXrControllerMonitor, Log, "%s tracked hand seen.", handName);
			presence.bTrackedHandSeen = true;
		}
	}

	TOptional<EDrsXrControllerMode> FXrControllerMonitor::GetCandidateMode(EDrsHand hand) const
	{
		const EDrsXrControllerMode profileMode = GetProfileMode(hand);
		if (profileMode != EDrsXrControllerMode::Unknown)
		{
			return profileMode;
		}

		// No profile, so the runtime isn't saying. Tracked joints mean tracked-hand mode.
		if (Source.CanTrackHands() && Source.IsTrackedHandJointTracked(hand))
		{
			return EDrsXrControllerMode::TrackedHand;
		}

		return {}; // Keep the current mode: joint dropouts never change it.
	}

	void FXrControllerMonitor::Reset()
	{
		LeftState = FDrsXrControllerState();
		RightState = FDrsXrControllerState();
		LeftProfileMode = EDrsXrControllerMode::Unknown;
		RightProfileMode = EDrsXrControllerMode::Unknown;
		LeftPresence = FControllerPresence();
		RightPresence = FControllerPresence();
		bPhysicalControllerProfileChanged = false;
	}

	bool FXrControllerMonitor::IsControllerPresent(EDrsHandMask hands) const
	{
		return IsTrueForAllHands(hands, [this](EDrsHand hand)
		{
			const FControllerPresence& presence = GetPresence(hand);
			return presence.bPhysicalControllerActive || presence.bTrackedHandSeen;
		});
	}

	bool FXrControllerMonitor::IsHandTracked(EDrsHandMask hands) const
	{
		return IsTrueForAllHands(hands, [this](EDrsHand hand) { return GetState(hand).Mode == EDrsXrControllerMode::TrackedHand; });
	}

	bool FXrControllerMonitor::IsPhysicalControllerActive(EDrsHandMask hands) const
	{
		return IsTrueForAllHands(hands, [this](EDrsHand hand) { return GetPresence(hand).bPhysicalControllerActive; });
	}
}
