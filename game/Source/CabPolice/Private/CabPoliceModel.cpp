#include "CabPoliceModel.h"

#include "CabContent.h"
#include "CabDeadZones.h"
#include "CabEdge.h"
#include "CabSmog.h"
#include "CabFlightModel.h"
#include "CabLaneAssist.h"

namespace
{
	constexpr double TrailEveryM = 8;
	constexpr int32 TrailMost = 200;
	const TCHAR* const Names[] = { TEXT("wrench"), TEXT("snake"), TEXT("drip") };

	// Turns one way towards another, by at most so many degrees
	FVector TurnTo(const FVector& Way, const FVector& Want, double MostDeg)
	{
		const double Between = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Way, Want), -1.0, 1.0)));
		if (Between <= MostDeg || Between < 0.01) { return Want; }
		FVector Axis = FVector::CrossProduct(Way, Want);
		if (Axis.SizeSquared() < 1e-6) { Axis = FVector::UpVector; }
		return Way.RotateAngleAxis(MostDeg, Axis.GetSafeNormal()).GetSafeNormal();
	}
}

bool FCabPoliceNumbers::Read(const FCabContent& Content, FCabPoliceNumbers& Out, FString& OutProblem)
{
	FCabPoliceNumbers T;
	TArray<FString> Missing;
	auto G = [&](const FString& Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	for (int32 i = 0; i < (int32)ECabUnit::Count; ++i)
	{
		const FString At = FString(TEXT("police.units.")) + Names[i];
		FCabUnitKind& Kind = T.Kinds[i];
		Kind.Id = Names[i];
		Kind.TopMs = G(At + TEXT(".top_kmh")) / 3.6;
		Kind.TurnDegS = G(At + TEXT(".turn_deg_s"));
		Kind.HitsToDisable = FMath::RoundToInt(G(At + TEXT(".hits_to_disable")));
		const TArray<double> Size = Content.TuningList(At + TEXT(".size_m")); // Width, height and length
		if (Size.Num() == 3) { Kind.SizeM = FVector(Size[2], Size[0], Size[1]); }
		else { Missing.Add(At + TEXT(".size_m")); }
	}
	T.Kinds[(int32)ECabUnit::Snake].NarrowestM = G(TEXT("police.units.snake.min_width_m"));
	for (const TCHAR* Layer : { TEXT("halo"), TEXT("glassline"), TEXT("middles"), TEXT("shade"), TEXT("sump") })
	{
		T.Patrols.Add(Layer, FMath::RoundToInt(G(FString(TEXT("police.patrols_within_1km.")) + Layer)));
		T.ArrivalS.Add(Layer, G(FString(TEXT("police.arrival_s.")) + Layer));
	}
	const TSharedPtr<FJsonValue> Levels = Content.Value(TEXT("tuning"), TEXT("police.max_units"));
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Levels && Levels->TryGetArray(List))
	{
		for (const TSharedPtr<FJsonValue>& One : *List)
		{
			TStaticArray<int32, 3> Most;
			for (int32 i = 0; i < 3; ++i) { Most[i] = FMath::RoundToInt(One->AsObject()->GetNumberField(Names[i])); }
			T.Most.Add(Most);
		}
	}
	if (T.Most.Num() != 5) { Missing.Add(TEXT("police.max_units")); }
	T.EyesM = G(TEXT("senses.police_eyes.m"));
	T.BeamM = G(TEXT("senses.searchlight.m"));
	T.BeamDeg = G(TEXT("senses.searchlight.deg"));
	T.SweepDeg = G(TEXT("senses.searchlight.sweep_deg"));
	T.SweepS = FMath::Max(0.1, G(TEXT("senses.searchlight.sweep_s")));
	T.BeamTurnDegS = G(TEXT("senses.searchlight.turn_deg_s"));
	T.EyesDeg = G(TEXT("senses.police_eyes.deg"));
	T.ScanM = G(TEXT("senses.police_scan.m"));
	T.DroneM = G(TEXT("senses.drone.m"));
	T.DroneDeg = G(TEXT("senses.drone.deg"));
	T.WarmAfterDarkS = G(TEXT("senses.drone.heat_after_dark_s"));
	T.CameraM = G(TEXT("senses.camera.m"));
	T.CameraDeg = G(TEXT("senses.camera.deg"));
	T.CameraAgainS = G(TEXT("senses.camera.repeat_s"));
	T.DarkM = G(TEXT("senses.limits_m.dark"));
	T.HiddenM = G(TEXT("senses.limits_m.hidden"));
	T.LowProfileBase = G(TEXT("senses.low_profile_range.base"));
	T.LowProfilePer = G(TEXT("senses.low_profile_range.per_point"));
	T.DroneIdPerS = G(TEXT("id.drone_per_s"));
	T.AlongsideIdPerS = G(TEXT("id.police_alongside_per_s"));
	T.CameraId = G(TEXT("id.camera"));
	T.GateId = G(TEXT("id.gate"));
	T.FollowM = G(TEXT("police.units.wrench.follow_m"));
	const TArray<double> Aside = Content.TuningList(TEXT("police.unmarked_aside_m"));
	if (Aside.Num() == 2) { T.TailAside = FVector2D(Aside[0], Aside[1]); } else { Missing.Add(TEXT("police.unmarked_aside_m")); }
	T.FollowS = G(TEXT("police.units.wrench.follow_s"));
	const TArray<double> Every = Content.TuningList(TEXT("police.units.snake.pass_every_s"));
	if (Every.Num() == 2) { T.PassEveryS[0] = Every[0]; T.PassEveryS[1] = Every[1]; }
	else { Missing.Add(TEXT("police.units.snake.pass_every_s")); }
	T.PassMs = G(TEXT("police.units.snake.pass_ms"));
	T.RecoverS = G(TEXT("police.units.snake.recover_s"));
	T.DroneCheckS = G(TEXT("police.units.drip.check_s"));
	T.KnockSpring = G(TEXT("police.knock.spring"));
	T.KnockFadePerS = G(TEXT("police.knock.fade_per_s"));
	T.KnockWallMs = G(TEXT("police.knock.wall_from_kmh")) / 3.6;
	T.KnockWallHits = FMath::RoundToInt(G(TEXT("police.knock.wall_hits")));
	T.DisableMs = G(TEXT("police.disable_hit_kmh")) / 3.6;
	T.NoSpawnM = G(TEXT("police.no_spawn_within_m"));
	T.CatchUpM = G(TEXT("police.catch_up.beyond_m"));
	T.CatchUp = G(TEXT("police.catch_up.speed"));
	T.AttackersPerS = FMath::RoundToInt(G(TEXT("police.attackers_per_s")));
	T.ShareAfterS = G(TEXT("police.foreman.share_after_s"));
	for (int32 i = 0; i < (int32)ECabUnit::Count; ++i) { T.LookAheadS[i] = G(FString(TEXT("police.look_ahead_s.")) + Names[i]); }
	T.GuessS = G(TEXT("police.foreman.guess_s"));
	T.JoinAheadM[0] = G(TEXT("police.join_ahead_m.wrench"));
	T.JoinAheadM[1] = G(TEXT("police.join_ahead_m.snake"));
	T.BoostMs = G(TEXT("police.units.wrench.boost_kmh")) / 3.6;
	T.BoostFromM = G(TEXT("police.units.wrench.boost_from_m"));
	T.BoostS = G(TEXT("police.units.wrench.boost_s"));
	T.BoostRefillS = G(TEXT("police.units.wrench.boost_refill_s"));
	T.DecideEveryS = G(TEXT("police.foreman.decide_every_s"));
	T.NudgeEveryS = G(TEXT("police.nudge.every_s"));
	T.StopsBelowMs = G(TEXT("police.stops.below_kmh")) / 3.6;
	T.StopsSlowMs = G(TEXT("police.stops.slow_kmh")) / 3.6;
	T.StopsMs2 = G(TEXT("police.stops.brakes_ms2"));
	T.StopsHoldS = G(TEXT("police.stops.hold_s"));
	T.NudgeM = G(TEXT("police.nudge.within_m"));
	T.NudgeMs = G(TEXT("police.nudge.push_ms"));
	T.WallSlideDeg = G(TEXT("police.wall_slide_deg"));
	T.StuckS = G(TEXT("police.stuck_s"));
	T.SpeedUpMs2 = G(TEXT("police.speed_up_ms2"));
	T.DeadPullMs2 = G(TEXT("dead_zones.pull_ms2"));
	T.DeadMostMs = G(TEXT("flight.hard_drop.ms"));
	T.BoxedKmh = G(TEXT("escape.boxed.below_kmh"));
	T.BoxedM = G(TEXT("escape.boxed.within_m"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

int32 FCabPoliceModel::CountAfter(int32 Suspect, ECabUnit Kind) const
{
	int32 Out = 0;
	for (const FCabPoliceUnit& One : All)
	{
		Out += One.Suspect == Suspect && One.Kind == Kind && (One.Duty == ECabDuty::Follow || One.Duty == ECabDuty::Chase || One.Duty == ECabDuty::Search);
	}
	return Out;
}

int32 FCabPoliceModel::Put(ECabUnit Kind, const FVector& Place, double Heading, ECabDuty Duty, int32 Suspect)
{
	FCabPoliceUnit& One = All.AddDefaulted_GetRef();
	One.Id = ++LastId;
	One.Kind = Kind;
	One.Duty = Duty;
	One.Suspect = Suspect;
	One.Place = Place;
	const double Turn = FMath::DegreesToRadians(Heading);
	One.Way = FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0);
	One.Beam = One.Way;
	One.bBeam = CabSmog::In(Place);
	// Already flying. From a standstill, the cab was gone before it had begun
	One.SpeedMs = Numbers.Kinds[(int32)Kind].TopMs * (Duty == ECabDuty::Patrol ? 0.4 : 0.8);
	One.AttackS = Random.FRandRange(1, 3);
	One.PlanS = Random.FRandRange(0, 0.2);
	return One.Id;
}

int32 FCabPoliceModel::PutWaiting(const FVector& Place, double Heading, int32 Suspect, double ForS)
{
	const int32 Id = Put(ECabUnit::Wrench, Place, Heading, ECabDuty::Search, Suspect);
	FCabPoliceUnit& One = All.Last();
	One.SpeedMs = 0;
	One.bGoal = true;
	One.Goal = Place;
	One.AttackS = -ForS; // It has looked round for that much less
	// Counted first: if there is one too many after it, another goes home
	All.Swap(0, All.Num() - 1);
	return Id;
}

int32 FCabPoliceModel::PutTail(const FVector& Place, double Heading, int32 Suspect, double ForS)
{
	const int32 Id = Put(ECabUnit::Wrench, Place, Heading, ECabDuty::Follow, Suspect);
	FCabPoliceUnit& One = All.Last();
	One.bPlain = true;
	One.TailsS = ForS;
	One.bBeam = false;
	return Id;
}

void FCabPoliceModel::Tip(int32 Suspect, const FVector& Place)
{
	FKnown& Knows = Known.FindOrAdd(Suspect);
	Knows.LastSeen = Place;
	Knows.LastVelocity = FVector::ZeroVector;
	Knows.TrailFrom += Knows.Trail.Num();
	Knows.Trail.Reset();
}

int32 FCabPoliceModel::Notice(int32 Suspect, int32 Many, TFunctionRef<TOptional<FVector>(const FVector&)> Newest)
{
	int32 Count = 0;
	for (FCabPoliceUnit& One : All)
	{
		if (Count >= Many || One.Suspect != Suspect || One.Duty != ECabDuty::Search || One.StunS > 0 || One.bSees) { continue; }
		const TOptional<FVector> There = Newest(One.Place);
		if (!There) { continue; }
		++Count;
		if (One.bGoal && FVector::Dist(One.Goal, *There) < 25) { continue; } // On its way already
		One.Goal = *There;
		One.bGoal = true;
		One.AttackS = 0;
		One.DutyS = 1;
		One.Path = FCabPath();
	}
	return Count;
}

void FCabPoliceModel::Hit(int32 Id, const FVector& Push)
{
	FCabPoliceUnit* One = All.FindByPredicate([Id](const FCabPoliceUnit& Unit) { return Unit.Id == Id; });
	if (!One || One->Duty == ECabDuty::Disabled || One->HitAgainS > 0) { return; }
	One->HitAgainS = 1;
	if (Push.Size() < Numbers.DisableMs) { return; }
	One->SpeedMs *= 0.3;
	if (++One->Hits >= Numbers.Kinds[(int32)One->Kind].HitsToDisable)
	{
		One->Duty = ECabDuty::Disabled;
		One->DutyS = 0;
	}
}

void FCabPoliceModel::Knock(int32 Id, const FVector& Push, double Share)
{
	FCabPoliceUnit* One = All.FindByPredicate([Id](const FCabPoliceUnit& Unit) { return Unit.Id == Id; });
	if (!One) { return; }
	One->Thrown += Push * Share * Numbers.KnockSpring;
	Hit(Id, Push);
}

void FCabPoliceModel::Scatter(const FVector& Place, double ReachM, double Ms)
{
	for (FCabPoliceUnit& One : All) { if (One.Duty != ECabDuty::Disabled && FVector::Dist(One.Place, Place) < ReachM) { One.Thrown += (One.Place - Place).GetSafeNormal() * Ms; } }
}

int32 FCabPoliceModel::Stun(const FVector& Place, double ReachM, double Seconds, bool bAll)
{
	int32 Count = 0;
	for (FCabPoliceUnit& One : All)
	{
		if ((One.Kind != ECabUnit::Drip && !bAll) || One.Duty == ECabDuty::Disabled || FVector::Dist(One.Place, Place) > ReachM) { continue; }
		One.StunS = FMath::Max(One.StunS, Seconds);
		One.bSees = false;
		One.Path = FCabPath();
		++Count;
	}
	return Count;
}

int32 FCabPoliceModel::Nearest(int32 Suspect, const FVector& Place, double LongM, double ReachM, bool bWhoSees) const
{
	int32 Best = 0;
	for (const FCabPoliceUnit& One : All)
	{
		if (One.Suspect != Suspect || One.Duty == ECabDuty::Disabled || One.StunS > 0 || One.LureS > 0 || (bWhoSees && !One.bSees)) { continue; }
		const double Gap = FVector::Dist(One.Place, Place) - (LongM + Numbers.Kinds[(int32)One.Kind].SizeM.X) / 2;
		if (Gap <= ReachM) { ReachM = Gap; Best = One.Id; }
	}
	return Best;
}

void FCabPoliceModel::Tempt(int32 Id, const FVector& Place, const FVector& Ms, double Seconds)
{
	FCabPoliceUnit* One = All.FindByPredicate([Id](const FCabPoliceUnit& Unit) { return Unit.Id == Id; });
	if (!One) { return; }
	One->LureS = Seconds;
	One->Lure = Place;
	One->LureMs = Ms;
	One->bSees = One->bPassing = One->bAttacking = false;
	One->Path = FCabPath();
}

void FCabPoliceModel::Shove(int32 Id, const FVector& Ms)
{
	constexpr double SwayS = 2;
	FCabPoliceUnit* One = All.FindByPredicate([Id](const FCabPoliceUnit& Unit) { return Unit.Id == Id; });
	if (!One) { return; }
	One->Thrown += Ms;
	One->SpeedMs *= 0.2;
	One->StunS = FMath::Max(One->StunS, SwayS); // Until it has hold of itself again
}

void FCabPoliceModel::Disable(int32 Id)
{
	FCabPoliceUnit* One = All.FindByPredicate([Id](const FCabPoliceUnit& Unit) { return Unit.Id == Id; });
	if (!One || One->Duty == ECabDuty::Disabled) { return; }
	One->Hits = FMath::Max(One->Hits, Numbers.Kinds[(int32)One->Kind].HitsToDisable);
	One->Duty = ECabDuty::Disabled;
	One->DutyS = 0;
}

TOptional<FVector> FCabPoliceModel::LastSeen(int32 Suspect) const
{
	const FKnown* Knows = Known.Find(Suspect);
	return Knows && !Knows->LastSeen.IsZero() ? TOptional<FVector>(Knows->LastSeen) : TOptional<FVector>();
}

// traffic-police-and-gps.md, Searchlights: on the cab in a chase, otherwise slowly from side to side.
void FCabPoliceModel::Shine(FCabPoliceUnit& Unit, const FCabSuspect* After, double Seconds) const
{
	Unit.bBeam = CabSmog::In(Unit.Place);
	FVector Want = Unit.Way;
	const FKnown* Knows = After ? Known.Find(After->Id) : nullptr;
	if (Knows && (Unit.Duty == ECabDuty::Chase || Unit.Duty == ECabDuty::Follow))
	{
		Want = ((Unit.bSees || Knows->SeenS < Numbers.GuessS ? After->Place : Knows->LastSeen) - Unit.Place).GetSafeNormal();
	}
	else
	{
		// Round the place that it goes to look at, once that is near enough to light it
		if (Unit.Duty == ECabDuty::Search && Unit.bGoal && FVector::Dist(Unit.Goal, Unit.Place) < Numbers.BeamM * 1.5) { Want = (Unit.Goal - Unit.Place).GetSafeNormal(); }
		Want = Want.RotateAngleAxis(Numbers.SweepDeg * FMath::Sin((Unit.DutyS / Numbers.SweepS + Unit.Id * 0.37) * UE_DOUBLE_TWO_PI), FVector::UpVector);
	}
	if (Want.IsNearlyZero()) { Want = Unit.Way; }
	// No further round than it can look itself
	Want = TurnTo(Unit.Way, Want, (Unit.Kind == ECabUnit::Drip ? Numbers.DroneDeg : Numbers.EyesDeg) / 2);
	Unit.Beam = TurnTo(Unit.Beam, Want, Numbers.BeamTurnDegS * Seconds);
}

// systems-reference.md, Being seen: add up what changes the range, apply it once, then the limits, then the line of sight.
bool FCabPoliceModel::Sees(const FCabPoliceUnit& Unit, const FCabSuspect& Suspect, const FCabPoliceWorld& World) const
{
	const bool bDrone = Unit.Kind == ECabUnit::Drip;
	const FVector To = Suspect.Place - Unit.Place;
	const double Away = To.Size();
	double Range = (bDrone ? Numbers.DroneM : Numbers.EyesM) * (Numbers.LowProfileTimes(Suspect.LowProfile) + Suspect.RangeTimes - 1 + (bDrone ? Suspect.DroneRangeTimes - 1 : Suspect.EyesLess));
	const bool bLit = Unit.bBeam && FVector::DotProduct(To.GetSafeNormal(), Unit.Beam) >= FMath::Cos(FMath::DegreesToRadians(Numbers.BeamDeg / 2));
	Range = FMath::Min(Range, bLit ? FMath::Max(Suspect.LimitM, Numbers.BeamM) : Suspect.LimitM);
	// A drone feels the warm engine for a few seconds
	if (Suspect.bDark && !(bDrone && Suspect.DarkS < Numbers.WarmAfterDarkS)) { Range = FMath::Min(Range, Numbers.DarkM); }
	if (Suspect.bHidden) { Range = FMath::Min(Range, Numbers.HiddenM); }
	if (Away > Range || (bDrone && Suspect.bLikeOthers) || (Suspect.bSmoke && FVector::DotProduct(To, Suspect.Ahead) > 0)) { return false; }
	const double Deg = bDrone ? Numbers.DroneDeg : Numbers.EyesDeg;
	// Right beside it, it notices anybody
	if (Away > Numbers.ScanM && FVector::DotProduct(To / Away, Unit.Way) < FMath::Cos(FMath::DegreesToRadians(Deg / 2))) { return false; }
	return World.Clear(Unit.Place, Suspect.Place);
}

bool FCabPoliceModel::SpawnPlace(const FCabRouteNetwork& Network, const FCabPoliceWorld& World, const TArray<FCabSuspect>& Suspects, const FVector& Around, double FromM, double ToM, FVector& Out, double& OutHeading)
{
	TArray<int32> Near;
	for (int32 i = 0; i < Network.Lines().Num(); ++i)
	{
		const FCabRouteLine& One = Network.Lines()[i];
		if (One.bOfficial && Network.IsOpen(i) && One.Around.ComputeSquaredDistanceToPoint(Around) < ToM * ToM) { Near.Add(i); }
	}
	for (int32 Try = 0; Try < 12 && Near.Num(); ++Try)
	{
		const FCabRouteLine& Line = Network.Lines()[Near[Random.RandHelper(Near.Num())]];
		FVector Way;
		const FVector Place = CabLane::Spot(Line, true, Random.FRand() * Line.Path.LengthM(), &Way);
		const double Away = FVector::Dist(Place, Around);
		if (Away < FromM || Away > ToM) { continue; }
		bool bFair = true;
		for (const FCabSuspect& One : Suspects)
		{
			const double Far = FVector::Dist(Place, One.Place);
			bFair &= Far > Numbers.NoSpawnM && (Far > 700 || !World.Clear(One.Place, Place));
		}
		if (!bFair) { continue; }
		Out = Place;
		OutHeading = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
		if (!Line.bOneWay && FVector::DotProduct(Around - Place, Way) < 0) { OutHeading += 180; }
		return true;
	}
	return false;
}

// Once a second: who goes after whom, who gives up, and who is called.
void FCabPoliceModel::Decide(const FCabRouteNetwork& Network, const FCabPoliceWorld& World, TArray<FCabSuspect>& Suspects)
{
	// Far from everybody, or done
	All.RemoveAll([&](const FCabPoliceUnit& Unit)
	{
		double Nearest = 1e9;
		bool bInView = false;
		for (const FCabSuspect& One : Suspects)
		{
			const double Away = FVector::Dist(One.Place, Unit.Place);
			Nearest = FMath::Min(Nearest, Away);
			bInView |= Away < Numbers.NoSpawnM || (Away < 700 && World.Clear(One.Place, Unit.Place));
		}
		const bool bGone = Unit.Duty == ECabDuty::Disabled ? Unit.DutyS > 15 : Unit.Duty == ECabDuty::Leave || Unit.StuckS > Numbers.StuckS;
		return Nearest > 1500 || (bGone && !bInView);
	});

	for (FCabSuspect& One : Suspects)
	{
		FKnown& Knows = Known.FindOrAdd(One.Id);
		const FString Layer = Network.LayerAt(One.Place.Z);
		const bool bHunt = One.Hunt == ECabHunt::Pursuit || One.Hunt == ECabHunt::Search;
		const int32 Level = FMath::Max(One.Level, One.Hunt == ECabHunt::Pursuit || One.bChecked ? 1 : 0);
		for (int32 k = 0; k < (int32)ECabUnit::Count; ++k)
		{
			const ECabUnit Kind = (ECabUnit)k;
			// In the Sump, only drones come below level 5
			int32 Most = Level > 0 ? Numbers.Most[FMath::Min(Level, 5) - 1][k] : 0;
			if (Layer == TEXT("sump") && Kind != ECabUnit::Drip && Level < 5) { Most = 0; }
			const ECabDuty Now = One.Hunt == ECabHunt::Search ? ECabDuty::Search : bHunt ? ECabDuty::Chase : ECabDuty::Follow;
			int32 Have = 0;
			for (FCabPoliceUnit& Unit : All)
			{
				if (Unit.Suspect != One.Id || Unit.Kind != Kind || Unit.Duty == ECabDuty::Disabled || Unit.Duty == ECabDuty::Patrol || Unit.Duty == ECabDuty::Leave) { continue; }
				if (Unit.TailsS > 0 && !bHunt)
				{
					if (Unit.DutyS < Unit.TailsS) { continue; }
					Unit.TailsS = 0;
					Unit.Duty = ECabDuty::Leave;
					Unit.DutyS = 0;
					Unit.Suspect = 0;
					Unit.Path = FCabPath();
					Unit.bGoal = false;
					continue;
				}
				Unit.TailsS = 0; // From now on it is one of them
				const bool bBored = Unit.Duty == ECabDuty::Follow && Now == ECabDuty::Follow && !One.bChecked && Unit.DutyS > Numbers.FollowS;
				if (++Have > Most || bBored)
				{
					--Have;
					Unit.Duty = Kind == ECabUnit::Wrench && !bBored ? ECabDuty::Patrol : ECabDuty::Leave;
					Unit.DutyS = 0;
					Unit.Suspect = 0;
					Unit.Path = FCabPath();
					Unit.bGoal = false;
				}
				else if (Unit.Duty != Now)
				{
					Unit.Duty = Now;
					Unit.DutyS = 0;
					Unit.bGoal = false;
					Unit.PlanS = 0;
				}
			}
			// The nearest patrol that has seen it comes at once
			while (Have < Most && Kind == ECabUnit::Wrench)
			{
				FCabPoliceUnit* Best = nullptr;
				for (FCabPoliceUnit& Unit : All)
				{
					if (Unit.Kind != Kind || Unit.Duty != ECabDuty::Patrol) { continue; }
					const double Away = FVector::Dist(Unit.Place, One.Place);
					if (Away < 600 && (!Best || Away < FVector::Dist(Best->Place, One.Place))) { Best = &Unit; }
				}
				if (!Best) { break; }
				Best->Duty = Now;
				Best->DutyS = 0;
				Best->Suspect = One.Id;
				Best->PlanS = 0;
				Best->Path = FCabPath();
				++Have;
			}
			// Everybody else has to fly here first
			if (Have >= Most || !bHunt)
			{
				Knows.ArriveS[k] = 0;
				continue;
			}
			Knows.ArriveS[k] += Numbers.DecideEveryS;
			if (Knows.ArriveS[k] < Numbers.ArrivalS.FindRef(Layer)) { continue; }
			FVector Place;
			double Heading = 0;
			// They join from the side or ahead, so that flying straight on is no way out
			const double Ahead = Kind == ECabUnit::Drip ? 0 : Numbers.JoinAheadM[k];
			const FVector Around = Knows.LastSeen + Knows.LastVelocity.GetSafeNormal() * Ahead;
			if (SpawnPlace(Network, World, Suspects, Around, Kind == ECabUnit::Drip ? 100 : Numbers.NoSpawnM, 650, Place, Heading))
			{
				Put(Kind, Place, Heading, Now, One.Id);
				Knows.ArriveS[k] = 0;
			}
		}

		// Patrols within a kilometre
		int32 Near = 0;
		for (const FCabPoliceUnit& Unit : All) { Near += Unit.Kind == ECabUnit::Wrench && Unit.Duty != ECabDuty::Disabled && FVector::Dist(Unit.Place, One.Place) < 1000; }
		FVector Place;
		double Heading = 0;
		if (!bHunt && Near < Numbers.Patrols.FindRef(Layer) && SpawnPlace(Network, World, Suspects, One.Place, Numbers.NoSpawnM, 950, Place, Heading)) { Put(ECabUnit::Wrench, Place, Heading); }
	}
}

// Where a unit wants to be next.
FVector FCabPoliceModel::Aim(FCabPoliceUnit& Unit, const FCabRouteNetwork& Network, const FCabPoliceWorld& World, const FCabSuspect* Suspect, double Seconds, double& OutSpeedMs)
{
	const FCabUnitKind& Kind = Numbers.Kinds[(int32)Unit.Kind];
	const double Lane = 100 / 3.6;
	Unit.PlanS -= Seconds;

	// Along a way it planned, looking ahead by as much as its turns need
	auto Along = [&](double SpeedMs) -> TOptional<FVector>
	{
		if (Unit.Path.Places.Num() < 2) { return {}; }
		double At = 0;
		Unit.Path.Nearest(Unit.Place, At, Unit.AlongM - 20, Unit.AlongM + 80);
		Unit.AlongM = FMath::Max(Unit.AlongM, At);
		if (Unit.AlongM > Unit.Path.LengthM() - 8) { return {}; }
		return Unit.Path.At(Unit.AlongM + FMath::Clamp(SpeedMs * 0.5, 12.0, 45.0));
	};
	auto Plan = [&](const FVector& To)
	{
		const FCabRoute Route = Finder.Find(Network, Unit.Place, Unit.Heading(), To);
		Unit.Path = Route.IsSet() ? Route.Path : FCabPath();
		Unit.AlongM = 0;
	};

	if (Unit.Duty == ECabDuty::Patrol || Unit.Duty == ECabDuty::Leave || !Suspect)
	{
		OutSpeedMs = Unit.Duty == ECabDuty::Leave ? Lane * 1.5 : Lane;
		if (FMath::Abs(Unit.Way.Z) > 0.9)
		{
			// A lift carries them as fast as everybody else, or they would hold up the cab behind
			const FCabLaneSpot Spot = Network.Nearest(Unit.Place, [&](int32 One) { return Network.Lines()[One].IsColumn(); }, 15);
			if (Spot.IsSet())
			{
				const FCabRouteLine& Lift = Network.Lines()[Spot.Line];
				OutSpeedMs = FMath::Max(OutSpeedMs, FMath::Min(Lift.ColumnMs, FMath::Sqrt(OutSpeedMs * OutSpeedMs + Numbers.SpeedUpMs2 * FMath::Max(0.0, Lift.ColumnToM - Spot.AlongM - 40))));
			}
		}
		if (const TOptional<FVector> Next = Along(OutSpeedMs)) { return *Next; }
		if (Unit.PlanS <= 0)
		{
			Unit.PlanS = 2;
			// Anywhere along the lanes, within a kilometre
			TArray<int32> Near;
			for (int32 i = 0; i < Network.Points().Num(); ++i)
			{
				const FCabRoutePoint& One = Network.Points()[i];
				const double Away = FVector::Dist(One.Place, Unit.Place);
				if (Away > 200 && Away < 1000 && One.Lines.ContainsByPredicate([&](int32 Line) { return Network.Lines()[Line].bOfficial; })) { Near.Add(i); }
			}
			if (Near.Num()) { Plan(Network.Points()[Near[Random.RandHelper(Near.Num())]].Place); }
		}
		return Unit.Place + Unit.Way * 40;
	}

	FKnown& Knows = Known.FindOrAdd(Suspect->Id);
	// What one unit sees, all know a second later
	const bool bKnows = Unit.bSees || Knows.SeenS < Numbers.GuessS;
	const FVector Target = bKnows ? Suspect->Place : Knows.LastSeen;
	const FVector Moving = bKnows ? Suspect->Velocity : FVector::ZeroVector;
	const double Away = FVector::Dist(Unit.Place, Target);
	OutSpeedMs = Kind.TopMs * (Away > Numbers.CatchUpM ? 1 + Numbers.CatchUp : 1);
	if (Unit.Kind == ECabUnit::Wrench)
	{
		// It has a boost too, and fills it up again before the next one
		if (Unit.Duty == ECabDuty::Chase && Unit.BoostedS >= 0 && Away > Numbers.BoostFromM && FVector::DotProduct(Unit.Way, (Target - Unit.Place).GetSafeNormal()) > 0.7)
		{
			Unit.BoostedS += Seconds;
			OutSpeedMs = FMath::Max(OutSpeedMs, Numbers.BoostMs);
			if (Unit.BoostedS >= Numbers.BoostS) { Unit.BoostedS = -Numbers.BoostRefillS; }
		}
		else { Unit.BoostedS = Unit.BoostedS < 0 ? FMath::Min(0.0, Unit.BoostedS + Seconds) : FMath::Max(0.0, Unit.BoostedS - Seconds * Numbers.BoostS / FMath::Max(0.1, Numbers.BoostRefillS)); }
	}

	// Follows the way the cab took, which is always wide enough for somebody
	auto Trail = [&]() -> TOptional<FVector>
	{
		const TArray<FVector>& T = Knows.Trail;
		if (Unit.PlanS <= 0)
		{
			Unit.PlanS = 0.2;
			Unit.Trail = INDEX_NONE;
			for (int32 i = T.Num() - 1, Looked = 0; i >= 0 && Looked < 10; i -= FMath::Max(1, T.Num() / 20))
			{
				if (FVector::Dist(T[i], Unit.Place) > 250) { continue; }
				++Looked;
				if (World.Clear(Unit.Place, T[i])) { Unit.Trail = Knows.TrailFrom + i; break; }
			}
		}
		const int32 At = Unit.Trail == INDEX_NONE ? INDEX_NONE : Unit.Trail - Knows.TrailFrom;
		if (!T.IsValidIndex(At)) { return {}; }
		if (FVector::Dist(T[At], Unit.Place) < 12) { ++Unit.Trail; }
		return T[FMath::Min(At + 1, T.Num() - 1)];
	};
	auto Reach = [&](const FVector& Place, const FVector& IfClear) -> FVector
	{
		if (FVector::Dist(Unit.Place, Place) < 400 && World.Clear(Unit.Place, Place))
		{
			Unit.Path = FCabPath();
			return IfClear;
		}
		if (const TOptional<FVector> Next = Trail()) { return *Next; }
		Unit.GoalS -= Seconds;
		if (Unit.GoalS <= 0 || Unit.Path.Places.IsEmpty())
		{
			Unit.GoalS = 3;
			Plan(Place);
		}
		if (const TOptional<FVector> Next = Along(Unit.SpeedMs)) { return *Next; }
		return Place;
	};

	if (Unit.Duty == ECabDuty::Search)
	{
		OutSpeedMs = Kind.TopMs * 0.5;
		if (Unit.bGoal && FVector::Dist(Unit.Place, Unit.Goal) < 14)
		{
			OutSpeedMs = 0;
			Unit.AttackS += Seconds; // Looking around
			if (Unit.AttackS > (Unit.Kind == ECabUnit::Drip ? Numbers.DroneCheckS : 1.5)) { Unit.bGoal = false; }
			const double Turn = Unit.AttackS * 1.5;
			return Unit.Place + Unit.Way.RotateAngleAxis(60, FVector::UpVector) * 20 + FVector(0, 0, FMath::Sin(Turn));
		}
		if (!Unit.bGoal || Unit.DutyS > 25)
		{
			Unit.AttackS = 0;
			Unit.DutyS = 1;
			if (Unit.Goal.IsZero() || !Unit.bGoal)
			{
				// First where it was last seen, then the likely places, then further and further out
				if (Unit.Kind == ECabUnit::Drip && Suspect->Hides.Num()) { Unit.Goal = Suspect->Hides[Knows.NextHide++ % Suspect->Hides.Num()]; }
				else if (FVector::Dist(Unit.Place, Knows.LastSeen) > 80) { Unit.Goal = Knows.LastSeen; }
				else
				{
					const double Out = FMath::Min(300.0, 60 + Knows.SeenS * 5);
					Unit.Goal = Knows.LastSeen + FVector(Random.FRandRange(-Out, Out), Random.FRandRange(-Out, Out), Random.FRandRange(-Out, Out) * 0.3);
				}
			}
			Unit.bGoal = true;
		}
		return Reach(Unit.Goal, Unit.Goal);
	}

	if (Unit.Duty == ECabDuty::Follow)
	{
		const FVector Behind = Moving.Size() > 3 ? -Moving.GetSafeNormal() : (Unit.Place - Target).GetSafeNormal();
		const double Gap = Suspect->bChecked ? 12 : Numbers.FollowM;
		OutSpeedMs = FMath::Clamp(Moving.Size() + (Away - Gap) * 0.6, 0.0, Kind.TopMs);
		// A car without signs keeps to the right, where the cab does not hide it from a look behind
		const FVector Aside = Unit.TailsS > 0 ? FVector(-Behind.Y, Behind.X, 0).GetSafeNormal() * Numbers.TailAside.X + FVector(0, 0, Numbers.TailAside.Y) : FVector::ZeroVector;
		return Reach(Target, Target + Aside + Behind * FMath::Min(Gap * 0.6, Away));
	}

	// ---- Chase
	Unit.AttackS -= Seconds;
	const FVector Soon = Target + Moving * FMath::Min(1.0, Away / FMath::Max(10.0, Unit.SpeedMs));
	const bool bSlow = Moving.Size() * 3.6 < Numbers.BoxedKmh;
	if (Suspect->bStops) { Unit.bAttacking = false; Unit.AttackS = FMath::Max(Unit.AttackS, 1.0); }

	if (Unit.Kind == ECabUnit::Snake)
	{
		if (Unit.RecoverS > 0) // It went past, and swings wide
		{
			Unit.RecoverS -= Seconds;
			OutSpeedMs = Kind.TopMs * 0.6;
			return Unit.Place + Unit.Way * 60;
		}
		if (Unit.bAttacking)
		{
			const FVector To = Target - Unit.Place;
			if (FVector::DotProduct(To, Unit.Way) < 0 || Away < 5)
			{
				Unit.bAttacking = false;
				Unit.RecoverS = Numbers.RecoverS;
				Unit.AttackS = Random.FRandRange(Numbers.PassEveryS[0], Numbers.PassEveryS[1]);
			}
			return Reach(Target, Soon);
		}
		if (Unit.AttackS <= 0 && bKnows && Away < 200 && AttackWaitS <= 0 && World.Clear(Unit.Place, Target))
		{
			Unit.bAttacking = true;
			AttackWaitS += 1.0 / FMath::Max(1, Numbers.AttackersPerS);
		}
		OutSpeedMs = FMath::Clamp(Moving.Size() + (Away - 70) * 0.8, 15.0, OutSpeedMs);
		return Reach(Target, Soon);
	}

	if (Unit.Kind == ECabUnit::Drip)
	{
		OutSpeedMs = FMath::Min(OutSpeedMs, Moving.Size() + FMath::Max(0.0, Away - 15));
		return Reach(Target, Soon + FVector(0, 0, 4));
	}

	// A Wrench: alongside, and a nudge now and then. One ahead and one behind when there are two
	int32 Mates = 0, Before = 0;
	for (const FCabPoliceUnit& One : All)
	{
		if (One.Kind != Unit.Kind || One.Duty != ECabDuty::Chase || One.Suspect != Unit.Suspect || FVector::Dist(One.Place, Target) > 50) { continue; }
		++Mates;
		Before += One.Id < Unit.Id;
	}
	const FVector Going = Moving.Size() > 2 ? Moving.GetSafeNormal() : (Target - Unit.Place).GetSafeNormal2D();
	const double Beside = (Suspect->SizeM.X + Kind.SizeM.X) / 2 + 2;
	if (Unit.bAttacking && (Unit.AttackS < -1.2 || Away > Numbers.NudgeM * 1.5))
	{
		Unit.bAttacking = false;
		Unit.AttackS = Numbers.NudgeEveryS;
	}
	else if (!Unit.bAttacking && Unit.AttackS <= 0 && !bSlow && bKnows && Away < Numbers.NudgeM && AttackWaitS <= 0)
	{
		Unit.bAttacking = true;
		Unit.AttackS = 0;
		AttackWaitS += 1.0 / FMath::Max(1, Numbers.AttackersPerS);
	}
	if (Away < 60)
	{
		FVector Right = FVector::CrossProduct(Going, FVector::UpVector).GetSafeNormal();
		if (Right.IsZero()) { Right = FVector::ForwardVector; }
		const double Side = FVector::DotProduct(Unit.Place - Target, Right) >= 0 ? 1 : -1;
		FVector Spot = Unit.bAttacking ? Target : Target + Right * Side * ((Suspect->SizeM.Y + Kind.SizeM.Y) / 2 + 3);
		if (bSlow || (Mates > 1 && !Unit.bAttacking)) { Spot = Target + Going * (Before % 2 ? Beside : -Beside); }
		OutSpeedMs = FMath::Clamp(Moving.Size() + FVector::DotProduct(Spot - Unit.Place, Going) * 1.2 + (Unit.bAttacking ? Numbers.NudgeMs : 0), 0.0, OutSpeedMs);
		if (bSlow) { OutSpeedMs = FMath::Min(Kind.TopMs, FVector::Dist(Spot, Unit.Place) * 1.5); }
		return Reach(Target, Spot + Moving * 0.6);
	}
	return Reach(Target, Soon);
}

void FCabPoliceModel::Fly(FCabPoliceUnit& Unit, const FCabPoliceWorld& World, const FVector& Where, double WantMs, double Seconds)
{
	// They are paid to catch you, not to fall out of the city after you
	const FVector To = CabEdge::Inside(Where, CabEdge::Numbers().PoliceStopM);
	if (!To.Equals(Where, 1)) { WantMs = FMath::Min(WantMs, FVector::Dist(To, Unit.Place) * 0.5); }
	const FCabUnitKind& Kind = Numbers.Kinds[(int32)Unit.Kind];
	FVector Half = Kind.SizeM / 2;
	if (Kind.NarrowestM > 0) { Half.Y = FMath::Max(Half.Y, Kind.NarrowestM / 2); }
	FVector Want = (To - Unit.Place).GetSafeNormal();
	const double LookM = FMath::Max(12.0, Unit.SpeedMs * Numbers.LookAheadS[(int32)Unit.Kind]);
	auto Free = [&](const FVector& Way, double Metres)
	{
		FVector Normal;
		return World.Sweep(Unit.Place, Unit.Place + Way * Metres, Half + FVector(0, 0.5, 0.3), FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), Normal) * Metres;
	};
	// Seeing a cab past a corner is not fitting past it. If the way there is blocked, the nearest way that is open
	const double ToM = FMath::Min(LookM, FVector::Dist(To, Unit.Place));
	if (!Want.IsZero() && ToM > 6 && Free(Want, ToM) < ToM * 0.98)
	{
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Want).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
		double Best = -1e9;
		FVector Around = Want;
		for (const FVector2D& Off : { FVector2D(12, 0), FVector2D(-12, 0), FVector2D(28, 0), FVector2D(-28, 0), FVector2D(50, 0), FVector2D(-50, 0), FVector2D(80, 0), FVector2D(-80, 0), FVector2D(0, 25), FVector2D(0, -25), FVector2D(0, 55), FVector2D(0, -55) })
		{
			const FVector Way = Want.RotateAngleAxis(Off.X, FVector::UpVector).RotateAngleAxis(Off.Y, Right).GetSafeNormal();
			// Open space counts most, then how little it leads away, and how little it has to turn
			const double Score = Free(Way, LookM) / LookM * 100 - Off.Size() * 0.6 + FVector::DotProduct(Way, Unit.Way) * 15;
			if (Score > Best) { Best = Score; Around = Way; }
		}
		Want = Around;
	}
	// It brakes for a wall that it is still heading for
	const double Open = Free(Unit.Way, LookM * 1.3);
	if (Open < LookM * 1.29) { WantMs = FMath::Min(WantMs, FMath::Sqrt(2 * Numbers.SpeedUpMs2 * 1.5 * FMath::Max(0.0, Open - 3)) + 6); }
	if (!Want.IsZero())
	{
		// It slows down for a corner that it could not fly otherwise. The Snake does not, and that is its weakness
		const double Between = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Unit.Way, Want), -1.0, 1.0)));
		if (Between > 25 && Unit.Kind != ECabUnit::Snake) { WantMs = FMath::Min(WantMs, FMath::Max(12.0, Kind.TopMs * (1 - Between / 120))); }
		Unit.Way = TurnTo(Unit.Way, Want, (Unit.RecoverS > 0 ? 0.25 : 1) * Kind.TurnDegS * Seconds);
	}
	// systems-reference.md, Smog: it clogs them as well
	Unit.Clogged = CabSmog::Clog(Unit.Clogged, CabSmog::In(Unit.Place), Seconds);
	const double Thin = 1 - CabSmog::Numbers().Loses * Unit.Clogged;
	if (Unit.Clogged > 0) { WantMs = FMath::Min(WantMs, FMath::Max(Kind.TopMs * (1 + Numbers.CatchUp), Numbers.BoostMs) * Thin); }
	const double Change = Numbers.SpeedUpMs2 * Thin * Seconds;
	Unit.SpeedMs = FMath::Clamp(WantMs, Unit.SpeedMs - Change * 1.5, Unit.SpeedMs + Change);

	Unit.FallsMs = CabDeadZones::At(Unit.Place) ? FMath::Min(Numbers.DeadMostMs, Unit.FallsMs + Numbers.DeadPullMs2 * Seconds) : FMath::Max(0.0, Unit.FallsMs - Numbers.DeadPullMs2 * 3 * Seconds);
	FVector Step = (Unit.Way * Unit.SpeedMs - FVector(0, 0, Unit.FallsMs)) * Seconds;
	const FVector Start = Unit.Place;
	for (int32 Bounce = 0; Bounce < 2 && !Step.IsNearlyZero(1e-4); ++Bounce)
	{
		FVector Normal;
		const double Share = World.Sweep(Unit.Place, Unit.Place + Step, Half, Unit.Heading(), Normal);
		Unit.Place += Step * Share;
		if (Share >= 1) { break; }
		// The same walls as the cab, and the same crashes
		const double Into = -FVector::DotProduct(Unit.Way * Unit.SpeedMs, Normal);
		if (Into > Numbers.DisableMs) { Hit(Unit.Id, -Normal * Into); }
		if (Unit.Duty == ECabDuty::Disabled) { return; }
		Unit.bAttacking = false;
		Step = FVector::VectorPlaneProject(Step * (1 - Share), Normal) + Normal * 0.02;
		const FVector Slide = FVector::VectorPlaneProject(Unit.Way, Normal);
		// Head on, it backs off and turns along the wall. Glancing, it only slides
		if (Into > Unit.SpeedMs * FMath::Sin(FMath::DegreesToRadians(Numbers.WallSlideDeg))) { Unit.SpeedMs *= 0.5; }
		if (Slide.Size() > 0.05) { Unit.Way = (Slide.GetSafeNormal() + Normal * 0.15).GetSafeNormal(); }
		else { Unit.Way = (FVector::CrossProduct(Normal, FVector::UpVector) + Normal * 0.3).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector); }
	}
	const bool bStuck = WantMs > 5 && FVector::Dist(Start, Unit.Place) < 2 * Seconds;
	Unit.StuckS = bStuck ? Unit.StuckS + Seconds : FMath::Max(0.0, Unit.StuckS - Seconds);
}

void FCabPoliceModel::Step(const FCabRouteNetwork& Network, const FCabPoliceWorld& World, TArray<FCabSuspect>& Suspects, double Seconds)
{
	AttackWaitS = FMath::Max(0.0, AttackWaitS - Seconds);
	for (FCabSuspect& One : Suspects)
	{
		One.bSeen = One.bPatrolNear = One.bBoxed = false;
		One.IdGained = 0;
		FKnown& Knows = Known.FindOrAdd(One.Id);
		Knows.SeenS += Seconds;
		// Whoever brakes wants to give up. A push would only keep them from it
		const double Ms = One.Velocity.Size(), Ease = Seconds > 0 ? (Knows.WasMs - Ms) / Seconds : 0;
		Knows.WasMs = Ms;
		Knows.StopsS = Ms < Numbers.StopsBelowMs && Ease > Numbers.StopsMs2 ? FMath::Min(Numbers.StopsHoldS, Knows.StopsS + Seconds * 2) : FMath::Max(0.0, Knows.StopsS - Seconds);
		One.bStops = Ms < Numbers.StopsSlowMs || Knows.StopsS > 0.2;
		for (FCabPoliceUnit& Unit : All)
		{
			if (Unit.Duty == ECabDuty::Disabled) { continue; }
			const double Away = FVector::Dist(Unit.Place, One.Place);
			if (Away > 500 || Unit.StunS > 0 || Unit.LureS > 0 || !Sees(Unit, One, World))
			{
				if (Unit.Suspect == One.Id) { Unit.bSees = false; }
				continue;
			}
			if (Unit.Suspect == One.Id) { Unit.bSees = true; }
			One.bSeen = true;
			One.bPatrolNear |= Unit.Kind == ECabUnit::Wrench;
			if (Unit.Kind == ECabUnit::Drip) { One.IdGained = FMath::Max(One.IdGained, Numbers.DroneIdPerS * One.DroneIdTimes * Seconds); }
			else if (Away < Numbers.ScanM) { One.IdGained = FMath::Max(One.IdGained, Numbers.AlongsideIdPerS * One.AlongsideIdTimes * Seconds); }
			const double Gap = Away - (One.SizeM.X + Numbers.Kinds[(int32)Unit.Kind].SizeM.X) / 2;
			One.bBoxed |= Unit.Duty == ECabDuty::Chase && Unit.Kind != ECabUnit::Drip && Gap < Numbers.BoxedM && One.Velocity.Size() * 3.6 < Numbers.BoxedKmh;
		}
		if (One.bSeen)
		{
			Knows.SeenS = 0;
			Knows.LastSeen = One.Place;
			Knows.LastVelocity = One.Velocity;
		}
		// The trail goes on for a little after they lose it, as far as anybody could guess
		if ((One.bSeen || Knows.SeenS < FMath::Max(Numbers.ShareAfterS, Numbers.GuessS - 0.5)) && (Knows.Trail.IsEmpty() || FVector::Dist(Knows.Trail.Last(), One.Place) > TrailEveryM))
		{
			// A jump, as from the debug menu or a new start, is no trail
			if (Knows.Trail.Num() && FVector::Dist(Knows.Trail.Last(), One.Place) > 300) { Knows.TrailFrom += Knows.Trail.Num(); Knows.Trail.Reset(); }
			Knows.Trail.Add(One.Place);
			if (Knows.Trail.Num() > TrailMost) { Knows.Trail.RemoveAt(0); ++Knows.TrailFrom; }
		}
		if (Knows.LastSeen.IsZero()) { Knows.LastSeen = One.Place; }
	}
	DecideS -= Seconds;
	if (DecideS <= 0)
	{
		DecideS += FMath::Max(0.1, Numbers.DecideEveryS);
		Decide(Network, World, Suspects);
	}
	for (FCabPoliceUnit& Unit : All)
	{
		Unit.DutyS += Seconds;
		Unit.HitAgainS = FMath::Max(0.0, Unit.HitAgainS - Seconds);
		if (Unit.Thrown.Size() > 0.5)
		{
			Unit.Thrown *= FMath::Exp(-Seconds * Numbers.KnockFadePerS);
			FVector Wall;
			const FVector Off = Unit.Thrown * Seconds;
			const double Share = World.Sweep(Unit.Place, Unit.Place + Off, Numbers.Kinds[(int32)Unit.Kind].SizeM / 2, Unit.Heading(), Wall);
			Unit.Place += Off * Share;
			if (Share < 1)
			{
				// Knocked into a building, which counts for more than the ramming did
				const double Into = -FVector::DotProduct(Unit.Thrown, Wall);
				Unit.Thrown += Wall * FMath::Max(0.0, Into) * 1.2;
				Unit.Hits += Into >= Numbers.KnockWallMs ? Numbers.KnockWallHits : 0;
				if (Unit.Duty != ECabDuty::Disabled && Unit.Hits >= Numbers.Kinds[(int32)Unit.Kind].HitsToDisable)
				{
					Unit.Duty = ECabDuty::Disabled;
					Unit.DutyS = 0;
				}
			}
		}
		else { Unit.Thrown = FVector::ZeroVector; }
		if (Unit.Duty == ECabDuty::Disabled)
		{
			// Drifts down and stops
			Unit.SpeedMs = FMath::Max(0.0, Unit.SpeedMs - 10 * Seconds);
			FVector Normal;
			const FVector To = Unit.Place + (Unit.Way * Unit.SpeedMs - FVector(0, 0, FMath::Max(0.0, 6 - Unit.DutyS))) * Seconds;
			Unit.Place += (To - Unit.Place) * World.Sweep(Unit.Place, To, Numbers.Kinds[(int32)Unit.Kind].SizeM / 2, Unit.Heading(), Normal);
			continue;
		}
		if (Unit.StunS > 0)
		{
			// Hangs there, sinking a little, until it starts again
			Unit.StunS = FMath::Max(0.0, Unit.StunS - Seconds);
			Unit.SpeedMs = FMath::Max(0.0, Unit.SpeedMs - 40 * Seconds);
			FVector Normal;
			const FVector To = Unit.Place + (Unit.Way * Unit.SpeedMs - FVector(0, 0, 1)) * Seconds;
			Unit.Place += (To - Unit.Place) * World.Sweep(Unit.Place, To, Numbers.Kinds[(int32)Unit.Kind].SizeM / 2, Unit.Heading(), Normal);
			continue;
		}
		const FCabSuspect* After = Unit.Suspect ? Suspects.FindByPredicate([&](const FCabSuspect& One) { return One.Id == Unit.Suspect; }) : nullptr;
		if (Unit.Suspect && !After)
		{
			Unit.Suspect = 0;
			Unit.Duty = ECabDuty::Leave;
			Unit.Path = FCabPath();
		}
		if (Unit.LureS > 0)
		{
			// It falls until something stops it, and the police go after it
			constexpr double FastestMs = 15, AsideM = 8;
			Unit.LureS = FMath::Max(0.0, Unit.LureS - Seconds);
			Unit.LureMs = FVector(Unit.LureMs.X, Unit.LureMs.Y, FMath::Max(-FastestMs, Unit.LureMs.Z - 9.8 * Seconds));
			const FVector Next = Unit.Lure + Unit.LureMs * Seconds;
			if (World.Clear(Unit.Lure, Next + Unit.LureMs.GetSafeNormal())) { Unit.Lure = Next; }
			else { Unit.LureMs = FVector::ZeroVector; }
			const double Gap = FMath::Max(0.0, FVector::Dist(Unit.Place, Unit.Lure) - AsideM);
			Fly(Unit, World, Unit.Lure, FMath::Min(Numbers.Kinds[(int32)Unit.Kind].TopMs, FMath::Sqrt(2 * Numbers.SpeedUpMs2 * Gap)), Seconds);
			continue;
		}
		double WantMs = 0;
		FVector To = Aim(Unit, Network, World, After, Seconds, WantMs);
		if (After)
		{
			// It wants to stop the cab, not to wreck both. As it comes close, it brakes to a speed that only nudges
			const FVector Across = After->Place - Unit.Place;
			const double Gap = FMath::Max(0.0, Across.Size() - (After->SizeM.X + Numbers.Kinds[(int32)Unit.Kind].SizeM.X) / 2 - 1);
			const double Theirs = FVector::DotProduct(After->Velocity, Across.GetSafeNormal());
			const double Bump = Unit.Kind == ECabUnit::Snake ? Numbers.PassMs : Unit.bAttacking ? Numbers.NudgeMs : 1;
			// It brakes earlier behind a cab that stops, or it would push it on
			if (After->bStops && FVector::DotProduct(Unit.Way, Across) > 0) { WantMs = FMath::Clamp(FMath::Max(0.0, Theirs) * 0.7 + FMath::Sqrt(Numbers.SpeedUpMs2 * FMath::Max(0.0, Gap - 2)), 0.0, WantMs); }
			else if (FVector::DotProduct(Unit.Way, Across) > 0) { WantMs = FMath::Clamp(FMath::Max(0.0, Theirs) + Bump + FMath::Sqrt(2 * Numbers.SpeedUpMs2 * Gap), 0.0, WantMs); }
		}
		if (!After || Unit.Duty == ECabDuty::Patrol || Unit.Duty == ECabDuty::Leave)
		{
			constexpr double BehindM = 160; // At full speed it stops in less
			// Whoever is after nobody waits behind a cab, as the traffic does, and most of all in a lane straight up or down
			for (const FCabSuspect& One : Suspects)
			{
				const FCabUnitKind& Its = Numbers.Kinds[(int32)Unit.Kind];
				const FVector Across = One.Place - Unit.Place;
				double Ahead = FVector::DotProduct(Across, Unit.Way), Beside = (Across - Unit.Way * Ahead).Size();
				if (Unit.Path.Places.Num() > 1 && Across.Size() < BehindM)
				{
					// Also on its way, when it points elsewhere because it swings back to the middle of its lane
					double At = 0;
					const double Off = Unit.Path.Nearest(One.Place, At, Unit.AlongM, Unit.AlongM + BehindM);
					if (Off < Beside && At > Unit.AlongM + 1) { Ahead = At - Unit.AlongM; Beside = Off; }
				}
				if (Ahead <= 0 || Beside > (One.SizeM.X + Its.SizeM.X) / 2 + 1) { continue; }
				double Gap = FMath::Max(0.0, Ahead - (One.SizeM.X + Its.SizeM.X) / 2 - 4);
				// A cab that comes towards it, such as down a lane that leads up: out of its way in time, as braking alone does not help
				if (const double Comes = -FVector::DotProduct(One.Velocity, Unit.Way); Comes > 3)
				{
					constexpr double SeesS = 2, AsideM = 14;
					FVector Aside = Unit.Way * FVector::DotProduct(Across, Unit.Way) - Across;
					if (Aside.Size() < 0.5) { Aside = CabLane::Right(FMath::Abs(Unit.Way.Z) > 0.9 ? FVector::ForwardVector : Unit.Way); }
					To = Unit.Place + Unit.Way * 14 + Aside.GetSafeNormal() * AsideM;
					Gap = FMath::Max(0.0, Gap - Comes * SeesS);
					WantMs = FMath::Min(WantMs, 12 + FMath::Sqrt(2 * Numbers.SpeedUpMs2 * Gap)); // It needs some speed to get aside
					continue;
				}
				WantMs = FMath::Min(WantMs, FMath::Max(0.0, FVector::DotProduct(One.Velocity, Unit.Way)) + FMath::Sqrt(2 * Numbers.SpeedUpMs2 * Gap));
			}
		}
		Fly(Unit, World, To, WantMs, Seconds);
		Shine(Unit, After, Seconds);
	}
}
