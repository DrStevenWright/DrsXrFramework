// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsPlayerUtils/DrsPlayerUtils.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DrsPlayerUtils)

namespace
{
	const APawn* FindOwningPawn(const UObject* object)
	{
		const AActor* actor = Cast<AActor>(object);
		if (!actor && object)
		{
			actor = object->GetTypedOuter<AActor>();
		}

		while (actor && !actor->IsA<APawn>())
		{
			actor = actor->GetOwner();
		}

		return Cast<APawn>(actor);
	}
}

FString Drs::Player::GetUserName(const UObject* object)
{
	// Placeholder username based on pawn name and player ID.
	if (const APawn* pawn = FindOwningPawn(object))
	{
		if (const APlayerState* playerState = pawn->GetPlayerState())
		{
			return FString::Printf(TEXT("%s (player %d)"), *pawn->GetName(), playerState->GetPlayerId());
		}
		return pawn->GetName();
	}
	else
	{
		return TEXT("Invalid");
	}
}
