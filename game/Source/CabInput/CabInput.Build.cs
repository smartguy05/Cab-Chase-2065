using UnrealBuildTool;

public class CabInput : ModuleRules
{
	public CabInput(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "Slate", "SlateCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabContent", "Json" });
	}
}
