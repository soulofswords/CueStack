using UnrealBuildTool;

public class CueStack : ModuleRules
{
	public CueStack(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DMXProtocol",
			"DMXRuntime"
		});
	}
}
