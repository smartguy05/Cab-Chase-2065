using UnrealBuildTool;

public class CabPolice : ModuleRules
{
	public CabPolice(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabFlight", "CabRoutes", "CabTraffic" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabDamage", "CabGrey", "CabHud", "CabInput", "Json", "Slate", "SlateCore" });
	}
}
