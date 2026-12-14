// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using System.IO;
using UnrealBuildTool;

public class DrsXrPlatform : ModuleRules
{
	public DrsXrPlatform(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"DrsBase",
			"DrsXrArbiter",
			"Engine",
			"HeadMountedDisplay",
			"InputCore",
		]);

		PrivateDependencyModuleNames.AddRange(
		[
			"ApplicationCore",
			"DrsInput",
			"OpenXRHandTracking",
			"OpenXRHMD",
			"Projects",
			"Slate",
			"SlateCore",
			"XRBase",
		]);

		AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenXR");

		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(
			[
				"UnrealEd",
			]);
		}

		// DRS's Android manifest entries, for any vendor (today the Meta Quest hand-tracking and FrameSync entries).
		if (Target.Platform == UnrealTargetPlatform.Android)
		{
			AdditionalPropertiesForReceipt.Add("AndroidPlugin", Path.Combine(ModuleDirectory, "DrsXrPlatform_UPL.xml"));
		}
	}
}
