using UnrealBuildTool;

public class CabEngineTest : ModuleRules
{
	public CabEngineTest(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json", "RHI", "RenderCore" });

		// Only the asset generator needs these.
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "MaterialEditor", "MeshDescription", "StaticMeshDescription", "ImageCore" });
			AddEngineThirdPartyPrivateStaticDependencies(Target, "FreeType2");
		}

		// The packaged game reads its settings from the same file.
		RuntimeDependencies.Add("$(ProjectDir)/Config/scene.json", StagedFileType.UFS);
	}
}
