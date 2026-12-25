#pragma once

#include "CoreMinimal.h"
#include "CabPack.h"
#include "Dom/JsonObject.h"
#include "Misc/Optional.h"

/** One item from any list in the data files: a mission, a place, a line of script. */
struct CABCONTENT_API FCabItem
{
	FString Id;
	FString File; // Such as script/M01.csv
	FString Pack; // The pack that added it. "game" if it is ours

	/** Everything it holds. In CSV files, every value is a string. */
	TSharedPtr<FJsonObject> Fields;

	/** Empty if it has no such field. */
	FString Text(FStringView Field) const;

	/** From JSON or CSV. Not set if there is no such field, or it is not a plain number. +2 and -30% are not plain. */
	TOptional<double> Number(FStringView Field) const;
};

/** One row of cabs.csv. Sizes are in metres. */
struct FCabCab
{
	FString Id;
	FString Name;
	int32 Speed = 0;
	int32 Acceleration = 0;
	int32 Handling = 0;
	int32 Toughness = 0;
	int32 LowProfile = 0;
	int32 SlotsStart = 0;
	int32 SlotsMax = 0;
	int32 Price = 0;
	FString Unlock;
	double RepairPerPercent = 0;
	double WidthM = 0;
	double HeightM = 0;
	double LengthM = 0;
	FString Trait;
	FString TraitValues;
};

/** One row of controls.csv, in the words of the file. */
struct FCabControl
{
	FString Id;
	FString Name;
	FString GamepadHow;
	FString Gamepad;
	FString KeyboardHow;
	FString Keyboard;
};

struct FCabContentOptions
{
	FString GameFolder;          // Our own content, the first pack
	TArray<FString> PackFolders; // Full paths, in the player's order. The last one wins
	FString GameVersion;         // Numbers and dots. Current() takes it from the project's settings
	FCabPackLimits Limits;
	TArray<FString> OffFolders;  // Folder names of packs that the player switched off. Only listed, never read
};

/**
 * All the words and numbers of the game, with the player's packs on top. It never changes once loaded,
 * and belongs to no player.
 *
 * IDs, fields and paths are compared letter for letter, so M01 and m01 differ. Unreal's own FString
 * comparison and maps ignore case.
 *
 * How a pack changes things:
 * - An item in a list with IDs is found by its ID. The fields it gives replace ours. Values inside { } are
 *   merged the same way. Lists inside an item are replaced whole. An empty CSV cell changes nothing.
 * - Values outside such lists, as in tuning.json, are merged by their path. A new name there needs the prefix.
 * - Lists of numbers or of { } in tuning.json keep their length.
 * - A tuning number is at most a million either way. If ours is 0 or more, it stays 0 or more. If ours is
 *   negative, it stays 0 or less. It may not become 0 if it says how often something happens: names that end
 *   in per_second, every_s or _minutes.
 * - version and note at the top of a file are ignored.
 * - A pack cannot add an action to controls.csv, or a new word where the game needs code for it, such as a kind of
 *   step. Its missions, lines and jobs use the words that ours use.
 * - A new mission extra:night_run is in missions/night_run.json, its lines in script/night_run.csv, and its
 *   words are extra:goal.night_run.STEP, because a file name cannot hold a colon on Windows.
 * - Lines or words that a pack leaves out do not switch it off.
 * - A pack that another needs is loaded before it, wherever the player put it.
 */
class CABCONTENT_API FCabContent
{
public:
	/** Never fails. A broken pack is switched off, and Packs() says why. */
	static TSharedRef<const FCabContent> Load(const FCabContentOptions& Options);

	/** What the running game uses. Loaded the first time it is asked for. */
	static TSharedRef<const FCabContent> Current();

	/**
	 * Reads every file again, for trying changes while the game runs. False if our own content is now broken: then
	 * Current() stays as it was, and OutProblems says why. Whoever still holds the old content can go on using it.
	 */
	static bool Reload(TArray<FString>& OutProblems);

	/** Where our own content is: content/ in the editor, Data/ in a built game. See game/README.md. */
	static FString GameFolder();

	/** Where the player puts packs. */
	static FString PacksFolder();

	/** False if our own content is missing or broken. Problems() says what is wrong. */
	bool IsReady() const;
	const TArray<FString>& Problems() const;

	/** The player's packs in the order they were given, on or off. Ours is not among them. */
	const TArray<FCabPackReport>& Packs() const;
	const TArray<FCabOverride>& Overrides() const;
	/** The folder names of the packs that the player switched off. */
	const TArray<FString>& SwitchedOff() const;

	/**
	 * An item by its ID, or null. Table is the file without its ending, then the list inside it if it is JSON:
	 * cabs, text, fares/fares, map/places/places. All missions are in missions, and all spoken lines in script.
	 */
	const FCabItem* Find(FStringView Table, FStringView Id) const;

	/** Every item of a table, in the order of the files. New ones from packs come last. */
	TArray<const FCabItem*> All(FStringView Table) const;

	/** Any other value in a JSON file, such as ("radio", "breaks.songs_between"). Null if there is none. */
	TSharedPtr<FJsonValue> Value(FStringView File, FStringView Path) const;

	/** From tuning.json, such as "flight.boost.seconds". Not set if there is no such number. */
	TOptional<double> Tuning(FStringView Path) const;
	TOptional<bool> TuningFlag(FStringView Path) const;
	/** Empty if it is not a list of numbers. */
	TArray<double> TuningList(FStringView Path) const;
	/** Every value in tuning.json by its path, in the order of the file. A list is one value. */
	TArray<FString> TuningPaths() const;
	/** One value as it would be written in JSON, whatever its type. Not set if there is none, or it is a { }. */
	TOptional<FString> TuningText(FStringView Path) const;
	/** The pack whose value is used. "game" if it is ours. Empty if there is no such value. */
	FString TuningPack(FStringView Path) const;

	/** The words of text.csv, not yet filled in. Not set if there is no such ID. */
	TOptional<FString> Text(FStringView Id) const;

	/**
	 * Fills {name} from Values and {=costs.repaint} from tuning.json. Unknown ones stay as they are.
	 * What has been filled in is never filled again, because a name may come from a stranger's pack.
	 */
	FString Fill(const FString& Text, const TMap<FString, FString>& Values) const;

	const TArray<FCabCab>& Cabs() const;
	const FCabCab* Cab(FStringView Id) const;
	const TArray<FCabControl>& Controls() const;

private:
	TSharedPtr<const struct FCabLoaded> Loaded;
	bool bReady = false;
	TArray<FString> ProblemList;
	TArray<FCabPackReport> PackList;
	TArray<FCabOverride> OverrideList;
	TArray<FString> OffList;
	TArray<FCabCab> CabList;
	TArray<FCabControl> ControlList;
};
