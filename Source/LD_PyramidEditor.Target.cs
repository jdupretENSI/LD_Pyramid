using UnrealBuildTool;

public class LD_PyramidEditorTarget : TargetRules
{
	public LD_PyramidEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("LD_Pyramid");
	}
}
