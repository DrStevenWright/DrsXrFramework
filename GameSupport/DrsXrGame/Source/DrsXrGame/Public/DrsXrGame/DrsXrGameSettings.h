// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DeveloperSettings.h"

#include "DrsXrGameSettings.generated.h"

class UMaterialInterface;

/**
 * Project settings for the DrsXrGame plugin.
 */
UCLASS(Config = DrsXrGame, DefaultConfig, DisplayName = "XR Game")
class DRSXRGAME_API UDrsXrGameSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UDrsXrGameSettings()
	{
		// Project Settings > DRS > XR Game.
		CategoryName = TEXT("DRS");
	}

	static const UDrsXrGameSettings& Get() { return *GetDefault<UDrsXrGameSettings>(); }

	/**
	 * The material used in rendering the hand mesh collision shapes (loaded when the shapes are first shown).
	 * Prerequisite: It needs the 'Used with Instanced Static Meshes' flag.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Hand Mesh", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UMaterialInterface> HandCollisionRenderMaterial;
};
