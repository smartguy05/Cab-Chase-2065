#include "CabJobs.h"

#include "CabCity.h"
#include "CabFinds.h"
#include "CabChimes.h"
#include "CabContent.h"
#include "CabInputGame.h"
#include "CabJobsScreen.h"
#include "CabLaw.h"
#include "CabMapScreen.h"
#include "CabSaves.h"
#include "CabNavigator.h"
#include "CabObstacle.h"
#include "CabPassenger.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "CabWanted.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"

DEFINE_LOG_CATEGORY(LogCabJobs);

namespace
{
	constexpr double ThinkEveryS = 0.4; // One journey is looked up at a time
	constexpr double NoticeForS = 5;
	constexpr double RemarkEveryS = 9;

	FString Word(const FString& Id, const TMap<FString, FString>& Values = {})
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		return Content->Fill(Content->Text(Id).Get(FString()), Values);
	}
	FString MarksOf(int32 Count) { return Word(TEXT("common.marks"), { { TEXT("count"), FText::AsNumber(Count).ToString() } }); }
	FString TimeOf(double Seconds)
	{
		const int32 Whole = FMath::Max(0, FMath::CeilToInt(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
	}
	FString FareName(const FString& Id)
	{
		const FCabItem* Fare = FCabContent::Current()->Find(TEXT("fares/fares"), Id);
		if (!Fare) { Fare = FCabContent::Current()->Find(TEXT("fares/ordinary_passengers"), Id); }
		if (!Fare) { Fare = FCabContent::Current()->Find(TEXT("fares/help"), Id); }
		return Fare ? Fare->Text(TEXT("name")) : FString();
	}
}

UCabJobs::UCabJobs()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

const FCabItem* UCabJobs::FareItem(const FString& Id)
{
	const FCabItem* Fare = FCabContent::Current()->Find(TEXT("fares/fares"), Id);
	if (!Fare) { Fare = FCabContent::Current()->Find(TEXT("fares/ordinary_passengers"), Id); }
	return Fare ? Fare : FCabContent::Current()->Find(TEXT("fares/help"), Id);
}

UCabJobs* UCabJobs::Of(const APawn* Pawn) { return Pawn ? Pawn->FindComponentByClass<UCabJobs>() : nullptr; }
ACabPawn* UCabJobs::Cab() const { return Cast<ACabPawn>(GetOwner()); }
ACabPlayerController* UCabJobs::Player() const { return Cab() ? Cast<ACabPlayerController>(Cab()->GetController()) : nullptr; }
UCabWanted* UCabJobs::Wanted() const { return UCabWanted::Of(Cab()); }
UCabNavigator* UCabJobs::Navigator() const { return UCabNavigator::Of(Cab()); }

double UCabJobs::RepairEach() const
{
	const FCabCab* Kind = Cab() && Cab()->Flight() ? FCabContent::Current()->Cab(Cab()->Flight()->Numbers().Cab) : nullptr;
	return Kind ? Kind->RepairPerPercent : 0;
}

void UCabJobs::BeginPlay()
{
	Super::BeginPlay();
	FString Problem;
	FCabRouteFinder Finder;
	if (!FCabJobNumbers::Read(*FCabContent::Current(), Numbers, Problem) || !FCabRouteFinder::Read(*FCabContent::Current(), Finder, Problem) || !FCabDeeds::Read(*FCabContent::Current(), Deeds, Problem) || !FCabMapNumbers::Read(*FCabContent::Current(), MapNumbers, Problem))
	{
		UE_LOG(LogCabJobs, Error, TEXT("There are no jobs: %s"), *Problem);
		return;
	}
	bReady = true;
	Teacher.Emplace();
	if (!Teacher->Read(*FCabContent::Current())) { Teacher.Reset(); UE_LOG(LogCabJobs, Error, TEXT("Nothing is taught, because prompts.json lacks its rules")); }
	Arrive();
	Pinned = MakeUnique<FCabJobBoard>(Numbers, Finder, FMath::Rand());
	CallInS = Numbers.TrialFirstS;
	HailInS = Numbers.HailFromS;
	RefreshInS = Numbers.RefreshS;
	ACabPawn* Mine = Cab();
	Mine->OnCrash.AddUObject(this, &UCabJobs::Crashed);
	Mine->StopHelp = [Weak = TWeakObjectPtr<const UCabJobs>(this)](const FCabFlightState& State, const FCabFlightNumbers& Flight, FCabFlightInput& Input)
	{
		const UCabJobs* Me = Weak.Get();
		if (!Me || (!Me->Now && !Me->Hailing)) { return; }
		if (!Me->Now && FVector::Dist(Me->Hailing->From.Place, State.Place) > Me->Numbers.ArriveM) { return; } // They may only be flying past
		// Somebody heavy, or with far too many bags
		if (Input.Climb > 0 && Me->Now && Me->Now->IsAboard()) { Input.Climb *= 1 + Me->Now->HardValue(TEXT("climb")); }
		// Nobody gets out during a pursuit, so there is nothing to stop for
		const UCabWanted* Police = Me->Wanted();
		if (Me->Now && Me->Now->IsAboard() && Police && Police->Heat() && Police->Heat()->Hunt() == ECabHunt::Pursuit) { return; }
		const TOptional<FVector> Place = Me->Now ? Me->Now->StopPlace(State.Place) : TOptional<FVector>(Me->Hailing->From.Place);
		if (!Place || FVector::Dist(*Place, State.Place) > Me->Numbers.StopFromM) { return; }
		// Never against a wall that stands between. Traffic moves on
		FHitResult Wall;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CabStopHelp), false, Me->GetOwner());
		if (Me->GetWorld()->LineTraceSingleByChannel(Wall, CabUnits::ToUnreal(State.Place), CabUnits::ToUnreal(*Place), ECC_Pawn, Params) && !Cast<ICabObstacle>(Wall.GetActor())) { return; }
		CabStopHelp(Me->Numbers, *Place, State, Flight, Input);
	};
	// Only noted here, because whoever runs the game must put the cab back first
	Mine->OnWreckOver.AddWeakLambda(this, [this](ACabPawn*) { bWreckOver = true; });
	if (UCabWanted* Police = Wanted())
	{
		Police->OnEvent.AddUObject(this, &UCabJobs::WantedSays);
		Police->OnCaughtOver.AddWeakLambda(this, [this](ACabPawn*) { bCaughtOver = true; });
	}
	if (UCabCity* City = UCabCity::Of(this))
	{
		// The stops of a round that are left, because their order is up to the player
		City->Blips.Add([Weak = TWeakObjectPtr<const UCabJobs>(this)](const APawn* For, TArray<FCabBlip>& Out)
		{
			if (Weak.IsValid() && Weak->GetOwner() == For && Weak->Waver() && !Weak->Ride())
			{
				FCabBlip One;
				One.Place = Weak->Waver()->From.Place;
				One.Shape = { { 0, -5 }, { 4, 3 }, { -4, 3 }, { 0, -5 } };
				One.Colour = FLinearColor(1.f, 0.6f, 0.1f);
				Out.Add(One);
			}
			if (Weak.IsValid() && Weak->GetOwner() == For) { Weak->ShowCover(Out); }
			const FCabRide* Its = Weak.IsValid() && Weak->GetOwner() == For ? Weak->Ride() : nullptr;
			if (!Its || !Its->Step() || Its->Step()->Type != "visit_all") { return; }
			for (int32 i = 0; i < Its->Job().Stops.Num(); ++i)
			{
				if (Its->IsStopDone(i)) { continue; }
				FCabBlip One;
				One.Place = Its->Job().Stops[i].Place;
				One.Shape = { { 0, -6 }, { 6, 0 }, { 0, 6 }, { -6, 0 }, { 0, -6 } };
				One.Colour = FLinearColor(1.f, 0.75f, 0.2f);
				One.bKeepAtEdge = true;
				Out.Add(One);
			}
		});
	}
}

int32 UCabJobs::Marks() const { return Owns().Marks; }
int32 UCabJobs::JobsDone() const { return Owns().JobsDone; }

FCabProgress& UCabJobs::Owns() const
{
	UCabSaves* Saves = UCabSaves::Of(this);
	const ULocalPlayer* Local = Player() ? Player()->GetLocalPlayer() : nullptr;
	if (Saves && (Local || Seat >= 0))
	{
		// The controller may be gone when the last save is made
		if (Local) { Seat = UCabInputHost::Seat(Local); }
		return Saves->Player(Seat);
	}
	if (!Alone) { Alone = MakeShared<FCabProgress>(FCabProgress::New(*FCabContent::Current())); }
	return *Alone;
}

void UCabJobs::Arrive()
{
	Load();
	News.Reset();
	// Whose buttons went back to how they were should not find out in a chase
	if (UCabInputHost* Buttons = GetWorld() && GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UCabInputHost>() : nullptr) { if (const FString Said = Buttons->TakeMessage(); !Said.IsEmpty()) { News.Add(Said); } }
	// Or they wonder why a new flight begins with a hurt cab
	if (const FCabDamageModel* Hurt = Cab()->Damage(); Hurt && FMath::RoundToInt(Hurt->Health()) < 100) { News.Add(Word(TEXT("flight.still_hurt"))); }
}

void UCabJobs::Load()
{
	const FCabOwned* Mine = Owns().Mine();
	FString Problem;
	if (!Mine || !Cab()->UseCab(Mine->Build, Problem)) { UE_LOG(LogCabJobs, Error, TEXT("The saved cab cannot fly: %s"), *Problem); return; }
	FCabDamageModel* Hurt = Cab()->Damage();
	if (Hurt) { Hurt->RepairTo(100); } // It may have been another save's cab
	// Never so hurt that it would explode at once
	if (!Hurt || Mine->Health() < 1) { return; }
	for (int32 i = 0; i < FMath::Min(CabDamage::Areas, Mine->Damage.Num()); ++i) { Hurt->Take(Mine->Damage[i], (ECabArea)i); }
}

void UCabJobs::Keep()
{
	FCabProgress& All = Owns();
	const FCabDamageModel* Hurt = Cab() ? Cab()->Damage() : nullptr;
	FCabOwned* Mine = All.Mine();
	// A cab that is only being tried from the pause screen is not theirs
	if (Mine && Hurt && !Hurt->IsWrecked() && Cab()->Flight() && Cab()->Flight()->Numbers().Cab == Mine->Build.Cab)
	{
		Mine->Damage.Reset();
		if (Hurt->Health() < 100) { for (int32 i = 0; i < CabDamage::Areas; ++i) { Mine->Damage.Add(Hurt->At((ECabArea)i)); } }
	}
	if (UCabSaves* Saves = UCabSaves::Of(this)) { Saves->Save(); }
	KeptS = 0;
	KeptMany = Found();
}

int32 UCabJobs::Found()
{
	const FCabProgress& All = Owns();
	return HashCombine(All.HidesFound.Num() + 100 * All.ParkingFound.Num() + 100000 * All.Shortcuts.Num(), HashCombine(All.Learned.Num() + 100 * All.Stops.Num(), GetTypeHash(All.Garage)));
}

void UCabJobs::KeepNowAndThen(double Seconds)
{
	KeptS += Seconds;
	const TCHAR* When = Found() != KeptMany ? TEXT("saves.after_find_s") : TEXT("saves.every_s");
	if (KeptS < FCabContent::Current()->Tuning(When).Get(60)) { return; }
	const double From = FPlatformTime::Seconds();
	Keep();
	UE_LOG(LogCabJobs, Log, TEXT("Saved by itself in %.1f ms"), (FPlatformTime::Seconds() - From) * 1000);
}

void UCabJobs::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bReady && !bAtTitle) { Keep(); }
	HideScreen();
	if (Figure) { Figure->Destroy(); }
	if (Finds) { Finds->Destroy(); }
	if (ACabPawn* Mine = Cab())
	{
		Mine->StopHelp = nullptr;
		Mine->OnCrash.RemoveAll(this);
		Mine->OnWreckOver.RemoveAll(this);
	}
	if (UCabWanted* Police = Wanted())
	{
		Police->OnEvent.RemoveAll(this);
		Police->OnCaughtOver.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void UCabJobs::Crashed(ACabPawn*, const FCabPawnHit& Hit) { CrashLost += Hit.Lost; CrashedForDeeds = true; }

void UCabJobs::WantedSays(UCabWanted* Who, FName What)
{
	if (What == "caught") { CaughtAt = Who->Heat()->Level(); }
	else if (What == "pursuit") { Remark(TEXT("chase")); }
	else if (What == "escaped") { bEscaped = true; Remark(TEXT("escaped")); }
	else if (What == "let_go") { bLetGo = true; }
}

// ---- Words

void UCabJobs::Say(const FString& File, const FString& Prefix, const FString& Step, const FString& Trigger)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabItem* Best = nullptr;
	int32 Least = MAX_int32, Same = 0;
	for (const FCabItem* One : Content->All(TEXT("script")))
	{
		if (One->File != File || !One->Id.StartsWith(Prefix, ESearchCase::CaseSensitive) || One->Text(TEXT("step")) != Step || One->Text(TEXT("trigger")) != Trigger) { continue; }
		// The version they have not heard for longest, and any of those that are alike
		const int32 Times = Heard.FindRef(One->Id);
		Same = Times < Least ? 1 : Times == Least ? Same + 1 : Same;
		if (Times < Least || (Times == Least && FMath::RandHelper(Same) == 0)) { Best = One; }
		Least = FMath::Min(Least, Times);
	}
	if (!Best) { return; }
	++Heard.FindOrAdd(Best->Id);
	const TSharedPtr<FJsonValue> Name = Content->Value(TEXT("fares"), TEXT("subtitle_names.") + Best->Text(TEXT("speaker")));
	const FString Speaks = Name ? Name->AsString() : FareName(Best->Text(TEXT("speaker")));
	const FString Text = (Speaks.IsEmpty() ? FString() : Speaks + TEXT(": ")) + Best->Text(TEXT("text"));
	// Long enough to read, until the voices are recorded
	Queue.Add({ Text, FMath::Max(3.0, 1.5 + Text.Len() * 0.05) });
}

void UCabJobs::Remark(const TCHAR* Trigger)
{
	if (!Now || !Now->HasPassenger() || RemarkInS > 0) { return; }
	if (Now->Job().bOrdinary)
	{
		const FString When = Trigger;
		if (When != TEXT("crash") && When != TEXT("chase")) { return; }
		RemarkInS = RemarkEveryS;
		Say(TEXT("script/passengers.csv"), TEXT("PAS_") + Now->Job().Fare.ToUpper() + TEXT("_"), TEXT("ordinary"), When);
		return;
	}
	RemarkInS = RemarkEveryS;
	Say(TEXT("script/common.csv"), TEXT("ANY_") + Now->Job().Fare.ToUpper() + TEXT("_"), TEXT("fare"), Trigger);
}

void UCabJobs::Tell(const FString& Text)
{
	NoticeText = Text;
	NoticeS = NoticeForS;
}

FString UCabJobs::Goal() const
{
	if (!Now || !Now->Step()) { return FString(); }
	const FCabJob& Job = Now->Job();
	const FCabJobStep& Step = *Now->Step();
	if (Now->IsWaitingForPolice()) { return Word(TEXT("goal.job.escape")); }
	if (Now->IsUnnoticed()) { return Word(TEXT("goal.job.be_noticed")); }
	const FCabJobPlace* To = Now->Target();
	if (Job.bOrdinary && Step.Id == "drive") { return Word(TEXT("goal.ordinary.drive"), { { TEXT("place"), To ? To->Name : FString() } }); }
	// A built game does not keep the capitals of a name as they were written, and words are looked up letter for letter
	FString Id = TEXT("goal.job.") + Step.Id.ToString().ToLower();
	if (Step.Id == "drive" && !Job.Cargo.IsEmpty()) { Id = TEXT("goal.job.drive_cargo"); }
	if (Step.Id == "to_pickup" && !Job.Cargo.IsEmpty()) { Id = TEXT("goal.job.to_cargo"); }
	return Word(Id, { { TEXT("name"), FareName(Job.Fare) }, { TEXT("place"), To ? To->Name : FString() }, { TEXT("done"), FString::FromInt(Now->StopsDone()) },
		{ TEXT("total"), FString::FromInt(Job.Stops.Num()) }, { TEXT("seconds"), FString::FromInt(FMath::CeilToInt(Now->ChaseLeftS())) } });
}

FString UCabJobs::GoalFloor() const
{
	const FCabJobPlace* To = Now && !Now->IsWaitingForPolice() && !Now->IsUnnoticed() ? Now->Target() : nullptr;
	if (!To || !Cab()->Flight()) { return FString(); }
	// The cab's own floor is counted as on the screen
	const int32 Floor = FMath::RoundToInt32(To->Place.Z / CabUnits::FloorM), Up = Floor - FMath::FloorToInt32(Cab()->Flight()->State.Place.Z / CabUnits::FloorM);
	return Word(Up > 1 ? TEXT("goal.floor_up") : Up < -1 ? TEXT("goal.floor_down") : TEXT("goal.floor_here"), { { TEXT("floor"), FString::FromInt(Floor) }, { TEXT("count"), FString::FromInt(FMath::Abs(Up)) } });
}

bool UCabJobs::IsNearPlace() const
{
	const FCabJobPlace* To = Now ? Now->Target() : nullptr;
	return To && Cab()->Flight() && FVector::Dist(To->Place, Cab()->Flight()->State.Place) <= Numbers.ArriveM;
}

double UCabJobs::TimeLeftS() const { return Now && Now->IsAboard() && Now->Job().TargetS > 0 ? FMath::Max(0.0, Now->Job().TargetS - Now->RideS()) : -1; }

// How to do what is asked for now, in this player's own buttons.
FString UCabJobs::Label() const
{
	return !GarageNear().IsEmpty() ? TEXT("garage") : !bEverPickedUp && Now && Now->Step() && Now->Step()->Type == "pickup" && IsNearPlace() ? TEXT("hover")
		: Now && Now->Step() && Now->Step()->Type == "visit_all" && Now->Job().Stops.Num() - Now->StopsDone() > 1 ? TEXT("next_stop") : TEXT("");
}

FString UCabJobs::Prompt() const
{
	const FString Fixed = Label();
	const FString Lesson = Fixed.IsEmpty() && Teacher && ACabPlayerController::OptionOf(Cab(), "prompts") > 0 ? Teacher->Showing() : Fixed;
	// Nobody remembers a button that they were told about once, so it is there whenever it would do something
	return Lesson.IsEmpty() && CanAsk() ? PromptText(TEXT("assist_now")) + TEXT(" ") + Word(TEXT("assist.") + Now->Job().Fare) : PromptText(Lesson);
}

// ---- The ride

bool UCabJobs::Start(const FString& TemplateId)
{
	const UCabCity* City = UCabCity::Of(this);
	if (!bReady || !City || !City->IsOpen()) { return false; }
	for (int32 i = 0; i < 40; ++i)
	{
		const FCabJob Job = Pinned->ThinkOf(*FCabContent::Current(), City->Network(), TemplateId);
		if (Job.IsSet()) { return Start(Job); }
	}
	return false;
}

bool UCabJobs::Start(const FCabJob& Job)
{
	const UCabCity* City = UCabCity::Of(this);
	if (!bReady || !Job.IsSet() || !City || !City->IsOpen()) { return false; }
	const FCabJob Mine = Job; // It may be the one that is waiting
	StopHailing(false);
	EndRide();
	Owns().Stops.Reset(); // They chose the job, so the GPS leads there
	Leading.Forget();
	Waiting.Reset();
	Pinned->Took(Mine.Id);
	Now = MakeUnique<FCabRide>(Numbers, Mine, *FCabContent::Current());
	CrashLost = 0;
	NearMissesBefore = Cab()->NearMisses();
	if (Wanted()) { Wanted()->Refill(); }
	Deeds.Begin();
	bPainted = bHelped = false;
	Using = bWantsFavour && FavourHelps(Mine) ? Owns().Favour : FString();
	GunS = 0;
	GoingTo.Reset();
	UE_LOG(LogCabJobs, Log, TEXT("%s %s: from %s to %s by %d stops, %.1f km, %d marks, %.0f s, Heat %.0f"), *Mine.Id, *Mine.Title, *Mine.From.Id, *Mine.To.Id, Mine.Stops.Num(), Mine.Km, Mine.Pay, Mine.TargetS, Mine.Heat);
	OnEvent.Broadcast(this, "started");
	return true;
}

void UCabJobs::EndRide()
{
	if (!Now) { return; }
	if (Figure && !Now->IsDone()) { Figure->Hide(); }
	Now.Reset();
	Using.Reset();
	FeelWeight();
	GoingTo.Reset();
	Leading.Forget(); // Their own stops take over again
	if (Navigator()) { Navigator()->KeepToRoads(false); Navigator()->GoNowhere(); }
	if (Wanted()) { Wanted()->GateIdTimes = 1; Wanted()->bAlwaysWitnessed = Wanted()->bWavedThrough = false; }
	bTailWaits = false;
	bForgot = false;
	StopHailing(false);
	if (Wanted() && Wanted()->Heat()) { Wanted()->Heat()->Unload(); }
	CallInS = Numbers.TrialNextS;
}

void UCabJobs::FeelWeight()
{
	FCabFlightModel* Flight = Cab() ? Cab()->Flight() : nullptr;
	if (!Flight) { return; }
	FCabLoad Load;
	auto Add = [&Load](const TSharedPtr<FJsonObject>& From)
	{
		double Its = 0;
		if (From && From->TryGetNumberField(TEXT("climb"), Its)) { Load.Climb *= 1 + Its; }
		if (From && From->TryGetNumberField(TEXT("turn_radius"), Its)) { Load.TurnRadius *= 1 + Its; }
		if (From && From->TryGetNumberField(TEXT("ram_force"), Its)) { Load.Ram *= 1 + Its; }
	};
	if (Now && Now->IsAboard())
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		const FCabItem* Fare = Now->HasPassenger() ? Content->Find(TEXT("fares/fares"), Now->Job().Fare) : nullptr;
		const TSharedPtr<FJsonObject>* Values = nullptr;
		for (const TCHAR* Which : { TEXT("quirk_values"), TEXT("values") }) { if (Fare && Fare->Fields->TryGetObjectField(Which, Values)) { Add(*Values); } }
		const TSharedPtr<FJsonValue> Cargo = Now->Job().Cargo.IsEmpty() ? nullptr : Content->Value(TEXT("jobs"), TEXT("cargo.") + Now->Job().Cargo + TEXT(".change"));
		if (Cargo && Cargo->Type == EJson::Object) { Add(Cargo->AsObject()); }
	}
	Flight->Carry(Load);
	HeavyFromM = Taught.ClimbedM;
	if (Load.IsHeavy()) { UE_LOG(LogCabJobs, Log, TEXT("Heavy: climbs %.2f, turns %.2f as wide, rams %.2f"), Load.Climb, Load.TurnRadius, Load.Ram); }
}

void UCabJobs::Leave()
{
	if (!Now) { return; }
	UE_LOG(LogCabJobs, Log, TEXT("Left %s"), *Now->Job().Id);
	// Somebody who waved finds another cab
	if (!Now->Job().bOrdinary) { Pinned->Return(FCabJob(Now->Given())); }
	EndRide();
}

// Benny can be heard. fares.json, screams_on_hard_drop.
void UCabJobs::Scream()
{
	const FCabItem* Fare = FCabContent::Current()->Find(TEXT("fares/fares"), Now->Job().Fare);
	const TSharedPtr<FJsonObject>* Values = nullptr;
	if (!Fare || Fare->Text(TEXT("quirk")) != TEXT("screams_on_hard_drop") || !Fare->Fields->TryGetObjectField(TEXT("quirk_values"), Values)) { return; }
	const UCabLaw* Law = UCabLaw::Of(this);
	const double Within = (*Values)->GetNumberField(TEXT("police_within_m"));
	const FVector Here = Cab()->Flight()->State.Place;
	if (Law && Law->Model() && Wanted()->Heat()->bTracksId && Law->Model()->Units().ContainsByPredicate([&](const FCabPoliceUnit& One) { return FVector::Dist(One.Place, Here) < Within; }))
	{
		Wanted()->Heat()->AddId((*Values)->GetNumberField(TEXT("id_per_hard_drop")));
	}
}

void UCabJobs::Work(double Seconds)
{
	if (LeftBehind()) { return; }
	if (bForgot && (ForgotInS -= Seconds) <= 0) { ForgotInS = ThinkEveryS; Remember(); }
	UCabWanted* Police = Wanted();
	const FCabFlightState& State = Cab()->Flight()->State;
	const FCabHeat* Heat = Police ? Police->Heat() : nullptr;
	FCabRideStep Step;
	Step.Place = State.Place;
	Step.Kmh = State.Velocity().Size() * 3.6;
	if (Heat)
	{
		Step.bPursuit = Heat->Hunt() == ECabHunt::Pursuit;
		Step.bHunted = Heat->IsHunted();
		Step.bMade = Heat->IsMade();
		Step.HeatLevel = Heat->Level();
		Step.bSeen = Police->IsSeen();
		Step.bOrderly = Police->IsOrderly();
		Step.bOnRoad = Police->IsOnRoad();
		Step.bSpeeding = Police->IsSpeeding();
		Step.bTailed = Police->IsTailed();
	}
	AnyShots(Seconds);
	Step.CrashLost = CrashLost;
	Step.MoodMore = Cab()->Built().Changed(TEXT("mood_start"), 0);
	Step.ShakeTimes = Cab()->Built().Changed(TEXT("passenger_shake"), 1);
	Step.bHardDrop = State.bDropping && !bWasDropping;
	Step.NearMisses = Cab()->NearMisses() - NearMissesBefore;
	CrashLost = 0;
	NearMissesBefore = Cab()->NearMisses();
	bWasDropping = State.bDropping;
	const bool bWasAboard = Now->IsAboard(), bPassenger = Now->HasPassenger();
	if (Now->HasPassenger() && Heat)
	{
		if (Step.bHardDrop) { Remark(TEXT("hard_drop")); Scream(); }
		if (Step.CrashLost > 0) { Remark(TEXT("crash")); }
		else if (Step.NearMisses > 0) { Remark(TEXT("near_miss")); }
	}

	TArray<FString> Events;
	Now->Step(Step, Seconds, Events);
	if (Now->IsTelling() && Police && Police->Heat()) { Police->Heard(); }
	if (Police) { Police->bWavedThrough = Now->IsWavedThrough(); }
	if (Navigator()) { Navigator()->KeepToRoads(Now->HasCover()); }
	// Behind a corner there is no room for it, so it comes a little later
	if (bTailWaits && Police && !Step.bHunted && Police->SendTail(Numbers.TailStartsM, Numbers.TailStaysS))
	{
		bTailWaits = false;
		Tell(Word(TEXT("cover.tail")));
	}
	for (const FString& One : Events)
	{
		UE_LOG(LogCabJobs, Log, TEXT("%s: %s, mood %.0f, %.0f s"), *Now->Job().Id, *One, Now->Mood(), Now->RideS());
		if (One == TEXT("heat"))
		{
			if (Police) { Police->StartChase(FMath::Max(Now->Job().Heat, Now->Job().TwistHeat), Numbers.HotFromM); }
			continue;
		}
		if (One == TEXT("quirk")) { ShowQuirk(); continue; }
		if (One == TEXT("tail")) { bTailWaits = true; continue; }
		if (One == TEXT("cover_back"))
		{
			Tell(FCabContent::Current()->Fill(Word(TEXT("cover.back")), { { TEXT("seconds"), FString::FromInt(FMath::RoundToInt32(Numbers.CoverSafeS)) } }));
			continue;
		}
		if (One == TEXT("cover_gone"))
		{
			bTailWaits = false;
			Tell(Word(TEXT("cover.seen")));
			if (Police) { Police->StartChase(Numbers.CoverHeat, Numbers.HotFromM); }
			continue;
		}
		if (One == TEXT("tip"))
		{
			Say(TEXT("script/common.csv"), TEXT("ANY_NANA_"), TEXT("office"), TEXT("tip_off"));
			if (Police) { Police->StartChase(Numbers.TipHeat, Numbers.HotFromM); }
			continue;
		}
		if (One == TEXT("drive,ping"))
		{
			Tell(Word(TEXT("cargo.ping")));
			if (Heat && !Heat->IsHunted()) { Police->StartChase(Now->Job().Heat, Numbers.HotFromM); }
		}
		if (One == TEXT("drive,battery_dead")) { Tell(Word(TEXT("cargo.battery_dead"))); }
		FString Where, When;
		One.Split(TEXT(","), &Where, &When);
		if (Now->Job().bOrdinary) { continue; }
		if (When == TEXT("half_time") && Now->Job().bChangesEnd)
		{
			bForgot = true;
			ForgotInS = 0;
		}
		if (When == TEXT("mood_low")) { RemarkInS = 0; Remark(TEXT("mood_low")); }
		else { Say(TEXT("script/jobs.csv"), Now->Job().Id + TEXT("_"), Where, When); }
	}
	if (!bWasAboard && Now->IsAboard())
	{
		CabChimes::Play(this, "door_shut");
		if (Heat && Now->HasPassenger())
		{
			bEverPickedUp = true;
			// Oriel is covered in what she stole
			const FCabItem* Fare = FCabContent::Current()->Find(TEXT("fares/fares"), Now->Job().Fare);
			const TSharedPtr<FJsonObject>* Values = nullptr;
			if (!Fare || !Fare->Fields->TryGetObjectField(TEXT("quirk_values"), Values) || !(*Values)->TryGetNumberField(TEXT("gate_id_multiplier"), Police->GateIdTimes)) { Police->GateIdTimes = 1; }
			Police->Heat()->Unload();
			// The police learn to look for faces in mission 2, and never look for ordinary ones
			Police->Heat()->bTracksId = Numbers.TrialMissions >= 2 && !Now->Job().bOrdinary;
			if (Police->Heat()->bTracksId && Owns().Photos > 0)
			{
				Police->Heat()->AddId(Owns().Photos);
				Owns().Photos = 0;
			}
		}
		FeelWeight();
		if (Now->Job().bOrdinary) { TookOrdinary(); }
		else if (const FCabItem* Fare = Now->HasPassenger() ? FCabContent::Current()->Find(TEXT("fares/fares"), Now->Job().Fare) : nullptr; Fare && UCabWanted::KnowsHelp(Fare->Text(TEXT("assist")))) { Tell(PromptText(TEXT("assist_later"), false) + TEXT(" ") + Word(TEXT("assist.") + Fare->Id)); }
	}
	if (Now->IsDone() && bPassenger && Now->Job().HasEnd() && Figure) { Figure->Leave(Now->Job().To.Id, Now->Job().To.Place, State.Place); }
	else { ShowPassenger(); }
	if (Now->IsDone() && Now->Job().HasEnd()) { CabChimes::Play(this, "door_open"); }
	if (Now->IsDone()) { ShowResults(); }
	else if (!Now->Failed().IsNone()) { ShowFailed(Now->Failed(), FString()); }
	else { Guide(); }
}

bool UCabJobs::MakeFigure()
{
	if (Figure) { return true; }
	FActorSpawnParameters How;
	How.Owner = Cab(); // The light above them is only for this player
	Figure = GetWorld()->SpawnActor<ACabPassenger>(How);
	return Figure != nullptr;
}

void UCabJobs::ShowPassenger()
{
	const FCabJobStep* Step = Now->Step();
	const bool bWaits = Step && !Now->IsAboard() && Now->Job().Cargo.IsEmpty() && !Now->Job().Fare.IsEmpty() && Now->Target() && Now->Target()->Id == Now->Job().From.Id;
	if (!bWaits)
	{
		if (Figure) { Figure->Hide(); }
		return;
	}
	if (!MakeFigure()) { return; }
	Figure->Dress(FareItem(Now->Job().Fare));
	Figure->Wave(false);
	const FCabJobPlace& From = Now->Job().From;
	if (Figure->WaitAt(From.Id, From.Place) && Step->Type == "pickup")
	{
		Figure->Board(Now->HoldShare(), Cab()->Flight()->State.Place);
		if (Now->HoldShare() > 0 && !bDoorOpen) { CabChimes::Play(this, "door_open"); }
		bDoorOpen = Now->HoldShare() > 0;
	}
}

// Shows the way to wherever the ride goes next.
void UCabJobs::Guide()
{
	if (Owns().Stops.Num()) { return; }
	if (Now->IsUnnoticed())
	{
		// The one it was sent to stays, also when another is nearer on the way
		if (GoingTo.StartsWith(TEXT("before_")) || !Navigator()) { return; }
		const UCabLaw* Law = UCabLaw::Of(this);
		FVector Spot;
		const FCabWatchPlace* Camera = Law ? Law->WatchedRoad(Cab()->Flight()->State.Place, Numbers.BeforeCameraM, Spot) : nullptr;
		GoingTo = TEXT("before_") + (Camera ? Camera->Id : FString(TEXT("nothing")));
		if (Camera) { Navigator()->GoTo(GoingTo, Spot, Camera->Name); }
		else { Navigator()->GoNowhere(); }
		if (Camera) { UE_LOG(LogCabJobs, Log, TEXT("%s sees the road at %s"), *Camera->Id, *Spot.ToCompactString()); }
		return;
	}
	const FCabJobPlace* To = Now->Target();
	const FString Id = To ? To->Id : FString();
	if (Id == GoingTo || !Navigator()) { return; }
	GoingTo = Id;
	if (!To || !Navigator()->GoTo(Id)) { Navigator()->GoNowhere(); }
}

// ---- Offers and the board

void UCabJobs::Think(double Seconds)
{
	const UCabCity* City = UCabCity::Of(this);
	const bool bHunted = Wanted() && Wanted()->Heat() && Wanted()->Heat()->Hunt() != ECabHunt::None;
	if (Waiting)
	{
		WaitingS -= Seconds;
		if (WaitingS <= 0)
		{
			// Nothing is lost by ignoring it
			if (Pinned->IsFull()) { Pinned->Remove(0); }
			Pinned->Pin(*Waiting);
			Waiting.Reset();
			CallInS = FMath::FRandRange(Numbers.CallFromS, Numbers.CallToS);
			Say(TEXT("script/common.csv"), TEXT("ANY_NANA_"), TEXT("office"), TEXT("offer_waiting"));
		}
	}
	RefreshInS -= Seconds;
	if (RefreshInS <= 0)
	{
		Pinned->Clear();
		RefreshInS = Numbers.RefreshS;
	}
	Pinned->Reputation = Owns().Reputation;
	Pinned->Carried = Owns().Carried;
	CallInS -= Seconds;
	ThinkInS -= Seconds;
	if (ThinkInS > 0) { return; }
	ThinkInS = ThinkEveryS;
	const bool bCall = !Now && !Waiting && bForHire && !bHunted && CallInS <= 0;
	if (!bCall && Pinned->IsFull()) { return; }
	const FCabJob Job = Pinned->Think(*FCabContent::Current(), City->Network(), bCall);
	if (!Job.IsSet()) { return; }
	if (!bCall)
	{
		Pinned->Pin(Job);
		return;
	}
	Waiting = Job;
	WaitingS = Numbers.OfferWaitS;
	CabChimes::Play(this, "offer");
	UE_LOG(LogCabJobs, Log, TEXT("Nana offers %s %s"), *Job.Id, *Job.Title);
	Say(TEXT("script/jobs.csv"), Job.Id + TEXT("_NANA_"), TEXT("offer"), TEXT("start"));
}

FCabListPage UCabJobs::PageOf(const FCabJob& Job) const
{
	FCabListPage Page;
	Page.Title = Job.Title;
	Page.Text = Word(TEXT("type.") + Job.Type);
	Page.Aside = [this, Job](TFunction<int32()>) -> TSharedRef<SWidget> { return SNew(SCabJobMap, this).Job([Job]() -> const FCabJob* { return &Job; }); };
	auto Fact = [&](const TCHAR* Label, const FString& Value) { if (!Value.IsEmpty()) { Page.Facts.Add({ Word(Label), Value }); } };
	Fact(TEXT("job.fare"), FareName(Job.Fare));
	Fact(TEXT("job.from"), Job.From.Name);
	Fact(TEXT("job.to"), Job.To.Name);
	Fact(TEXT("job.distance"), Word(TEXT("job.km"), { { TEXT("km"), FString::Printf(TEXT("%.1f"), Job.Km) } }));
	TArray<FString> Layers;
	TArray<FCabJobPlace> Places = Job.Stops;
	Places.Insert(Job.From, 0);
	if (Job.HasEnd()) { Places.Add(Job.To); }
	for (const FCabJobPlace& One : Places)
	{
		Layers.AddUnique(Word(TEXT("layer.") + One.Layer));
	}
	Fact(TEXT("job.layers"), FString::Join(Layers, TEXT(", ")));
	Fact(TEXT("job.pay"), MarksOf(Job.Offered()));
	if (Job.TargetS > 0) { Fact(TEXT("job.time"), TimeOf(Job.TargetS)); }
	Fact(TEXT("job.police"), Word(Job.Heat > 0 && Job.Steps.ContainsByPredicate([](const FCabJobStep& One) { return One.bSetsHeat; }) ? TEXT("job.police.hot") : Job.Heat > 0 || Job.bCover || Job.Type == TEXT("quiet_ride") || Job.Type == TEXT("decoy") || Job.Type == TEXT("errands") ? TEXT("job.police.some") : TEXT("job.police.quiet")));
	if (!Job.Cargo.IsEmpty()) { Fact(TEXT("job.cargo"), Word(TEXT("cargo.") + Job.Cargo)); }
	if (!Job.Fare.IsEmpty()) { Fact(TEXT("job.quirk"), Word(TEXT("quirk.") + Job.Fare)); }
	const FCabItem* Fare = Job.bOrdinary ? nullptr : FCabContent::Current()->Find(TEXT("fares/fares"), Job.Fare);
	if (Fare && UCabWanted::KnowsHelp(Fare->Text(TEXT("assist")))) { Fact(TEXT("job.assist"), Word(TEXT("assist.") + Job.Fare)); }
	if (!Owns().Favour.IsEmpty() && !Job.bOrdinary)
	{
		Fact(TEXT("job.favour"), Word(bWantsFavour && FavourHelps(Job) ? TEXT("job.favour_used") : TEXT("job.favour_from"), { { TEXT("name"), FareName(Owns().Favour) } }) + TEXT(" ") + Word(FavourHelps(Job) ? TEXT("favour.") + Owns().Favour : TEXT("job.favour_no")));
		if (FCabContent::Current()->Find(TEXT("fares/help"), Job.Fare)) { Page.Facts.Add({ FString(), Word(TEXT("job.favour_replace"), { { TEXT("name"), FareName(Owns().Favour) } }) }); }
	}
	return Page;
}

void UCabJobs::Close()
{
	if (Player()) { Player()->CloseList(); }
}

// OnBoard is its place there, or below 0 for one from the radio.
void UCabJobs::ShowJob(const FCabJob& Job, int32 OnBoard, bool bAtFavour)
{
	ACabPlayerController* Me = Player();
	if (!Me) { return; }
	FCabListPage Page = PageOf(Job);
	Page.Rows = { Word(TEXT("job.accept")), Word(TEXT("job.later")), Word(TEXT("job.decline")) };
	if (FavourHelps(Job)) { Page.Rows.Add(Word(bWantsFavour ? TEXT("job.favour_keep") : TEXT("job.favour_use"))); }
	if (bAtFavour) { Page.Focus = Page.Rows.Num() - 1; }
	Me->OpenList(Page, [this, Mine = Job, OnBoard](int32 Row)
	{
		if (Row == 3)
		{
			bWantsFavour = !bWantsFavour;
			ShowJob(Mine, OnBoard, true);
			return;
		}
		if (Row == 0)
		{
			if (OnBoard >= 0) { Pinned->Remove(OnBoard); }
			Start(Mine);
			Close();
			return;
		}
		if (OnBoard >= 0)
		{
			if (Row == 2) { Pinned->Remove(OnBoard); }
			OpenBoard();
			return;
		}
		Waiting.Reset();
		CallInS = FMath::FRandRange(Numbers.CallFromS, Numbers.CallToS);
		if (Row != 2)
		{
			if (Pinned->IsFull()) { Pinned->Remove(0); }
			Pinned->Pin(Mine);
		}
		Close();
	});
}

void UCabJobs::OpenOffer() { if (Waiting) { ShowJob(FCabJob(*Waiting), -1); } }

void UCabJobs::AskToLeave()
{
	FCabListPage Page;
	Page.Title = Now->Job().Title;
	Page.Text = Word(TEXT("pause.leave_ask"));
	Page.Rows = { Word(TEXT("pause.resume")), Word(TEXT("pause.leave")) };
	Player()->OpenList(Page, [this](int32 Row)
	{
		if (Row == 1) { Leave(); }
		Close();
	});
}

void UCabJobs::OpenBoard(bool bAtSort)
{
	ACabPlayerController* Me = Player();
	if (!Me || !bReady) { return; }
	FCabListPage Page;
	Page.Title = Word(TEXT("job.board"));
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	if (Now)
	{
		Page.Text = Now->Job().Title;
		Page.Facts.Add({ Word(TEXT("pause.goal")), Goal() });
		Page.Rows = { Word(TEXT("pause.resume")), Word(TEXT("map.title")), Word(TEXT("pause.leave")) };
		Me->OpenList(Page, [this](int32 Row)
		{
			if (Row == 2) { AskToLeave(); }
			else if (Row == 1)
			{
				Player()->CloseList();
				OpenMap();
			}
			else { Close(); }
		});
		return;
	}
	const TArray<FCabJob> Listed = Pinned->Jobs();
	const TArray<int32> Order = FCabJobBoard::Order(Listed, SortBy);
	if (Listed.IsEmpty()) { Page.Text = Word(TEXT("job.empty")); }
	TArray<FString> Notes;
	for (const int32 Which : Order)
	{
		const FCabJob& One = Listed[Which];
		// What it can be sorted by, for the one in front
		Notes.Add(Word(TEXT("type.") + One.Type) + TEXT(" ") + Word(TEXT("layer.") + One.From.Layer) + TEXT("."));
		if (!One.Faction.IsEmpty()) { Notes.Last() += TEXT(" ") + Word(TEXT("job.for"), { { TEXT("name"), Word(TEXT("faction.") + One.Faction) } }); }
		Page.Rows.Add(Word(TEXT("job.row"), { { TEXT("title"), One.Title }, { TEXT("pay"), MarksOf(One.Offered()) }, { TEXT("km"), FString::Printf(TEXT("%.1f"), One.Km) } }));
	}
	Page.Aside = [this, Listed, Order](TFunction<int32()> Focus) -> TSharedRef<SWidget>
	{
		// One that is not a job shows nothing
		return SNew(SCabJobMap, this).Job([Listed, Order, Focus]() -> const FCabJob* { const int32 Row = Focus(); return Order.IsValidIndex(Row) ? &Listed[Order[Row]] : nullptr; });
	};
	Page.Note = [Notes](int32 Row) { return Notes.IsValidIndex(Row) ? Notes[Row] : FString(); };
	static const TCHAR* const Sorts[] = { TEXT("job.sort_pay"), TEXT("job.sort_faction"), TEXT("job.sort_layer") };
	static_assert(UE_ARRAY_COUNT(Sorts) == (int32)ECabJobSort::Count);
	Page.Rows.Add(Word(TEXT("job.sort")) + TEXT(": ") + Word(Sorts[(int32)SortBy]));
	if (bAtSort) { Page.Focus = Listed.Num(); }
	Page.Rows.Add(Word(TEXT("map.title")));
	Page.Rows.Add(Word(TEXT("garage.go")));
	Page.Rows.Add(Word(TEXT("tow.go")));
	Page.Rows.Add(Word(TEXT("pause.resume")));
	Me->OpenList(Page, [this, Listed, Order](int32 Row)
	{
		if (Order.IsValidIndex(Row)) { ShowJob(Listed[Order[Row]], Order[Row]); }
		else if (Row == Listed.Num())
		{
			SortBy = (ECabJobSort)(((int32)SortBy + 1) % (int32)ECabJobSort::Count);
			OpenBoard(true);
		}
		else if (Row == Listed.Num() + 1)
		{
			Player()->CloseList();
			OpenMap();
		}
		else if (Row == Listed.Num() + 2)
		{
			GoTo(TEXT("last_call"));
			Close();
		}
		else if (Row == Listed.Num() + 3)
		{
			Player()->CloseList();
			if (CanTow()) { AskToTow(); }
			else { Tell(Word(TEXT("tow.not_now"))); }
		}
		else { Close(); }
	});
}

// ---- The end

void UCabJobs::ShowResults()
{
	if (Now->Job().bOrdinary) { PaidByOrdinary(); return; }
	const FCabJob Job = Now->Job();
	FCabDamageModel* Hurt = Cab()->Damage();
	int32 Total = 0;
	const double Health = Hurt ? Hurt->Health() : 100, Mood = Now->Mood();
	const TArray<FCabPayLine> Lines = Now->Pay(Health, RepairEach(), Total);
	Owns().Marks = FMath::Max(0, Owns().Marks + Total);
	++Owns().JobsDone;
	// The repairs were in the bill. Until there is a garage to choose them in
	if (Hurt) { Hurt->RepairTo(100); }
	FCabListPage Page;
	Page.Title = Word(TEXT("results.title"));
	// What was said at the door is read here, or it would come up during the next job
	Page.Text = Job.Title + (Queue.Num() ? TEXT("\n") + Queue.Last().Text : FString());
	Queue.Reset();
	WordsS = 0;
	Words.Reset();
	FString Log;
	for (const FCabPayLine& One : Lines)
	{
		Page.Facts.Add({ Word(TEXT("results.") + One.Words.ToString().ToLower()), FText::AsNumber(One.Marks).ToString() });
		Log += FString::Printf(TEXT(" %s %d"), *One.Words.ToString().ToLower(), One.Marks);
	}
	Page.Facts.Add({ Word(TEXT("results.total")), MarksOf(Total) });
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	Reward(Job, Mood, Health, Page.Facts);
	if (!Using.IsEmpty())
	{
		Owns().Favour.Reset();
		bWantsFavour = false;
	}
	if (FCabContent::Current()->Find(TEXT("fares/help"), Job.Fare))
	{
		Owns().Favour = Job.Fare;
		Page.Facts.Add({ Word(TEXT("job.favour")), Word(TEXT("job.favour_from"), { { TEXT("name"), FareName(Job.Fare) } }) + TEXT(" ") + Word(TEXT("favour.") + Job.Fare) });
	}
	Page.Rows = { Word(TEXT("results.next")) };
	UE_LOG(LogCabJobs, Log, TEXT("Done %s in %.0f s:%s, total %d, now %d"), *Job.Id, Now->RideS(), *Log, Total, Owns().Marks);
	EndRide();
	Pinned->Clear(); // The board is new after every job
	RefreshInS = Numbers.RefreshS;
	Keep();
	CabChimes::Play(this, "done");
	if (Total > 0) { CabChimes::Play(this, "money"); }
	OnEvent.Broadcast(this, "done");
	// The cab stands still, so there is no countdown
	if (Player()) { Player()->OpenList(Page, [this](int32) { Player()->CloseList(); }); }
}

void UCabJobs::ShowFailed(FName Why, const FString& Cost)
{
	if (Now->Job().bOrdinary) { LostOrdinary(Why, Cost); return; }
	const FCabJob Job = Now->Job();
	UE_LOG(LogCabJobs, Log, TEXT("Failed %s: %s"), *Job.Id, *Why.ToString().ToLower());
	EndRide();
	Queue.Reset();
	Deeds.Failed(Owns());
	Owns().ChangeReputation(Job.Faction, FMath::RoundToInt(FCabContent::Current()->Tuning(TEXT("reputation.failed")).Get(0)));
	Keep();
	CabChimes::Play(this, "failed");
	OnEvent.Broadcast(this, "failed");
	FCabListPage Page;
	Page.Title = Word(TEXT("failed.") + Why.ToString().ToLower());
	Page.Text = Word(TEXT("failed.") + Why.ToString().ToLower() + TEXT(".tick"));
	if (!Cost.IsEmpty()) { Page.Facts.Add({ Job.Title, Cost }); }
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	Page.Rows = { Word(TEXT("failed.restart")), Word(TEXT("failed.leave")) };
	if (!Player()) { return; }
	Player()->OpenList(Page, [this, Job](int32 Row)
	{
		if (Row == 0) { Start(Job); }
		Close();
	});
}

void UCabJobs::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self)
{
	Super::TickComponent(DeltaSeconds, Kind, Self);
	const UCabCity* City = UCabCity::Of(this);
	if (!bAtTitle) { Owns().PlayedS += DeltaSeconds; }
	if (!bReady || !Cab() || !Cab()->Flight() || !City || !City->IsOpen()) { return; }
	if (bAtTitle)
	{
		StayAtTitle(DeltaSeconds);
		return;
	}
	ShowScreen();
	KeepNowAndThen(DeltaSeconds);
	RemarkInS -= DeltaSeconds;
	NoticeS -= DeltaSeconds;
	if (NoticeS <= 0)
	{
		NoticeText.Reset();
		if (News.Num())
		{
			Tell(News[0]);
			News.RemoveAt(0);
		}
	}
	if (Player() && !Player()->OnProgress.IsBoundToObject(this)) { Player()->OnProgress.BindUObject(this, &UCabJobs::OpenProgress); }
	if (Player() && !Player()->OnHelp.IsBoundToObject(this)) { Player()->OnHelp.BindWeakLambda(this, [this] { OpenHelp(); }); }
	if (Player() && !Player()->OnJobs.IsBoundToObject(this))
	{
		Player()->OnJobs.BindWeakLambda(this, [this] { OpenBoard(); });
		Player()->OnLeave.BindWeakLambda(this, [this] { if (Now) { AskToLeave(); } });
		Player()->OnAgain.BindWeakLambda(this, [this] { if (Now) { Start(FCabJob(Now->Given())); } });
		Player()->JobNow = [Me = TWeakObjectPtr<UCabJobs>(this)]() -> TOptional<FCabPauseJob>
		{
			if (!Me.IsValid() || !Me->Now || Me->Now->IsDone()) { return {}; }
			// Somebody who waved is not there to be picked up a second time
			return FCabPauseJob{ Me->Now->Job().Title, Me->Goal(), !Me->Now->Job().bOrdinary };
		};
	}
	if (Player() && !Player()->OnTitle.IsBoundToObject(this))
	{
		// The city opens again from the beginning. EndPlay saves
		Player()->OnTitle.BindWeakLambda(this, [this] { UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this))); });
	}
	if (Player() && !Player()->OnMap.IsBoundToObject(this)) { Player()->OnMap.BindUObject(this, &UCabJobs::OpenMap); }
	WatchDeeds(DeltaSeconds);
	PaintInBooth(DeltaSeconds);
	KnockAtDen();
	RideLift();
	Teach(DeltaSeconds);
	Explore(DeltaSeconds);
	Follow();
	WordsS -= DeltaSeconds;
	if (WordsS <= 0)
	{
		Words.Reset();
		if (Queue.Num())
		{
			Words = Queue[0].Text;
			WordsS = Queue[0].Seconds;
			Queue.RemoveAt(0);
		}
	}

	// systems-reference.md, Money: a fine for being caught, and the repairs for a wreck
	if (bCaughtOver)
	{
		bCaughtOver = false;
		const int32 Fine = FMath::Min(FMath::RoundToInt(Numbers.FinePerLevel * CaughtAt.Get(1)), FMath::FloorToInt(Owns().Marks * Numbers.FineMostShare));
		CaughtAt.Reset();
		Owns().Marks -= Fine;
		const FString Cost = Fine > 0 ? Word(TEXT("failed.fine"), { { TEXT("cost"), FString::FromInt(Fine) } }) : FString();
		if (Now) { ShowFailed("busted", Cost); }
		else { Tell(Cost); Keep(); }
	}
	if (bWreckOver)
	{
		bWreckOver = false;
		const int32 Bill = FMath::RoundToInt(100 * RepairEach());
		FString Cost;
		if (Bill <= Owns().Marks)
		{
			Owns().Marks -= Bill;
			Cost = Word(TEXT("failed.bill"), { { TEXT("cost"), FString::FromInt(Bill) } });
		}
		else if (FCabDamageModel* Hurt = Cab()->Damage())
		{
			// Never stuck: Ozzie patches it for nothing, but not all of it
			for (int32 i = 0; i < CabDamage::Areas; ++i) { Hurt->Take((100 - Numbers.PatchedTo) / CabDamage::Areas, (ECabArea)i); }
			Cost = Word(TEXT("failed.patched"));
		}
		if (Now) { ShowFailed("wrecked", Cost); }
		else { Tell(Cost); Keep(); }
	}
	if (Player() && !Player()->IsInScreen())
	{
		for (const FCabInputEvent& Event : TArray<FCabInputEvent>(Player()->CabEvents()))
		{
			if (!Event.bStarted) { continue; }
			if (Event.Action == "assist")
			{
				if (!GarageNear().IsEmpty()) { OpenGarage(); }
				else if (Waiting) { OpenOffer(); }
				else if (CanAsk()) { Ask(); }
				else if (Now && Now->Step() && Now->Step()->Type == "visit_all") { Now->NextStop(); }
				else { Ask(); }
			}
			else if (Event.Action == "city_map") { OpenMap(); }
			else if (Event.Action == "roof_light")
			{
				bForHire = !bForHire;
				Tell(Word(bForHire ? TEXT("flight.on_duty") : TEXT("flight.off_duty")));
				if (bForHire) { CallInS = FMath::Min(CallInS, Numbers.TrialNextS); }
			}
		}
	}
	Think(DeltaSeconds);
	const FCabDamageModel* Hurt = Cab()->Damage();
	const bool bStopped = (Hurt && Hurt->IsWrecked()) || (Wanted() && Wanted()->Heat() && Wanted()->Heat()->Hunt() == ECabHunt::Caught);
	if (!bStopped) { Hail(DeltaSeconds); }
	if (Now && !bStopped) { Work(DeltaSeconds); }
}

void UCabJobs::ShowScreen()
{
	ULocalPlayer* Local = Player() ? Player()->GetLocalPlayer() : nullptr;
	if (Shown || !Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	Shown = CabJobsScreen::Make(this);
	Shown->SetVisibility(ACabPlayerController::HudSeen(Local));
	Local->ViewportClient->AddViewportWidgetForPlayer(Local, Shown.ToSharedRef(), 12);
	ShownFor = Local;
}

void UCabJobs::HideScreen()
{
	ULocalPlayer* Local = ShownFor.Get();
	if (Shown && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Shown.ToSharedRef()); }
	Shown.Reset();
}
