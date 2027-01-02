using UnrealBuildTool;

public class CabHud : ModuleRules
{
	public CabHud(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabFlight", "CabRoutes", "CabTraffic" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabDamage", "CabGrey", "CabInput", "Json", "Slate", "SlateCore" });
	}
}
