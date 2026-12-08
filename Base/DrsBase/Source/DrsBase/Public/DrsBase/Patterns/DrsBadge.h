// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

namespace Drs
{
	/**
	 * Version of the Passkey pattern. A badge limits who can call a particular class function. A function that takes a
	 * TBadge<FOwner> argument can only be called from FOwner, since only FOwner can create the badge:
	 *
	 *     void SetMode(Drs::TBadge<FOwner>, bool isOn);    // Declared anywhere, even in a public header.
	 *     void FOwner::Update() { SetMode({}, true); }     // Compiles in FOwner's scope, and nowhere else.
	 *
	 * Sometimes we may need automated test code to have access to badged functions. Rather than break the encapsulation
	 * solely for test purposes, we allow test code to counterfeit the badge (DrsCounterfeitBadge.h).
	 */
	template <typename OwnerType>
	class TBadge
	{
		friend OwnerType;
		template <typename AnyOwnerType>
		friend TBadge<AnyOwnerType> CounterfeitBadge();

		// User-provided, not defaulted, so that {} can't get round it through aggregate initialisation.
		TBadge() {}
	};
}
