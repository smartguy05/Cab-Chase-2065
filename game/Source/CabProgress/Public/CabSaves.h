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

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	TMap<int32, TSharedPtr<FCabProgress>> Players;
	FString Where;
	int32 Slot = 1;

	FString FileOf(int32 InSlot) const;
};
