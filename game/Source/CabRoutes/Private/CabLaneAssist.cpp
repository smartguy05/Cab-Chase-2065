#include "CabLaneAssist.h"

#include "CabContent.h"

double CabLane::AsideM(const FCabRouteLine& Line) { return Line.bOneWay ? 0 : Line.WidthM / 4; }

FVector CabLane::Spot(const FCabRouteLine& Line, bool bForwards, double AlongM, FVector* OutWay)
{
	const double On = bForwards ? AlongM : Line.Path.LengthM() - AlongM;
	FVector Way;
	FVector Place = Line.Path.At(On, &Way);
	if (!bForwards) { Way = -Way; }
	Place += Right(Way) * AsideM(Line);
	if (Line.HasRise())
	{
		const double Rise = Line.RiseM(bForwards, On);
		Place.Z += Rise;
		Way = (Way + FVector(0, 0, Line.RiseM(bForwards, On + (bForwards ? 1 : -1)) - Rise)).GetSafeNormal();
	}
	if (OutWay) { *OutWay = Way; }
	return Place;
}

FVector CabLane::Right(const FVector& Way) { return FVector(Way.Y, -Way.X, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector(0, -1, 0)); }

bool FCabLaneAssistNumbers::Read(const FCabContent& Content, FCabLaneAssistNumbers& Out, FString& OutProblem)
{
	FCabLaneAssistNumbers T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const FString Path = FString(TEXT("flight.assists.lane_assist.")) + Name;
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	T.JoinWithinM = G(TEXT("join_within_m"));
	T.JoinWithinDeg = G(TEXT("join_within_deg"));
	T.EaseInS = G(TEXT("ease_in_s"));
	T.LeaveStick = G(TEXT("leave_stick"));
	T.LeaveHoldS = G(TEXT("leave_hold_s"));
	T.RejoinAfterS = G(TEXT("rejoin_after_s"));
	T.MouseLeaveDeg = G(TEXT("mouse_leave_deg"));
	T.MouseReturnS = G(TEXT("mouse_return_s"));
	T.MouseShiftM = G(TEXT("mouse_shift_m"));
	T.TurnAheadS = G(TEXT("turn_ahead_s"));
	T.BankMost = G(TEXT("bank_most"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

void FCabLaneAssist::LetGo()
{
	if (Line != INDEX_NONE) { WaitS = Numbers.RejoinAfterS; }
	Line = INDEX_NONE;
	Last = Next = Chosen = FCabLaneWay();
	HeldS = PushedS = AnsweredSide = 0;
}

bool FCabLaneAssist::StepPointed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabPointer& Pointer, bool bMouseStill, FCabFlightInput& Input)
{
	// Left and up from the nose
	FVector2D Off(CabFlight::TurnBetween(Cab.Nose, Pointer.Heading), Pointer.Pitch);
	const double Most = FMath::Max(1.0, Numbers.MouseLeaveDeg);
	// A swing towards an exit takes it. The pointer waits near the nose meanwhile, or it would leave the lane after the turn
	if (IsHolding() && FMath::Abs(Off.X) > Most && FMath::Abs(Off.Y) < Most && Answers(Network, Cab, Route, Off.X > 0 ? -1 : 1)) { Off.X = FMath::Clamp(Off.X, -Most * 0.9, Most * 0.9); Off.Y *= 0.4; }
	if (FMath::Abs(Off.X) < Most * 0.3 && !Pointer.bSteersByKey) { AnsweredSide = 0; }
	if (Off.Size() > Most) { LetGo(); }
	else if (IsHolding())
	{
		if (bMouseStill) { Off *= FMath::Exp(-Flight.StepS / FMath::Max(0.01, Numbers.MouseReturnS)); }
		Pointer.Heading = FMath::UnwindDegrees(Cab.Nose + Off.X);
		Pointer.Pitch = Off.Y;
		// A key that is held still pushes, like a stick
		if (!Pointer.bSteersByKey) { Input.Steer = 0; }
		if (!Pointer.bClimbsByKey) { Input.Climb = 0; }
		Shift = FVector2D(-Off.X, Off.Y) / Most;
	}
	if (Off.Size() <= Most) { Step(Network, Cab, Flight, Route, Input); }
	else { WaitS = FMath::Max(0.0, WaitS - Flight.StepS); }
	Shift = FVector2D::ZeroVector;
	return IsHolding();
}

FCabLaneWay FCabLaneAssist::NextLine(const FCabRouteNetwork& Network, const FCabRoute* Route, double Side) const
{
	constexpr double LeastDeg = 20; // Less than this is straight on
	const FCabRouteLine& Now = Network.Lines()[Line];
	const int32 Point = bForwards ? Now.To : Now.From;
	auto Turned = [](const FVector& Way) { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); };
	FVector Mine;
	Now.Path.At(bForwards ? Now.Path.LengthM() : 0, &Mine);
	const double Heading = Turned(bForwards ? Mine : -Mine);
	FCabLaneWay Best;
	double BestScore = UE_DOUBLE_BIG_NUMBER;
	for (const int32 One : Network.Points()[Point].Lines)
	{
		const FCabRouteLine& Onto = Network.Lines()[One];
		const bool bAlong = Onto.From == Point;
		if (One == Line || !Onto.bOfficial || !Network.IsOpen(One) || (Onto.bOneWay && !bAlong)) { continue; }
		FVector Way;
		Onto.Path.At(bAlong ? 0 : Onto.Path.LengthM(), &Way);
		const double Angle = CabFlight::TurnBetween(Heading, Turned(bAlong ? Way : -Way)); // To the right is below 0
		if (Side != 0 && (-Angle * Side < LeastDeg || !Network.Ramp({ Line, bForwards }, { One, bAlong }).IsSet())) { continue; }
		double Score = FMath::Abs(Angle + Side * 90);
		if (Network.IsHard({ Line, bForwards }, { One, bAlong })) { Score += 360; } // Only if there is nothing else
		if (Route)
		{
			// The GPS goes before straight on, and of two exits to the same side, before the other
			for (int32 i = 1; i < Route->Legs.Num(); ++i)
			{
				if (Route->Legs[i].Line == One && Route->Legs[i - 1].Line == Line && Route->Legs[i - 1].bForwards == bForwards && Route->Legs[i].bForwards == bAlong) { Score = -1; }
			}
		}
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = { One, bAlong };
		}
	}
	return Best;
}

bool FCabLaneAssist::Answers(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side)
{
	if (AnsweredSide == Side) { return true; } // Still the same push
	const FCabLaneTrip Trip{ Last, { Line, bForwards }, Next };
	const double Along = Trip.AlongOf(Network, Cab.Place), Left = Network.Lines()[Line].Path.LengthM() - Along;
	auto Turns = [Side](const FCabRamp& Ramp) { return Ramp.IsSet() && FVector::DotProduct(Ramp.Side, CabLane::Right(Ramp.In)) * Side > 0; };
	const FCabRamp& Ahead = Network.Ramp(Trip.Now, Next);
	const FCabRamp& Behind = Network.Ramp(Last, Trip.Now);
	// An exit to that side, while it can still be reached. Of two, the one of the GPS
	const FCabLaneWay Exit = NextLine(Network, Route, Side);
	const double Cut = Exit.IsSet() ? Network.Ramp(Trip.Now, Exit).CutM : 0;
	// From as far away for a tight curve as for a wide one, because the player does not know which it is
	if (Exit.IsSet() && Left > Cut - 5 && Left < FMath::Max(Cut, Network.RampTuning().GentleM) + FMath::Max(8.0, Cab.Speed) * Numbers.TurnAheadS)
	{
		Chosen = Exit;
		AnsweredSide = Side;
		return true;
	}
	// Already in a bend: a push the same way goes with it, and against it is leaving
	if (Ahead.IsSet() && Left < Ahead.CutM)
	{
		if (Turns(Ahead)) { AnsweredSide = Side; }
		return Turns(Ahead);
	}
	if (Behind.IsSet() && Along < Behind.CutM && Turns(Behind))
	{
		AnsweredSide = Side;
		return true;
	}
	return false;
}

void FCabLaneAssist::Join(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route)
{
	auto Holds = [&](const FCabLaneWay& From, const FCabLaneWay& Now, const FCabLaneWay& Onto)
	{
		Last = From;
		Line = Now.Line;
		bForwards = Now.bForwards;
		Next = Chosen = Onto;
		HeldS = PushedS = AnsweredSide = 0;
	};
	auto TryLane = [&](const FCabLaneSpot& Spot)
	{
		if (!Spot.IsSet()) { return false; }
		const FCabRouteLine& Its = Network.Lines()[Spot.Line];
		FVector Way;
		const FVector Middle = Its.Path.At(Spot.AlongM, &Way);
		const double Angle = CabFlight::TurnBetween(Cab.Travel, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
		const bool bWith = FMath::Abs(Angle) <= Numbers.JoinWithinDeg, bAgainst = FMath::Abs(Angle) >= 180 - Numbers.JoinWithinDeg;
		if (!bWith && (!bAgainst || Its.bOneWay)) { return false; }
		// On the wrong side of a two-way lane the cab would be pulled across the traffic
		const double Side = FVector::DotProduct(Cab.Place - Middle, CabLane::Right(bWith ? Way : -Way));
		if (!Its.bOneWay && Side < -1) { return false; }
		if (Setting == ECabAssist::Light && (FMath::Abs(Side - CabLane::AsideM(Its)) > 1.5 || FMath::Abs(Cab.Place.Z - Middle.Z - Its.RiseM(bWith, Spot.AlongM)) > 1.5)) { return false; }
		Holds({}, { Spot.Line, bWith }, {});
		return true;
	};
	// A lane of the GPS first, then one of its bends, and then any other
	if (Route)
	{
		TSet<int32> Wanted;
		for (const FCabRouteLeg& Leg : Route->Legs) { Wanted.Add(Leg.Line); }
		if (TryLane(Network.Nearest(Cab.Place, [&](int32 One) { return Wanted.Contains(One) && Network.Lines()[One].bOfficial; }, Numbers.JoinWithinM))) { return; }
	}
	auto OnRoute = [Route](const FCabLaneWay& From, const FCabLaneWay& Onto)
	{
		for (int32 i = 1; Route && i < Route->Legs.Num(); ++i)
		{
			if (Route->Legs[i - 1].Line == From.Line && Route->Legs[i - 1].bForwards == From.bForwards && Route->Legs[i].Line == Onto.Line && Route->Legs[i].bForwards == Onto.bForwards) { return true; }
		}
		return false;
	};
	FCabLaneWay From, Onto;
	double Share = 0;
	const double Away = Network.NearestRampAlong(Cab.Place, Setting == ECabAssist::Light ? 1.5 : Numbers.JoinWithinM, Cab.Travel, Numbers.JoinWithinDeg, OnRoute, From, Onto, Share);
	const FCabLaneSpot Spot = Network.NearestOfficial(Cab.Place, Numbers.JoinWithinM);
	if (From.IsSet() && (OnRoute(From, Onto) || Away < Spot.AwayM))
	{
		if (Share < 0.5) { Holds({}, From, Onto); }
		else { Holds(From, Onto, {}); }
		return;
	}
	TryLane(Spot);
}

void FCabLaneAssist::Bend(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, double Along, FCabFlightInput& Input) const
{
	constexpr double Spare = 0.75; // It never needs all of what the cab can do
	const FCabLaneWay Now{ Line, bForwards };
	const FCabRamp& Ahead = Network.Ramp(Now, Next);
	const FCabRamp& Behind = Network.Ramp(Last, Now);
	const double ToBend = Network.Lines()[Line].Path.LengthM() - Along - Ahead.CutM;
	const bool bBehind = Behind.IsSet() && Along < Behind.CutM;
	const FCabRamp& Ramp = bBehind ? Behind : Ahead;
	if (!Ramp.IsSet()) { return; }
	const double Metres = bBehind ? 0 : FMath::Max(0.0, ToBend);
	const double Banked = FMath::Lerp(1.0, Flight.TiltTurn, Numbers.BankMost);
	auto Needs = [&](double Ms) { return FMath::RadiansToDegrees(Ms / Ramp.RadiusM) / Spare; }; // Degrees a second
	double Dares = Flight.BoostTopMs;
	while (Dares > 8 && Needs(Dares) > Flight.TurnRate(Dares) * Banked) { Dares -= 1; }
	Input.MostTurnMs = FMath::Sqrt(Dares * Dares + Flight.BrakeMs2 * Metres); // Half of what the brakes can do
	if (Metres < Cab.Speed * 0.4)
	{
		const double Times = Needs(Cab.Speed) / FMath::Max(1.0, Flight.TurnRate(Cab.Speed));
		const double Much = FMath::Clamp((Times - 0.5) / FMath::Max(0.01, Flight.TiltTurn - 0.5), 0.0, Numbers.BankMost);
		Input.Bank = Much * FMath::Sign(FVector::DotProduct(Ramp.Side, CabLane::Right(Ramp.In)));
	}
}

void FCabLaneAssist::Step(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabFlightInput& Input)
{
	const double Dt = Flight.StepS;
	WaitS = FMath::Max(0.0, WaitS - Dt);
	if (Setting == ECabAssist::Off || Input.bBoost || Cab.bBoosting || Input.bDrift || Input.bDark || Input.bHardDrop)
	{
		LetGo();
		return;
	}
	double Push = FMath::Max(FMath::Abs(Input.Steer), FMath::Abs(Input.Climb));
	if (Line == INDEX_NONE)
	{
		if (WaitS > 0 || Push > Numbers.LeaveStick || Cab.Speed < 5) { return; }
		Join(Network, Cab, Route);
		if (Line == INDEX_NONE) { return; }
	}

	// Near a junction, a push to one side is a turn and not leaving. It lasts until the stick is let go
	if (FMath::Abs(Input.Steer) > Numbers.LeaveStick)
	{
		if (Answers(Network, Cab, Route, Input.Steer < 0 ? -1 : 1))
		{
			Input.Steer = 0;
			Push = FMath::Abs(Input.Climb);
		}
	}
	else if (Shift.IsZero()) { AnsweredSide = 0; }

	if (Push > Numbers.LeaveStick)
	{
		PushedS += Dt;
		if (PushedS >= Numbers.LeaveHoldS)
		{
			LetGo();
			return;
		}
	}
	else { PushedS = 0; }

	if (!Network.IsOpen(Line))
	{
		LetGo();
		return;
	}
	auto Trip = [&] { return FCabLaneTrip{ Last, { Line, bForwards }, Next }; };
	double Along = Trip().AlongOf(Network, Cab.Place), Left = Network.Lines()[Line].Path.LengthM() - Along;
	// Looks further ahead when fast, so bends start in time
	const double Look = FMath::Max(12.0, Cab.Speed * 0.9);
	const FCabRamp& Ramp = Network.Ramp({ Line, bForwards }, Next);
	// Once on a ramp it stays there. Before that, the player may still want another one
	const bool bOther = Chosen.IsSet() && (Chosen.Line != Next.Line || Chosen.bForwards != Next.bForwards) && Left > Network.Ramp({ Line, bForwards }, Chosen).CutM - 8;
	if (Left < Look + Network.RampTuning().RadiusM * 2 && (bOther || !(Ramp.IsSet() && Left < Ramp.CutM))) { Next = Chosen.IsSet() && Network.IsOpen(Chosen.Line) ? Chosen : NextLine(Network, Route); }
	if (Left < (Network.Ramp({ Line, bForwards }, Next).IsSet() ? 0.5 : 3.0))
	{
		if (!Next.IsSet())
		{
			LetGo();
			return;
		}
		Last = { Line, bForwards };
		Line = Next.Line;
		bForwards = Next.bForwards;
		Next = Chosen = FCabLaneWay();
		Along = Trip().AlongOf(Network, Cab.Place);
	}
	Bend(Network, Cab, Flight, Along, Input);
	// Less far in a bend, or it would cut off the inside. This far, it turns just as fast as the bend does
	const double InBend = FMath::Max(12.0, Cab.Speed * 0.8);
	const FCabRamp& Out = Network.Ramp({ Line, bForwards }, Next);
	const FCabRamp& Back = Network.Ramp(Last, { Line, bForwards });
	const double ToBend = Network.Lines()[Line].Path.LengthM() - Along - Out.CutM;
	double Sees = Look, InIt = 0;
	if (Back.IsSet() && Along < Back.CutM) { Sees = InBend; InIt = 1; }
	else if (Out.IsSet() && ToBend < Look) { InIt = 1 - FMath::Clamp(ToBend / Look, 0.0, 1.0); Sees = FMath::Lerp(Look, InBend, InIt); }
	FVector Way;
	FVector Aim = Trip().At(Network, Along + Sees, Way);

	Aim += (CabLane::Right(Way) * Shift.X + FVector::UpVector * Shift.Y) * Numbers.MouseShiftM;

	HeldS += Dt;
	const double Hold = Numbers.EaseInS > 0 ? FMath::Clamp(HeldS / Numbers.EaseInS, 0.0, 1.0) : 1;
	const FVector To = Aim - Cab.Place;
	// A light push shifts the cab aside. Letting go brings it back
	// In a bend the cab slides behind its nose, so it aims with the way that it really goes
	const double From = Cab.Nose + CabFlight::TurnBetween(Cab.Nose, Cab.Travel) * InIt;
	const double Turn = CabFlight::TurnBetween(From, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
	if (FMath::Abs(Input.Steer) < 0.05)
	{
		// Enough to close the turn within the look ahead, without overshooting
		const double Rate = FMath::Max(1.0, Flight.TurnRate(Cab, -Turn));
		Input.Steer = FMath::Clamp(-Turn * 3 / Rate, -1.0, 1.0) * Hold;
	}
	if (FMath::Abs(Input.Climb) < 0.05 && !Input.bStraightUp)
	{
		const double Seconds = FMath::Max(0.5, To.Size() / FMath::Max(5.0, Cab.Speed));
		const double Rise = To.Z / Seconds;
		Input.Climb = FMath::Clamp(Rise / (Rise > 0 ? Flight.ClimbMs * Flight.Lift(Cab.Place.Z) : Flight.DiveMs), -1.0, 1.0) * Hold;
	}
}
