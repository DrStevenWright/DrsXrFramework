// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

/**
 * DRS player/user utilities.
 */
namespace Drs::Player
{
	/**
	 * Returns a name for the user associated with a given context object (for log purposes). The context object can be
	 * the user's pawn, or an actor/component owned by that pawn. Currently returns a placeholder the username constructed
	 * from the pawn's name and player ID. ("Invalid" if no pawn is found).
	 * Usage: DRS_LOG(LogDrs, Log, "Example log output for user '%s'.", *Drs::Player::GetUserName(this));
	 */
	DRSPLAYERUTILS_API FString GetUserName(const UObject* object);
}
