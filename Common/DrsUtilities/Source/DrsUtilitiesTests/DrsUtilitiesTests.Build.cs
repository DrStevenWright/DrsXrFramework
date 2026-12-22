// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsUtilitiesTests : ModuleRules
{
	public DrsUtilitiesTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DrsGameUtils",
			"Engine",
		]);
	}
}
