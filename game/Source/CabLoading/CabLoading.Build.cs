using UnrealBuildTool;

public class CabLoading : ModuleRules
{
	public CabLoading(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CabContent" });
	}
}
