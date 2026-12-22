// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "DrsXrGame/Hand/DrsHandTranslucencyMode.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "DrsXrGameLibrary.generated.h"

/**
 * Game-level XR-related Blueprint helpers.
 */
UCLASS()
class DRSXRGAME_API UDrsXrGameLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	/**
	 * Returns whether the local player's pawn is fully configured, spawned, posed and ready to go.
	 */
	UFUNCTION(BlueprintPure, Category = "DRS|XR Game", meta = (WorldContext = "worldContext"))
	static bool IsLocalPawnReady(const UObject* worldContext);

	/**
	 * Returns the hand translucency mode, as set per device profile (Drs.XrGame.HandTranslucencyMode).
	 * This specifies whether hands can be translucent, and whether they start translucent by default.
	 */
	UFUNCTION(BlueprintPure, Category = "DRS|XR Game")
	static EDrsHandTranslucencyMode GetHandTranslucencyMode();
};
