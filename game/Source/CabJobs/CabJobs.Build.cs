using UnrealBuildTool;

public class CabJobs : ModuleRules
{
	public CabJobs(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabFlight", "CabProgress", "CabRoutes", "CabTraffic", "CabPolice" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabDamage", "CabHud", "CabInput", "InputCore", "Json", "Slate", "SlateCore" });
	}
}
