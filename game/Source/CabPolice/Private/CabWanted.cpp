#include "CabWanted.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabDamageModel.h"
#include "CabMouths.h"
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
	if (!FCabZapperNumbers::Read(*Content, Zaps, Problem)) { UE_LOG(LogCabWanted, Error, TEXT("There is no bug zapper: %s"), *Problem); }
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->OnCrash.AddUObject(this, &UCabWanted::Crashed); }
}

void UCabWanted::EndPlay(const EEndPlayReason::Type Reason)
{
	HideScreen();
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->OnCrash.RemoveAll(this); }
	Super::EndPlay(Reason);
}

void UCabWanted::Forget()
{
	if (Hunted) { Hunted->Clear(); }
	Used.Reset();
	bCaught = bHidden = false;
	Zapper = FCabZapper();
	CaughtForS = 0;
	Manners = FCabLaneManners();
	Blend = FCabBlend();
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->Script.Reset(); }
}

void UCabWanted::TipOff()
{
	if (Law() && Law()->Model() && Cab() && Cab()->Flight()) { Law()->Model()->Tip((int32)GetUniqueID(), Cab()->Flight()->State.Place); }
}

bool UCabWanted::StartChase(double AtHeat, double FromM)
{
	UCabLaw* Police = Law();
	if (!Hunted || !Police || !Police->Model() || !Cab() || !Cab()->Flight()) { return false; }
	Hunted->SetHeat(FMath::Max(Hunted->Heat(), AtHeat));
	TipOff();
	const FCabFlightState& State = Cab()->Flight()->State;
	const double Turn = FMath::DegreesToRadians(State.Nose);
	const FVector Ahead(FMath::Cos(Turn), FMath::Sin(Turn), 0);
	for (const double Metres : { FromM, FromM * 0.65, FromM * 0.4 })
	{
		for (const double Up : { 0.0, 12.0, -12.0 })
		{
			const FVector Place = State.Place - Ahead * Metres + FVector(0, 0, Up);
			if (!Police->Clear(State.Place, Place)) { continue; }
			Police->Model()->Put(ECabUnit::Wrench, Place, State.Nose, ECabDuty::Chase, (int32)GetUniqueID());
			return true;
		}
	}
	return true;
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
	Out.bDark = Pawn->IsDark() && Zapper.LitS <= 0; // The flash can be seen from far away
	Out.DarkS = DarkS;
	Out.bHidden = bHidden;
	if (Hunted->IsHunted() && IsBlending()) { Out.RangeTimes += Numbers.BlendRange; }
	Out.Level = Hunted->Level();
	Out.Hunt = Hunted->Hunt();
	Out.bChecked = Hunted->IsAskedToStop();
	const UCabCity* City = UCabCity::Of(this);
	if (City && City->Network().LayerAt(State.Place.Z) == TEXT("sump")) { Out.LimitM = Pawn->HasLightsOn() ? Numbers.SmogM : Numbers.SmogUnlitM; }
	if (Pawn->IsInTheDark() && !Pawn->HasLightsOn()) { Out.EyesLess = Numbers.UnlitRange; }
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

bool FCabZapperNumbers::Read(const FCabContent& Content, FCabZapperNumbers& Out, FString& OutProblem)
{
	const FCabItem* Item = Content.Find(TEXT("accessories"), TEXT("bug_zapper"));
	FCabZapperNumbers Made;
	if (Item)
	{
		Made.RechargeS = Item->Number(TEXT("recharge_seconds")).Get(0);
		TArray<FString> Effects;
		Item->Text(TEXT("effects")).ParseIntoArray(Effects, TEXT(";"));
		for (const FString& One : Effects)
		{
			FString Name, Value;
			if (!One.TrimStartAndEnd().Split(TEXT(":"), &Name, &Value)) { continue; }
			(Name == TEXT("stun_drones_m") ? Made.ReachM : Name == TEXT("stun_drones_seconds") ? Made.StunS : Name == TEXT("lit_seconds") ? Made.LitS : Made.Other) = FCString::Atod(*Value);
		}
	}
	if (Made.RechargeS <= 0 || Made.ReachM <= 0 || Made.StunS <= 0)
	{
		OutProblem = TEXT("The accessory bug_zapper needs recharge_seconds, stun_drones_m and stun_drones_seconds.");
		return false;
	}
	Out = Made;
	return true;
}

// cabs-and-garage.md, Accessories: which of the two buttons sets it off, 1 or 2. 0 if it is not fitted.
int32 UCabWanted::ZapperButton() const
{
	const ACabPawn* Pawn = Cab();
	int32 Button = 0;
	for (const FString& Id : Pawn ? Pawn->Build().Fitted : TArray<FString>())
	{
		const FCabItem* Item = FCabContent::Current()->Find(TEXT("accessories"), Id);
		if (!Item || Item->Text(TEXT("type")) != TEXT("active")) { continue; }
		++Button;
		if (Id == TEXT("bug_zapper")) { return Button; }
	}
	return 0;
}

void UCabWanted::UseZapper(double Seconds)
{
	Zapper.WaitS = FMath::Max(0.0, Zapper.WaitS - Seconds);
	Zapper.LitS = FMath::Max(0.0, Zapper.LitS - Seconds);
	const ACabPawn* Pawn = Cab();
	const ACabPlayerController* Player = Cast<ACabPlayerController>(Pawn->GetController());
	const int32 Button = ZapperButton();
	if (!Zaps.IsSet() || !Button || !Player || Zapper.WaitS > 0) { return; }
	const FName Action = Button == 1 ? FName("accessory_1") : FName("accessory_2");
	if (!Player->CabEvents().ContainsByPredicate([Action](const FCabInputEvent& Event) { return Event.bStarted && Event.Action == Action; })) { return; }
	Zapper.WaitS = Zaps.RechargeS;
	Zapper.LitS = Zaps.LitS;
	bEverZapped = true;
	const int32 Count = Law()->Zap(Pawn->Flight()->State.Place, Zaps.ReachM, Zaps.StunS);
	UE_LOG(LogCabWanted, Log, TEXT("Bug zapper: %d drones"), Count);
}

bool UCabWanted::IsDroneNear() const
{
	const FCabPoliceModel* Model = Law() ? Law()->Model() : nullptr;
	const ACabPawn* Pawn = Cab();
	return Model && Zaps.IsSet() && ZapperButton() && Pawn && Pawn->Flight() && Model->Units().ContainsByPredicate([&](const FCabPoliceUnit& One)
	{
		return One.Kind == ECabUnit::Drip && One.Duty != ECabDuty::Disabled && One.StunS <= 0 && FVector::Dist(One.Place, Pawn->Flight()->State.Place) < Zaps.ReachM;
	});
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
		else if (One.Kind == "steam_vent" && Away < Numbers.SteamM) { Hide = One.Kind; bWorks = bStill; }
		else if (Away < Numbers.HideM)
		{
			if (One.Kind == "cab_rank") { Hide = One.Kind; bWorks = bStill && !Hunted->IsMade(); }
			else if (One.Kind == "parking_tower" || One.Kind == "smog_bank") { Hide = One.Kind; bWorks = bStill; }
			else if (One.Kind == "ledge") { Hide = One.Kind; bWorks = bStill && bDark; }
			// A garage needs reputation, which comes in step 2.8
		}
	}
	bWasInCrowd = bCrowd;
	if (Hide.IsNone() && bDark && State.bPerched) { Hide = "ledge"; bWorks = true; }
	if (Hide.IsNone() && bStill && CabMouths::IsInside(State.Place, Numbers.RoomM)) { Hide = "parking_tower"; bWorks = true; }
	if (Hide.IsNone() && bStill && Law()->IsInTrees(State.Place)) { Hide = "trees"; bWorks = true; }
	const UCabCity* City = UCabCity::Of(this);
	if (Hide.IsNone() && City && City->Giants())
	{
		for (int32 i = 0; i < City->Giants()->Count(); ++i)
		{
			const FVector To = State.Place - City->Giants()->PlaceOf(i), Size = City->Giants()->SizeOf(i);
			const double Below = -To.Z - Size.Z / 2;
			if (FVector2D(To.X, To.Y).Size() < Size.X * 0.4 && Below > 0 && Below < Numbers.HaulerM) { Hide = "hauler"; bWorks = true; }
		}
	}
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

// Cameras and gates. True if a camera saw the cab in this step.
bool UCabWanted::Watch(double Seconds)
{
	const ACabPawn* Pawn = Cab();
	const FVector Place = Pawn->Flight()->State.Place;
	UCabLaw* Police = Law();
	const FCabSuspect Me = Suspect();
	bool bCamera = false;
	double Range = Senses.CameraM * Senses.LowProfileTimes(Me.LowProfile);
	if (Me.bDark) { Range = FMath::Min(Range, Senses.DarkM); }
	for (TPair<int32, double>& One : CameraWaitS) { One.Value -= Seconds; }
	for (int32 i = 0; i < Police->Cameras().Num() && !bHidden; ++i)
	{
		const FCabWatchPlace& One = Police->Cameras()[i];
		const FVector To = Place - One.Place;
		if (To.Size() > Range) { continue; }
		const double Turn = FMath::DegreesToRadians(One.Facing);
		if (FVector::DotProduct(To.GetSafeNormal(), FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0)) < FMath::Cos(FMath::DegreesToRadians(Senses.CameraDeg / 2))) { continue; }
		if (!Police->Clear(One.Place, Place)) { continue; }
		bCamera = true;
		Police->CameraSaw(i, Place);
		double& Wait = CameraWaitS.FindOrAdd(i);
		if (Wait <= 0)
		{
			Wait = Senses.CameraAgainS;
			Hunted->AddId(Cab()->Built().Changed(TEXT("camera_id"), Senses.CameraId));
		}
	}
	FeltS -= Seconds;
	if (bCamera && FeltS <= 0)
	{
		FeltS = FCabContent::Current()->Tuning(TEXT("rumble_watched_every_s")).Get(0.8);
		CastChecked<ACabPawn>(GetOwner())->Rumble().Tap("watched");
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
			Hunted->AddId(Cab()->Built().Changed(TEXT("gate_drone_id"), Senses.GateId) * GateIdTimes);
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
		if (Them && Hit.Area == ECabArea::Front) { Hunted->HitPolice(Hit.IntoKmh, Object); }
	}
	else if (bSeen || bAlwaysWitnessed) { Hunted->Offence(Hit.Kind == "building" ? "hit_property" : "hit_vehicle", 0, Object); }
}

void UCabWanted::Told(const FCabSuspect& Seen, double Seconds)
{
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
	// Nobody catches a cab that has just exploded
	if (Pawn->Damage() && Pawn->Damage()->IsWrecked()) { return; }
	DarkS = Pawn->IsDark() ? DarkS + Seconds : 0;
	UseZapper(Seconds);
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
	Hunted->AddId(Seen.IdGained);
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
