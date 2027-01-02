#include "CabWanted.h"

#include "CabCity.h"
#include "CabChimes.h"
#include "CabContent.h"
#include "CabDens.h"
#include "CabLifts.h"
#include "CabDamageModel.h"
#include "CabEcho.h"
#include "CabWantedBoards.h"
#include "CabMouths.h"
#include "CabSmog.h"
#include "CabLaneAssist.h"
#include "CabLaw.h"
#include "CabInputGame.h"
#include "CabPlayerInput.h"
#include "CabTrafficActors.h"
#include "CabNavigator.h"
#include "CabUnits.h"
#include "CabWantedScreen.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabWanted, Log, All);

bool FCabWantedNumbers::Read(const FCabContent& Content, FCabWantedNumbers& Out, FString& OutProblem)
{
	FCabWantedNumbers T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	T.SpeedingFrom = G(TEXT("heat.noticed.speeding_from_x"));
	T.OffLaneM = G(TEXT("heat.noticed.off_lane_beyond_m"));
	T.OffLaneS = G(TEXT("heat.noticed.off_lane_s"));
	T.AgainstS = G(TEXT("heat.noticed.against_after_s"));
	T.InLaneMs = G(TEXT("heat.noticed.in_lane_from_kmh")) / 3.6;
	T.LaneGraceS = G(TEXT("heat.noticed.lane_grace_s"));
	T.BlendM = G(TEXT("escape.blend.within_m"));
	T.BlendOthers = G(TEXT("escape.blend.others"));
	T.BlendFromShare = G(TEXT("escape.blend.from_share_of_limit"));
	T.BlendAfterS = G(TEXT("escape.blend.after_s"));
	T.BlendRange = G(TEXT("escape.blend.range"));
	const TArray<double> Room = Content.TuningList(TEXT("traffic.garages.room_m"));
	if (Room.Num() == 3) { T.RoomM = FVector(Room[0], Room[1], Room[2]); } else { Missing.Add(TEXT("traffic.garages.room_m")); }
	T.HideM = G(TEXT("escape.places.within_m"));
	T.HideMs = G(TEXT("escape.places.below_kmh")) / 3.6;
	T.HaulerM = G(TEXT("escape.places.hauler_below_m"));
	T.SteamM = G(TEXT("escape.places.steam_m"));
	T.FoundM = G(TEXT("escape.places.found_m"));
	T.CrowdM = G(TEXT("escape.crowd.within_m"));
	T.CrowdMs = G(TEXT("escape.crowd.arrive_below_kmh")) / 3.6;
	T.CrowdScatterS = G(TEXT("escape.crowd.scatters_for_s"));
	T.SteamHealthPerS = -G(TEXT("escape.steam_vent.health_per_s"));
	T.SteamLeast = G(TEXT("escape.steam_vent.min_health"));
	T.CaughtS = G(TEXT("escape.caught_s"));
	T.SmogM = G(TEXT("senses.limits_m.smog"));
	T.SmogUnlitM = G(TEXT("senses.limits_m.smog_headlights_off"));
	T.UnlitRange = G(TEXT("senses.range_changes.headlights_off_in_dark_eyes"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

void FCabLaneManners::Step(const FCabRouteNetwork& Network, const FCabWantedNumbers& Numbers, const FVector& Place, const FVector& Velocity, double Seconds)
{
	bSpeeding = bAgainst = bLeft = false;
	SinceS += Seconds;
	bNoLanes = Network.LayerAt(Place.Z) == TEXT("sump");
	ON_SCOPE_EXIT
	{
		bInLane = SinceS <= Numbers.LaneGraceS && !bAgainst;
		bOnRoad = bNoLanes || (OffS <= Numbers.LaneGraceS && !bAgainst);
		bRoams = !bInLane && !bNoLanes && Velocity.Size() > Numbers.InLaneMs;
	};
	const FCabLaneSpot Spot = Network.NearestOfficial(Place, 120);
	const double Fast = Velocity.Size();
	if (!Spot.IsSet())
	{
		AgainstS = 0;
		OffS += Seconds;
	}
	else
	{
		const FCabRouteLine& Line = Network.Lines()[Spot.Line];
		FVector Way;
		const FVector Middle = Line.Path.At(Spot.AlongM, &Way);
		const double Along = Fast > 0.1 ? FVector::DotProduct(Velocity / Fast, Way) : 0;
		// Its outer lanes are road too
		if (Spot.AwayM <= Line.WidthM / 2 || (Spot.AwayM <= Line.HalfM() && FMath::Abs(Place.Z - Middle.Z - Line.RiseM(Line.bOneWay || FVector::DotProduct(Place - Middle, CabLane::Right(Way)) >= 0, Spot.AlongM)) <= Line.WidthM / 2))
		{
			OffS = 0;
			bWasIn |= Fast > Numbers.InLaneMs && FMath::Abs(Along) > 0.7;
			// Only whoever flies along a lane can speed in it or be on its wrong side. Crossing one is nothing
			bSpeeding = Line.SpeedMs > 0 && FMath::Abs(Along) > 0.7 && Fast > Line.LimitMs(Spot.AlongM) * Numbers.SpeedingFrom;
			const double Side = FVector::DotProduct(Place - Middle, CabLane::Right(Way));
			const bool bWrong = Fast > Numbers.InLaneMs && (Line.bOneWay ? Along < -0.7 : (Along > 0.7 && Side < -1) || (Along < -0.7 && Side > 1));
			if (Fast > Numbers.InLaneMs && FMath::Abs(Along) > 0.7 && !bWrong)
			{
				SinceS = 0;
				LimitMs = Line.LimitMs(Spot.AlongM);
			}
			AgainstS = bWrong ? AgainstS + Seconds : 0;
			bAgainst = AgainstS > Numbers.AgainstS;
			return;
		}
		AgainstS = 0;
		// Cutting a corner on its ramp is not leaving the road
		const double Ramp = Network.NearestRamp(Place, Network.RampTuning().RadiusM * 2.5), Off = FMath::Min(Spot.AwayM, Ramp);
		if (Fast > Numbers.InLaneMs && Ramp <= Line.HalfM()) { SinceS = 0; }
		OffS = Off > Line.HalfM() + Numbers.OffLaneM ? OffS + Seconds : 0;
	}
	if (bWasIn && OffS > Numbers.OffLaneS)
	{
		bLeft = true;
		bWasIn = false;
	}
}

void FCabBlend::Step(const FCabWantedNumbers& Numbers, const FCabLaneManners& Manners, double SpeedMs, const FVector& Place, TConstArrayView<FVector> Others, bool bSeen, bool bMade, double Seconds)
{
	int32 Near = 0;
	for (const FVector& One : Others) { Near += FVector::DistSquared(One, Place) < FMath::Square(Numbers.BlendM); }
	const bool bLikeThem = Manners.bInLane && !Manners.bSpeeding && !Manners.bAgainst && SpeedMs >= Manners.LimitMs * Numbers.BlendFromShare && Near >= Numbers.BlendOthers;
	if (bSeen || bMade || Manners.bSpeeding || !Manners.bInLane) { ForS = 0; }
	// A gap in the traffic does not give it away at once
	else { ForS = FMath::Clamp(ForS + (bLikeThem ? Seconds : -Seconds), 0.0, Numbers.BlendAfterS * 2); }
}

bool FCabBlend::Works(const FCabWantedNumbers& Numbers) const { return Numbers.BlendAfterS > 0 && ForS >= Numbers.BlendAfterS; }

UCabWanted::UCabWanted() { PrimaryComponentTick.bCanEverTick = false; }
UCabWanted* UCabWanted::Of(const APawn* Pawn) { return Pawn ? Pawn->FindComponentByClass<UCabWanted>() : nullptr; }
const ACabPawn* UCabWanted::Cab() const { return Cast<ACabPawn>(GetOwner()); }
UCabLaw* UCabWanted::Law() const { return UCabLaw::Of(this); }

void UCabWanted::BeginPlay()
{
	Super::BeginPlay();
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FString Problem;
	FCabHeatNumbers Heats;
	if (!FCabHeatNumbers::Read(*Content, FCabDamageNumbers::Hardness(ACabPlayerController::OptionOf(Cab(), "difficulty")), Heats, Problem) || !FCabWantedNumbers::Read(*Content, Numbers, Problem) || !FCabPoliceNumbers::Read(*Content, Senses, Problem))
	{
		UE_LOG(LogCabWanted, Error, TEXT("The police cannot want this cab: %s"), *Problem);
		return;
	}
	Hunted = MakeUnique<FCabHeat>(Heats);
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->OnCrash.AddUObject(this, &UCabWanted::Crashed); }
}

void UCabWanted::EndPlay(const EEndPlayReason::Type Reason)
{
	HideScreen();
	if (WantedBoards && Reason == EEndPlayReason::Destroyed) { WantedBoards->End(); }
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->OnCrash.RemoveAll(this); }
	Super::EndPlay(Reason);
}

void UCabWanted::Forget()
{
	if (Hunted) { Hunted->Clear(); }
	Used.Reset();
	bCaught = bHidden = false;
	LitS = SmokeS = GhostS = DecoyS = 0;
	CaughtForS = 0;
	Manners = FCabLaneManners();
	Blend = FCabBlend();
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->Script.Reset(); }
}

void UCabWanted::TipOff()
{
	if (Law() && Law()->Model() && Cab() && Cab()->Flight()) { Law()->Model()->Tip((int32)GetUniqueID(), Cab()->Flight()->State.Place); }
}

void UCabWanted::Heard()
{
	if (!Hunted || bCaught || !Law() || !Law()->Model() || !Cab() || !Cab()->Flight()) { return; }
	TipOff();
	Law()->Model()->Notice((int32)GetUniqueID(), MAX_int32, [Here = Cab()->Flight()->State.Place](const FVector&) { return TOptional<FVector>(Here); });
}

bool UCabWanted::StartChase(double AtHeat, double FromM)
{
	UCabLaw* Police = Law();
	if (!Hunted || !Police || !Police->Model() || !Cab() || !Cab()->Flight()) { return false; }
	Hunted->SetHeat(FMath::Max(Hunted->Heat(), AtHeat));
	TipOff();
	if (const TOptional<FVector> Spot = SpotBehind(FromM)) { Police->Model()->Put(ECabUnit::Wrench, *Spot, Cab()->Flight()->State.Nose, ECabDuty::Chase, (int32)GetUniqueID()); }
	return true;
}

bool UCabWanted::SendTail(double FromM, double ForS)
{
	UCabLaw* Police = Law();
	if (!Police || !Police->Model() || !Cab() || !Cab()->Flight()) { return false; }
	const TOptional<FVector> Spot = SpotBehind(FromM);
	if (!Spot) { return false; }
	TipOff();
	Police->Model()->PutTail(*Spot, Cab()->Flight()->State.Nose, (int32)GetUniqueID(), ForS);
	return true;
}

bool UCabWanted::IsTailed() const { return Law() && Law()->Model() && Law()->Model()->IsTailed((int32)GetUniqueID()); }

TOptional<FVector> UCabWanted::SpotBehind(double FromM) const
{
	const FCabFlightState& State = Cab()->Flight()->State;
	const double Turn = FMath::DegreesToRadians(State.Nose);
	const FVector Ahead(FMath::Cos(Turn), FMath::Sin(Turn), 0);
	for (const double Metres : { FromM, FromM * 0.65, FromM * 0.4 })
	{
		for (const double Up : { 0.0, 12.0, -12.0 })
		{
			const FVector Place = State.Place - Ahead * Metres + FVector(0, 0, Up);
			if (Law()->Clear(State.Place, Place)) { return Place; }
		}
	}
	return {};
}

double UCabWanted::ShieldSeen() const
{
	const FCabDamageModel* Damage = Cab()->Damage();
	return Damage && Damage->ShieldShare() > 0 && !Cab()->IsDark() ? Cab()->Built().Changed(TEXT("shield_seen"), 1) : 1;
}

double UCabWanted::IdTimes() const
{
	// Also for the car that follows a straight ride: nobody looks twice at a cab that flies like all the others
	if (bWavedThrough) { return 0; }
	const UCabCity* City = UCabCity::Of(this);
	const bool bHalo = City && City->Network().LayerAt(Cab()->Flight()->State.Place.Z) == TEXT("halo");
	return bHalo && !Hunted->IsHunted() ? FMath::Max(0.0, Cab()->Built().Changed(TEXT("halo_id"), 1)) : 1;
}

FCabSuspect UCabWanted::Suspect() const
{
	const ACabPawn* Pawn = Cab();
	const FCabFlightState& State = Pawn->Flight()->State;
	FCabSuspect Out;
	Out.Id = (int32)GetUniqueID();
	Out.Place = State.Place;
	Out.Velocity = State.Velocity();
	Out.SizeM = Pawn->Flight()->Numbers().SizeM;
	Out.LowProfile = Pawn->Built().Cab.LowProfile + (Pawn->Damage() ? Pawn->Damage()->Stage().LowProfile : 0);
	Out.DroneIdTimes = Pawn->Built().Changed(TEXT("gate_drone_id"), 1);
	Out.AlongsideIdTimes = Pawn->Built().Changed(TEXT("police_id"), 1);
	Out.bDark = Pawn->IsDark() && LitS <= 0; // The flash can be seen from far away
	Out.DarkS = DarkS;
	Out.bHidden = bHidden;
	Out.DroneRangeTimes = Pawn->Built().Changed(TEXT("drone_range"), 1) + ShieldSeen() - 1;
	Out.bSmoke = SmokeS > 0;
	Out.bLikeOthers = GhostS > 0;
	Out.Ahead = FVector(FMath::Cos(FMath::DegreesToRadians(State.Nose)), FMath::Sin(FMath::DegreesToRadians(State.Nose)), 0);
	if (Hunted->IsHunted() && IsBlending()) { Out.RangeTimes += Numbers.BlendRange; }
	Out.Level = Hunted->Level();
	Out.Hunt = Hunted->Hunt();
	Out.bChecked = Hunted->IsAskedToStop();
	const UCabCity* City = UCabCity::Of(this);
	if (City && City->Network().LayerAt(State.Place.Z) == TEXT("sump")) { Out.LimitM = Pawn->HasLightsOn() ? Numbers.SmogM : Numbers.SmogUnlitM; }
	if (Pawn->IsInTheDark() && !Pawn->HasLightsOn()) { Out.EyesLess = Numbers.UnlitRange; }
	if (const FCabTrafficVehicle* It = Fake())
	{
		// They have eyes for the fake only
		Out.Place = It->Place;
		Out.Velocity = It->Velocity();
		Out.bDark = Out.bHidden = Out.bSmoke = Out.bLikeOthers = false;
	}
	if (Out.Hunt == ECabHunt::Search && Law())
	{
		// Where drones look: near where the cab was last seen, not where it is, and first the kinds it has used before
		const FVector Lost = Law()->Model() ? Law()->Model()->LastSeen(Out.Id).Get(State.Place) : State.Place;
		TArray<const FCabHidePlace*> Near;
		for (const FCabHidePlace& One : Law()->Hides()) { if (FVector::Dist(One.Place, Lost) < 350) { Near.Add(&One); } }
		Near.Sort([&](const FCabHidePlace& A, const FCabHidePlace& B)
		{
			const int32 UsedA = Used.FindRef(A.Kind), UsedB = Used.FindRef(B.Kind);
			return UsedA != UsedB ? UsedA > UsedB : FVector::DistSquared(A.Place, Lost) < FVector::DistSquared(B.Place, Lost);
		});
		for (const FCabHidePlace* One : Near) { Out.Hides.Add(One->Place); }
	}
	return Out;
}

// ---- cabs-and-garage.md, Accessories: those with a button

void UCabWanted::Refill()
{
	for (FCabGadget& One : Fitted) { One.Used = 0; One.WaitS = 0; }
}

const FCabTrafficVehicle* UCabWanted::Fake() const
{
	const UCabCity* City = UCabCity::Of(this);
	const FCabTrafficVehicle* It = DecoyS > 0 && City && City->Traffic() && City->Traffic()->Model() ? City->Traffic()->Model()->Find(Decoy) : nullptr;
	return It && It->Driver != ECabDriver::Wrecked ? It : nullptr;
}

bool UCabWanted::IsUnitNear(double WithinM, bool bDronesOnly) const
{
	const FCabPoliceModel* Model = Law() ? Law()->Model() : nullptr;
	const ACabPawn* Pawn = Cab();
	return Model && Pawn && Pawn->Flight() && Model->Units().ContainsByPredicate([&](const FCabPoliceUnit& One)
	{
		return (One.Kind == ECabUnit::Drip || !bDronesOnly) && One.Duty != ECabDuty::Disabled && One.StunS <= 0 && FVector::Dist(One.Place, Pawn->Flight()->State.Place) < WithinM;
	});
}

namespace
{
	// A lane for the fake cab to fly off along
	FCabLaneSpot LaneNear(const UCabCity& City, const FVector& Place)
	{
		constexpr double WithinM = 80;
		const FCabRouteNetwork& Network = City.Network();
		return Network.Nearest(Place, [&](int32 One) { return Network.Lines()[One].IsRoad() && !Network.Lines()[One].IsColumn(); }, WithinM);
	}
}

bool UCabWanted::CanUse(const FCabGadget& One) const
{
	const ACabPawn* Pawn = Cab();
	if (!One.IsReady() || !Hunted || !Pawn || !Pawn->Flight() || !Pawn->Damage() || bCaught) { return false; }
	if (One.Has(TEXT("needs_unseen")) && bSeen) { return false; }
	if (One.Has(TEXT("id")) && (!Hunted->bTracksId || Hunted->Id() <= 0)) { return false; }
	if (One.Has(TEXT("health")) && Pawn->Damage()->Health() <= 1) { return false; }
	if (One.Has(TEXT("boost_refill")) && Pawn->Flight()->State.BoostLeftS > Pawn->Flight()->Numbers().BoostSeconds * 0.95) { return false; }
	if (One.Has(TEXT("break_box")) && Hunted->BoxedShare() <= 0.01) { return false; }
	if (One.Has(TEXT("clamp")) && !Pawn->CanClamp()) { return false; }
	if (One.Has(TEXT("grapple_range_m")) && Pawn->IsClamped()) { return false; }
	if (One.Has(TEXT("decoy_seconds")))
	{
		const UCabCity* City = UCabCity::Of(this);
		if (!Hunted->IsHunted() || DecoyS > 0 || !City || !LaneNear(*City, Pawn->Flight()->State.Place).IsSet()) { return false; }
	}
	return true;
}

bool UCabWanted::IsHandy(const FCabGadget& One) const
{
	if (!CanUse(One)) { return false; }
	const bool bChased = Hunted->Hunt() == ECabHunt::Pursuit;
	if (One.Has(TEXT("stun_drones_m"))) { return IsUnitNear(One.Get(TEXT("stun_drones_m")), true); }
	if (One.Has(TEXT("fool_drones_seconds"))) { return Hunted->IsHunted() && IsUnitNear(Senses.DroneM, true); }
	if (One.Has(TEXT("stall_radius_m"))) { return bChased && IsUnitNear(One.Get(TEXT("stall_radius_m")), false); }
	if (One.Has(TEXT("block_sight_seconds"))) { return bChased && bSeen; }
	if (One.Has(TEXT("decoy_seconds")) || One.Has(TEXT("boost_refill"))) { return bChased; }
	if (One.Has(TEXT("grapple_range_m"))) { return bChased && Cab()->CanGrapple(One.Get(TEXT("grapple_range_m"))); }
	if (One.Has(TEXT("clamp"))) { return Hunted->Hunt() == ECabHunt::Search && !Cab()->IsClamped(); }
	return One.Has(TEXT("id")) ? Hunted->Id() >= Hunted->Tuned().FlaggedAt : One.Has(TEXT("break_box"));
}

double UCabWanted::WorkingShare(const FCabGadget& One) const
{
	if (One.Has(TEXT("clamp"))) { return Cab()->ClampShare(); }
	if (One.Has(TEXT("grapple_range_m"))) { return Cab()->HasLine() ? 1 : 0; }
	for (const TPair<const TCHAR*, double>& Each : { TPair<const TCHAR*, double>(TEXT("block_sight_seconds"), SmokeS), { TEXT("fool_drones_seconds"), GhostS }, { TEXT("decoy_seconds"), DecoyS } })
	{
		if (One.Get(Each.Key) > 0) { return FMath::Clamp(Each.Value / One.Get(Each.Key), 0.0, 1.0); }
	}
	return 0;
}

// The fake takes the nearest lane, the way this cab is flying, and the police believe that it is this one.
bool UCabWanted::SendDecoy()
{
	const UCabCity* City = UCabCity::Of(this);
	FCabTrafficModel* Traffic = City && City->Traffic() ? City->Traffic()->Model() : nullptr;
	const FCabFlightState& State = Cab()->Flight()->State;
	const FCabLaneSpot Spot = Traffic ? LaneNear(*City, State.Place) : FCabLaneSpot();
	if (!Spot.IsSet()) { return false; }
	const FCabRouteLine& Line = City->Network().Lines()[Spot.Line];
	FVector Way;
	Line.Path.At(Spot.AlongM, &Way);
	const double Nose = FMath::DegreesToRadians(State.Nose);
	const bool bForwards = Line.bOneWay || FVector::DotProduct(Way, FVector(FMath::Cos(Nose), FMath::Sin(Nose), 0)) >= 0;
	const double Along = bForwards ? Spot.AlongM : Line.Path.LengthM() - Spot.AlongM;
	Decoy = Traffic->Put(City->Network(), Traffic->Tuned().CabKind, Spot.Line, bForwards, FMath::Min(Along + 10, Line.Path.LengthM() - 1));
	return true;
}

// Out of the ring, whichever way is free, and everybody else the other way.
bool UCabWanted::BreakOut(double Ms, double ForS)
{
	constexpr double FreeM = 18, ReachM = 12;
	FCabFlightModel& Flight = *CastChecked<ACabPawn>(GetOwner())->Flight();
	const FCabFlightState& State = Flight.State;
	const bool bUp = Law()->Clear(State.Place, State.Place + FVector(0, 0, FreeM)), bDown = !bUp && Law()->Clear(State.Place, State.Place - FVector(0, 0, FreeM));
	if (bUp || bDown) { Flight.Throw(bUp ? Ms : -Ms, ForS); }
	Law()->Model()->Scatter(State.Place, ReachM, Ms);
	Hunted->BreakFree();
	return true;
}

bool UCabWanted::SetOff(const FCabGadget& One)
{
	ACabPawn* Pawn = CastChecked<ACabPawn>(GetOwner());
	const FVector Place = Pawn->Flight()->State.Place;
	if (One.Has(TEXT("decoy_seconds")))
	{
		if (!SendDecoy()) { return false; }
		DecoyS = One.Get(TEXT("decoy_seconds"));
	}
	if (One.Has(TEXT("clamp")) && !Pawn->Clamp(One.Get(TEXT("release_seconds")))) { return false; }
	if (One.Has(TEXT("grapple_range_m"))) { Pawn->Grapple(One.Get(TEXT("grapple_range_m")), -One.Get(TEXT("miss_speed")) / 100); } // A miss counts as used
	if (One.Has(TEXT("break_box"))) { BreakOut(One.Get(TEXT("bounce_ms")), One.Get(TEXT("bounce_seconds"))); }
	if (One.Has(TEXT("stun_drones_m"))) { UE_LOG(LogCabWanted, Log, TEXT("%d drones"), Law()->Zap(Place, One.Get(TEXT("stun_drones_m")), One.Get(TEXT("stun_drones_seconds")))); }
	if (One.Has(TEXT("stall_radius_m"))) { UE_LOG(LogCabWanted, Log, TEXT("%d vehicles"), Law()->Stall(Place, One.Get(TEXT("stall_radius_m")), One.Get(TEXT("stall_seconds")))); }
	if (One.Has(TEXT("block_sight_seconds")))
	{
		SmokeS = One.Get(TEXT("block_sight_seconds"));
		Pawn->Smoke(SmokeS);
	}
	if (One.Has(TEXT("boost_refill"))) { Pawn->Flight()->AddBoost(Pawn->Flight()->Numbers().BoostSeconds); }
	if (One.Has(TEXT("id"))) { Hunted->AddId(One.Get(TEXT("id"))); }
	if (One.Has(TEXT("health"))) { Pawn->Damage()->Take(FMath::Min(-One.Get(TEXT("health")), FMath::Max(0.0, Pawn->Damage()->Health() - 1)), ECabArea::Underside); }
	LitS = FMath::Max(LitS, One.Get(TEXT("lit_seconds")));
	GhostS = FMath::Max(GhostS, One.Get(TEXT("fool_drones_seconds")));
	if (bSeen && One.Has(TEXT("heat_if_witnessed"))) { Hunted->SetHeat(Hunted->Heat() + One.Get(TEXT("heat_if_witnessed"))); }
	return true;
}

int32 UCabWanted::Pursuer(double ReachM, bool bWhoSees) const
{
	const ACabPawn* Pawn = Cab();
	const FCabPoliceModel* Model = Law() ? Law()->Model() : nullptr;
	return Model && Pawn && Pawn->Flight() && Hunted && Hunted->IsHunted() && !bCaught ? Model->Nearest((int32)GetUniqueID(), Pawn->Flight()->State.Place, Suspect().SizeM.X, ReachM, bWhoSees) : 0;
}

// systems-reference.md, Fares in numbers.
bool UCabWanted::KnowsHelp(const FString& Kind)
{
	return Kind == TEXT("throw_jewel") || Kind == TEXT("shove") || Kind == TEXT("smoke_bomb");
}

bool UCabWanted::CanHelp(const FString& Kind, const TMap<FString, double>& Values) const
{
	if (Kind == TEXT("throw_jewel")) { return Pursuer(MAX_dbl, true) != 0; }
	if (Kind == TEXT("shove")) { return Pursuer(Values.FindRef(TEXT("range_m")), false) != 0; }
	return Kind == TEXT("smoke_bomb") && Hunted && !bCaught && Hunted->Hunt() == ECabHunt::Pursuit && bSeen && SmokeS <= 0;
}

bool UCabWanted::Help(const FString& Kind, const TMap<FString, double>& Values)
{
	if (!CanHelp(Kind, Values)) { return false; }
	ACabPawn* Pawn = CastChecked<ACabPawn>(GetOwner());
	const FCabFlightState& State = Pawn->Flight()->State;
	if (Kind == TEXT("throw_jewel")) { Law()->Model()->Tempt(Pursuer(MAX_dbl, true), State.Place, -State.Velocity().GetSafeNormal() * 4 + FVector(0, 0, 4), Values.FindRef(TEXT("seconds"))); }
	else if (Kind == TEXT("shove"))
	{
		const int32 Who = Pursuer(Values.FindRef(TEXT("range_m")), false);
		const FVector Away = (Law()->Model()->Find(Who)->Place - State.Place).GetSafeNormal();
		Law()->Model()->Shove(Who, Away * Values.FindRef(TEXT("push_ms")));
		CabVoices::Thump(this, Pawn->GetActorLocation());
	}
	else
	{
		SmokeS = Values.FindRef(TEXT("block_sight_seconds"));
		Pawn->Smoke(SmokeS);
	}
	return true;
}

bool UCabWanted::Shoot(double ReachM, double AddsHeat)
{
	const int32 Who = Pursuer(ReachM, false);
	const FCabPoliceUnit* It = Who ? Law()->Model()->Find(Who) : nullptr;
	if (!It || !Law()->Clear(Cab()->Flight()->State.Place, It->Place)) { return false; }
	Law()->Struck(It->Place);
	Law()->Model()->Disable(Who);
	Hunted->SetHeat(Hunted->Heat() + AddsHeat);
	return true;
}

void UCabWanted::UseGadgets(double Seconds)
{
	const ACabPawn* Pawn = Cab();
	if (FittedAs != Pawn->Build().Fitted)
	{
		FittedAs = Pawn->Build().Fitted;
		Fitted = FCabGadget::Of(*FCabContent::Current(), Pawn->Build(), Fitted);
	}
	for (double* One : { &LitS, &SmokeS, &GhostS, &DecoyS }) { *One = FMath::Max(0.0, *One - Seconds); }
	for (FCabGadget& One : Fitted) { One.WaitS = FMath::Max(0.0, One.WaitS - Seconds); }
	if (Pawn->Flight()->State.bBoosting && GhostS > 0 && Fitted.ContainsByPredicate([](const FCabGadget& One) { return One.Get(TEXT("fool_drones_seconds")) > 0 && One.Get(TEXT("ends_on_boost")) > 0; })) { GhostS = 0; }
	if (DecoyS > 0 && !Fake()) { DecoyS = 0; }
	CastChecked<ACabPawn>(GetOwner())->LoseSign(Fitted.ContainsByPredicate([](const FCabGadget& One) { return One.Used > 0 && One.Has(TEXT("decoy_seconds")); }));
	const ACabPlayerController* Player = Cast<ACabPlayerController>(Pawn->GetController());
	if (!Player) { return; }
	const FName Actions[] = { "accessory_1", "accessory_2" };
	for (int32 i = 0; i < FMath::Min(Fitted.Num(), (int32)UE_ARRAY_COUNT(Actions)); ++i)
	{
		if (!Player->CabEvents().ContainsByPredicate([&](const FCabInputEvent& Event) { return Event.bStarted && Event.Action == Actions[i]; })) { continue; }
		if (Fitted[i].Has(TEXT("grapple_range_m")) && Pawn->HasLine()) { CastChecked<ACabPawn>(GetOwner())->DropLine(); continue; }
		if (!CanUse(Fitted[i]) || !SetOff(Fitted[i])) { UE_LOG(LogCabWanted, Log, TEXT("%s: not now"), *Fitted[i].Name); CabChimes::Play(this, "empty"); continue; }
		Fitted[i].Use();
		// The bug zapper and its like have a blow of their own, and a line its hook
		if (Fitted[i].Has(TEXT("block_sight_seconds"))) { CabChimes::Play(this, "smoke"); }
		else if (!Fitted[i].Has(TEXT("grapple_range_m")) && !Fitted[i].Has(TEXT("stun_drones_m")) && !Fitted[i].Has(TEXT("stall_radius_m"))) { CabChimes::Play(this, "gadget"); }
		EverUsed.Add(Fitted[i].Id);
		UE_LOG(LogCabWanted, Log, TEXT("%s: used %d of %d"), *Fitted[i].Name, Fitted[i].Used, Fitted[i].Uses);
	}
}

// systems-reference.md, Smog. Noticing a trail is not seeing the cab.
void UCabWanted::TearSmog(double Seconds)
{
	constexpr double EveryS = 0.25, SniffEveryS = 0.5;
	const CabSmog::FNumbers& Smog = CabSmog::Numbers();
	const FCabFlightState& State = Cab()->Flight()->State;
	for (FTorn& One : Torn) { One.LeftS -= Seconds; }
	Torn.RemoveAll([](const FTorn& One) { return One.LeftS <= 0; });
	TornInS -= Seconds;
	if (TornInS <= 0 && CabSmog::In(State.Place) && !Cab()->IsDark())
	{
		TornInS = EveryS;
		if (const double Much = CabSmog::Trail(State.Velocity().Size()); Much >= 0) { Torn.Add({ State.Place, FMath::Lerp(Smog.NoticedM, Smog.NoticedFullM, Much), Smog.LastsS }); }
	}
	SniffInS -= Seconds;
	if (Torn.IsEmpty() || SniffInS > 0 || Hunted->Hunt() != ECabHunt::Search || !Law()->Model()) { return; }
	SniffInS = SniffEveryS;
	Law()->Model()->Notice((int32)GetUniqueID(), MAX_int32, [this](const FVector& From) -> TOptional<FVector>
	{
		for (int32 i = Torn.Num() - 1; i >= 0; --i)
		{
			if (FVector::Dist(Torn[i].Place, From) < Torn[i].NoticedM && Law()->Clear(From, Torn[i].Place)) { return Torn[i].Place; }
		}
		return {};
	});
}

void UCabWanted::ShowEcho(double Seconds)
{
	const double WithinM = Cab()->Built().Changed(TEXT("show_openings_m"), 0);
	const UCabCity* City = UCabCity::Of(this);
	if ((WithinM <= 0 && !Echo) || !City || !Law()) { return; }
	if (!Echo)
	{
		Echo = NewObject<UCabEcho>(GetOwner());
		Echo->SetupAttachment(GetOwner()->GetRootComponent());
		Echo->RegisterComponent();
		Echo->Frames = FCabEchoFrame::All(City->Network(), Law()->Hides());
		UE_LOG(LogCabWanted, Display, TEXT("Echo map: %d openings in the city"), Echo->Frames.Num());
	}
	Echo->Show(Cab()->Flight()->State.Place, WithinM, Seconds);
}

// gameplay-systems.md, Escaping and hiding.
void UCabWanted::LookForHides(double Seconds)
{
	const ACabPawn* Pawn = Cab();
	const FCabFlightState& State = Pawn->Flight()->State;
	const double Fast = State.Velocity().Size();
	const bool bStill = Fast < Numbers.HideMs, bDark = Pawn->IsDark();
	ScatteredS = FMath::Max(0.0, ScatteredS - Seconds);
	Hide = NAME_None;
	bool bWorks = false, bCrowd = false;
	const UCabCity* City = UCabCity::Of(this);
	const bool bNoSign = Fitted.ContainsByPredicate([](const FCabGadget& One) { return One.Used > 0 && One.Has(TEXT("cab_rank_hiding")); }); // It flew off with the fake
	for (const FCabHidePlace& One : Law()->Hides())
	{
		const double Away = FVector::Dist(One.Place, State.Place);
		if (Away > FMath::Max(Numbers.FoundM, Numbers.CrowdM)) { continue; }
		if (Away < Numbers.FoundM && !Found.Contains(One.Id)) { Found.Add(One.Id); }
		if (One.Kind == "crowd" && Away < Numbers.CrowdM)
		{
			bCrowd = true;
			if (!bWasInCrowd && Fast > Numbers.CrowdMs) { ScatteredS = Numbers.CrowdScatterS; }
			Hide = One.Kind;
			bWorks = bDark && Fast < Numbers.CrowdMs && ScatteredS <= 0;
		}
		// Anywhere in a parking tower, and not in front of it
		else if (!One.Shape.Half.IsZero()) 
		{
			if (!One.Shape.Holds(State.Place)) { continue; }
			Hide = One.Kind;
			// A hidden garage hides nobody before its door is shut
			bWorks = bStill && (One.Kind != "garage" || (City && City->Dens() && City->Dens()->IsShut(One.Id)));
		}
		else if (One.Kind == "steam_vent" && Away < Numbers.SteamM) { Hide = One.Kind; bWorks = bStill; }
		else if (Away < Numbers.HideM)
		{
			if (One.Kind == "cab_rank") { Hide = One.Kind; bWorks = bStill && !Hunted->IsMade() && !bNoSign; }
			else if (One.Kind == "parking_tower" || One.Kind == "smog_bank") { Hide = One.Kind; bWorks = bStill; }
			else if (One.Kind == "ledge") { Hide = One.Kind; bWorks = bStill && bDark; }
		}
	}
	bWasInCrowd = bCrowd;
	if (Hide.IsNone() && bDark && State.bPerched) { Hide = "ledge"; bWorks = true; }
	if (Hide.IsNone() && bStill && CabMouths::IsInside(State.Place, Numbers.RoomM)) { Hide = "parking_tower"; bWorks = true; }
	if (Hide.IsNone() && bStill && Law()->IsInTrees(State.Place)) { Hide = "trees"; bWorks = true; }
	if (Hide.IsNone() && City && City->Giants())
	{
		for (int32 i = 0; i < City->Giants()->Count(); ++i)
		{
			const FVector To = State.Place - City->Giants()->PlaceOf(i), Size = City->Giants()->SizeOf(i);
			const double Below = -To.Z - Size.Z / 2;
			if (FVector2D(To.X, To.Y).Size() < Size.X * 0.4 && Below > 0 && Below < Numbers.HaulerM) { Hide = "hauler"; bWorks = true; }
		}
	}
	if (Hide.IsNone() && City && City->Lifts() && City->Lifts()->Hides(State.Place)) { Hide = "freight_lift"; bWorks = true; }
	const bool bNow = !Hide.IsNone() && bWorks;
	if (bNow && (!bHidden || LastHide != Hide) && Hunted->Hunt() == ECabHunt::Search) { ++Used.FindOrAdd(Hide); }
	bHidden = bNow;
	LastHide = Hide;
	if (bHidden && Hide == "steam_vent")
	{
		FCabDamageModel* Hurt = Cast<ACabPawn>(GetOwner())->Damage();
		if (Hurt && Hurt->Health() > Numbers.SteamLeast) { Hurt->Take(FMath::Min(Numbers.SteamHealthPerS * Seconds, Hurt->Health() - Numbers.SteamLeast), ECabArea::Underside); }
	}
}

// Whoever is seen going into a freight lift is awaited where it stops next. docs/gameplay/systems-reference.md, Freight lifts.
void UCabWanted::RideLift()
{
	bAwaited = false;
	const UCabCity* City = UCabCity::Of(this);
	ACabLifts* Lifts = City ? City->Lifts() : nullptr;
	FCabPoliceModel* Police = Law()->Model();
	if (!Lifts || !Police) { return; }
	const FVector Place = Cab()->Flight()->State.Place;
	const int32 In = Lifts->In(Place), Me = Suspect().Id;
	if (In == INDEX_NONE || !Hunted->IsHunted()) { LiftSeen = INDEX_NONE; return; }
	const ACabLifts::FLift& Lift = Lifts->All()[In];
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	if (!Lift.Car.bGoes)
	{
		const double WithinM = Content->Tuning(TEXT("freight_lift.seen_entering_m")).Get(0);
		if (Lift.Car.StayS <= 0 && Police->Units().ContainsByPredicate([&](const FCabPoliceUnit& One) { return One.Suspect == Me && One.bSees && FVector::Dist(One.Place, Place) < WithinM; })) { LiftSeen = In; }
		return;
	}
	if (LiftSeen != In) { return; }
	if (Lift.Watched == INDEX_NONE) { Lifts->Watch(In, Lift.Car.At); }
	// They come just before the doors open, which nobody in there can see. Whoever rides on leaves them behind
	constexpr double NearM = 30, FrontM = 28;
	bAwaited = Lift.Car.At == Lift.Watched;
	if (!bAwaited || FMath::Abs(Lift.Car.Stops[Lift.Watched] - Lift.Car.Z) > NearM) { return; }
	double Heading;
	const FVector Before = Lifts->Before(In, Lift.Watched, FrontM, Heading);
	const int32 Many = FMath::RoundToInt32(Content->Tuning(TEXT("freight_lift.waiting_units")).Get(1));
	for (int32 i = 0; i < Many; ++i) { Police->PutWaiting(Before + FVector(0, 0, i * 6), Heading, Me, Content->Tuning(TEXT("freight_lift.stays_s")).Get(0)); }
	UE_LOG(LogCabWanted, Log, TEXT("%d wait at floor %d of %s"), Many, Lift.Floors[Lift.Watched], *Lift.Name);
	LiftSeen = INDEX_NONE;
}

// Cameras and gates. True if a camera saw the cab in this step.
bool UCabWanted::Watch(double Seconds)
{
	const ACabPawn* Pawn = Cab();
	const FVector Place = Pawn->Flight()->State.Place;
	UCabLaw* Police = Law();
	const FCabSuspect Me = Suspect();
	bool bCamera = false;
	double Range = Senses.CameraM * Senses.LowProfileTimes(Me.LowProfile) * ShieldSeen();
	if (Me.bDark) { Range = FMath::Min(Range, Senses.DarkM); }
	for (TPair<int32, double>& One : CameraWaitS) { One.Value -= Seconds; }
	for (int32 i = 0; i < Police->Cameras().Num() && !bHidden; ++i)
	{
		const FCabWatchPlace& One = Police->Cameras()[i];
		const FVector To = Place - One.Place;
		if (To.Size() > Range || (Me.bSmoke && FVector::DotProduct(To, Me.Ahead) > 0)) { continue; }
		const double Turn = FMath::DegreesToRadians(One.Facing);
		if (FVector::DotProduct(To.GetSafeNormal(), FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0)) < FMath::Cos(FMath::DegreesToRadians(Senses.CameraDeg / 2))) { continue; }
		if (!Police->Clear(One.Place, Place)) { continue; }
		bCamera = true;
		Police->CameraSaw(i, Place);
		double& Wait = CameraWaitS.FindOrAdd(i);
		if (Wait <= 0)
		{
			Wait = Senses.CameraAgainS;
			Hunted->AddId(Cab()->Built().Changed(TEXT("camera_id"), Senses.CameraId) * IdTimes());
		}
	}
	FeltS -= Seconds;
	bWatched &= bCamera || FeltS > -2; // Once for each camera, not once a second
	if (bCamera && FeltS <= 0)
	{
		FeltS = FCabContent::Current()->Tuning(TEXT("rumble_watched_every_s")).Get(0.8);
		CastChecked<ACabPawn>(GetOwner())->Rumble().Tap("watched");
		if (!bWatched) { CabChimes::Play(this, "camera"); }
		bWatched = true;
	}
	const UCabCity* City = UCabCity::Of(this);
	GateSide.SetNumZeroed(Police->Gates().Num());
	for (int32 i = 0; i < Police->Gates().Num(); ++i)
	{
		const FCabWatchPlace& One = Police->Gates()[i];
		double& Was = GateSide[i];
		const FCabRouteLine& Line = City->Network().Lines()[One.Line];
		if (FVector::Dist(One.Place, Place) > 150) { Was = 0; continue; }
		FVector Way;
		Line.Path.At(One.AlongM, &Way);
		const double Side = FVector::DotProduct(Place - One.Place, Way);
		const bool bThrough = Was != 0 && Was * Side < 0 && FMath::Abs(Was) < 20 && FMath::Abs(Side) < 20;
		Was = Side == 0 ? 0.01 : Side;
		FVector Aside = Place - One.Place - Way * Side;
		// The gate reaches as high and as low as its two ways are there
		const double Rise = Line.RiseM(Line.bOneWay || FVector::DotProduct(Aside, CabLane::Right(Way)) >= 0, One.AlongM);
		Aside.Z -= Rise;
		if (!bThrough || FVector2D(Aside).Size() > Line.HalfM() || FMath::Abs(Aside.Z) > Line.WidthM / 2) { continue; }
		// A truck between the cab and the emitter on the right blocks it
		if (Police->Clear(One.Place + CabLane::Right(Way) * Line.HalfM() + FVector(0, 0, Rise), Place))
		{
			UE_LOG(LogCabWanted, Log, TEXT("Scanned by a gate"));
			Police->GateScanned(i);
			CastChecked<ACabPawn>(GetOwner())->Rumble().Tap("scanned");
			CabChimes::Play(this, "scan");
			Hunted->AddId(Cab()->Built().Changed(TEXT("gate_drone_id"), Senses.GateId) * GateIdTimes * IdTimes());
		}
		else { UE_LOG(LogCabWanted, Log, TEXT("Something was between the cab and the gate")); }
	}
	return bCamera;
}

void UCabWanted::Crashed(ACabPawn* Pawn, const FCabPawnHit& Hit)
{
	if (!Hunted) { return; }
	const uint32 Object = Hit.What.IsValid() ? Hit.What->GetUniqueID() : 1;
	if (Hit.Kind == "police")
	{
		// Only whoever flew into the other is to blame, and a nudge from behind is theirs
		const ACabPoliceUnits* Them = Cast<ACabPoliceUnits>(Hit.What.Get());
		for (const FCabPoliceUnit& One : Law()->Model()->Units())
		{
			if (FVector::Dist(One.Place, Pawn->Flight()->State.Place) < 9) { UE_LOG(LogCabWanted, Log, TEXT("With police %s %d, duty %s, at %s, flying %s, cab %s"), One.bPlain ? TEXT("plain") : TEXT("unit"), One.Id, *FString::FromInt((int32)One.Duty), *One.Place.ToCompactString(), *One.Velocity().ToCompactString(), *Pawn->Flight()->State.Velocity().ToCompactString()); }
		}
		if (Them && Hit.Area == ECabArea::Front) { Hunted->HitPolice(Hit.IntoKmh, Object); }
	}
	else if (bSeen || bAlwaysWitnessed) { Hunted->Offence(Hit.Kind == "building" ? "hit_property" : "hit_vehicle", 0, Object); }
}

void UCabWanted::Told(const FCabSuspect& Told, double Seconds)
{
	FCabSuspect Seen = Told;
	if (Fake()) { Seen.bSeen = Seen.bBoxed = Seen.bPatrolNear = false; Seen.IdGained = 0; }
	ACabPawn* Pawn = Cast<ACabPawn>(GetOwner());
	const UCabCity* City = UCabCity::Of(this);
	if (!Pawn || !Pawn->Flight() || !Hunted || !City || !Law()) { return; }
	ShowScreen();
	if (UCabNavigator* Navigator = UCabNavigator::Of(Pawn); Navigator && !Navigator->Others)
	{
		Navigator->Others = [Me = TWeakObjectPtr<UCabWanted>(this)](TFunctionRef<void(const FVector&, const FVector&)> Tell)
		{
			const UCabLaw* Police = Me.IsValid() ? Me->Law() : nullptr;
			if (!Police || !Police->Model()) { return; }
			for (const FCabPoliceUnit& One : Police->Model()->Units()) { Tell(One.Place, One.Way * One.SpeedMs); }
		};
	}
	ShowEcho(Seconds);
	if (!WantedBoards) { WantedBoards = NewObject<UCabWantedBoards>(this); }
	WantedBoards->Step(*Pawn, bCaught ? 0 : Hunted->Level(), Seconds);
	// Nobody catches a cab that has just exploded
	if (Pawn->Damage() && Pawn->Damage()->IsWrecked()) { return; }
	DarkS = Pawn->IsDark() ? DarkS + Seconds : 0;
	UseGadgets(Seconds);
	if (bCaught)
	{
		CaughtForS += Seconds;
		if (CaughtForS > Numbers.CaughtS)
		{
			bCaught = false;
			OnCaughtOver.Broadcast(Pawn);
		}
		return;
	}
	LookForHides(Seconds);
	RideLift();
	const FCabFlightState& State = Pawn->Flight()->State;
	Manners.Step(City->Network(), Numbers, State.Place, State.Velocity(), Seconds);
	bSeen = Watch(Seconds) || Seen.bSeen;
	Pawn->bInLane = Manners.bInLane;
	TArray<FVector> Others;
	if (Hunted->IsHunted() && City->Traffic() && City->Traffic()->Model())
	{
		for (const FCabTrafficVehicle& One : City->Traffic()->Model()->Vehicles()) { if (One.AwayM < 300) { Others.Add(One.Place); } }
	}
	const bool bWasBlending = IsBlending();
	Blend.Step(Numbers, Manners, State.Velocity().Size(), State.Place, Others, Seen.bSeen, Hunted->IsMade(), Seconds);
	if (IsBlending() != bWasBlending && Hunted->IsHunted()) { UE_LOG(LogCabWanted, Log, TEXT("%s"), bWasBlending ? TEXT("No longer lost in the traffic") : TEXT("Lost in the traffic")); }
	const double Learnt = Seen.IdGained * IdTimes();
	const bool bPasses = Seen.IdGained > 0 && Learnt <= 0 && Hunted->bTracksId;
	if (bPasses && !bPassed) { UE_LOG(LogCabWanted, Log, TEXT("The police are close, and nobody looks twice. ID %.0f"), Hunted->Id()); }
	bPassed = bPasses;
	Hunted->AddId(Learnt);
	if (bSeen || bAlwaysWitnessed)
	{
		if (Manners.bLeft) { Hunted->Offence("leave_lane"); }
		if (Manners.bSpeeding) { Hunted->Offence("speeding_per_s", Seconds); }
		if (Manners.bAgainst) { Hunted->Offence("against_traffic_per_s", Seconds); }
	}
	FCabHeatStep Step;
	Step.bSeen = Seen.bSeen;
	Step.bLawful = Manners.IsLawful();
	// The Foreman remembers the kind of place. The second time, hiding no longer hurries the search
	Step.bHidden = bHidden && Used.FindRef(Hide) < 2;
	Step.bAwaited = bAwaited;
	Step.bCarried = Pawn->IsCarried();
	Step.bBoxed = Seen.bBoxed;
	Step.bPatrolNear = Seen.bPatrolNear;
	Step.Kmh = State.Velocity().Size() * 3.6;
	TArray<FName> Events;
	if (const int32 Now = ACabPlayerController::OptionsVersion(Cab()); Now != SetAs)
	{
		// The player may change how hard it is in the middle of a chase
		SetAs = Now;
		FCabHeatNumbers Heats;
		FString Problem;
		if (FCabHeatNumbers::Read(*FCabContent::Current(), FCabDamageNumbers::Hardness(ACabPlayerController::OptionOf(Cab(), "difficulty")), Heats, Problem)) { Hunted->SetNumbers(Heats); }
	}
	Hunted->Step(Step, Seconds, Events);
	TearSmog(Seconds);
	for (const FName One : Events)
	{
		UE_LOG(LogCabWanted, Log, TEXT("%s: Heat %.0f, ID %.0f"), *One.ToString(), Hunted->Heat(), Hunted->Id());
		if (One == "caught")
		{
			bCaught = true;
			CaughtForS = 0;
			FCabFlightInput Stop;
			Stop.Brake = 0;
			Pawn->Script = Stop;
		}
		if (const FName Kind = One == "pursuit" ? "hunted" : One == "escaped" || One == "caught" ? One : FName(); !Kind.IsNone()) { CabChimes::Play(this, Kind); }
		OnEvent.Broadcast(this, One);
	}
}

void UCabWanted::ShowScreen()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	if (Screen || !Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	Screen = CabWantedScreen::Make(this);
	Screen->SetVisibility(ACabPlayerController::HudSeen(Local));
	Local->ViewportClient->AddViewportWidgetForPlayer(Local, Screen.ToSharedRef(), 11);
	ScreenFor = Local;
}

void UCabWanted::HideScreen()
{
	ULocalPlayer* Local = ScreenFor.Get();
	if (Screen && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Screen.ToSharedRef()); }
	Screen.Reset();
}
