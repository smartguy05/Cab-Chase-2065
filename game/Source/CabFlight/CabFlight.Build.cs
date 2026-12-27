using UnrealBuildTool;

public class CabFlight : ModuleRules
{
	public CabFlight(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabInput", "CabDamage" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "Slate", "SlateCore" });
	}
}
