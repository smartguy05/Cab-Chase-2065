using UnrealBuildTool;

public class CabEngineTestTarget : TargetRules
{
	public CabEngineTestTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("CabEngineTest");
	}
}
