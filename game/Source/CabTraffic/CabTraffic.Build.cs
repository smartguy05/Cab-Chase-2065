using UnrealBuildTool;

public class CabTraffic : ModuleRules
{
	public CabTraffic(ReadOnlyTargetRules Target) : base(Target)
	{
		// Each file by itself: two of them may have a helper of the same name
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabFlight", "CabRoutes" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabGrey", "Json", "RHI" });
	}
}
