#include "CabChimes.h"
#include "CabCity.h"
#include "CabFinds.h"
#include "CabContent.h"
#include "CabHidden.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabLedges.h"
#include "CabNavigator.h"
#include "CabPassenger.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "CabWanted.h"

// Ordinary people who wave at the cab from a drop-off place. docs/gameplay/gameplay-systems.md, Ordinary passengers.

namespace
{
	constexpr double PassedM = 70;             // Whoever came this near and flew on has seen them
	constexpr double HoverOutM = 3.2, HoverUpM = 1; // Where a cab stops at a deck, as at the piers
	constexpr int32 Looks = 6;                 // This many places are tried at once

	FString Word(const FString& Id, const TMap<FString, FString>& Values = {})
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		return Content->Fill(Content->Text(Id).Get(FString()), Values);
	}
}

// Somebody at a place that the cab can see from here, ahead of it. Not set if there is none, or if they want to go too far.
FCabJob UCabJobs::SomebodyNear()
{
	const FCabFlightState& State = Cab()->Flight()->State;
	const UCabCity* City = UCabCity::Of(this);
	TArray<FVector> Decks;
	auto Add = [&](const FCabLedge& Edge, double Left)
	{
		const FVector Place = Edge.At(Left, -HoverOutM, HoverUpM), To = Place - State.Place;
		const double Away = To.Size();
		if (Away < Numbers.HailFromM || Away > Numbers.HailWithinM || FMath::Abs(To.Z) > Numbers.HailUpM) { return; }
		if (State.Speed > 5 && FVector::DotProduct(To, State.Velocity()) < 0) { return; }
		if (City->Network().LayerAt(Place.Z) == TEXT("sump")) { return; } // D94
		Decks.Add(Place);
	};
	for (const FCabLedge& One : CabLedges::All()) { Add(One, 0); }
	for (const FCabPlatform& One : CabLedges::Platforms()) { Add(One.Edge, 0); }
	for (int32 i = 0; i < Looks && Decks.Num(); ++i)
	{
		const int32 Pick = FMath::RandHelper(Decks.Num());
		const FVector Place = Decks[Pick];
		Decks.RemoveAtSwap(Pick);
		// Nobody waves at two cabs
		bool bTaken = false;
		for (TObjectIterator<UCabJobs> Other; Other; ++Other) { bTaken |= *Other != this && Other->GetWorld() == GetWorld() && Other->Hailing.IsSet() && FVector::Dist(Other->Hailing->From.Place, Place) < 20; }
		if (bTaken || CabWallBetween(*GetWorld(), State.Place, Place, Cab())) { continue; }
		return Pinned->ThinkOrdinary(*FCabContent::Current(), City->Network(), { TEXT("hail"), Word(TEXT("goal.ordinary.here")), City->Network().LayerAt(Place.Z), Place });
	}
	return FCabJob();
}

void UCabJobs::StopHailing(bool bSoonAnother)
{
	if (Hailing && Figure && !Now) { Figure->Hide(); }
	Hailing.Reset();
	HailInS = bSoonAnother ? 0 : FMath::FRandRange(Numbers.HailFromS, Numbers.HailToS);
}

void UCabJobs::Hail(double Seconds)
{
	const FCabFlightState& State = Cab()->Flight()->State;
	const FCabHeat* Heat = Wanted() ? Wanted()->Heat() : nullptr;
	if (Now) { return; }
	if (!bForHire || (Heat && Heat->IsHunted()) || !GarageNear().IsEmpty())
	{
		if (Hailing) { StopHailing(false); }
		return;
	}
	if (!Hailing)
	{
		HailInS -= Seconds;
		// The last one walks away first
		if (HailInS > 0 || (Figure && Figure->IsShown())) { return; }
		HailInS = 1;
		FCabJob Made = SomebodyNear();
		if (!Made.IsSet()) { return; }
		UE_LOG(LogCabJobs, Log, TEXT("%s waves at %s, and wants to go to %s: %.1f km, %d marks"), *Made.Fare, *Made.From.Place.ToCompactString(), *Made.To.Id, Made.Km, Made.Pay);
		Hailing = MoveTemp(Made);
		HailedS = 0;
		HailLeastM = MAX_dbl;
	}
	HailedS += Seconds;
	const double Away = FVector::Dist(Hailing->From.Place, State.Place);
	HailLeastM = FMath::Min(HailLeastM, Away);
	const bool bFlewPast = HailLeastM < PassedM && Away > PassedM * 2;
	bHailMet |= bFlewPast;
	// Nothing happens to whoever flies past
	if (bFlewPast || Away > Numbers.HailGoneM || (HailedS > Numbers.HailStaysS && Away > PassedM)) { StopHailing(false); return; }
	if (!MakeFigure()) { return; }
	Figure->Dress(FareItem(Hailing->Fare));
	if (!Figure->WaitAt(Hailing->From.Id, Hailing->From.Place)) { StopHailing(false); return; }
	Figure->Wave(true);
	if (Away > Numbers.HoverM || State.Velocity().Size() * 3.6 >= Numbers.BelowKmh) { return; }
	Now = MakeUnique<FCabRide>(Numbers, *Hailing, *FCabContent::Current());
	CrashLost = 0;
	NearMissesBefore = Cab()->NearMisses();
}

// The cab left before they got in, so they go on waving.
bool UCabJobs::LeftBehind()
{
	const FCabHeat* Heat = Wanted() ? Wanted()->Heat() : nullptr;
	if (!Now->Job().bOrdinary || Now->IsAboard() || (FVector::Dist(Now->Job().From.Place, Cab()->Flight()->State.Place) <= Numbers.HoverM * 1.5 && !(Heat && Heat->IsHunted()))) { return false; }
	Now.Reset();
	return true;
}

// The door shuts.
void UCabJobs::TookOrdinary()
{
	bHailMet = true;
	Hailing.Reset();
	Owns().Stops.Reset(); // They stopped for them, so the GPS leads there
	Leading.Forget();
	GoingTo.Reset();
	if (Waiting)
	{
		// What Nana had just offered is kept
		if (Pinned->IsFull()) { Pinned->Remove(0); }
		Pinned->Pin(*Waiting);
		Waiting.Reset();
	}
	Say(TEXT("script/passengers.csv"), TEXT("PAS_") + Now->Job().Fare.ToUpper() + TEXT("_"), TEXT("ordinary"), TEXT("hail"));
	if (Wanted()) { Wanted()->bAlwaysWitnessed = Now->Complication() == TEXT("always_witness"); }
	UE_LOG(LogCabJobs, Log, TEXT("%s gets in"), *Now->Job().Fare);
}

void UCabJobs::ShowQuirk()
{
	const FString Hard = Now->Complication();
	UE_LOG(LogCabJobs, Log, TEXT("%s: %s at mood %.0f"), *Now->Job().Fare, *Hard, Now->Mood());
	Say(TEXT("script/passengers.csv"), TEXT("PAS_") + Now->Job().Fare.ToUpper() + TEXT("_"), TEXT("ordinary"), TEXT("quirk"));
	if (Hard == TEXT("calls_police") && Wanted() && Wanted()->Heat())
	{
		Wanted()->Heat()->SetHeat(Wanted()->Heat()->Heat() + Now->HardValue(TEXT("heat")));
		Wanted()->TipOff();
	}
	else if (Hard == TEXT("takes_photos")) { Owns().Photos = FMath::RoundToInt(Now->HardValue(TEXT("next_fare_id"))); }
	else if (Hard == TEXT("forgets_address")) { bForgot = true; }
	else if (Hard == TEXT("gives_hint"))
	{
		const FVector Here = Cab()->Flight()->State.Place;
		const FCabHidden* Best = nullptr;
		for (const FCabHidden& One : CabHidden::All())
		{
			if (Owns().HiddenFound.Contains(One.Id) || Owns().Hints.Contains(One.Id)) { continue; }
			if (!Best || FVector::DistSquared(One.Place, Here) < FVector::DistSquared(Best->Place, Here)) { Best = &One; }
		}
		if (!Best) { return; }
		Owns().Hints.Add(Best->Id);
		News.Add(Word(TEXT("flight.hint")));
	}
}

// One try each time, until one works out.
void UCabJobs::Remember()
{
	double Seconds = 0, Km = 0;
	const FVector Here = Cab()->Flight()->State.Place;
	const FCabRouteNetwork& Network = UCabCity::Of(this)->Network();
	const FCabJobPlace To = Now->Job().bChangesEnd ? Pinned->ChangedEnd(*FCabContent::Current(), Network, Now->Job(), Here, Seconds) : Pinned->OtherEnd(*FCabContent::Current(), Network, Now->Job(), Here, Seconds, Km);
	if (To.Id.IsEmpty()) { return; }
	bForgot = false;
	Now->ChangeEnd(To, Seconds);
	News.Add(Word(TEXT("flight.new_address"), { { TEXT("place"), To.Name } }));
	UE_LOG(LogCabJobs, Log, TEXT("%s means %s"), *Now->Job().Fare, *To.Id);
}

// Marks, a little experience and no page: it is quick work between bigger jobs.
void UCabJobs::PaidByOrdinary()
{
	const FCabJob Job = Now->Job();
	int32 Total = 0;
	Now->Pay(100, 0, Total);
	Owns().Marks += Total;
	if (Total > 0) { CabChimes::Play(this, "money"); }
	Queue.Reset();
	Say(TEXT("script/passengers.csv"), TEXT("PAS_") + Job.Fare.ToUpper() + TEXT("_"), TEXT("ordinary"), TEXT("arrived"));
	if (FMath::RandHelper(3) == 0) { Say(TEXT("script/common.csv"), TEXT("ANY_NANA_"), TEXT("office"), TEXT("ordinary_done")); }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const int32 More = FMath::RoundToInt(Content->Tuning(TEXT("experience.ordinary")).Get(0));
	UE_LOG(LogCabJobs, Log, TEXT("%s paid %d of %d at mood %.0f, now %d"), *Job.Fare, Total, Job.Pay, Now->Mood(), Owns().Marks);
	EndRide();
	Tell(Word(TEXT("flight.paid"), { { TEXT("count"), FText::AsNumber(Total).ToString() } }));
	Promote(Owns().Earn(*Content, More));
	Keep();
}

// Nobody has to start that again.
void UCabJobs::LostOrdinary(FName Why, const FString& Cost)
{
	UE_LOG(LogCabJobs, Log, TEXT("%s: %s"), *Now->Job().Fare, *Why.ToString().ToLower());
	EndRide();
	Queue.Reset();
	const FString Said = Word(TEXT("failed.") + Why.ToString().ToLower());
	Tell(Cost.IsEmpty() ? Said : Said + TEXT(". ") + Cost);
	Keep();
}
