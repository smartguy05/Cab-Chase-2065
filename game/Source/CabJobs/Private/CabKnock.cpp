#include "CabCity.h"
#include "CabContent.h"
#include "CabDens.h"
#include "CabHorn.h"
#include "CabJobs.h"
#include "CabLifts.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "CabWanted.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabKnock, Log, All);

// The hidden garages of the factions: for friends, unseen, and for a price each time. docs/gameplay/systems-reference.md, Reputation.
void UCabJobs::KnockAtDen()
{
	const UCabCity* City = UCabCity::Of(this);
	ACabDens* Dens = City ? City->Dens() : nullptr;
	const UCabWanted* Police = Wanted();
	if (!Dens || !Police) { return; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto N = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("dens.")) + Name).Get(0); };
	const FCabFlightState& State = Cab()->Flight()->State;
	FVector In;
	const int32 Here = Dens->At(State.Place, N(TEXT("near_m")), In);
	if (Here != AtDen)
	{
		// One visit lasts until they have gone
		AtDen = Here;
		bDenPaid = bDenShut = false;
		DenSaid.Reset();
	}
	if (Here == INDEX_NONE) { return; }
	const ACabDens::FDen& Den = Dens->All()[Here];
	const int32 Cost = FMath::RoundToInt32(N(TEXT("cost")));
	const TMap<FString, FString> Who = { { TEXT("faction"), Content->Text(TEXT("faction.") + Den.Faction).Get(FString()) }, { TEXT("cost"), FString::FromInt(Cost) } };
	auto SayOnce = [&](const TCHAR* Id)
	{
		if (DenSaid == Id) { return; }
		DenSaid = Id;
		Tell(Content->Fill(Content->Text(Id).Get(FString()), Who));
	};
	if (In.Y > N(TEXT("in_m")))
	{
		if (!bDenPaid)
		{
			bDenPaid = true;
			Owns().Marks -= FMath::Min(Cost, Owns().Marks);
			CabHorn::Chime(this, CabUnits::ToUnreal(State.Place), true);
			UE_LOG(LogCabKnock, Log, TEXT("In the hidden garage %s for %d marks"), *Den.Id, Cost);
			SayOnce(TEXT("flight.den_in"));
			Keep();
		}
		// Nobody is ever locked in: whoever comes near the door from inside gets out
		if (In.Y < N(TEXT("out_m"))) { Dens->Ask(Here); }
		else if (!bDenShut && Dens->IsShut(Den.Id)) { bDenShut = true; SayOnce(TEXT("flight.den_shut")); }
		return;
	}
	if (State.Velocity().Size() * 3.6 > N(TEXT("below_kmh"))) { return; }
	switch (ACabDens::Answer(Owns().Known(Den.Faction), FMath::RoundToInt32(Content->Tuning(TEXT("reputation.garage_at")).Get(0)), Police->IsSeen(), bDenPaid, Owns().Marks, Cost))
	{
	case ACabDens::EAnswer::NotKnown: SayOnce(TEXT("flight.den_unknown")); break;
	case ACabDens::EAnswer::Seen: SayOnce(TEXT("flight.den_seen")); break;
	case ACabDens::EAnswer::Poor: SayOnce(TEXT("flight.den_poor")); break;
	default: SayOnce(TEXT("flight.den_open")); Dens->Ask(Here); break;
	}
}

void UCabJobs::RideLift()
{
	const UCabCity* City = UCabCity::Of(this);
	const ACabLifts* Lifts = City ? City->Lifts() : nullptr;
	const int32 In = Lifts ? Lifts->In(Cab()->Flight()->State.Place) : INDEX_NONE;
	if (In == INDEX_NONE) { LiftSaid.Reset(); return; }
	const ACabLifts::FLift& Lift = Lifts->All()[In];
	if (!Lift.Car.bGoes) { return; }
	bRodeLift = true;
	const bool bWatched = Lift.Watched == Lift.Car.At, bOn = Lift.Car.Stops.IsValidIndex(Lift.Car.At + Lift.Car.Way);
	const FString Says = bWatched ? bOn ? TEXT("flight.lift_watched") : TEXT("flight.lift_watched_end") : bOn ? TEXT("flight.lift_shut") : TEXT("flight.lift_shut_end");
	// After a warning there is nothing more to say about it
	if (LiftSaid == Says || (!LiftSaid.IsEmpty() && !bWatched)) { return; }
	LiftSaid = Says;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Tell(Content->Fill(Content->Text(Says).Get(FString()), { { TEXT("floor"), FString::FromInt(Lift.Floors[Lift.Car.At]) } }));
}

// As soon as a faction trusts them, its garages are on their map
void UCabJobs::ShowDens(const FString& Faction, int32 Before)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const int32 Needed = FMath::RoundToInt32(Content->Tuning(TEXT("reputation.garage_at")).Get(0));
	if (Before >= Needed || Owns().Known(Faction) < Needed) { return; }
	int32 More = 0;
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("hiding")) == TEXT("garage") && One->Text(TEXT("faction")) == Faction) { Owns().HidesFound.AddUnique(One->Id); ++More; }
	}
	if (More) { News.Add(Content->Fill(Content->Text(TEXT("flight.den_known")).Get(FString()), { { TEXT("faction"), Content->Text(TEXT("faction.") + Faction).Get(FString()) } })); }
}
