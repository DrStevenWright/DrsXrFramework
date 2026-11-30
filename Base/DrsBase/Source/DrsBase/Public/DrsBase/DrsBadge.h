// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

namespace Drs
{
	/**
	 * Limits who can call a function to one class, without making that class a friend of everything the function can
	 * reach. A function that takes a TBadge<FOwner> argument can only be called from FOwner, since only FOwner can create
	 * the badge:
	 *
	 *     void SetMode(Drs::TBadge<FOwner>, bool isOn);    // Declared anywhere, even in a public header.
	 *     void FOwner::Update() { SetMode({}, true); }      // Compiles here, and nowhere else.
	 *
	 * Unlike an unexported function, it is enforced in every build, monolithic included, and within the module too.
	 */
	template <typename OwnerType>
	class TBadge
	{
		friend OwnerType;

		// User-provided, not defaulted, so that {} can't get round it through aggregate initialisation.
		TBadge() {}
	};
}
