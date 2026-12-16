using UnrealBuildTool;

public class LD_PyramidTarget : TargetRules
{
	public LD_PyramidTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("LD_Pyramid");
	}
}
