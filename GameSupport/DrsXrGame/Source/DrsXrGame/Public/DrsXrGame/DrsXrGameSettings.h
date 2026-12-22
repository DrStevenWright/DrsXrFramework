// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DeveloperSettings.h"

#include "DrsXrGameSettings.generated.h"

class UMaterialInterface;

/**
 * Project settings for DrsXrGame. They hold what is shared by every component, so that a component needs no property
 * of its own for it. They are the plugin's own config file (Config/DefaultDrsXrGame.ini, which a project's file of the
 * same name overrides and Project Settings writes), so the defaults are in config, not in code.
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
	 * The material of the debug shapes the framework draws, such as the hand collision view. It needs a "Color"
	 * parameter, and the usage flags of whatever it draws (none for static meshes). Loaded when a debug view is first
	 * shown, not at startup. The framework's own is /DrsXrGame/Debug/M_DebugRender.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Debug", meta = (AllowedClasses = "/Script/Engine.MaterialInterface"))
	TSoftObjectPtr<UMaterialInterface> DebugRenderMaterial;
};
