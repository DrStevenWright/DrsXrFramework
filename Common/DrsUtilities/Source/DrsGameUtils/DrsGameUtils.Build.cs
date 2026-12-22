// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsGameUtils : ModuleRules
{
	public DrsGameUtils(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.Add("Core");
		PrivateDependencyModuleNames.AddRange(
		[
			"CoreUObject",
			"Engine",
		]);
	}
}
