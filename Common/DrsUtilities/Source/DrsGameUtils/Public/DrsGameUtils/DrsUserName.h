// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

class APawn;

namespace Drs
{
	/**
	 * Returns a name for the user of a pawn, for log output, or "None" for a null pawn. There are no usernames yet, so it
	 * is the pawn's name, followed by the player ID once the pawn has a player state: "BP_DrsPawn_C_0 (player 257)".
	 * Machines in a session can name the same pawn differently, but its player ID is the same on all of them.
	 * Usage: DRS_LOG(LogDrs, Log, "Example log output for user '%s'.", *Drs::GetUserName(pawn));
	 */
	DRSGAMEUTILS_API FString GetUserName(const APawn* pawn);
}
