using UnrealBuildTool;
using System.Collections.Generic;

public class CueStackTarget : TargetRules
{
	public CueStackTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("CueStack");
	}
}
