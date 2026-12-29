using UnrealBuildTool;

public class CabFlight : ModuleRules
{
	public CabFlight(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabInput", "CabDamage" });
		// Made by tools/cab_outlines
		RuntimeDependencies.Add("$(ProjectDir)/Outlines/cabs.json", StagedFileType.NonUFS);
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "Slate", "SlateCore" });
	}
}
