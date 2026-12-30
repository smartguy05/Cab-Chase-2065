#pragma once

#include "CabProgress.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CabSaves.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCabSaves, Log, All);

// One save on the disk, with the copy before it. docs/production/technical-plan.md, Saves.
struct CABPROGRESS_API FCabSaveFile
{
	enum class EFound { Nothing, Good, Previous, Damaged, TooNew };

	explicit FCabSaveFile(const FString& InPath) : Path(InPath) {}
	bool Save(const FCabProgress& Progress) const;
	// Previous means that the newest was damaged, and the one before it was read.
	EFound Load(const FCabContent& Content, FCabProgress& Out) const;
	// Puts a file that nobody can read out of the way, without losing it.
	void SetAside() const;

	FString Path;
	FString Before() const { return Path + TEXT(".previous"); }
	FString New() const { return Path + TEXT(".new"); }
};

// What the title screen shows of a slot.
struct FCabSaveSlot
{
	FCabSaveFile::EFound State = FCabSaveFile::EFound::Nothing;
	int32 Rank = 1;
	int32 JobsDone = 0;
	double PlayedS = 0;
	FDateTime At = FDateTime::MinValue();
	bool IsGood() const { return State == FCabSaveFile::EFound::Good || State == FCabSaveFile::EFound::Previous; }
};

// What every player has. Only the first player's is saved: the other one's is for this evening.
UCLASS()
class CABPROGRESS_API UCabSaves : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UCabSaves* Of(const UObject* World);

	FCabProgress& Player(int32 Index);
	void Save();
	// Outside the game's folder, so that a new version of the game leaves it alone. Empty if nothing is saved, as in a film.
	const FString& Folder() const { return Where; }
	static constexpr int32 Slots = 3;
	FCabSaveSlot Look(int32 InSlot) const;
	// The one that was played last, or 0.
	int32 Newest() const;
	// From now on the first player plays this one. A new game puts what was there aside, as slotN.json.replaced, and only the last one of those is kept.
	void Use(int32 InSlot, bool bNew);

	void UseFolder(const FString& Path) { Where = Path; } // For tests

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	TMap<int32, TSharedPtr<FCabProgress>> Players;
	FString Where;
	int32 Slot = 1;
	bool bLeaveAlone = false; // The save is from a newer version

	FString FileOf(int32 InSlot) const;
};
