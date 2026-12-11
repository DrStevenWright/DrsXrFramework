// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/GameModeBase.h"

#include "DrsGameMode.generated.h"

/** Framework game mode (server only). Sets the framework's default game classes. */
UCLASS()
class DRSCORE_API ADrsGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADrsGameMode();

protected:
	/**
	 * Spawns the pawn on the floor under the start spot. An XR pawn's origin is the user's floor, so spawning it at the
	 * centre of a player start's capsule, as the engine does, would put the floor half a capsule below the user's.
	 */
	virtual APawn* SpawnDefaultPawnFor_Implementation(AController* newPlayer, AActor* startSpot) override;
};
