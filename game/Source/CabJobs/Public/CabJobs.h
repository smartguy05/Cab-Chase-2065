#pragma once

#include "CabGaps.h"
#include "CabJobModel.h"
#include "CabDeeds.h"
#include "CabMap.h"
#include "CabProgress.h"
#include "CabShopScreen.h"
#include "CabTeacher.h"
#include "Components/ActorComponent.h"
#include "CabJobs.generated.h"

class ACabFinds;
class ACabPassenger;
class ACabPawn;
class ACameraActor;
class SCabTitleScreen;
class ACabPlayerController;
class SWidget;
class UCabJobs;
class UCabNavigator;
class UCabWanted;
class ULocalPlayer;
struct FCabListPage;
struct FCabMouth;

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
	// A fare or an ordinary passenger, by ID. Null for cargo
	static const struct FCabItem* FareItem(const FString& Id);
	// Announced on the radio, and not yet read. Null if there is none.
	const FCabJob* Offer() const { return Waiting.IsSet() ? &Waiting.GetValue() : nullptr; }
	const FCabJobBoard* Board() const { return Pinned.Get(); }
	int32 Marks() const;
	int32 JobsDone() const;
	// Writes down how the cab is, and saves. After every job and purchase.
	void Keep();
	// Saves by itself in between: soon after a find, and every so often. Or a power cut would take what they found
	void KeepNowAndThen(double Seconds);
	bool IsForHire() const { return bForHire; }
	// Who waves at the cab now, or null
	const FCabJob* Waver() const { return Hailing.IsSet() ? &Hailing.GetValue() : nullptr; }
	void HailSoon() { StopHailing(true); } // For the debug menu
	const FCabJobNumbers& Tuned() const { return Numbers; }

	// Begins at once, whatever else there was. False if the city is not open.
	bool Start(const FCabJob& Job);
	// The same for one template with a journey of its own, as the debug menu does.
	bool Start(const FString& TemplateId);
	void Leave();

	void OpenOffer();
	void OpenMap();
	// Ozzie fetches the cab, wherever it is. False during a job or a chase.
	bool Tow();
	bool CanTow() const;
	void AskToTow(const FString& Stop = FString()); // There instead, if this player may start at that stop
	bool CanStartAt(const FString& Stop) const;
	bool StartAt(const FString& Stop);
	TMulticastDelegate<void(ACabPawn*)> OnTow; // Puts the cab at the garage
	// Sends the GPS to a place of content/map/places.json, and nowhere else first.
	void GoTo(const FString& PlaceId);
	const FCabProgress& Progress() const { return Owns(); }
	void OpenBoard(bool bAtSort = false);
	// The garage that the cab hovers in, by its place. Empty if there is none, or if it is shut to them now.
	FString GarageNear() const;
	// The last one that they were in. Empty in a new game
	FString LastGarage();
	void OpenGarage();
	// Rank, achievements and who knows them. From the pause screen.
	void OpenProgress();
	// Every prompt to read again. Also from the pause screen.
	void OpenHelp(int32 At = 0);

	// started, done and failed.
	FCabJobEvent OnEvent;

	// For the screen.
	FString Goal() const;
	FString GoalFloor() const;                   // Where that is, up or down. Empty if it is nowhere in particular
	FString Said() const { return Words; }       // Who speaks, and what
	FString Notice() const { return NoticeText; } // Something that happened, such as a fine
	FString Prompt() const;
	FString PromptText(const FString& Id, bool bPictures = true) const; // One of content/prompts.json, in this player's own buttons
	double TimeLeftS() const;                    // Below 0 if nothing is timed
	bool IsNearPlace() const;

	// Set before it begins: the title screen comes first, and nothing else happens until a game is chosen there.
	bool bAtTitle = false;
	TMulticastDelegate<void(ACabPawn*)> OnBegin; // Puts the cab where a game starts

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self) override;

private:
	FCabJobNumbers Numbers;
	bool bReady = false;
	TUniquePtr<FCabJobBoard> Pinned;
	ECabJobSort SortBy = ECabJobSort::Pay;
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
	FCabDeeds Deeds;
	int32 MissesCounted = 0;
	FVector WasAt = FVector::ZeroVector; // A frame ago, for the Daredevil Gaps
	CabGaps::FRuns GapRuns;
	bool CrashedForDeeds = false, bLetGo = false, bEscaped = false;
	double PlaceInS = 0;
	FCabMapNumbers MapNumbers;
	FCabStops Leading;
	FCabShortcuts Ways;
	double ExploreInS = 0;
	TWeakPtr<SWidget> MapShown;
	bool bWasDropping = false;
	bool bWasPursued = false;
	TOptional<int32> CaughtAt; // The Heat level when they were caught
	bool bCaughtOver = false;
	bool bWreckOver = false;
	FString GoingTo;
	UPROPERTY()
	TObjectPtr<ACabPassenger> Figure; // Who waits, gets in or walks away
	void ShowPassenger();
	bool MakeFigure();
	// Somebody ordinary who waves now. CabHail.cpp
	TOptional<FCabJob> Hailing;
	double HailInS = 0, HailedS = 0, HailLeastM = 0;
	bool bHailMet = false; // Picked somebody up, or flew past
	double ForgotInS = 0;
	bool bForgot = false;  // The passenger thinks about where they live
	void Hail(double Seconds);
	FCabJob SomebodyNear();
	void StopHailing(bool bSoonAnother);
	bool LeftBehind();
	void TookOrdinary();
	void ShowQuirk();
	// What the passenger can do for them, and whether they were asked. CabHelp.cpp
	bool bHelped = false;
	bool bDoorOpen = false; // Somebody is getting in
	bool bTailWaits = false; // A car without signs comes as soon as there is room behind the cab
	double GunS = 0; // How long Anders has waited
	bool CanAsk() const;
	void Ask();
	void AnyShots(double Seconds);
	// A favour of the help, and the job that it is used on. CabHelp.cpp
	bool bWantsFavour = false;
	FString Using;
	bool FavourHelps(const FCabJob& Job) const;
	void ShowCover(TArray<struct FCabBlip>& Out) const;
	void FeelWeight(); // The cab flies as whoever or whatever is in it makes it
	void Remember();
	void PaidByOrdinary();
	void LostOrdinary(FName Why, const FString& Cost);
	UPROPERTY()
	TObjectPtr<ACabFinds> Finds; // The small hidden things that this player can see

	struct FSaying { FString Text; double Seconds = 0; };
	TArray<FSaying> Queue;
	FString Words;
	double WordsS = 0;
	FString NoticeText;
	double NoticeS = 0;
	double KeptS = 0;   // Since the last save
	int32 KeptMany = 0; // What they had found then
	int32 Found();
	TArray<FString> News; // Notices that wait for their turn
	double RemarkInS = 0; // Passengers do not remark on everything
	TMap<FString, int32> Heard;

	// What they are taught, and what they did of it since the game began
	TOptional<FCabTeacher> Teacher;
	struct FTaught
	{
		bool bStarted = false, bAsked = false, bBoxed = false, bSteam = false, bDead = false, bLowMood = false, bPursued = false, bLightsOff = false;
		FVector Place = FVector::ZeroVector;
		double Nose = 0, TurnedDeg = 0, ClimbedM = 0, FollowedM = 0, LaneS = 0, IdleS = 0, HotMost = 0, Health = 100, WarnS = 0, ToldWarnS = 0;
	} Taught;
	// The respray booth they are in. CabPaint.cpp
	int32 InBooth = -1;
	double PaintS = 0;
	bool bPainted = false; // Once for each job
	FString BoothSaid;
	void PaintInBooth(double Seconds);
	// The hidden garage they are in or in front of. CabKnock.cpp
	int32 AtDen = INDEX_NONE;
	bool bDenPaid = false, bDenShut = false;
	FString DenSaid;
	void KnockAtDen();
	// What to know in a freight lift
	void RideLift();
	FString LiftSaid;
	bool bRodeLift = false;
	void ShowDens(const FString& Faction, int32 Before);
	double HeavyFromM = 0; // How high it had climbed when somebody heavy got in
	int32 TaughtGadget = 0; // Which accessory a prompt is about
	bool bMapOpened = false;
	void Teach(double Seconds);
	FString Label() const; // What a button does here, such as opening the garage. Always shown there

	TSharedPtr<SWidget> Shown;
	TWeakObjectPtr<ULocalPlayer> ShownFor;

	ACabPawn* Cab() const;
	ACabPlayerController* Player() const;
	UCabWanted* Wanted() const;
	UCabNavigator* Navigator() const;
	double RepairEach() const;
	FCabProgress& Owns() const;
	void Load();
	void Arrive(); // Load, and what they are told about it
	void StayAtTitle(double Seconds);
	void OpenTitle();
	void TitleMain();
	void TitleSlots(bool bNew);
	void TitleHowHard(int32 Slot);
	void Begin(int32 Slot, bool bNew);
	TWeakPtr<SCabTitleScreen> Title;
	UPROPERTY()
	TObjectPtr<ACameraActor> TitleView;
	FVector TitlePlace = FVector::ZeroVector;
	double TitleHeading = 0;
	double TitleS = 0;
	double CalmS = 0;     // For so long the graphics card has had nothing left to prepare
	bool bStoodStill = false;
	bool bPrepared = false;
	void Rebuild(); // The cab as it is now, after a change in the garage
	// What the player looks at in the garage
	struct FShop
	{
		struct FRow { TFunction<void()> Do; TFunction<void(int32)> Turn; TOptional<FCabBuild> Show; };
		struct FAsk { FString Name; int32 Cost = 0; FString About; TArray<double> Would; TOptional<FCabBuild> Show; TFunction<CabGarage::ENo()> Buy; int32 From = 0; };
		int32 Tab = 0;
		int32 Focus = 0;
		FString Said;
		TArray<FRow> Rows;
		TOptional<FAsk> Ask; // Whether to buy that
		FCabLook Look;       // The paint they are trying
		TOptional<FString> Spells; // Their own words for the roof sign, while they write them
		int32 WroteFrom = 0;
	} Shop;
	using FAddRow = TFunctionRef<void(FCabShopRow Row, TFunction<void()> Do, TOptional<FCabBuild> Show, TFunction<void(int32)> Turn)>;
	void OpenAchievements(int32 Group);
	void Announce(const TArray<FString>& Earned);
	void Reward(const FCabJob& Job, double Mood, double Health, TArray<TPair<FString, FString>>& Facts);
	void WatchDeeds(double Seconds);
	void LookForHidden(const FVector& Here);
	void FoundHidden(const FCabItem& Thing);
	void Promote(const TArray<int32>& Ranks);
	void TellLooks(const TArray<FString>& Had); // Those that are new in the garage
	void MapChose(FCabMapMenu& Menu);
	void Follow();
	void Explore(double Seconds);
	FString NameOf(const FCabMouth& Garage) const;
	void LeaveGarage();
	void ShowShop();
	void ShowRow(int32 Row);
	void ShopChose(const FCabShopChoice& Chosen);
	void Changed(CabGarage::ENo Said, int32 Cost);
	void AskToBuy(FShop::FAsk Ask);
	void AddCabs(const FAddRow& Add);
	void AddUpgrades(const FAddRow& Add);
	void AddAccessories(const FAddRow& Add);
	void AddPaint(const FAddRow& Add);
	void AddLetters(const FAddRow& Add);
	void AddRepair(const FAddRow& Add);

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
	void ShowJob(const FCabJob& Job, int32 OnBoard, bool bAtFavour = false);
	void AskToLeave();
	FCabListPage PageOf(const FCabJob& Job) const;
	void Close();
	void Crashed(ACabPawn* Pawn, const struct FCabPawnHit& Hit);
	void WantedSays(UCabWanted* Who, FName What);
	void ShowScreen();
	void HideScreen();
};
