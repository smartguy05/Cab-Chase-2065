#pragma once

#include "CoreMinimal.h"

// What the loader says about a pack. The rules for packs are in docs/production/technical-plan.md,
// under "Packs: mods and extra content".

/** The first thing found wrong with a pack. */
enum class ECabPackProblem : uint8
{
	None,
	NoPackFile,    // There is no pack.json
	BadPackFile,   // pack.json cannot be read, lacks something, or its name could not be shown on a screen
	BadPackId,     // Not small letters, digits and _, starting with a letter. Or it is "game", which is ours
	SamePackId,    // An earlier pack in the player's order has this ID
	GameVersion,   // Made for a newer game, or the version is not numbers and dots
	MissingNeed,   // A pack it needs is not there, or was switched off. Id is the pack it needs
	NeedsLoop,     // Packs that need each other in a circle, or one that needs itself
	OutsideFolder, // A file or folder in it is a link, or a path leads out of it
	TooBig,        // Over one of FCabPackLimits
	BadFile,       // Not UTF-8, not whole JSON with { } on the outside, or not a whole CSV table with IDs
	UnknownField,  // A CSV column, or a field of an item in JSON, that the game does not have
	UnknownId,     // No such ID or tuning number. A new one must begin with the pack's own ID
	BadId,         // The pack's own ID, then something other than letters, digits, _ and . Or a file named after another item
	RepeatedId,    // The same ID twice in one list
	MissingField,  // Something new that lacks a field which all of ours have
	WrongType,     // Such as words where the game has a number
	OutOfRange,
	BadReference,  // Names something that does not exist: a place, a mission, a faction, an effect, a trait
	BadText,       // Empty, too long, with marks such as * or <, or with a {blank} that nothing fills
	BadMission,    // The steps could never be finished
};

/** One pack, whether it works or not. */
struct FCabPackReport
{
	FString Folder;  // The folder's own name, never its full path
	FString Id;      // Empty if it has no good one
	FString Name;    // The folder's name if pack.json gives no good one
	FString Version;
	FString Author;

	/** False if it was switched off. Then nothing at all of it is used, not even its good parts. */
	bool bOn = false;

	ECabPackProblem Problem = ECabPackProblem::None;
	FString ProblemFile; // Inside the pack, such as missions/M03.json. Empty for NoPackFile
	FString ProblemId;   // The ID at fault, or the path of a tuning value or list, if there is one

	/** For the player: the words of problem.pack, problem.pack_game or problem.pack_needs in content/text.csv. Empty if the pack is on. */
	FString Message;

	/** Files that were not read, because the game has no use for them. Never run, never a reason to refuse. */
	TArray<FString> Ignored;
};

/** One pack changed what another, or the game itself, had set. */
struct FCabOverride
{
	FString Table; // As in FCabContent::Find, or the name of a file such as tuning
	FString Id;    // Empty for a value that does not belong to an item
	FString Field; // Or the path of the value
	FString Loser; // The pack whose value is no longer used. "game" is the game's own content
	FString Winner;
};

/** The most a pack may hold. First draft, not tested. Our own largest data file is 0.14 MB. */
struct FCabPackLimits
{
	int64 MaxFileBytes = 4 * 1024 * 1024;
	int64 MaxTotalBytes = 32 * 1024 * 1024;
	int32 MaxFiles = 1000; // Data files only: not pack.json, and not models, which come later
	int32 MaxAllFiles = 10000; // Everything in the folder, with the folders in it
	int32 MaxDepth = 32;   // { and [ inside each other, in one JSON file
};

/** Rules for packs that need no files. */
struct CABCONTENT_API FCabPackRules
{
	/** Whether a path from a pack stays inside it: relative, with no "..", drive or empty part, on every system. */
	static bool StaysInside(const FString& Path);

	/** Whether a pack made for one version works in another. Compares number by number, so 0.10 is newer than 0.9. */
	static bool WorksWith(const FString& PackVersion, const FString& GameVersion);

	/**
	 * The full paths of the pack folders, in the order to load them. The last one wins.
	 * Order and Off hold folder names, because a broken pack may have no ID. Packs that Order does not know
	 * come after the others, by name. If the folder does not exist, there are no packs.
	 */
	static TArray<FString> FindFolders(const FString& PacksFolder, const TArray<FString>& Order, const TArray<FString>& Off);
};
