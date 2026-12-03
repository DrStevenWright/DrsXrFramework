// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DeveloperSettings.h"

#include "DrsXrGameSettings.generated.h"

/** Project settings for the XrGame plugin. */
UCLASS(Config = Game, DefaultConfig, DisplayName = "XR Game")
class DRSXRGAME_API UDrsXrGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDrsXrGameSettings();

	/**
	 * Enables translucency for the hand meshes. Culling meshes prevent the hand's geometry showing through itself at the
	 * cost of an extra render pass, which is a performance concern on standalone devices.
	 */
	UPROPERTY(Config, EditAnywhere, Category = NoCategory)
	bool bTranslucentHands = false;
};
