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
	Last = Next = FCabLaneWay();
	HeldS = PushedS = 0;
}

bool FCabLaneAssist::StepPointed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabPointer& Pointer, bool bMouseStill, FCabFlightInput& Input)
{
	// Left and up from the nose
	FVector2D Off(CabFlight::TurnBetween(Cab.Nose, Pointer.Heading), Pointer.Pitch);
	const double Most = FMath::Max(1.0, Numbers.MouseLeaveDeg);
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

FCabLaneWay FCabLaneAssist::NextLine(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Steer) const
{
	const FCabRouteLine& Now = Network.Lines()[Line];
	const int32 Point = bForwards ? Now.To : Now.From;
	FCabLaneWay Best;
	double BestScore = UE_DOUBLE_BIG_NUMBER;
	for (const int32 One : Network.Points()[Point].Lines)
	{
		const FCabRouteLine& Onto = Network.Lines()[One];
		const bool bAlong = Onto.From == Point;
		if (One == Line || !Onto.bOfficial || !Network.IsOpen(One) || (Onto.bOneWay && !bAlong)) { continue; }
		FVector Way;
		Onto.Path.At(bAlong ? 0 : Onto.Path.LengthM(), &Way);
		if (!bAlong) { Way = -Way; }
		const double Angle = CabFlight::TurnBetween(Cab.Travel, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
		// Straight on, unless the GPS or the player wants another way. A push to the right is a smaller heading
		double Score = FMath::Abs(Angle + Steer * 90);
		if (Network.IsHard({ Line, bForwards }, { One, bAlong })) { Score += 360; } // Only if there is nothing else
		if (Route && FMath::Abs(Steer) < 0.2)
		{
			for (int32 i = 1; i < Route->Legs.Num(); ++i)
			{
				if (Route->Legs[i].Line == One && Route->Legs[i - 1].Line == Line && Route->Legs[i].bForwards == bAlong) { Score = -1; }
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

void FCabLaneAssist::Step(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabFlightInput& Input)
{
	const double Dt = Flight.StepS;
	WaitS = FMath::Max(0.0, WaitS - Dt);
	if (Setting == ECabAssist::Off || Input.bBoost || Cab.bBoosting || Input.bDrift || Input.bDark || Input.bHardDrop)
	{
		LetGo();
		return;
	}
	const double Push = FMath::Max(FMath::Abs(Input.Steer), FMath::Abs(Input.Climb));
	auto WayAt = [&](int32 One, double Along) { FVector Way; Network.Lines()[One].Path.At(Along, &Way); return Way; };

	if (Line == INDEX_NONE)
	{
		if (WaitS > 0 || Push > Numbers.LeaveStick || Cab.Speed < 5) { return; }
		const FCabLaneSpot Spot = Network.NearestOfficial(Cab.Place, Numbers.JoinWithinM);
		if (!Spot.IsSet()) { return; }
		const FVector Way = WayAt(Spot.Line, Spot.AlongM);
		const double Angle = CabFlight::TurnBetween(Cab.Travel, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
		const bool bWith = FMath::Abs(Angle) <= Numbers.JoinWithinDeg, bAgainst = FMath::Abs(Angle) >= 180 - Numbers.JoinWithinDeg;
		if (!bWith && (!bAgainst || Network.Lines()[Spot.Line].bOneWay)) { return; }
		// On the wrong side of a two-way lane the cab would be pulled across the traffic
		const FVector Mine = bWith ? Way : -Way;
		FVector Middle = Network.Lines()[Spot.Line].Path.At(Spot.AlongM);
		const double Side = FVector::DotProduct(Cab.Place - Middle, CabLane::Right(Mine));
		if (!Network.Lines()[Spot.Line].bOneWay && Side < -1) { return; }
		if (Setting == ECabAssist::Light && (FMath::Abs(Side - CabLane::AsideM(Network.Lines()[Spot.Line])) > 1.5 || FMath::Abs(Cab.Place.Z - Middle.Z - Network.Lines()[Spot.Line].RiseM(bWith, Spot.AlongM)) > 1.5)) { return; }
		Line = Spot.Line;
		bForwards = bWith;
		Last = Next = FCabLaneWay();
		HeldS = PushedS = 0;
	}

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
	if (Left < Look + Network.RampTuning().RadiusM * 2 && !(Ramp.IsSet() && Left < Ramp.CutM)) { Next = NextLine(Network, Cab, Route, FMath::Clamp(Input.Steer + Shift.X, -1.0, 1.0)); }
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
		Next = FCabLaneWay();
		Along = Trip().AlongOf(Network, Cab.Place);
	}
	FVector Way;
	FVector Aim = Trip().At(Network, Along + Look, Way);

	Aim += (CabLane::Right(Way) * Shift.X + FVector::UpVector * Shift.Y) * Numbers.MouseShiftM;

	HeldS += Dt;
	const double Hold = Numbers.EaseInS > 0 ? FMath::Clamp(HeldS / Numbers.EaseInS, 0.0, 1.0) : 1;
	const FVector To = Aim - Cab.Place;
	// A light push shifts the cab aside. Letting go brings it back
	const double Turn = CabFlight::TurnBetween(Cab.Nose, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
	if (FMath::Abs(Input.Steer) < 0.05)
	{
		// Enough to close the turn within the look ahead, without overshooting
		const double Rate = FMath::Max(1.0, Flight.TurnRate(Cab.Speed));
		Input.Steer = FMath::Clamp(-Turn * 3 / Rate, -1.0, 1.0) * Hold;
	}
	if (FMath::Abs(Input.Climb) < 0.05 && !Input.bStraightUp)
	{
		const double Seconds = FMath::Max(0.5, To.Size() / FMath::Max(5.0, Cab.Speed));
		const double Rise = To.Z / Seconds;
		Input.Climb = FMath::Clamp(Rise / (Rise > 0 ? Flight.ClimbMs * Flight.Lift(Cab.Place.Z) : Flight.DiveMs), -1.0, 1.0) * Hold;
	}
}
