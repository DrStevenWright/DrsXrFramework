// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsGraphicsUtils : ModuleRules
{
	public DrsGraphicsUtils(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"Engine",
		]);

		// The view fade draws with a scene view extension (RenderCore, RHI) and converts Blueprint delegates (DrsBase).
		PrivateDependencyModuleNames.AddRange(
		[
			"DrsBase",
			"RenderCore",
			"RHI",
		]);

		if (Target.Type == TargetType.Editor)
		{
			PrivateDependencyModuleNames.AddRange(
			[
				"UnrealEd",
			]);
		}
	}
}
