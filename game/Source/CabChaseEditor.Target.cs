using UnrealBuildTool;

public class CabChaseEditorTarget : TargetRules
{
	public CabChaseEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("CabChase");
		ExtraModuleNames.Add("CabContent");
		ExtraModuleNames.Add("CabInput");
		ExtraModuleNames.Add("CabDamage");
		ExtraModuleNames.Add("CabFlight");
		ExtraModuleNames.Add("CabRoutes");
		ExtraModuleNames.Add("CabTraffic");
		ExtraModuleNames.Add("CabHud");
		ExtraModuleNames.Add("CabPolice");
		ExtraModuleNames.Add("CabJobs");
		ExtraModuleNames.Add("CabProgress");
		ExtraModuleNames.Add("CabRadio");
		ExtraModuleNames.Add("CabLoading");
		ExtraModuleNames.Add("CabGrey");
		ExtraModuleNames.Add("CabDebug");
	}
}
