// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsBase/DrsHand.h"
#include "HAL/IConsoleManager.h"

namespace Drs
{
	/**
	 * A console variable wrapper that is also a single source of truth in code. It registers the variable, reads and
	 * sets it, and broadcasts every change, whether set from code, the console or an ini file. Declare these wrappers
	 * at file or namespace scope just like a TAutoConsoleVariable. Reads and changes are for the game thread.
	 *
	 *     Drs::TConsoleVar<bool> DebugHands(TEXT("Drs.XrGame.DebugHands"), false, TEXT("Draw the hand joints."));
	 *     if (DebugHands.Get()) { ... }
	 *     DebugHands.OnChanged().AddUObject(this, &UMyComponent::HandleDebugHandsChanged);
	 */
	template <typename T>
	class TConsoleVar
	{
	public:
		using FOnChanged = TMulticastDelegate<void(const T&)>;

		TConsoleVar(const TCHAR* name, const T& defaultValue, const TCHAR* help, EConsoleVariableFlags flags = ECVF_Default)
			: Variable(name, defaultValue, help, flags)
		{
			Variable->OnChangedDelegate().AddRaw(this, &TConsoleVar::HandleChanged);
		}

		/** The variable holds a delegate bound to this object, so it must not move. */
		TConsoleVar(const TConsoleVar&) = delete;
		TConsoleVar& operator=(const TConsoleVar&) = delete;

		/** The variable's name, as typed in the console. */
		FString GetName() const { return IConsoleManager::Get().FindConsoleObjectName(Variable.AsVariable()); }

		/** Gets the current value of this console variable. */
		T Get() const { return Variable.GetValueOnGameThread(); }

		/** Sets the variable as code does, which an ini file or the console can override later. */
		void Set(const T& value) { Variable->Set(*LexToString(value), ECVF_SetByCode); }

		/** Delegate broadcast with the new value whenever the variable changes. */
		FOnChanged& OnChanged() { return Changed; }

		/** Returns the wrapped console variable. */
		IConsoleVariable* AsVariable() const { return Variable.AsVariable(); }

	private:
		void HandleChanged(IConsoleVariable*)
		{
			Changed.Broadcast(Get());
		}

		TAutoConsoleVariable<T> Variable;
		FOnChanged Changed;
	};

	
	/**
	 * A console variable wrapper designed for hand-based features. It can apply to a specific hand or both hands.
	 * These permutations are typed as "Off", "Left", "Right" or "Both" in the console variable parameters (case-insensitive).
	 * Use it for per-hand debug switches. Like TConsoleVar, it registers the variable and broadcasts every change. The
	 * hands are parsed only when the variable changes, so Get is cheap enough to call every frame, on the game thread.
	 */
	class DRSBASE_API FHandConsoleVar
	{
	public:
		using FOnChanged = TMulticastDelegate<void(EDrsHandMask)>;

		FHandConsoleVar(const TCHAR* name, EDrsHandMask defaultHands, const TCHAR* help, EConsoleVariableFlags flags = ECVF_Default);
		FHandConsoleVar(const FHandConsoleVar&) = delete;
		FHandConsoleVar& operator=(const FHandConsoleVar&) = delete;

		/** The hands the variable is set for. An unrecognised value counts as Off. */
		EDrsHandMask Get() const { return Hands; }

		/** Whether the variable is set for this hand. */
		bool IsSet(const EDrsHand hand) const { return Drs::Contains(Get(), hand); }

		/** Whether the variable is set for this hand and not the other. */
		bool IsSetOnly(const EDrsHand hand) const { return Get() == Drs::ToMask(hand); }

		/** Sets or clears the variable for one or more hands. */
		void Set(const EDrsHandMask hands);

		/** Sets or clears the variable for a specific hand, leaving the other as it is. */
		void Set(const EDrsHand hand, const bool isSet);

		/** Flips the console variable's value for a specific hand. */
		void Toggle(const EDrsHand hand) { Set(hand, !IsSet(hand)); }

		/** Broadcast with the new hands whenever the variable changes. */
		FOnChanged& OnChanged() { return Changed; }

		/** Returns the console variable's parameters as a string. */
		static const TCHAR* ToValueString(const EDrsHandMask hands);

		/** Returns the console variable's parameters as an enum mask. */
		static EDrsHandMask FromValueString(const FString& value);

	private:
		void HandleChanged(IConsoleVariable*);

		TAutoConsoleVariable<FString> Variable;
		FOnChanged Changed;

		// The variable's value, parsed when it changes.
		EDrsHandMask Hands = EDrsHandMask::None;
	};
}
