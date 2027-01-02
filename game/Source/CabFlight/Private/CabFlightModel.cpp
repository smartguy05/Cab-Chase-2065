#include "CabFlightModel.h"

#include "CabSmog.h"
#include "CabContent.h"
#include "CabEdge.h"
#include "CabUnits.h"
#include "Dom/JsonObject.h"

#include <cmath>

namespace
{
	constexpr double KmhPerMs = 3.6;
	constexpr double KmhAt100 = 100;
	constexpr double KmhAt200 = 200;
	// Shown only, so not in tuning.json: how far the cab leans and dips. First draft, not tested
	constexpr double LeanDeg = 25;
	constexpr double DrawEaseS = 0.2;
	constexpr double DriftLean = 1.5;
	constexpr double BrakeDipDeg = 6;
	constexpr double NoseUpDeg = 75;
	constexpr double NoseDownDeg = 85;
	constexpr double NoseLiftDeg = 35; // With a trigger. All of it looked like a rocket, and the tail left the screen
	constexpr double NoseFullMs = 6; // Slower than this it rises and sinks more and more level
	constexpr double SteerEaseS = 0.15;
	constexpr double PerchStopS = 0.3;

	FVector Way(double Degrees)
	{
		const double R = FMath::DegreesToRadians(Degrees);
		return FVector(FMath::Cos(R), FMath::Sin(R), 0);
	}

	double Tidy(double Degrees) { return FMath::UnwindDegrees(Degrees); }
}

double CabFlight::TurnBetween(double A, double B) { return FMath::UnwindDegrees(B - A); }

double CabFlight::SwingCamera(TFunctionRef<double(double)> Free)
{
	const double Usual = Free(0);
	if (Usual > 0.9) { return 0; }
	// Only for much more room, as a wall behind the cab is in the way from everywhere. Of two alike the smaller swing
	double Best = 0, Most = Usual + 0.15;
	for (const double Deg : { -12.0, 12.0, -24.0, 24.0, -36.0, 36.0, -48.0, 48.0 })
	{
		const double Score = Free(Deg) - FMath::Abs(Deg) * 0.003;
		if (Score > Most) { Most = Score + 0.02; Best = Deg; }
	}
	return Best;
}

FVector CabFlight::Crumpled(const FVector& Into, double Deep)
{
	const FVector Share = Into * Into;
	return FVector::OneVector - Share * Deep + (FVector::OneVector - Share) * Deep * 0.25;
}

double CabFlight::Ease(double Now, double Target, double Dt, double Seconds)
{
	return Seconds <= 0 ? Target : Now + (Target - Now) * (1 - FMath::Exp(-Dt / Seconds));
}

bool FCabFlightNumbers::Read(const FCabContent& Content, FStringView CabId, FCabFlightNumbers& Out, FString& OutProblem)
{
	FCabBuilt Built;
	return FCabBuilt::Read(Content, FCabBuild::Stock(FString(CabId)), Built, OutProblem) && Read(Content, Built, Out, OutProblem);
}

bool FCabFlightNumbers::Read(const FCabContent& Content, const FCabBuilt& Built, FCabFlightNumbers& Out, FString& OutProblem)
{
	const FCabCab* Cab = &Built.Cab;
	// The doc's numbers are for the Hackney, so a quicker cab follows its nose sooner than it does
	const FCabCab* Hackney = Content.Cab(TEXT("hackney"));
	if (!Hackney)
	{
		OutProblem = TEXT("cabs.csv has no cab called hackney.");
		return false;
	}
	TArray<FString> Missing;
	auto N = [&Content, &Missing](const FString& Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	auto F = [&N](const TCHAR* Path) { return N(FString(TEXT("flight.")) + Path); };

	FCabFlightNumbers T;
	T.Cab = Cab->Id;
	const double Steps = F(TEXT("steps_per_second"));
	T.StepS = Steps > 0 ? 1 / Steps : 0;
	T.TopMs = (F(TEXT("top_speed_kmh.base")) + F(TEXT("top_speed_kmh.per_speed")) * Cab->Speed) / KmhPerMs;
	T.BoostTopMs = T.TopMs * (1 + F(TEXT("boost.speed_bonus")));
	const double ZeroTo100 = F(TEXT("zero_to_100_s.base")) + F(TEXT("zero_to_100_s.per_acceleration")) * Cab->Acceleration;
	const double BoostReach = F(TEXT("boost.reach_s"));
	const double BoostFade = F(TEXT("boost.fade_s"));
	T.BrakeMs2 = KmhAt200 / KmhPerMs / FMath::Max(0.5, F(TEXT("brake_200_to_0_s")) + F(TEXT("brake_s_per_handling")) * (Cab->Handling - Hackney->Handling));
	T.CoastMs2 = F(TEXT("coast_ms2"));
	T.GlideMs2 = F(TEXT("glide_ms2"));
	T.ReverseMs = F(TEXT("reverse_kmh")) / KmhPerMs;
	T.ReverseAfterS = F(TEXT("reverse_after_s"));
	auto TurnFor = [&F](const FCabCab& One) { return F(TEXT("turn_deg_s.base")) + F(TEXT("turn_deg_s.per_handling")) * One.Handling; };
	T.TurnDegS = TurnFor(*Cab);
	T.TurnShareAtTop = F(TEXT("turn_deg_s.share_at_top_speed"));
	T.TurnFullBelowMs = F(TEXT("turn_deg_s.full_below_kmh")) / KmhPerMs;
	const double Climbs = F(TEXT("climb_ms_per_acceleration")) * (Cab->Acceleration - Hackney->Acceleration);
	T.ClimbMs = F(TEXT("climb_ms")) + Climbs;
	T.BoostClimbMs = F(TEXT("boost_climb_ms")) + Climbs;
	T.DiveMs = F(TEXT("dive_ms"));
	T.ClimbEaseS = F(TEXT("climb_ease_s"));
	T.DropMs = F(TEXT("hard_drop.ms"));
	T.DropReachS = F(TEXT("hard_drop.reach_s"));
	T.DropCatchM = F(TEXT("hard_drop.catch_m"));
	const double HackneyTurn = TurnFor(*Hackney);
	T.FollowDelayS = F(TEXT("follow_delay_s")) * (T.TurnDegS > 0 ? HackneyTurn / T.TurnDegS : 1);
	T.DriftTurn = Built.Changed(TEXT("drift_turn_multiplier"), F(TEXT("drift.turn_multiplier")));
	T.DriftSpeedCost = Built.Changed(TEXT("drift_speed_cost"), F(TEXT("drift.speed_cost")));
	T.DriftPush = F(TEXT("drift.release_push"));
	T.BoostSeconds = FMath::Max(F(TEXT("boost.least_seconds")), Built.Changed(TEXT("boost_seconds"), F(TEXT("boost.seconds"))));
	T.BoostMinSeconds = F(TEXT("boost.min_seconds"));
	T.BoostRefillSeconds = Built.Changed(TEXT("boost_refill_seconds"), F(TEXT("boost.refill_seconds")));
	T.DarkSinkMs = F(TEXT("dark.sink_ms"));
	T.PerchBelowMs = F(TEXT("dark.perch_below_kmh")) / KmhPerMs;
	T.PerchWithinM = F(TEXT("dark.perch_within_m"));
	T.LevelS = F(TEXT("assists.level_s"));
	T.WallGlideDeg = F(TEXT("assists.wall_glide_deg"));
	T.SteadyAfterHitS = F(TEXT("assists.steady_after_hit_s"));
	T.Bounce = F(TEXT("crash.bounce"));
	T.BounceMostMs = F(TEXT("crash.bounce_most_ms"));
	T.CrushS = F(TEXT("crash.crush_s"));
	T.CrushDeep = F(TEXT("crash.crush_deep"));
	T.CrushFullKmh = F(TEXT("crash.crush_full_kmh"));
	T.SpringBackS = F(TEXT("crash.spring_back_s"));
	T.ScrapeLossPerS = F(TEXT("assists.scrape_speed_loss_per_s"));
	T.TuckLookAheadS = F(TEXT("assists.tuck_look_ahead_s"));
	T.TuckRollS = F(TEXT("assists.tuck_roll_s"));
	T.ChuteLeads = F(TEXT("assists.chute_leads"));
	T.TiltDegS = F(TEXT("assists.tilt_deg_s"));
	T.TiltTurn = F(TEXT("assists.tilt_turn"));
	T.DeadShare = FMath::Clamp(Built.Changed(TEXT("dead_zone_effect"), 1), 0.0, 1.0);
	T.DeadPullMs2 = N(TEXT("dead_zones.pull_ms2")) * T.DeadShare;
	T.DeadLift = N(TEXT("dead_zones.lift_multiplier"));
	const TArray<double> LaneTurns = Content.TuningList(TEXT("flight.assists.lane_assist.upgrade_turn"));
	if (LaneTurns.IsValidIndex(Built.LaneTier)) { T.LaneTurn = LaneTurns[Built.LaneTier]; }
	else { Missing.Add(TEXT("flight.assists.lane_assist.upgrade_turn")); }
	T.bLaneBoost = Built.LaneTier >= F(TEXT("assists.lane_assist.boost_from_tier"));
	// The first band of damage does none
	const TArray<TSharedPtr<FJsonValue>>* Bands = nullptr;
	const TSharedPtr<FJsonObject>* First = nullptr;
	const TSharedPtr<FJsonValue> Damage = Content.Value(TEXT("tuning"), TEXT("damage.bands"));
	if (Damage && Damage->TryGetArray(Bands) && !Bands->IsEmpty() && (*Bands)[0]->TryGetObject(First) && (*First)->TryGetNumberField(TEXT("below_kmh"), T.CrashFromKmh)) {}
	else { Missing.Add(TEXT("damage.bands: below_kmh")); }
	T.SizeM = FVector(Cab->LengthM, Cab->WidthM, Cab->HeightM);

	// The layers, from the top down, each with its lift
	for (const FCabItem* Layer : Content.All(TEXT("map/districts/layers")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (Layer->Fields && Layer->Fields->TryGetArrayField(TEXT("floors"), Floors) && Floors->Num() == 2)
		{
			T.LiftFromFloor.Emplace((*Floors)[0]->AsNumber(), F(*(TEXT("lift.") + Layer->Id)));
		}
	}
	T.LiftFromFloor.Sort([](const TPair<double, double>& A, const TPair<double, double>& B) { return A.Key > B.Key; });
	if (T.LiftFromFloor.IsEmpty()) { Missing.Add(TEXT("map/districts.json: layers")); }

	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	// atanh below needs 100 km/h to be under top speed
	if (T.StepS <= 0 || T.TopMs * KmhPerMs <= KmhAt100 || ZeroTo100 <= 0 || BoostReach <= 0 || T.TurnDegS <= 0 || T.DropReachS <= 0 || T.DropCatchM <= 0)
	{
		OutProblem = FString::Printf(TEXT("The flight numbers of %s cannot work together: it needs steps, a top speed over 100 km/h, and times and distances over 0."), *T.Cab);
		return false;
	}
	// The push falls away as the cab nears top speed, so that it reaches 100 km/h in exactly the doc's time
	const double At100 = KmhAt100 / KmhPerMs;
	T.PushMs2 = T.TopMs * std::atanh(At100 / T.TopMs) / ZeroTo100;
	T.BoostPushMs2 = (T.BoostTopMs - T.TopMs) / BoostReach;
	T.BoostFadeMs2 = (T.BoostTopMs - T.TopMs) / FMath::Max(0.1, BoostFade);
	Out = T;
	return true;
}

double FCabFlightNumbers::Lift(double HeightM) const
{
	const double Floor = HeightM / CabUnits::FloorM;
	for (const TPair<double, double>& Layer : LiftFromFloor)
	{
		if (Floor >= Layer.Key) { return Layer.Value; }
	}
	return LiftFromFloor.IsEmpty() ? 1 : LiftFromFloor.Last().Value;
}

double FCabFlightNumbers::TurnRate(double SpeedMs) const
{
	const double Over = FMath::Abs(SpeedMs) - TurnFullBelowMs;
	if (Over <= 0) { return TurnDegS; }
	const double Share = FMath::Clamp(Over / FMath::Max(0.01, TopMs - TurnFullBelowMs), 0.0, 1.0);
	return TurnDegS * FMath::Lerp(1.0, TurnShareAtTop, Share);
}

double FCabFlightNumbers::BankTurn(const FCabFlightState& State, double Steer) const
{
	return Steer * State.TuckSide > 0 ? FMath::Lerp(1.0, TiltTurn, FMath::Clamp(State.Tuck, 0.0, 1.0)) : 1;
}

double FCabFlightNumbers::TurnRate(const FCabFlightState& State, double Steer) const
{
	return TurnRate(State.Speed) * (State.DriftCapMs >= 0 ? DriftTurn : 1) * BankTurn(State, Steer);
}

FVector FCabFlightState::Velocity() const
{
	return Way(Travel) * Speed + FVector(0, 0, Rise);
}

FCabFlightModel::FCabFlightModel(const FCabFlightNumbers& InNumbers) : Tuned(InNumbers), Empty(InNumbers)
{
	State.BoostLeftS = Tuned.BoostSeconds;
}

void FCabFlightModel::SetNumbers(const FCabFlightNumbers& InNumbers)
{
	Empty = InNumbers;
	Carry(Carried);
	State.BoostLeftS = FMath::Min(State.BoostLeftS, Tuned.BoostSeconds);
}

void FCabFlightModel::Carry(const FCabLoad& InLoad)
{
	Carried = InLoad;
	Tuned = Empty;
	Tuned.ClimbMs *= Carried.Climb;
	Tuned.BoostClimbMs *= Carried.Climb;
	// A wider bend at the same speed is a slower turn, and the cab follows its nose later
	Tuned.TurnDegS /= FMath::Max(0.1, Carried.TurnRadius);
	Tuned.FollowDelayS *= Carried.TurnRadius;
}

FVector FCabFlightModel::Step(const FCabFlightInput& In)
{
	const double Dt = Tuned.StepS;
	const double Lift = Tuned.Lift(State.Place.Z);
	bWasDark = In.bDark;
	if (State.bPerched && !In.bDark) { State.bPerched = false; }

	// Boost: it burns while the button is held, and what is left stays in the meter. An empty one needs a new press
	if (In.bBoost && !State.bBoostHeld && !In.bDark && State.BoostLeftS >= Tuned.BoostMinSeconds) { State.bBoosting = true; }
	if (!In.bBoost) { State.bBoosting = false; }
	State.bBoostHeld = In.bBoost;
	if (State.bBoosting)
	{
		State.BoostLeftS -= Dt;
		if (State.BoostLeftS <= 0 || In.bDark) { State.BoostLeftS = FMath::Max(0.0, State.BoostLeftS); State.bBoosting = false; }
	}
	else if (Tuned.BoostRefillSeconds > 0)
	{
		State.BoostLeftS = FMath::Min(Tuned.BoostSeconds, State.BoostLeftS + Tuned.BoostSeconds / (Tuned.BoostRefillSeconds * FMath::Max(0.1, In.BoostRefillTimes)) * Dt);
	}

	State.Clogged = CabSmog::Clog(State.Clogged, In.bSmog, Dt);
	Speeds(In, Dt);
	Turn(In, Dt, Lift);
	Height(In, Dt, Lift);
	Looks(In, Dt);
	State.SteadyS = FMath::Max(0.0, State.SteadyS - Dt);
	if (State.CrushS > 0)
	{
		// Pressed against what it hit, however hard the player still pushes
		State.CrushS -= Dt;
		State.Crush = FMath::Max(State.Crush, State.CrushMost * FMath::Clamp(1 - State.CrushS / FMath::Max(Tuned.CrushS, Dt), 0.0, 1.0));
		FVector V = State.Velocity() - State.CrushMoving;
		V += FMath::Max(0.0, -FVector::DotProduct(V, State.CrushOut)) * State.CrushOut;
		if (State.CrushS <= 0) { V += State.ReboundMs * State.CrushOut; }
		Go(V + State.CrushMoving);
	}
	else { State.Crush = CabFlight::Ease(State.Crush, 0, Dt, Tuned.SpringBackS); }
	State.Drawn = State.CrushS > 0 ? FVector::ZeroVector : State.Drawn + (In.Draw - State.Drawn) * FMath::Min(1.0, Dt / DrawEaseS);
	return (State.Velocity() + State.Drawn) * Dt;
}

void FCabFlightModel::Speeds(const FCabFlightInput& In, double Dt)
{
	double& V = State.Speed;
	const double Before = V;
	const double Thin = 1 - CabSmog::Numbers().Loses * State.Clogged;
	const double Top = Tuned.TopMs * Thin, BoostTop = Tuned.BoostTopMs * Thin, PushMs2 = Tuned.PushMs2 * Thin, BoostPushMs2 = Tuned.BoostPushMs2 * Thin;
	if (State.bPerched)
	{
		V = CabFlight::Ease(V, 0, Dt, PerchStopS);
		return;
	}

	// Drifting costs speed while it lasts, and gives some back when let go
	const bool bDrift = In.bDrift && !In.bDark && V > 1;
	if (bDrift && State.DriftCapMs < 0)
	{
		State.DriftEntryMs = V;
		State.DriftCapMs = V * (1 - Tuned.DriftSpeedCost);
	}
	else if (!bDrift && State.DriftCapMs >= 0)
	{
		State.DriftCapMs = -1;
		if (!In.bDark && V > 0) { V = FMath::Min(V + State.DriftEntryMs * Tuned.DriftPush, FMath::Max(V, Top)); }
	}

	const double Push = In.bDark ? 0 : (State.bBoosting ? 1 : In.Accelerate);
	const double Brake = In.bDark ? 0 : In.Brake;
	if (Brake > 0 && V <= 0.01 && V >= -0.01) { State.StandstillS += Dt; }
	else if (Brake <= 0) { State.StandstillS = 0; }

	if (Brake > 0 && V > 0.01)
	{
		V = FMath::Max(0.0, V - Brake * Tuned.BrakeMs2 * Dt);
	}
	else if (Brake > 0 && State.StandstillS >= Tuned.ReverseAfterS)
	{
		// Holding the brake at a standstill backs out of a dead end
		V = FMath::Max(-Tuned.ReverseMs, V - Brake * PushMs2 * Dt);
	}
	else if (Push > 0 && V < 0)
	{
		V = FMath::Min(0.0, V + Push * Tuned.BrakeMs2 * Dt);
	}
	else if (Push > 0 && Brake <= 0)
	{
		const double Cap = State.bBoosting ? BoostTop : Top;
		if (V < Cap)
		{
			const double Share = FMath::Min(V, Top) / Top;
			double A = Push * PushMs2 * (1 - Share * Share);
			if (State.bBoosting) { A = FMath::Max(A, BoostPushMs2); }
			V = FMath::Min(Cap, V + A * Dt);
		}
		else
		{
			// A boost is over when it is over. Coasting down from it took ten seconds, longer than the next one needs
			V = FMath::Max(Cap, V - FMath::Max(Tuned.CoastMs2, Tuned.BoostFadeMs2) * Dt);
		}
	}
	else if (Brake <= 0)
	{
		// Coasting, and gliding while dark
		const double Slows = In.bDark || (In.bRolls && !In.bStraightUp && V <= Top) ? Tuned.GlideMs2 : In.bStraightUp ? Tuned.BrakeMs2 : V > Top ? FMath::Max(Tuned.CoastMs2, Tuned.BoostFadeMs2) : Tuned.CoastMs2;
		V = V > 0 ? FMath::Max(0.0, V - Slows * Dt) : FMath::Min(0.0, V + Slows * Dt);
	}
	if (State.DriftCapMs >= 0 && V > State.DriftCapMs) { V = FMath::Max(State.DriftCapMs, V - Tuned.BrakeMs2 * 0.5 * Dt); }
	if (In.MostTurnMs > 0 && V > In.MostTurnMs) { V = FMath::Max(In.MostTurnMs, FMath::Min(V, Before - Tuned.BrakeMs2 * Dt)); }
	if (In.MostForwardMs > 0 && !In.bDark && V > In.MostForwardMs) { V = FMath::Max(In.MostForwardMs, FMath::Min(V, Before - Tuned.BrakeMs2 * Dt)); }
}

void FCabFlightModel::Turn(const FCabFlightInput& In, double Dt, double Lift)
{
	if (State.bPerched) { return; }
	const double Rate = Tuned.TurnRate(State, In.Steer) * In.LaneTurn;
	const double Moving = FMath::Clamp(FMath::Abs(State.Speed) / 20, 0.0, 1.0);
	State.Nose = Tidy(State.Nose - (In.Steer * Rate + In.PullDegS * Moving) * Dt);
	// The nose moves first and the cab follows. Weak lift corrects a slide more slowly, and a heavy hit is
	// steadied within a second whatever the lift
	double Follow = Tuned.FollowDelayS / FMath::Max(0.05, Lift) / Tuned.BankTurn(State, In.Steer) / In.LaneTurn;
	if (State.SteadyS > 0) { Follow = FMath::Min(Follow, Tuned.SteadyAfterHitS / 3); }
	State.Travel = Tidy(State.Travel + CabFlight::TurnBetween(State.Travel, State.Nose) * (1 - FMath::Exp(-Dt / FMath::Max(0.001, Follow))));
}

void FCabFlightModel::Height(const FCabFlightInput& In, double Dt, double Lift)
{
	double& R = State.Rise;
	State.bOffGrid = In.Grid < 1 && !State.bPerched;
	if (State.bOffGrid)
	{
		// The cab still drives, so it can turn back. What holds it up fades, whatever it has on board
		const CabEdge::FNumbers& Edge = CabEdge::Numbers();
		State.bDropping = State.bCatching = false;
		const double Want = In.bDark || In.bHardDrop ? -Tuned.DropMs : In.Climb >= 0 ? In.Climb * Tuned.ClimbMs * Lift * In.Grid : In.Climb * Tuned.DiveMs;
		R = FMath::Max(-Edge.DropMs, FMath::Lerp(R, CabFlight::Ease(R, Want, Dt, Tuned.ClimbEaseS), In.Grid) - Edge.PullMs2 * (1 - In.Grid) * Dt);
		return;
	}
	if (In.bHardDrop && !In.bDark)
	{
		// Lift cuts out
		State.bDropping = true;
		State.bCatching = false;
		R = FMath::Max(-Tuned.DropMs, R - Tuned.DropMs / Tuned.DropReachS * Dt);
		return;
	}
	if (State.bDropping)
	{
		State.bDropping = false;
		State.bCatching = R < -0.1;
		// As long as from full speed, however short the drop was. By the distance alone a tap on the button took the climb away for a minute
		CatchMs2 = -R * Tuned.DropMs / (2 * Tuned.DropCatchM);
	}

	if (State.ThrownS > 0)
	{
		State.ThrownS -= Dt;
		return;
	}
	double Target = 0;
	if (In.bDark) { Target = -Tuned.DarkSinkMs; }
	else if (In.Climb >= 0) { Target = In.Climb * (State.bBoosting ? Tuned.BoostClimbMs : Tuned.ClimbMs) * Lift; }
	else { Target = In.Climb * Tuned.DiveMs; }

	if (State.bCatching)
	{
		R += CatchMs2 * Dt;
		if (R >= FMath::Min(Target, 0.0)) { State.bCatching = false; }
		return;
	}
	if (State.bPerched) { Target = FMath::Min(Target, 0.0); }
	if (In.LiftMs2 > 0)
	{
		// Gently off, but quick enough to stop behind somebody
		const double Most = (FMath::Abs(In.LiftMs) > FMath::Abs(R) ? 1 : 3) * In.LiftMs2 * Dt;
		R += FMath::Clamp(In.LiftMs - R, -Most, Most);
		return;
	}
	if (In.bDead && !State.bPerched)
	{
		// It falls, and hardly anything holds it. Diving still works, and climbing a little
		State.bFalling = true;
		const double Holds = Target < R && In.Climb < 0 ? 1 : 1 - Tuned.DeadShare;
		R = FMath::Max(-Tuned.DropMs, FMath::Lerp(R, CabFlight::Ease(R, Target, Dt, Tuned.ClimbEaseS), Holds) - Tuned.DeadPullMs2 * (1 - FMath::Max(0.0, In.Climb) * Tuned.DeadLift) * Dt);
		return;
	}
	State.bFalling = false; // Lift is back, and catches it within a few metres
	R = CabFlight::Ease(R, Target, Dt, Tuned.ClimbEaseS);
}

void FCabFlightModel::Looks(const FCabFlightInput& In, double Dt)
{
	// The cab leans into a turn, and levels itself once the stick is let go
	const double Moving = FMath::Clamp(FMath::Abs(State.Speed) / 20, 0.0, 1.0);
	const double Lean = In.Steer * LeanDeg * Moving * (State.DriftCapMs >= 0 ? DriftLean : 1);
	const bool bLetGo = FMath::Abs(In.Steer) < 0.05;
	State.Roll = CabFlight::Ease(State.Roll, Lean, Dt, bLetGo ? Tuned.LevelS / 3 : SteerEaseS);
	const double Dip = (In.Brake > 0 && State.Speed > 1) ? BrakeDipDeg * In.Brake : 0;
	// The nose points where the cab is going. Straight up or down it stays level, like a lift, but a dive is nose first
	const bool bDives = State.bDropping || (In.MostForwardMs > 0 && State.Rise < 0);
	double Nose = bDives ? FMath::RadiansToDegrees(FMath::Atan2(State.Rise, FMath::Max(0.0, State.Speed))) : 0;
	if (!bDives && State.Speed > 0) { Nose = FMath::RadiansToDegrees(FMath::Atan2(State.Rise, State.Speed)) * FMath::Min(1.0, State.Speed / NoseFullMs); }
	if (In.bLift && !bDives) { Nose = FMath::Clamp(Nose, -NoseLiftDeg, NoseLiftDeg); }
	if (State.bPerched) { Nose = 0; }
	if (bWantsNose) { State.Pitch = CabFlight::Ease(State.Pitch, -90, Dt, Tuned.TuckRollS / 3); }
	else { State.Pitch = CabFlight::Ease(State.Pitch, FMath::Clamp(Nose - Dip, -NoseDownDeg, NoseUpDeg), Dt, bLetGo ? Tuned.LevelS / 3 : SteerEaseS); }
	const bool bTilts = FMath::Abs(In.Tilt) > 0.5;
	if (bTilts || (FMath::Abs(In.Bank) > 0.02 && !bWantsTuck))
	{
		// The player tilts it. The longer they hold, the further it goes. Over to the other side it passes level first, if there is room
		const double Side = (bTilts ? In.Tilt : In.Bank) < 0 ? -1 : 1;
		if (State.Tuck < 0.01) { State.TuckSide = Side; }
		const double Target = State.TuckSide == Side || bWantsTuck ? (bTilts ? 1 : FMath::Min(1.0, FMath::Abs(In.Bank))) : 0;
		const double Most = Tuned.TiltDegS / 90 * Dt;
		State.Tuck += FMath::Clamp(Target - State.Tuck, -Most, Most);
		return;
	}
	if (bWantsTuck && State.Tuck < 0.01) { State.TuckSide = State.Roll < 0 ? -1 : 1; }
	State.Tuck = CabFlight::Ease(State.Tuck, bWantsTuck ? 1.0 : 0.0, Dt, Tuned.TuckRollS / 3);
}

FCabFlightHit FCabFlightModel::Hit(const FVector& Normal, const FVector& Moving, double Share)
{
	FCabFlightHit Out;
	Out.Normal = Normal.GetSafeNormal();
	FVector V = State.Velocity() - Moving;
	const double Into = -FVector::DotProduct(V, Out.Normal);
	const double All = V.Size();
	if (Into <= 0 || All <= 0) { return Out; }
	Out.IntoKmh = Into * KmhPerMs;

	// Both go on together, as fast as their weights leave them
	const FVector Together = Moving - Out.Normal * Into * FMath::Clamp(Share, 0.0, 1.0);
	// Only the part of the speed going into the surface counts, so a glancing hit slides along with a scrape
	const double AngleDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Into / All, 0.0, 1.0)));
	if (AngleDeg < Tuned.WallGlideDeg || Out.IntoKmh < Tuned.CrashFromKmh)
	{
		V += Into * Out.Normal;
		V *= FMath::Max(0.0, 1 - Tuned.ScrapeLossPerS * Tuned.StepS);
	}
	else
	{
		// It crumples first, which takes the speed. The little that is left throws it off afterwards, in Step
		V += Into * Out.Normal;
		State.CrushS = FMath::Max(Tuned.CrushS, Tuned.StepS);
		State.CrushOut = Out.Normal;
		State.CrushMoving = Together;
		State.ReboundMs = FMath::Min(Tuned.Bounce * Into, Tuned.BounceMostMs) * FMath::Max(0.0, 1 - 2 * Share);
		State.CrushMost = Tuned.CrushDeep * FMath::Clamp(Out.IntoKmh / FMath::Max(1.0, Tuned.CrushFullKmh), 0.0, 1.0);
		Out.bCrash = true;
		State.SteadyS = Tuned.SteadyAfterHitS;
		State.DriftCapMs = -1;
	}

	Go(V + Together);
	if (Out.Normal.Z > 0.7) { State.bCatching = false; }
	return Out;
}

void FCabFlightModel::Go(const FVector& V)
{
	State.Rise = V.Z;
	State.ThrownS = 0;
	const FVector Flat(V.X, V.Y, 0);
	const double FlatSpeed = Flat.Size();
	if (FlatSpeed < 0.01)
	{
		State.Speed = 0;
		return;
	}
	const double Going = FMath::RadiansToDegrees(FMath::Atan2(Flat.Y, Flat.X));
	// Thrown backwards is reversing along the nose, so the cab does not spin round to face the way it bounced
	const bool bForwards = FMath::Abs(CabFlight::TurnBetween(State.Nose, Going)) <= 90;
	State.Travel = Tidy(bForwards ? Going : Going + 180);
	State.Speed = bForwards ? FlatSpeed : -FlatSpeed;
}

void FCabFlightModel::LedgeBelow(double DistanceM)
{
	if (bWasDark && FMath::Abs(State.Speed) < Tuned.PerchBelowMs && DistanceM <= Tuned.PerchWithinM) { State.bPerched = true; }
}

void FCabFlightModel::WantTuck(bool bTuck) { bWantsTuck = bTuck; }

void FCabFlightModel::Run(const FCabFlightInput& Input, double Seconds)
{
	const int32 Count = FMath::RoundToInt(Seconds / Tuned.StepS);
	for (int32 i = 0; i < Count; ++i)
	{
		Moved(State.Place + Step(Input));
	}
}

int32 FCabFlightModel::StepsFor(double FrameS, double StepS, double& Carry)
{
	constexpr double LongestFrameS = 0.25;
	if (StepS <= 0 || !(FrameS > 0)) { return 0; }
	Carry += FMath::Min(FrameS, LongestFrameS);
	const int32 Count = FMath::FloorToInt32(Carry / StepS + 1e-9);
	Carry = FMath::Max(0.0, Carry - Count * StepS);
	return Count;
}
