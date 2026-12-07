// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Kismet/BlueprintFunctionLibrary.h"

#include "DrsCoreLibrary.generated.h"

/** Game-level helpers. */
UCLASS()
class DRSCORE_API UDrsCoreLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Quits the application, after fading the view (and audio) to black over a specified number seconds (0 = no fade). */
	UFUNCTION(BlueprintCallable, Category = "DRS|Core", meta = (WorldContext = "worldContext"))
	static void ExitDrsApplication(const UObject* worldContext, float fadeTime = 0.5f);
};
