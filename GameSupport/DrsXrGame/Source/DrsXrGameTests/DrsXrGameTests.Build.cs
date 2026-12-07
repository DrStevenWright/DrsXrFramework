// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsXrGameTests : ModuleRules
{
	public DrsXrGameTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DrsBase",
			"DrsInput",
			"DrsXrGame",
			"Engine",
			"HeadMountedDisplay",
		]);
	}
}
