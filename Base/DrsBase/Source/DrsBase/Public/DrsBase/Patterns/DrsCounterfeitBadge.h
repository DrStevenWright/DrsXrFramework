// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "Misc/Build.h"

#include "DrsBase/Patterns/DrsBadge.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace Drs
{
	/**
	 * Counterfeits any TBadge, to allow it to be called from test code without breaking encapsulation.
	 * 
	 * e.g. hand->SetControllerMode(Drs::CounterfeitBadge<UDrsXrManagerComponent>(), mode);
	 * 
	 * For tests only: Tools/CheckTestOnly.ps1 fails if this header or CounterfeitBadge is used outside a Tests module.
	 */
	template <typename OwnerType>
	TBadge<OwnerType> CounterfeitBadge()
	{
		return TBadge<OwnerType>();
	}
}

#endif
