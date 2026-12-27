using UnrealBuildTool;

public class CabRoutes : ModuleRules
{
	public CabRoutes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CabContent", "CabFlight" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });
	}
}
