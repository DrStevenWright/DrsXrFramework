// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsBase/DrsConsoleVar.h"

namespace Drs
{
	FHandConsoleVar::FHandConsoleVar(const TCHAR* name, EDrsHandMask defaultHands, const TCHAR* help, EConsoleVariableFlags flags)
		: Variable(name, ToValueString(defaultHands), help, flags)
	{
		// From the variable rather than the default, in case it was set before it was registered.
		Hands = FromValueString(Variable.GetValueOnGameThread());
		Variable->OnChangedDelegate().AddRaw(this, &FHandConsoleVar::HandleChanged);
	}

	void FHandConsoleVar::Set(const EDrsHandMask hands)
	{
		Variable->Set(ToValueString(hands), ECVF_SetByCode);
	}

	void FHandConsoleVar::Set(const EDrsHand hand, const bool isSet)
	{
		const EDrsHandMask handMask = Drs::ToMask(hand);
		Set(isSet ? (Get() | handMask) : (Get() & ~handMask));
	}

	const TCHAR* FHandConsoleVar::ToValueString(EDrsHandMask hands)
	{
		switch (hands)
		{
		case EDrsHandMask::Left:
			return TEXT("Left");
		case EDrsHandMask::Right:
			return TEXT("Right");
		case EDrsHandMask::Both:
			return TEXT("Both");
		default:
			return TEXT("Off");
		}
	}

	EDrsHandMask FHandConsoleVar::FromValueString(const FString& value)
	{
		if (value.Equals(TEXT("Left"), ESearchCase::IgnoreCase))
		{
			return EDrsHandMask::Left;
		}

		if (value.Equals(TEXT("Right"), ESearchCase::IgnoreCase))
		{
			return EDrsHandMask::Right;
		}

		if (value.Equals(TEXT("Both"), ESearchCase::IgnoreCase))
		{
			return EDrsHandMask::Both;
		}

		return EDrsHandMask::None;
	}

	void FHandConsoleVar::HandleChanged(IConsoleVariable* variable)
	{
		Hands = FromValueString(variable->GetString());
		Changed.Broadcast(Hands);
	}
}
