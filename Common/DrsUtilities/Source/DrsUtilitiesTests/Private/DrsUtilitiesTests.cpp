// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsGameUtils/DrsUserName.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, DrsUtilitiesTests)

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsUtilitiesUserNameTest, "Drs.Utilities.UserName", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsUtilitiesUserNameTest::RunTest(const FString& parameters)
{
	TestEqual(TEXT("Null pawn"), Drs::GetUserName(nullptr), FString(TEXT("None")));

	APawn* pawn = NewObject<APawn>();
	TestEqual(TEXT("No player state"), Drs::GetUserName(pawn), pawn->GetName());

	APlayerState* playerState = NewObject<APlayerState>();
	playerState->SetPlayerId(257);
	pawn->SetPlayerState(playerState);
	TestEqual(TEXT("With a player state"), Drs::GetUserName(pawn), pawn->GetName() + TEXT(" (player 257)"));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
