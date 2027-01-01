using UnrealBuildTool;

public class CabRadio : ModuleRules
{
	public CabRadio(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "CabContent" });
		PrivateDependencyModuleNames.AddRange(new string[] { "CabFlight", "CabInput", "CabPolice", "CabProgress", "Json", "Slate", "SlateCore" });
		PrivateIncludePathModuleNames.Add("TargetPlatform"); // What a decoder says about a song
		// Made by tools/import_music.py. Songs, ready to be played, beside the game
		RuntimeDependencies.Add("$(ProjectDir)/Music/...", StagedFileType.NonUFS);
	}
}
