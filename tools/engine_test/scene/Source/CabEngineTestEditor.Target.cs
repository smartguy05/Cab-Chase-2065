using UnrealBuildTool;

public class CabEngineTestEditorTarget : TargetRules
{
	public CabEngineTestEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("CabEngineTest");
	}
}
