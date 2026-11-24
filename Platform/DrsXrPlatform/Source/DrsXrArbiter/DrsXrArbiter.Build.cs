// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsXrArbiter : ModuleRules
{
	public DrsXrArbiter(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"Projects",
		]);

		PrivateDependencyModuleNames.AddRange(
		[
			"DrsBase",
			"Engine",
			"HeadMountedDisplay",
			"Json",
			"XRBase",
		]);

		// The OpenXR headers needed for the runtime probe.
		AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenXR");

		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(
			[
				"UnrealEd",
			]);
		}
	}
}
