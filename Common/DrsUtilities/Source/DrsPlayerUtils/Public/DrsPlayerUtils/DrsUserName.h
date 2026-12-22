// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

namespace Drs
{
	/**
	 * Returns a name for the user associated with a given object for log purposes. The object can be the user's pawn,
	 * or an actor/component that the pawn owns. There are no usernames yet, so as a placeholder the username is
	 * constructed from the pawn's name and player ID. ("Invalid" if no pawn is found)
	 * Usage: DRS_LOG(LogDrs, Log, "Example log output for user '%s'.", *Drs::GetUserName(this));
	 */
	DRSPLAYERUTILS_API FString GetUserName(const UObject* object);
}
