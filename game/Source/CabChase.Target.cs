using UnrealBuildTool;

public class CabChaseTarget : TargetRules
{
	public CabChaseTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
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
		if (Configuration != UnrealTargetConfiguration.Shipping) { ExtraModuleNames.Add("CabDebug"); }
	}
}
