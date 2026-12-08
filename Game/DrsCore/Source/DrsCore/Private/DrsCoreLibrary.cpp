// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsCore/DrsCoreLibrary.h"

#include "DrsGraphicsUtils/ViewFade/DrsViewFadeLibrary.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(DrsCoreLibrary)

void UDrsCoreLibrary::ExitDrsApplication(const UObject* worldContext, float fadeTime)
{
	const UWorld* world = worldContext ? worldContext->GetWorld() : nullptr;
	APlayerController* controller = world ? world->GetFirstPlayerController() : nullptr;
	if (!controller)
	{
		return;
	}

	const auto quit = [weakController = TWeakObjectPtr<APlayerController>(controller)]()
	{
		if (APlayerController* playerController = weakController.Get())
		{
			UKismetSystemLibrary::QuitGame(playerController, playerController, EQuitPreference::Quit, false);
		}
	};

	if (fadeTime <= 0.0f || world->GetNetMode() == NM_DedicatedServer)
	{
		quit();
		return;
	}

	UDrsViewFadeLibrary::StartViewFade(world, FLinearColor::Black, fadeTime, false, true);

	FTimerHandle handle;
	world->GetTimerManager().SetTimer(handle, FTimerDelegate::CreateLambda(quit), fadeTime, false);
}
