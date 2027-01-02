using System;
using System.IO;
using UnrealBuildTool;

public class CabChase : ModuleRules
{
	// Files in content/ that only help to make the game. The game itself never reads them.
	static readonly string[] NotForTheGame = { "assets.csv", "map/mission_trips.json" };

	public CabChase(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent", "CabInput", "CabFlight", "CabGrey", "CabRoutes", "CabTraffic", "CabHud", "CabPolice", "CabJobs", "CabProgress" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Chaos", "PhysicsCore" });

		// The editor reads content/ directly. A built game gets its own copy.
		if (!Target.bBuildEditor)
		{
			PutContentBesideTheGame();
		}
	}

	// NonUFS keeps the files outside Unreal's locked archive, so that anyone can read them.
	void PutContentBesideTheGame()
	{
		string Content = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", "..", "content"));
		if (!Directory.Exists(Content))
		{
			throw new BuildException("The folder content/ was not found beside game/.");
		}
		foreach (string Source in Directory.EnumerateFiles(Content, "*", SearchOption.AllDirectories))
		{
			string Name = Path.GetRelativePath(Content, Source).Replace('\\', '/');
			bool bIsData = Name.EndsWith(".json") || Name.EndsWith(".csv");
			if (bIsData && Array.IndexOf(NotForTheGame, Name) < 0)
			{
				RuntimeDependencies.Add("$(ProjectDir)/Data/" + Name, Source, StagedFileType.NonUFS);
			}
		}
	}
}
