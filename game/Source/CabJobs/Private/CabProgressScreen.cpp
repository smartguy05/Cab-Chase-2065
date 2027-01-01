// What a player gets for their work besides marks: experience, rank, reputation and achievements, and the page that shows them.
// docs/gameplay/exploration-and-progress.md. The rules are in CabProgress.
#include "CabCity.h"
#include "CabHeat.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabFinds.h"
#include "CabHorn.h"
#include "CabHidden.h"
#include "CabListScreen.h"
#include "CabPawn.h"
#include "CabProgress.h"
#include "CabUnits.h"
#include "CabWanted.h"

namespace
{
	FString Word(const FString& Id, const TMap<FString, FString>& Values = {})
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		return Content->Fill(Content->Text(Id).Get(Id), Values);
	}
	FString Number(int32 Count) { return FText::AsNumber(Count).ToString(); }

	// The district around a place, or nothing between them
	FString DistrictAt(const FVector& Place)
	{
		for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/districts/districts")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
			if (!One->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2) { continue; }
			const double Floor = Place.Z / CabUnits::FloorM;
			if (FMath::Abs(Place.X - One->Number(TEXT("x")).Get(0)) <= One->Number(TEXT("size_x")).Get(0) / 2 && FMath::Abs(Place.Y - One->Number(TEXT("y")).Get(0)) <= One->Number(TEXT("size_y")).Get(0) / 2
				&& Floor >= (*Floors)[0]->AsNumber() && Floor <= (*Floors)[1]->AsNumber()) { return One->Id; }
		}
		return FString();
	}
	const TCHAR* const Groups[] = { TEXT("story"), TEXT("driving"), TEXT("police"), TEXT("exploring") };
}

void UCabJobs::Announce(const TArray<FString>& Earned)
{
	for (const FString& One : Earned)
	{
		const FCabItem* Item = FCabContent::Current()->Find(TEXT("achievements"), One);
		UE_LOG(LogCabJobs, Log, TEXT("Achievement: %s"), *One);
		News.Add(Word(TEXT("flight.achievement"), { { TEXT("name"), Item ? Item->Text(TEXT("name")) : One } }));
	}
}

// Side jobs only, until the story counts too
void UCabJobs::Reward(const FCabJob& Job, double Mood, double Health, TArray<TPair<FString, FString>>& Facts)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const int32 More = FMath::RoundToInt(Content->Tuning(TEXT("experience.side_job")).Get(0));
	const TArray<FString> Looks = CabGarage::EarnedLooks(*Content, Owns());
	const TArray<int32> Ranks = Owns().Earn(*Content, More);
	Facts.Add({ Word(TEXT("results.experience")), Number(More) });
	Facts.Add({ Word(TEXT("progress.rank")), Number(Owns().Rank(*Content)) });
	if (!Job.Faction.IsEmpty())
	{
		const int32 Before = Owns().Known(Job.Faction);
		Owns().ChangeReputation(Job.Faction, FMath::RoundToInt(Content->Tuning(TEXT("reputation.side_job")).Get(0)));
		ShowDens(Job.Faction, Before);
		Facts.Add({ Word(TEXT("results.reputation_with"), { { TEXT("faction"), Word(TEXT("faction.") + Job.Faction) } }), Number(Owns().Known(Job.Faction)) });
	}
	TArray<FString> Earned;
	Deeds.Done(Job.Fare, Mood, Health, Owns(), Earned);
	// A present from a passenger, or from friends
	TellLooks(Looks);
	Announce(Earned);
	Promote(Ranks);
}

void UCabJobs::TellLooks(const TArray<FString>& Had)
{
	for (const FString& One : CabGarage::EarnedLooks(*FCabContent::Current(), Owns())) { if (!Had.Contains(One)) { News.Add(Word(TEXT("flight.look_earned"), { { TEXT("name"), Word(One) } })); } }
}

void UCabJobs::Promote(const TArray<int32>& Ranks)
{
	for (const int32 Rank : Ranks)
	{
		UE_LOG(LogCabJobs, Log, TEXT("Driver rank %d"), Rank);
		News.Add(Word(TEXT("flight.rank_up"), { { TEXT("rank"), Number(Rank) } }));
		const FString Its = TEXT("rank:") + FString::FromInt(Rank);
		auto Tells = [&](const FString& Id) { News.Add(Word(TEXT("flight.look_earned"), { { TEXT("name"), Word(Id) } })); };
		for (const FString& One : CabGarage::EarnedLooks(*FCabContent::Current(), Owns()))
		{
			FString Kind, Id;
			if (One.Split(TEXT("."), &Kind, &Id) && CabPaint::From(*FCabContent::Current(), Id).Equals(Its)) { Tells(One); }
		}
		if (CabPaint::SignsFrom(*FCabContent::Current()).Equals(Its)) { Tells(TEXT("paint.sign")); }
	}
	if (Ranks.Num()) { Say(TEXT("script/common.csv"), TEXT("ANY_NANA_"), TEXT("office"), TEXT("rank_up")); }
}

// Murals are found by seeing them from in front, with nothing in the way, and the small things by going there
void UCabJobs::LookForHidden(const FVector& Here)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double Within = Content->Tuning(TEXT("achievements.finds_within_m")).Get(0);
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		const TOptional<double> Faces = One->Number(TEXT("faces"));
		if (One->Text(TEXT("kind")) != TEXT("hidden") || !Faces || Owns().HiddenFound.Contains(One->Id)) { continue; }
		const FVector There(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM), Out = FRotator(0, *Faces, 0).Vector();
		const FVector Off = Here - There;
		if (Off.Size() > Within || (Off.GetSafeNormal() | Out) < 0.35) { continue; }
		FCollisionQueryParams Skip;
		Skip.AddIgnoredActor(Cab());
		if (GetWorld()->LineTraceTestByObjectType(CabUnits::ToUnreal(Here), CabUnits::ToUnreal(There + Out * 0.5), FCollisionObjectQueryParams(ECC_WorldStatic), Skip)) { continue; }
		FoundHidden(*One);
	}
	if (!Finds)
	{
		FActorSpawnParameters How;
		How.Owner = Cab();
		Finds = GetWorld()->SpawnActor<ACabFinds>(How);
	}
	const FCabHidden* Its = Finds ? Finds->Look(Here, Cab()->Flight()->State.Velocity().Size() * 3.6, Owns().HiddenFound) : nullptr;
	if (const FCabItem* Item = Its ? Content->Find(TEXT("map/places/places"), Its->Id) : nullptr) { FoundHidden(*Item); }
}

void UCabJobs::FoundHidden(const FCabItem& Thing)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	TArray<FString> Earned;
	const TArray<FString> Looks = CabGarage::EarnedLooks(*Content, Owns());
	if (!Deeds.Find(Thing.Id, Owns(), Earned)) { return; }
	const FString Set = Deeds.SetOf(Thing.Id);
	UE_LOG(LogCabJobs, Log, TEXT("Found %s"), *Thing.Id);
	News.Add(Word(TEXT("flight.found.") + Set, { { TEXT("name"), Thing.Text(TEXT("name")) }, { TEXT("done"), Number(Deeds.FoundIn(Set, Owns())) }, { TEXT("total"), Number(Deeds.InSet(Set)) } }));
	TellLooks(Looks);
	Announce(Earned);
	const bool bWhole = Deeds.FoundIn(Set, Owns()) >= Deeds.InSet(Set);
	Promote(Owns().Earn(*Content, FMath::RoundToInt(Content->Tuning(TEXT("experience.hidden")).Get(0) + (bWhole ? Content->Tuning(TEXT("experience.set")).Get(0) : 0))));
	Keep();
}

void UCabJobs::WatchDeeds(double Seconds)
{
	const FCabFlightState& State = Cab()->Flight()->State;
	const UCabWanted* Police = Wanted();
	const FCabHeat* Heat = Police ? Police->Heat() : nullptr;
	FCabDeedStep Step;
	Step.Kmh = State.Velocity().Size() * 3.6;
	for (const FString& Gap : UCabCity::Of(this)->GapsPassed(WasAt, State.Place, Step.Kmh, State.Tuck, GapRuns))
	{
		const FCabItem* Item = Owns().HiddenFound.Contains(Gap) ? nullptr : FCabContent::Current()->Find(TEXT("map/places/places"), Gap);
		if (!Item) { continue; }
		FoundHidden(*Item);
		CabHorn::Chime(Cab(), Cab()->GetActorLocation(), true);
	}
	WasAt = State.Place;
	Step.NearMisses = Cab()->NearMisses() - MissesCounted;
	MissesCounted = Cab()->NearMisses();
	Step.bCrashed = CrashedForDeeds;
	Step.bLetGo = bLetGo;
	Step.bEscaped = bEscaped;
	CrashedForDeeds = bLetGo = bEscaped = false;
	if (Heat)
	{
		Step.Id = Heat->Id();
		Step.HeatLevel = Heat->Level();
		Step.bHunted = Heat->IsHunted();
		Step.bMade = Heat->IsMade();
		Step.bAgainst = Police->IsAgainstTraffic();
		if (Police->IsHidden()) { Step.HidesIn = Police->HidingIn().ToString().ToLower(); }
	}
	Step.Layer = UCabCity::Of(this)->Network().LayerAt(State.Place.Z);
	PlaceInS -= Seconds;
	if (PlaceInS <= 0)
	{
		PlaceInS = 1;
		Step.District = DistrictAt(State.Place);
	}
	TArray<FString> Earned;
	Deeds.Step(Step, Seconds, Owns(), Earned);
	Announce(Earned);
	if (Earned.Num()) { Keep(); }
}

// Pause shows it, and comes back afterwards
void UCabJobs::OpenProgress()
{
	if (!Player()) { return; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabProgress& Me = Owns();
	FCabListPage Page;
	Page.Title = Word(TEXT("pause.progress"));
	const int32 Next = Me.ToNextRank(*Content);
	Page.Facts.Add({ Word(TEXT("progress.rank")), Number(Me.Rank(*Content)) });
	if (Next > 0) { Page.Facts.Add({ Word(TEXT("results.experience")), Word(TEXT("progress.next"), { { TEXT("count"), Number(Next) } }) }); }
	Page.Facts.Add({ Word(TEXT("progress.jobs")), Number(Me.JobsDone) });
	Page.Facts.Add({ Word(TEXT("progress.achievements")), Word(TEXT("progress.of"), { { TEXT("done"), Number(Me.Achievements.Num()) }, { TEXT("total"), Number(Content->All(TEXT("achievements")).Num()) } }) });
	Page.Facts.Add({ Word(TEXT("progress.districts")), Word(TEXT("progress.of"), { { TEXT("done"), Number(Me.Districts.Num()) }, { TEXT("total"), Number(Content->All(TEXT("map/districts/districts")).Num()) } }) });
	for (const TCHAR* Set : { TEXT("dogs"), TEXT("cats"), TEXT("signs"), TEXT("boosters"), TEXT("murals"), TEXT("gaps") }) { Page.Facts.Add({ Word(FString(TEXT("progress.")) + Set), Word(TEXT("progress.of"), { { TEXT("done"), Number(Deeds.FoundIn(Set, Me)) }, { TEXT("total"), Number(Deeds.InSet(Set)) } }) }); }
	Page.Facts.Add({ Word(TEXT("progress.factions")), Word(TEXT("progress.of_hundred")) });
	for (const TCHAR* One : { TEXT("velvet_table"), TEXT("brass_choir"), TEXT("understory"), TEXT("lowtide") }) { Page.Facts.Add({ Word(FString(TEXT("faction.")) + One), Number(Me.Known(One)) }); }
	Page.Rows = { Word(TEXT("progress.achievements")), Word(TEXT("common.back")) };
	Player()->OpenList(Page, [this](int32 Row)
	{
		if (Row == 0) { OpenAchievements(0); return; }
		Player()->CloseList();
		Player()->OpenPauseScreen();
	});
}

// One group at a time, or it would not fit on a small screen
void UCabJobs::OpenAchievements(int32 Group)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabListPage Page;
	Page.Title = Word(TEXT("progress.group"), { { TEXT("group"), Word(FString(TEXT("progress.group.")) + Groups[Group]) } });
	for (const FCabItem* One : Content->All(TEXT("achievements")))
	{
		if (One->Text(TEXT("group")) == Groups[Group]) { Page.Facts.Add({ One->Text(TEXT("name")), Owns().Achievements.Contains(One->Id) ? Word(TEXT("progress.earned")) : One->Text(TEXT("rule")) }); }
	}
	Page.Rows = { Word(TEXT("progress.next_page")), Word(TEXT("common.back")) };
	Player()->OpenList(Page, [this, Group](int32 Row)
	{
		if (Row == 0) { OpenAchievements((Group + 1) % (int32)UE_ARRAY_COUNT(Groups)); }
		else { OpenProgress(); }
	});
}
