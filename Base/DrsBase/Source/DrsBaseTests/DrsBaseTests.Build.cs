// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsBaseTests : ModuleRules
{
	public DrsBaseTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DrsBase",
			"DrsBaseBlueprint",
			"Projects", // IPluginManager, for the version test.
		]);

		// For the EControllerHand values used by the hand tests.
		PrivateIncludePathModuleNames.Add("InputCore");
	}
}
