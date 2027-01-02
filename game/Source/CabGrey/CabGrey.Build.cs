using UnrealBuildTool;

public class CabGrey : ModuleRules
{
	public CabGrey(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabLoading" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabContent", "Json" });

		// Made by tools/grey_district. Readable beside the game, like the data files
		RuntimeDependencies.Add("$(ProjectDir)/Grey/noodle_heights.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/signs.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/city.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/garages.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/ledges.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/finds.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/glows.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/trams.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/landmarks.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/harbor.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/alleys.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/hides.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/rooms.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/streets.json", StagedFileType.NonUFS);
		RuntimeDependencies.Add("$(ProjectDir)/Grey/platforms.json", StagedFileType.NonUFS);
	}
}
