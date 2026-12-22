// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsXrGame : ModuleRules
{
	public DrsXrGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"DrsBase",
			"DrsInput",
			"DrsXrPlatform",
			"Engine",
			"HeadMountedDisplay",
		]);

		PrivateDependencyModuleNames.Add("DrsPlayerUtils");
	}
}
