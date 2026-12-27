using UnrealBuildTool;

public class CueStackEditor : ModuleRules
{
	public CueStackEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"CueStack",
			"Slate",
			"SlateCore",
			"InputCore",
			"UnrealEd",
			"ToolMenus",
			"LevelEditor",
			"AssetRegistry",
			"EditorSubsystem",
			"Json"
		});
	}
}
