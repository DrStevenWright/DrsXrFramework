// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsXrMixedReality : ModuleRules
{
	public DrsXrMixedReality(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DrsBase",
			"Engine",
		]);

		PrivateDependencyModuleNames.AddRange(
		[
			"DrsGraphicsUtils",
		]);

		// Passthrough is only supported on standalone (Android) headsets.
		var IsPassthroughSupported = Target.Platform == UnrealTargetPlatform.Android && Target.Type != TargetType.Server;
		PrivateDefinitions.Add("DRS_PASSTHROUGH_SUPPORTED=" + (IsPassthroughSupported ? "1" : "0"));

		if (IsPassthroughSupported)
		{
			PrivateDependencyModuleNames.AddRange(
			[
				"DrsXrPlatform",
				"HeadMountedDisplay",
				"OpenXRHMD",
				"RenderCore",
				"RHI",
			]);
			AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenXR");
		}
	}
}
