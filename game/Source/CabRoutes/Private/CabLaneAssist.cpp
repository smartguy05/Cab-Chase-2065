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
	T.JoinBackDeg = G(TEXT("join_back_deg"));
	T.ReturnDeg = G(TEXT("return_deg"));
	T.ReturnS = G(TEXT("return_s"));
	T.EaseInS = G(TEXT("ease_in_s"));
	T.LeaveStick = G(TEXT("leave_stick"));
	T.LeaveHoldS = G(TEXT("leave_hold_s"));
	T.ChangeStick = G(TEXT("change_stick"));
	T.ChangeMouseDeg = G(TEXT("change_mouse_deg"));
	T.ChangeHoldS = G(TEXT("change_hold_s"));
	T.RejoinAfterS = G(TEXT("rejoin_after_s"));
	T.MouseLeaveDeg = G(TEXT("mouse_leave_deg"));
	T.MouseReturnS = G(TEXT("mouse_return_s"));
	T.MouseShiftM = G(TEXT("mouse_shift_m"));
	T.TurnAheadS = G(TEXT("turn_ahead_s"));
	T.BankMost = G(TEXT("bank_most"));
	T.ColumnEnterMs = G(TEXT("column_enter_kmh")) / 3.6;
	T.ColumnWithinM = G(TEXT("column_within_m"));
	T.ColumnCatchMs = G(TEXT("column_catch_kmh")) / 3.6;
	T.ColumnCatchM = G(TEXT("column_catch_m"));
	T.ColumnMs2 = G(TEXT("column_ms2"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

DEFINE_LOG_CATEGORY_STATIC(LogCabLiftRide, Log, All); // Verbose tells of every step

namespace
{
	// 1 for a column that goes up, and -1 for one that goes down
	double UpOf(const FCabRouteLine& Line) { return Line.Path.Places.Last().Z > Line.Path.Places[0].Z ? 1 : -1; }
}

int32 FCabLaneAssist::ColumnHere(const FCabRouteNetwork& Network, const FCabFlightState& Cab) const
{
	if (FMath::Abs(Cab.Speed) > Numbers.ColumnCatchMs) { return INDEX_NONE; }
	constexpr double EndM = 10; // At its very end there is nowhere left to go
	const FCabLaneSpot Spot = Network.Nearest(Cab.Place, [&](int32 One) { return Network.Lines()[One].IsColumn() && Network.IsOpen(One); }, Numbers.ColumnCatchM * 1.5);
	if (!Spot.IsSet()) { return INDEX_NONE; }
	const FCabRouteLine& Its = Network.Lines()[Spot.Line];
	// Its foot counts too, where the way in bends upright, because that is where people wait for it
	const FVector Middle = Its.Path.At((Its.ColumnFromM + Its.ColumnToM) / 2);
	const bool bInside = FVector::Dist2D(Cab.Place, Middle) <= Numbers.ColumnCatchM && Spot.AlongM >= Its.ColumnFromM - Its.ColumnTurnM * UE_DOUBLE_HALF_PI && Spot.AlongM < Its.ColumnToM - EndM;
	return bInside ? Spot.Line : INDEX_NONE;
}

void FCabLaneAssist::LetGo()
{
	if (Line != INDEX_NONE) { WaitS = Numbers.RejoinAfterS; }
	Line = INDEX_NONE;
	Last = Next = Chosen = FCabLaneWay();
	HeldS = PushedS = AnsweredSide = ChangedSide = 0;
	bRides = bLooks = bTurnsIn = false;
}

bool FCabLaneAssist::StepPointed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabPointer& Pointer, bool bMouseStill, FCabFlightInput& Input)
{
	// Left and up from the nose
	FVector2D Off(CabFlight::TurnBetween(Cab.Nose, Pointer.Heading), Pointer.Pitch);
	const double Most = FMath::Max(1.0, Numbers.MouseLeaveDeg);
	Pointer.bLooks = false;
	if (bRides && !Pointer.bSteersByKey)
	{
		// Looking around in a lift is not leaving it. The cab turns to the way out by itself, and before the end the view goes back behind it
		constexpr double TurnBackM = 100;
		bLooks = (bLooks || !bMouseStill) && RideLeftM > TurnBackM;
		if (bLooks) { Pointer.bLooks = true; }
		else
		{
			Off *= FMath::Exp(-Flight.StepS / FMath::Max(0.01, Numbers.MouseReturnS));
			Pointer.Heading = FMath::UnwindDegrees(Cab.Nose + Off.X);
			Pointer.Pitch = Off.Y;
		}
		Input.Steer = 0;
		if (!Pointer.bClimbsByKey) { Input.Climb = 0; }
		Input.MostForwardMs = 0;
		Step(Network, Cab, Flight, Route, Input);
		return IsHolding();
	}
	bLooks = false;
	// A swing towards an exit takes it. The pointer waits near the nose meanwhile, or it would leave the lane after the turn
	if (IsHolding() && FMath::Abs(Off.X) > Most && FMath::Abs(Off.Y) < Most && Answers(Network, Cab, Route, Off.X > 0 ? -1 : 1)) { Off.X = FMath::Clamp(Off.X, -Most * 0.9, Most * 0.9); Off.Y *= 0.4; }
	// Towards the lane beside, it changes to that. The pointer stays near the nose meanwhile
	else if (IsHolding() && FMath::Abs(Off.X) > Numbers.ChangeMouseDeg && FMath::Abs(Off.Y) < Most && Changes(Network, Cab, Route, Off.X > 0 ? -1 : 1)) { Off.X = FMath::Clamp(Off.X, -Most * 0.6, Most * 0.6); }
	if (FMath::Abs(Off.X) < Most * 0.3 && !Pointer.bSteersByKey) { AnsweredSide = ChangedSide = 0; }
	// Wherever they look as they come to a column, it takes them. Only pointing steeply the other way is flying past it
	constexpr double AgainstDeg = 40;
	const int32 Column = WaitS > 0 ? INDEX_NONE : ColumnHere(Network, Cab);
	const bool bInto = Column != INDEX_NONE && Off.Y * UpOf(Network.Lines()[Column]) > -AgainstDeg;
	if (bInto)
	{
		if (Line != Column) { LetGo(); WaitS = 0; }
		if (!Pointer.bSteersByKey) { Input.Steer = 0; }
		if (!Pointer.bClimbsByKey) { Input.Climb = 0; }
		Step(Network, Cab, Flight, Route, Input);
		if (IsHolding()) { return true; }
	}
	else if (Off.Size() > Most) { LetGo(); }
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
	if (Off.Size() <= Most && !bInto) { Step(Network, Cab, Flight, Route, Input); }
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
		if (One == Line || !Onto.IsRoad() || !Network.IsOpen(One) || (Onto.bOneWay && !bAlong)) { continue; }
		FVector Way;
		Onto.Path.At(bAlong ? 0 : Onto.Path.LengthM(), &Way);
		const double Angle = CabFlight::TurnBetween(Heading, Turned(bAlong ? Way : -Way)); // To the right is below 0
		if (Side != 0 && (-Angle * Side < LeastDeg || !Network.Ramp({ Line, bForwards }, { One, bAlong }).IsSet())) { continue; }
		double Score = FMath::Abs(Angle + Side * 90);
		if (Side == 0 && Onto.IsColumn()) { Score += 180; } // Nobody is taken to another level without asking for it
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

double FCabLaneAssist::HeldAside(const FCabRouteNetwork& Network, double AlongM) const
{
	constexpr double BlendM = 20; // Where the road changes into one with fewer lanes
	const FCabRouteLine& Its = Network.Lines()[Line];
	const double Here = Its.RowAside(Row);
	return Next.IsSet() ? FMath::Lerp(Here, Network.Lines()[Next.Line].RowAside(Row), FMath::Clamp((AlongM - Its.Path.LengthM()) / BlendM + 0.5, 0.0, 1.0)) : Here;
}

FCabLaneWay FCabLaneAssist::ExitAhead(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side) const
{
	const FCabLaneTrip Trip{ Last, { Line, bForwards }, Next };
	const double Left = Network.Lines()[Line].Path.LengthM() - Trip.AlongOf(Network, Cab.Place);
	// Of two, the one of the GPS
	const FCabLaneWay Exit = NextLine(Network, Route, Side);
	const double Cut = Exit.IsSet() ? Network.Ramp(Trip.Now, Exit).CutM : 0;
	// From as far away for a tight curve as for a wide one, because the player does not know which it is
	return Exit.IsSet() && Left > Cut - 5 && Left < FMath::Max(Cut, Network.RampTuning().GentleM) + FMath::Max(8.0, Cab.Speed) * Numbers.TurnAheadS ? Exit : FCabLaneWay();
}

bool FCabLaneAssist::Answers(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side)
{
	if (AnsweredSide == Side) { return true; } // Still the same push
	const FCabLaneTrip Trip{ Last, { Line, bForwards }, Next };
	const double Along = Trip.AlongOf(Network, Cab.Place), Left = Network.Lines()[Line].Path.LengthM() - Along;
	auto Turns = [Side](const FCabRamp& Ramp) { return Ramp.IsSet() && FVector::DotProduct(Ramp.Side, CabLane::Right(Ramp.In)) * Side > 0; };
	const FCabRamp& Ahead = Network.Ramp(Trip.Now, Next);
	const FCabRamp& Behind = Network.Ramp(Last, Trip.Now);
	const FCabLaneWay Exit = ExitAhead(Network, Cab, Route, Side);
	if (Exit.IsSet())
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

bool FCabLaneAssist::Changes(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side)
{
	if (ChangedSide == Side) { return ChangedS < Numbers.ChangeHoldS; }
	const int32 Onto = Row + (Side > 0 ? 1 : -1);
	if (Onto < 0 || Onto >= Network.Lines()[Line].Rows || ExitAhead(Network, Cab, Route, Side).IsSet()) { return false; }
	Row = Onto;
	ChangedSide = Side;
	ChangedS = 0;
	return true;
}

void FCabLaneAssist::Join(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route)
{
	constexpr int32 MostTried = 8; // More lanes than this are never in reach of one place
	auto OnRoute = [Route](const FCabLaneWay& From, const FCabLaneWay& Onto)
	{
		for (int32 i = 1; Route && i < Route->Legs.Num(); ++i)
		{
			if (Route->Legs[i - 1].Line == From.Line && Route->Legs[i - 1].bForwards == From.bForwards && Route->Legs[i].Line == Onto.Line && Route->Legs[i].bForwards == Onto.bForwards) { return true; }
		}
		return false;
	};
	// The lane beside the inner one, if the cab is nearer to that
	auto RowOf = [&](const FCabLaneWay& One)
	{
		const FCabRouteLine& Its = Network.Lines()[One.Line];
		if (Its.Rows < 2) { return 0.0; }
		FVector Way;
		const FVector Inner = CabLane::Spot(Its, One.bForwards, FCabLaneTrip{ {}, One, {} }.AlongOf(Network, Cab.Place), &Way);
		return FVector::DotProduct(Cab.Place - Inner, CabLane::Right(Way)) > Its.RowM / 2 ? Its.RowM : 0.0;
	};
	FCabLaneTrip Best;
	FCabLaneWay Bending; // Set if it is joined halfway through a bend, which it then finishes
	double BestScore = UE_DOUBLE_BIG_NUMBER;
	const double Look = FMath::Max(12.0, Cab.Speed * 0.9);
	auto Turned = [](const FVector& Way) { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); };
	// Which way leads where the cab is going? The nearest one may bend off, and would throw the cab one way and then the other
	auto Try = [&](FCabLaneTrip Trip, double AwayM, bool bWanted)
	{
		const FCabLaneWay Given = Trip.Next;
		if (!Trip.Next.IsSet())
		{
			Line = Trip.Now.Line;
			bForwards = Trip.Now.bForwards;
			Trip.Next = NextLine(Network, Route);
			Line = INDEX_NONE;
		}
		const double Along = Trip.AlongOf(Network, Cab.Place);
		FVector Near, Far;
		FVector To = Trip.At(Network, Along + Look, Near) - Cab.Place;
		To += CabLane::Right(Near) * RowOf(Trip.Now);
		Trip.At(Network, Along + Look * 2, Far);
		const double First = CabFlight::TurnBetween(Cab.Travel, Turned(To)), Then = Far.Size2D() > 0.3 ? CabFlight::TurnBetween(Turned(To), Turned(Far)) : 0;
		const double Back = FMath::Abs(First) + FMath::Abs(Then) - FMath::Abs(First + Then); // Turned one way, and then back
		if (FMath::Abs(First) > Numbers.JoinWithinDeg || Back > Numbers.JoinBackDeg) { return; }
		// The GPS goes before a better fit
		const double Score = FMath::Abs(First) + Back + Numbers.JoinWithinDeg * AwayM / Numbers.JoinWithinM - (bWanted ? 1000 : 0);
		if (Score >= BestScore) { return; }
		BestScore = Score;
		Best = Trip;
		Bending = Given;
	};

	TArray<int32, TInlineAllocator<MostTried>> Tried;
	while (Tried.Num() < MostTried)
	{
		const FCabLaneSpot Spot = Network.Nearest(Cab.Place, [&](int32 One) { return Network.Lines()[One].IsRoad() && Network.IsOpen(One) && !Tried.Contains(One); }, Numbers.JoinWithinM + 8);
		if (!Spot.IsSet()) { break; }
		Tried.Add(Spot.Line);
		const FCabRouteLine& Its = Network.Lines()[Spot.Line];
		FVector Way;
		const FVector Middle = Its.Path.At(Spot.AlongM, &Way);
		if (Way.Size2D() < 0.7) { continue; } // A column is entered from below or above
		const double Angle = CabFlight::TurnBetween(Cab.Travel, Turned(Way));
		const bool bWith = FMath::Abs(Angle) <= Numbers.JoinWithinDeg, bAgainst = FMath::Abs(Angle) >= 180 - Numbers.JoinWithinDeg;
		if (!bWith && (!bAgainst || Its.bOneWay)) { continue; }
		// On the wrong side of a two-way lane the cab would be pulled across the traffic
		const double Side = FVector::DotProduct(Cab.Place - Middle, CabLane::Right(bWith ? Way : -Way));
		if (!Its.bOneWay && Side < -1) { continue; }
		const double Over = RowOf({ Spot.Line, bWith }), Off = Side - CabLane::AsideM(Its) - Over;
		if (Spot.AwayM > Numbers.JoinWithinM && (Over == 0 || FMath::Abs(Off) > Numbers.JoinWithinM)) { continue; }
		if (Setting == ECabAssist::Light && (FMath::Abs(Off) > 1.5 || FMath::Abs(Cab.Place.Z - Middle.Z - Its.RiseM(bWith, Spot.AlongM)) > 1.5)) { continue; }
		const bool bWanted = Route && Route->Legs.ContainsByPredicate([&](const FCabRouteLeg& Leg) { return Leg.Line == Spot.Line && Leg.bForwards == bWith; });
		Try({ {}, { Spot.Line, bWith }, {} }, Over > 0 ? FMath::Min(Spot.AwayM, FMath::Abs(Off)) : Spot.AwayM, bWanted);
	}
	FCabLaneWay From, Onto;
	double Share = 0;
	const double Away = Network.NearestRampAlong(Cab.Place, Setting == ECabAssist::Light ? 1.5 : Numbers.JoinWithinM, Cab.Travel, Numbers.JoinWithinDeg, OnRoute, From, Onto, Share);
	if (From.IsSet() && (!Network.Lines()[Onto.Line].IsColumn() || OnRoute(From, Onto))) { Try(Share < 0.5 ? FCabLaneTrip{ {}, From, Onto } : FCabLaneTrip{ From, Onto, {} }, Away, OnRoute(From, Onto)); }
	if (!Best.Now.IsSet()) { return; } // Straight on, until one fits
	Last = Best.Last;
	ChangedSide = 0;
	Row = RowOf(Best.Now) > 0 ? 1 : 0;
	Line = Best.Now.Line;
	bForwards = Best.Now.bForwards;
	Next = Best.Next;
	Chosen = Bending;
	HeldS = PushedS = AnsweredSide = 0;
}

namespace
{
	// A bend never needs all of what the cab can do
	constexpr double Spare = 0.75;
	// The sign asks for less, because a player who steers does not bank by themselves
	constexpr double SignSpare = 0.45;
}

double FCabLaneAssist::Dares(const FCabFlightNumbers& Flight, double DegPerM, double Share) const
{
	const double Banked = FMath::Lerp(1.0, Flight.TiltTurn, Numbers.BankMost);
	double Ms = Flight.BoostTopMs;
	while (Ms > 8 && Ms * DegPerM / Share > Flight.TurnRate(Ms) * Banked * Flight.LaneTurn) { Ms -= 1; }
	return Ms;
}

bool FCabLaneAssist::SafeSpeed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, double& OutNowMs, double& OutSignMs, bool& bOutCurve) const
{
	constexpr double EveryM = 4, FurthestM = 400;
	constexpr int32 Window = 3; // Turning is measured over so many pieces, because the ways are made of straight bits
	FCabLaneAssist Mine = *this;
	if (!Mine.IsHolding())
	{
		Mine.Setting = ECabAssist::Full;
		Mine.Join(Network, Cab, Route);
		if (!Mine.IsHolding()) { return false; }
	}
	if (!Mine.Next.IsSet()) { Mine.Next = Mine.NextLine(Network, Route); }
	const double Limit = Network.Lines()[Mine.Line].SpeedMs;
	OutNowMs = OutSignMs = Limit > 0 ? Limit : Flight.BoostTopMs;
	bOutCurve = false;
	if (bRides) // In a column only its own speed counts
	{
		OutNowMs = OutSignMs = Network.Lines()[Mine.Line].ColumnMs;
		return true;
	}

	const double Reach = FMath::Min(FurthestM, Cab.Speed * Cab.Speed / FMath::Max(1.0, Flight.BrakeMs2) + 20);
	double Along = Mine.Trip().AlongOf(Network, Cab.Place), Flown = 0;
	TArray<TPair<double, double>, TInlineAllocator<128>> Past; // How far, and which way it pointed there
	FVector Was = FVector::ZeroVector;
	for (int32 i = 0; Flown < Reach && i < FurthestM / EveryM; ++i, Along += EveryM)
	{
		const double Length = Network.Lines()[Mine.Line].Path.LengthM();
		if (Along >= Length)
		{
			if (!Mine.Next.IsSet()) { break; }
			Along -= Length;
			Mine.Last = { Mine.Line, Mine.bForwards };
			Mine.Line = Mine.Next.Line;
			Mine.bForwards = Mine.Next.bForwards;
			Mine.Next = Mine.NextLine(Network, Route);
		}
		FVector Way;
		const FVector Place = Mine.Trip().At(Network, Along, Way);
		if (i > 0) { Flown += FVector::Dist(Place, Was); }
		Was = Place;
		const FCabRouteLine& On = Network.Lines()[Mine.Line];
		if (On.IsColumn() && Along > On.ColumnFromM - On.ColumnTurnM && Along < On.ColumnToM + On.ColumnTurnM)
		{
			// Into a column slowly. In it, how fast the cab goes forward does not matter
			const double Now = FMath::Sqrt(FMath::Square(Numbers.ColumnEnterMs) + Flight.BrakeMs2 * Flown);
			if (Now < OutNowMs)
			{
				OutNowMs = Now;
				OutSignMs = Numbers.ColumnEnterMs;
				bOutCurve = true;
			}
			break;
		}
		Past.Add({ Flown, Way.Size2D() > 0.2 || Past.IsEmpty() ? FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)) : Past.Last().Value });
		if (i < Window) { continue; }
		const TPair<double, double>& From = Past[i - Window];
		const double Bend = Dares(Flight, FMath::Abs(CabFlight::TurnBetween(From.Value, Past[i].Value)) / FMath::Max(1.0, Flown - From.Key), SignSpare);
		// The brakes at half are enough to be down to it in time
		const double Now = FMath::Sqrt(Bend * Bend + Flight.BrakeMs2 * From.Key);
		if (Now < OutNowMs)
		{
			OutNowMs = Now;
			OutSignMs = Bend;
			bOutCurve = true;
		}
	}
	return true;
}

void FCabLaneAssist::Bend(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, double Along, FCabFlightInput& Input) const
{
	const FCabLaneWay Now{ Line, bForwards };
	const FCabRamp& Ahead = Network.Ramp(Now, Next);
	const FCabRamp& Behind = Network.Ramp(Last, Now);
	const double ToBend = Network.Lines()[Line].Path.LengthM() - Along - Ahead.CutM;
	const bool bBehind = Behind.IsSet() && Along < Behind.CutM;
	const FCabRamp& Ramp = bBehind ? Behind : Ahead;
	if (!Ramp.IsSet()) { return; }
	const double Metres = bBehind ? 0 : FMath::Max(0.0, ToBend);
	auto Needs = [&](double Ms) { return FMath::RadiansToDegrees(Ms / Ramp.RadiusM) / Spare; }; // Degrees a second
	const double Most = Dares(Flight, FMath::RadiansToDegrees(1 / Ramp.RadiusM), Spare);
	Input.MostTurnMs = FMath::Sqrt(Most * Most + Flight.BrakeMs2 * Metres); // Half of what the brakes can do
	if (Metres < Cab.Speed * 0.4)
	{
		const double Times = Needs(Cab.Speed) / FMath::Max(1.0, Flight.TurnRate(Cab.Speed) * Flight.LaneTurn);
		const double Much = FMath::Clamp((Times - 0.5) / FMath::Max(0.01, Flight.TiltTurn - 0.5), 0.0, Numbers.BankMost);
		Input.Bank = Much * FMath::Sign(FVector::DotProduct(Ramp.Side, CabLane::Right(Ramp.In)));
	}
}

double FCabLaneAssist::Behind(const FVector& To, const FVector& Velocity, const FVector& Way, double UntilM, double Ms)
{
	constexpr double BesideM = 8, KeepM = 11, CloseInS = 2.5, SlowestMs = 3; // Between the middles of two vehicles
	const double Ahead = FVector::DotProduct(To, Way), Its = FVector::DotProduct(Velocity, Way);
	const FVector Beside = To - Way * Ahead;
	if (Ahead <= 0 || Ahead > UntilM || Beside.Size() > BesideM) { return UE_DOUBLE_BIG_NUMBER; }
	// Gone by the time that the cab is there
	const double Until = FMath::Clamp((Ahead - KeepM) / FMath::Max(SlowestMs, Ms - Its), 0.0, CloseInS);
	if ((Beside + (Velocity - Way * Its) * Until).Size() > BesideM) { return UE_DOUBLE_BIG_NUMBER; }
	return FMath::Max(0.0, Its) + (Ahead - KeepM) / CloseInS;
}

bool FCabLaneAssist::Ride(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, double Along, FCabFlightInput& Input)
{
	const FCabRouteLine& On = Network.Lines()[Line];
	const bool bWas = bRides;
	bRides = false;
	if (!On.IsColumn()) { return false; }
	const double Corner = On.ColumnTurnM * UE_DOUBLE_HALF_PI;
	const FVector Middle = On.Path.At((On.ColumnFromM + On.ColumnToM) / 2), To = Network.Points()[On.To].Place;
	const double Up = To.Z > Middle.Z ? 1 : -1, Left = (To.Z + On.Rises[0][1] - Cab.Place.Z) * Up;
	const FVector Off((Middle - Cab.Place).X, (Middle - Cab.Place).Y, 0);
	constexpr double ThereM = 2, SlowestMs = 3, NearM = 40;
	double Free = UE_DOUBLE_BIG_NUMBER;
	if (MostBehind && Along > On.ColumnFromM - Corner - NearM && Along < On.ColumnToM + Corner + NearM)
	{
		FVector Way;
		On.Path.At(Along, &Way);
		// What flies past below the exit is not in the lift
		constexpr double FurthestM = 200, PastM = 12;
		const bool bUpright = Along > On.ColumnFromM && Along < On.ColumnToM;
		Free = FMath::Max(0.1, MostBehind(Cab.Place, Way, bUpright ? FMath::Min(FurthestM, Left + PastM) : FurthestM, bUpright ? FMath::Abs(Cab.Rise) : Cab.Speed));
		Input.MostTurnMs = Input.MostTurnMs > 0 ? FMath::Min(Input.MostTurnMs, Free) : Free;
	}
	// Near its ends it takes the cab in and out, so that nobody stops there in the way of the others
	auto Keep = [&](double Ms) { if (Input.Brake < 0.05 && Cab.Speed < FMath::Min(Ms, Free)) { Input.Accelerate = FMath::Max(Input.Accelerate, 0.5); } };
	if (Along > On.ColumnToM && Along < On.ColumnToM + Corner + NearM) { Keep(Numbers.ColumnEnterMs); }
	if (Along < On.ColumnFromM)
	{
		// As fast as it may enter, and then only just as far as the middle
		const double Before = FMath::Sqrt(FMath::Square(Numbers.ColumnEnterMs) + Flight.BrakeMs2 * FMath::Max(0.0, On.ColumnFromM - Corner - Along));
		const double Near = FMath::Sqrt(FMath::Square(SlowestMs) + Flight.BrakeMs2 * FMath::Max(0.0, Off.Size() - Numbers.ColumnWithinM));
		const double Most = FMath::Min(Before, Near);
		Input.MostTurnMs = Input.MostTurnMs > 0 ? FMath::Min(Input.MostTurnMs, Most) : Most;
		Keep(FMath::Min(Numbers.ColumnEnterMs, Most) * 0.9);
	}
	const bool bInside = Along > On.ColumnFromM - Corner - (bWas ? 2 : 0) && Along < On.ColumnToM + Corner;
	// The road out may be lower than where it lets go, and it must not take the cab again for that
	constexpr double AgainM = 25;
	if (!bInside || Left < (bWas ? ThereM : AgainM) || Off.Size() > (bWas ? Numbers.ColumnCatchM + 6 : Numbers.ColumnWithinM)) { return false; } // Once it is carried, anywhere inside will do
	bRides = true;
	RideLeftM = Left;
	// Faster than any cab goes up or down by itself, which is why people use it, and gently at the end
	double Ms = FMath::Min3(On.ColumnMs, FMath::Sqrt(4 + 2 * Numbers.ColumnMs2 * FMath::Max(0.0, Left - ThereM)), Free);
	// Not faster again when somebody ahead has turned out, only to brake for the exit a moment later
	constexpr double SoonS = 3, CalmMs = 15;
	const double Has = FMath::Abs(Cab.Rise);
	if (Ms > Has && Left < FMath::Max(Has, CalmMs) * SoonS) { Ms = FMath::Min(Ms, FMath::Max(Has, CalmMs)); }
	UE_LOG(LogCabLiftRide, Verbose, TEXT("%s left %.1f free %.1f wants %.1f has %.1f off %.1f"), *On.Id, Left, FMath::Min(Free, 999.0), Ms, FMath::Abs(Cab.Rise), Off.Size());
	Input.LiftMs = Up * (1 - Input.Brake) * Ms;
	Input.LiftMs2 = Numbers.ColumnMs2;
	Input.Climb = 0;
	Input.Accelerate = Input.Brake = 0;
	Input.bLift = true;
	Input.MostTurnMs = 0.1;
	Input.Draw += (Off * 1.5).GetClampedToMaxSize(6);
	if (FMath::Abs(Input.Steer) < 0.05)
	{
		constexpr double Gain = 3;
		FVector Out;
		On.Path.At(On.Path.LengthM(), &Out);
		const double Turn = CabFlight::TurnBetween(Cab.Nose, FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X)));
		Input.Steer = FMath::Clamp(-Turn * Gain / FMath::Max(1.0, Flight.TurnRate(Cab, -Turn)), -0.6, 0.6);
	}
	return true;
}

void FCabLaneAssist::Step(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabFlightInput& Input)
{
	const double Dt = Flight.StepS;
	WaitS = FMath::Max(0.0, WaitS - Dt);
	// Nothing flies so far in one step, so the cab was put somewhere else. It may join the lane there at once
	constexpr double JumpM = 20;
	if (FVector::Dist(Cab.Place, WasAt) > JumpM)
	{
		LetGo();
		WaitS = 0;
	}
	WasAt = Cab.Place;
	if (Setting == ECabAssist::Off || (!Flight.bLaneBoost && !bRides && (Input.bBoost || Cab.bBoosting)) || Input.bDrift || Input.bDark || Input.bHardDrop)
	{
		LetGo();
		return;
	}
	// Up is also what a column does, so pushing that way is no leaving
	auto Goes = [&] { return bRides && Input.Climb * (Network.Lines()[Line].Path.Places.Last().Z - Network.Lines()[Line].Path.Places[0].Z) > 0; };
	if (FMath::Abs(Input.Steer) <= Numbers.LeaveStick) { bTurnsIn = false; }
	auto Steers = [&] { return bLooks || bTurnsIn ? 0 : FMath::Abs(Input.Steer); }; // Turning to look is not steering
	double Push = FMath::Max(Steers(), Goes() ? 0 : FMath::Abs(Input.Climb));
	if (Line == INDEX_NONE)
	{
		if (WaitS > 0) { return; }
		// Inside a column it is carried, whichever way it came in and even at a standstill, unless it pushes the other way
		const int32 Column = ColumnHere(Network, Cab);
		if (Column != INDEX_NONE && Input.Climb * UpOf(Network.Lines()[Column]) > -Numbers.LeaveStick)
		{
			Last = Next = Chosen = FCabLaneWay();
			Line = Column;
			bForwards = bRides = true;
			RideLeftM = UE_DOUBLE_BIG_NUMBER; // Ride measures it
			HeldS = PushedS = AnsweredSide = 0;
			bTurnsIn = FMath::Abs(Input.Steer) > Numbers.LeaveStick;
			Push = Goes() ? 0 : FMath::Abs(Input.Climb);
		}
		else
		{
			if (Push > Numbers.LeaveStick || Cab.Speed < 5) { return; }
			Join(Network, Cab, Route);
			if (Line == INDEX_NONE) { return; }
		}
	}

	// Near a junction, a push to one side is a turn and not leaving. It lasts until the stick is let go
	if (Steers() > Numbers.LeaveStick)
	{
		if (Answers(Network, Cab, Route, Input.Steer < 0 ? -1 : 1))
		{
			Input.Steer = 0;
			Push = Goes() ? 0 : FMath::Abs(Input.Climb);
		}
	}
	else if (Shift.IsZero()) { AnsweredSide = 0; }
	ChangedS += Dt;
	if (Steers() > Numbers.ChangeStick)
	{
		if (Changes(Network, Cab, Route, Input.Steer < 0 ? -1 : 1))
		{
			Input.Steer = 0;
			Push = Goes() ? 0 : FMath::Abs(Input.Climb);
		}
	}
	else if (Shift.IsZero()) { ChangedSide = 0; }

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
	double Along = Trip().AlongOf(Network, Cab.Place), Left = Network.Lines()[Line].Path.LengthM() - Along;
	// Looks further ahead when fast, so bends start in time
	const double Look = FMath::Max(12.0, Cab.Speed * 0.9);
	const FCabRamp& Ramp = Network.Ramp({ Line, bForwards }, Next);
	// Once on a ramp it stays there. Before that, the player may still want another one
	const bool bOther = Chosen.IsSet() && (Chosen.Line != Next.Line || Chosen.bForwards != Next.bForwards) && Left > Network.Ramp({ Line, bForwards }, Chosen).CutM - 8;
	// Soon enough to be slow for it. Half of what the brakes can do, as in Bend
	const double Slowing = Cab.Speed * Cab.Speed / FMath::Max(1.0, Flight.BrakeMs2);
	if (Left < FMath::Max(Look, Slowing) + Network.RampTuning().RadiusM * 2 && (bOther || !(Ramp.IsSet() && Left < Ramp.CutM))) { Next = Chosen.IsSet() && Network.IsOpen(Chosen.Line) ? Chosen : NextLine(Network, Route); }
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
	Input.LaneTurn = Flight.LaneTurn;
	Bend(Network, Cab, Flight, Along, Input);
	if (Ride(Network, Cab, Flight, Along, Input)) { return; }
	// The nose goes where the lane points in a moment, because the cab needs that long to turn and then to follow its nose.
	// Aiming at a place on the lane instead would turn too far in every bend, and then back
	constexpr double Gain = 3; // Degrees a second for each degree
	FVector Way, Ahead;
	const FVector Now = Trip().At(Network, Along, Way);
	Trip().At(Network, Along + Cab.Speed * (Flight.FollowDelayS / Flight.LaneTurn + 1 / Gain), Ahead);
	if (Ahead.Size2D() < 0.3) { Ahead = Way.Size2D() > 0.3 ? Way : FVector(FMath::Cos(FMath::DegreesToRadians(Cab.Nose)), FMath::Sin(FMath::DegreesToRadians(Cab.Nose)), 0); } // Upright, in a column
	const FVector Aim = Trip().At(Network, Along + Look, Way) + FVector::UpVector * Shift.Y * Numbers.MouseShiftM;
	Trip().At(Network, Along, Way);
	// Back to the middle at a shallow angle, or it would swing across the lane
	const double Aside = FVector::DotProduct(Now - Cab.Place, CabLane::Right(Way)) + Shift.X * Numbers.MouseShiftM + Network.Lines()[Line].RowAside(Row); // To the right is above 0
	const double Back = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Aside, FMath::Max(8.0, Cab.Speed * Numbers.ReturnS))), -Numbers.ReturnDeg, Numbers.ReturnDeg);

	HeldS += Dt;
	const double Hold = Numbers.EaseInS > 0 ? FMath::Clamp(HeldS / Numbers.EaseInS, 0.0, 1.0) : 1;
	const FVector To = Aim - Cab.Place;
	const double Turn = CabFlight::TurnBetween(Cab.Nose, FMath::RadiansToDegrees(FMath::Atan2(Ahead.Y, Ahead.X)) - Back);
	// A light push shifts the cab aside. Letting go brings it back
	if (FMath::Abs(Input.Steer) < 0.05)
	{
		const double Rate = FMath::Max(1.0, Flight.TurnRate(Cab, -Turn) * Flight.LaneTurn);
		Input.Steer = FMath::Clamp(-Turn * Gain / Rate, -1.0, 1.0) * Hold;
	}
	if (FMath::Abs(Input.Climb) < 0.05 && !Input.bStraightUp)
	{
		const double Seconds = FMath::Max(0.5, To.Size() / FMath::Max(5.0, Cab.Speed));
		const double Rise = To.Z / Seconds;
		Input.Climb = FMath::Clamp(Rise / (Rise > 0 ? (Cab.bBoosting ? Flight.BoostClimbMs : Flight.ClimbMs) * Flight.Lift(Cab.Place.Z) : Flight.DiveMs), -1.0, 1.0) * Hold;
	}
}
