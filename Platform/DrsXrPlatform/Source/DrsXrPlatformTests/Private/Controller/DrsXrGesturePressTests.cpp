// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#include "DrsXrPlatform/Controller/DrsXrGesturePress.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"

using Drs::XrPlatform::FXrGesturePress;

// A gesture is pressed at the press threshold and released only below the lower release threshold.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDrsXrGesturePressTest, "Drs.XrPlatform.GesturePress", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDrsXrGesturePressTest::RunTest(const FString& parameters)
{
	constexpr float pressThreshold = 0.9f;
	constexpr float releaseThreshold = 0.7f;

	FXrGesturePress press;
	TestFalse(TEXT("Not pressed initially"), press.bIsPressed);

	TestFalse(TEXT("Between the thresholds doesn't press"), press.Update(0.8f, pressThreshold, releaseThreshold));
	TestFalse(TEXT("Still not pressed"), press.bIsPressed);

	TestTrue(TEXT("Reaching the press threshold changes the press"), press.Update(0.9f, pressThreshold, releaseThreshold));
	TestTrue(TEXT("Pressed at the press threshold"), press.bIsPressed);

	TestFalse(TEXT("Dropping between the thresholds doesn't release"), press.Update(0.75f, pressThreshold, releaseThreshold));
	TestTrue(TEXT("Still pressed"), press.bIsPressed);

	TestFalse(TEXT("At the release threshold, still pressed"), press.Update(0.7f, pressThreshold, releaseThreshold));

	TestTrue(TEXT("Dropping below the release threshold changes the press"), press.Update(0.69f, pressThreshold, releaseThreshold));
	TestFalse(TEXT("Released below the release threshold"), press.bIsPressed);

	return true;
}

#endif
