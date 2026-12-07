// Copyright (c) 2026 Steven Wright. Licensed under the MIT License.

using UnrealBuildTool;

public class DrsXrGameEditor : ModuleRules
{
	public DrsXrGameEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
		[
			"Core",
			"CoreUObject",
			"DeveloperSettings",
			"DrsBase",
			"Engine",
		]);

		PrivateDependencyModuleNames.AddRange(
		[
			"AssetRegistry",
			"ContentBrowser",
			"DrsXrGame",
			"HeadMountedDisplay",
			"InputCore",
			"Slate",
			"SlateCore",
			"ToolMenus",
			"UnrealEd",
		]);
	}
}
