// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsGameUtils/DrsUserName.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

FString Drs::GetUserName(const APawn* pawn)
{
	const APlayerState* playerState = pawn ? pawn->GetPlayerState() : nullptr;
	return playerState ? FString::Printf(TEXT("%s (player %d)"), *pawn->GetName(), playerState->GetPlayerId()) : GetNameSafe(pawn);
}
