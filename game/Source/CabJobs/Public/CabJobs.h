#pragma once

#include "CabJobModel.h"
#include "CabProgress.h"
#include "Components/ActorComponent.h"
#include "CabJobs.generated.h"

class ACabPawn;
class ACabPlayerController;
class SWidget;
class UCabJobs;
class UCabNavigator;
class UCabWanted;
class ULocalPlayer;
struct FCabListPage;

DECLARE_LOG_CATEGORY_EXTERN(LogCabJobs, Log, All);
DECLARE_MULTICAST_DELEGATE_TwoParams(FCabJobEvent, UCabJobs*, FName What);

// One player's work: the offers on the radio, the job board, the ride they are on and their marks.
// The game mode puts it on each cab. docs/gameplay/gameplay-systems.md, Fares.
UCLASS()
class CABJOBS_API UCabJobs : public UActorComponent
{
	GENERATED_BODY()

public:
	UCabJobs();
	static UCabJobs* Of(const APawn* Pawn);

	const FCabRide* Ride() const { return Now.Get(); }
	// Announced on the radio, and not yet read. Null if there is none.
	const FCabJob* Offer() const { return Waiting.IsSet() ? &Waiting.GetValue() : nullptr; }
	const FCabJobBoard* Board() const { return Pinned.Get(); }
	int32 Marks() const;
	int32 JobsDone() const;
	// Writes down how the cab is, and saves. After every job and purchase.
	void Keep();
	bool IsForHire() const { return bForHire; }
	const FCabJobNumbers& Tuned() const { return Numbers; }

	// Begins at once, whatever else there was. False if the city is not open.
	bool Start(const FCabJob& Job);
	// The same for one template with a journey of its own, as the debug menu does.
	bool Start(const FString& TemplateId);
	void Leave();

	void OpenOffer();
	void OpenBoard();
	// The garage that the cab hovers in, by its place. Empty if there is none, or if it is shut to them now.
	FString GarageNear() const;
	void OpenGarage(const FString& Text = FString(), int32 Focus = 0);

	// started, done and failed.
	FCabJobEvent OnEvent;

	// For the screen.
	FString Goal() const;
	FString Said() const { return Words; }       // Who speaks, and what
	FString Notice() const { return NoticeText; } // Something that happened, such as a fine
	FString Prompt() const;
	double TimeLeftS() const;                    // Below 0 if nothing is timed
	bool IsNearPlace() const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self) override;

private:
	FCabJobNumbers Numbers;
	bool bReady = false;
	TUniquePtr<FCabJobBoard> Pinned;
	TUniquePtr<FCabRide> Now;
	TOptional<FCabJob> Waiting;
	double WaitingS = 0;
	double CallInS = 0;
	double ThinkInS = 0;
	double RefreshInS = 0;
	bool bForHire = true;
	bool bEverPickedUp = false;
	mutable int32 Seat = -1;                    // Which player this is
	mutable TSharedPtr<FCabProgress> Alone;    // Without a game around it, as in a test

	// Since the last step
	double CrashLost = 0;
	int32 NearMissesBefore = 0;
	bool bWasDropping = false;
	bool bWasPursued = false;
	TOptional<int32> CaughtAt; // The Heat level when they were caught
	bool bCaughtOver = false;
	bool bWreckOver = false;
	FString GoingTo;

	struct FSaying { FString Text; double Seconds = 0; };
	TArray<FSaying> Queue;
	FString Words;
	double WordsS = 0;
	FString NoticeText;
	double NoticeS = 0;
	double RemarkInS = 0; // Passengers do not remark on everything
	TMap<FString, int32> Heard;

	TSharedPtr<SWidget> Shown;
	TWeakObjectPtr<ULocalPlayer> ShownFor;

	ACabPawn* Cab() const;
	ACabPlayerController* Player() const;
	UCabWanted* Wanted() const;
	UCabNavigator* Navigator() const;
	double RepairEach() const;
	FCabProgress& Owns() const;
	void Load();
	void Rebuild(); // The cab as it is now, after a change in the garage
	void OpenUpgrades(const FString& Text = FString(), int32 Focus = 0);
	void OpenAccessories(const FString& Text = FString(), int32 Focus = 0);
	void OpenAccessory(const FString& Id, int32 From);
	void OpenCabs(const FString& Text = FString(), int32 Focus = 0);
	void AskToBuy(const FString& Name, int32 Cost, const FCabBuild& Then, TFunction<CabGarage::ENo()> Buy, TFunction<void(const FString&)> Back);

	void Think(double Seconds);
	void Work(double Seconds);
	void Guide();
	void Say(const FString& File, const FString& Prefix, const FString& Step, const FString& Trigger);
	void Remark(const TCHAR* Trigger);
	void Tell(const FString& Text);
	void Scream();
	void EndRide();
	void ShowResults();
	void ShowFailed(FName Why, const FString& Cost);
	void ShowJob(const FCabJob& Job, int32 OnBoard);
	void AskToLeave();
	FCabListPage PageOf(const FCabJob& Job) const;
	void Close();
	void Crashed(ACabPawn* Pawn, const struct FCabPawnHit& Hit);
	void WantedSays(UCabWanted* Who, FName What);
	void ShowScreen();
	void HideScreen();
};
