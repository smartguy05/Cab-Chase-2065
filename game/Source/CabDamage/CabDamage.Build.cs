using UnrealBuildTool;

public class CabDamage : ModuleRules
{
	public CabDamage(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CabContent" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });
	}
}
