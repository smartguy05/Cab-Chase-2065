using UnrealBuildTool;

public class CabTraffic : ModuleRules
{
	public CabTraffic(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabFlight", "CabRoutes" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });
	}
}
