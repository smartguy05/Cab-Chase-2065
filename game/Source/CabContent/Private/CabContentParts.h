#pragma once

#include "CabContent.h"

// What the parts of this module share. Nothing here is for other modules.

/** A map whose keys are compared letter for letter. Unreal's own maps ignore case. */
template <typename ValueType>
struct TCabExactKeys : BaseKeyFuncs<TPair<FString, ValueType>, FString, false>
{
	static const FString& GetSetKey(const TPair<FString, ValueType>& Element) { return Element.Key; }
	static bool Matches(const FString& A, const FString& B) { return A.Equals(B, ESearchCase::CaseSensitive); }
	static uint32 GetKeyHash(const FString& Key) { return FCrc::StrCrc32(*Key); }
};

template <typename ValueType>
using TCabMap = TMap<FString, ValueType, FDefaultSetAllocator, TCabExactKeys<ValueType>>;
using FCabWords = TCabMap<bool>;

using FCabValue = TSharedPtr<FJsonValue>;
using FCabObject = TSharedPtr<FJsonObject>;

/** The first thing found wrong. */
struct FCabFault
{
	ECabPackProblem Problem = ECabPackProblem::None;
	FString File;
	FString Id;

	/** Always false, so that a check can end with "return Fault.Set(...)". */
	bool Set(ECabPackProblem InProblem, const FString& InFile, const FString& InId = FString())
	{
		Problem = InProblem;
		File = InFile;
		Id = InId;
		return false;
	}
};

struct FCabTable
{
	TArray<TSharedPtr<const FCabItem>> Items;
	TCabMap<int32> Index;

	const FCabItem* Find(const FString& Id) const
	{
		const int32* At = Index.Find(Id);
		return At ? Items[*At].Get() : nullptr;
	}
};

/**
 * All content at one moment. Each pack is tried on a copy, and the copy is thrown away if the pack is broken.
 * Copies share their items and objects, so those are never changed, only replaced.
 */
struct FCabState
{
	TCabMap<FCabTable> Tables;
	TCabMap<FCabObject> Docs; // JSON files, without their lists of items
	TCabMap<FString> SetBy;   // Which pack last set a value. Not there if it was the game, or the pack that added the item
	TArray<FCabOverride> Overrides;

	const FCabItem* Find(const FString& Table, const FString& Id) const;
	FCabValue Value(const FString& File, FStringView Path) const;
};

/** What one file gave: one item, or the loose values of a JSON file if Id is empty. */
struct FCabGiven
{
	FString Table;
	FString Id;
	FString File;
	FCabObject Fields; // Only what was given. Empty CSV cells are left out
	bool bNew = false;
};

/** What our own content looks like. Packs are measured against it. */
struct FCabModel
{
	struct FShape
	{
		uint32 Types = 0; // One bit for each EJson
		bool bNeverNegative = true;
	};
	TCabMap<TArray<FString>> Columns;  // By table, only for CSV files
	TCabMap<TArray<FString>> Required; // By table: fields which all of ours have
	TCabMap<FShape> Shapes;            // By table and path, such as missions.steps[].hold_s
	TCabMap<FCabWords> Words;          // Words that only the game's code gives a meaning, by group
	TCabMap<bool> TriggerHeads;        // Before the first colon. True if what follows is always a number
	FCabWords TriggerEnds;             // After the first colon
};

namespace CabContent
{
	inline const FString GameId = TEXT("game");

	// Reading: CabContentRead.cpp
	bool ReadText(const FString& FullPath, int64 MaxBytes, FString& Out, int64& OutBytes, ECabPackProblem& Problem);
	bool ReadJson(const FString& Text, int32 MaxDepth, FCabObject& Out, ECabPackProblem& Problem);
	/** Every row has as many cells as there are columns. */
	bool ReadCsv(const FString& Text, TArray<FString>& Columns, TArray<TArray<FString>>& Rows);
	/** Whether a file or folder is really there, and not a link, a pipe or a device. */
	bool IsRealFile(const FString& Path);
	/** Every file in a folder and the folders in it, by name, with / between the parts. False if one of them is a link, or if there are too many. */
	bool ListFiles(const FString& Folder, int32 MaxDepth, int32 MaxAll, TArray<FString>& Out, FCabFault& Fault);

	// JSON
	FCabValue Get(const FCabObject& Object, FStringView Key);
	FCabValue Dig(const FCabObject& Object, FStringView Path);
	FCabObject AsObject(const FCabValue& Value);
	const TArray<FCabValue>& AsList(const FCabValue& Value);
	FString AsText(const FCabValue& Value); // Empty if it is not words
	FString Write(const FCabValue& Value);  // As JSON, for the log and for comparing
	bool IsPlainNumber(const FString& Text);
	/** Values at a path such as steps[].places[] or traffic_read_by.*, where * is any name. */
	TArray<FCabValue> Collect(const FCabObject& Object, const FString& Path);

	// Merging: CabContentMerge.cpp
	/** Whether the game has a data file with this name, or a place for it, such as missions/M03.json. */
	bool IsDataFile(const FString& File);
	bool LoadGame(const FString& Folder, FCabState& State, FCabModel& Model, TArray<FString>& Problems);
	bool Merge(FCabState& State, const FCabModel& Model, const FString& Pack, const FString& File, const FString& Text, int32 MaxDepth, TArray<FCabGiven>& Given, FCabFault& Fault);

	// Checking: CabContentRules.cpp
	void LearnWords(const TArray<FCabGiven>& Ours, FCabModel& Model);
	bool Check(const FCabState& State, const FCabModel& Model, const TArray<FCabGiven>& Given, FCabFault& Fault);
	/** Whether words can be shown on a screen: not empty, no odd marks, and at most this long. */
	bool CanBeShown(const FString& Text, int32 Longest);

	// Packs: CabPack.cpp
	void LoadPacks(const FCabContentOptions& Options, const FCabModel& Model, FCabState& State, TArray<FCabPackReport>& Reports);
}
