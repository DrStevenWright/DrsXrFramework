// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsCore/DrsGameMode.h"

#include "Components/CapsuleComponent.h"
#include "DrsCore/DrsGameState.h"
#include "DrsCore/DrsPawn.h"
#include "DrsCore/DrsPlayerController.h"
#include "DrsCore/DrsPlayerState.h"
#include "GameFramework/PlayerStart.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsGameMode)

ADrsGameMode::ADrsGameMode()
{
	GameStateClass = ADrsGameState::StaticClass();
	PlayerStateClass = ADrsPlayerState::StaticClass();
	PlayerControllerClass = ADrsPlayerController::StaticClass();
	DefaultPawnClass = ADrsPawn::StaticClass();
}

APawn* ADrsGameMode::SpawnDefaultPawnFor_Implementation(AController* newPlayer, AActor* startSpot)
{
	if (!startSpot)
	{
		return Super::SpawnDefaultPawnFor_Implementation(newPlayer, startSpot);
	}

	// As the engine does: the start spot's location, turned only about the vertical.
	FVector location = startSpot->GetActorLocation();
	const FRotator rotation(0.0, startSpot->GetActorRotation().Yaw, 0.0);

	// The bottom of the player start's capsule, where it stands on the floor.
	if (const APlayerStart* playerStart = Cast<APlayerStart>(startSpot))
	{
		if (const UCapsuleComponent* capsule = playerStart->GetCapsuleComponent())
		{
			location.Z -= capsule->GetScaledCapsuleHalfHeight();
		}
	}

	return SpawnDefaultPawnAtTransform(newPlayer, FTransform(rotation, location));
}
