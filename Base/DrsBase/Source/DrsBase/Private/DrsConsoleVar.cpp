// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsBase/DrsConsoleVar.h"

namespace Drs
{
	FHandConsoleVar::FHandConsoleVar(const TCHAR* name, EDrsHandMask defaultHands, const TCHAR* help, EConsoleVariableFlags flags)
		: Variable(name, ToValueString(defaultHands), help, flags)
	{
		Variable->OnChangedDelegate().AddRaw(this, &FHandConsoleVar::HandleChanged);
	}

	EDrsHandMask FHandConsoleVar::Get() const
	{
		return FromValueString(Variable.GetValueOnGameThread());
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

	void FHandConsoleVar::HandleChanged(IConsoleVariable*)
	{
		Changed.Broadcast(Get());
	}
}
