using UnrealBuildTool;

public class CabDebug : ModuleRules
{
	public CabDebug(ReadOnlyTargetRules Target) : base(Target)
	{
		// Players never get the debug menu. This stops a Shipping build that takes it in by mistake.
		if (Target.Configuration == UnrealTargetConfiguration.Shipping)
		{
			throw new BuildException("CabDebug must not be in a Shipping build. Find what asked for it.");
		}
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore" });
		// Nothing may depend on this module, so it knows the others instead. A new system's commands go in CabDebugGame.cpp.
		PrivateDependencyModuleNames.AddRange(new string[] { "ApplicationCore", "CabContent", "CabFlight", "CabGrey", "CabHud", "CabJobs", "CabPolice", "CabRoutes", "CabTraffic", "CabInput", "Json", "RenderCore", "RHI", "Slate", "SlateCore" });
	}
}
