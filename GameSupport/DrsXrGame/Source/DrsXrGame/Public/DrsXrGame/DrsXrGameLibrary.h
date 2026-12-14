// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Kismet/BlueprintFunctionLibrary.h"

#include "DrsXrGameLibrary.generated.h"

/**
 * Game-level VR-related Blueprint helpers.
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
};
