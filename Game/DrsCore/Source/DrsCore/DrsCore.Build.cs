// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsCore : ModuleRules
{
	public DrsCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DrsBase",
			"DrsXrGame",
			"Engine",
		]);

		PrivateDependencyModuleNames.AddRange(
		[
			"DrsGraphicsUtils",
			"DrsInput",
			"DrsXrPlatform",
			"EnhancedInput",
			"HeadMountedDisplay",
		]);
	}
}
