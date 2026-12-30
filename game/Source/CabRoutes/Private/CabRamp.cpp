#include "CabLaneAssist.h"
#include "CabRouteNetwork.h"

namespace
{
	constexpr double StraightDeg = 4; // Less than this is no bend
	constexpr double SettleM = 80;    // A route comes from and to other heights over this much
	constexpr double JoinM = 80;      // Where there is no ramp, one height becomes another over this much on each side

	bool IsFree(const FCabRamp& Ramp, const FCabAirTest& Clear)
	{
		constexpr int32 Pieces = 6;
		FVector Before = Ramp.At(0);
		for (int32 i = 1; i <= Pieces; ++i)
		{
			const FVector Next = Ramp.At(double(i) / Pieces);
			if (!Clear(Before, Next)) { return false; }
			Before = Next;
		}
		return true;
	}
}

FCabRamp FCabRamp::Make(const FVector& Corner, const FVector& In, const FVector& Out, double MostCutM, const FCabRampNumbers& Numbers, const FCabAirTest& Clear, const FCabRampRise& Rise)
{
	FCabRamp Made;
	const double Turn = FMath::Acos(FMath::Clamp(FVector::DotProduct(In, Out), -1.0, 1.0));
	if (FMath::RadiansToDegrees(Turn) < StraightDeg || FMath::RadiansToDegrees(Turn) > Numbers.SharpDeg) { return Made; }
	const double Tan = FMath::Tan(Turn / 2), Bulge = 1 / FMath::Cos(Turn / 2) - 1; // How far the middle is from the corner, for a radius of 1
	Made.Corner = Corner;
	Made.In = In;
	Made.Side = (Out - In * FVector::DotProduct(In, Out)).GetSafeNormal();
	Made.AngleRad = Turn;
	const double Least = FMath::Min(MostCutM / Tan, Numbers.LooseM / Bulge);
	double Radius = FMath::Min(MostCutM / Tan, FMath::Max(Numbers.RadiusM, Numbers.GentleM / Tan));
	auto Take = [&](double R)
	{
		Made.RadiusM = R;
		Made.CutM = R * Tan;
		if (Rise) { const TPair<double, double> Its = Rise(Made.CutM); Made.RiseIn = Its.Key; Made.RiseOut = Its.Value; }
	};
	// Without a look at the buildings it stays about inside the lane
	if (!Clear) { Take(FMath::Min(Radius, Least)); return Made; }
	for (; Radius > 4; Radius *= 0.75)
	{
		Take(Radius);
		if (IsFree(Made, Clear)) { return Made; }
	}
	return FCabRamp();
}

FVector FCabRamp::At(double Share, FVector* OutWay) const
{
	const double U = FMath::Clamp(Share, 0.0, 1.0), Turned = U * AngleRad, S = FMath::Sin(Turned), C = FMath::Cos(Turned);
	const double Steep = LengthM() > 0 ? (RiseOut - RiseIn) * 6 * U * (1 - U) / LengthM() : 0;
	if (OutWay) { *OutWay = (In * C + Side * S + FVector(0, 0, Steep)).GetSafeNormal(); }
	return Corner - In * CutM + In * (RadiusM * S) + Side * (RadiusM * (1 - C)) + FVector(0, 0, FMath::Lerp(RiseIn, RiseOut, U * U * (3 - 2 * U)));
}

double FCabRamp::Nearest(const FVector& Place, double& OutShare) const
{
	const FVector Middle = Corner - In * CutM + Side * RadiusM, From = Place - Middle;
	const double Turned = FMath::Atan2(FVector::DotProduct(From, In), -FVector::DotProduct(From, Side));
	OutShare = FMath::Clamp(Turned / AngleRad, 0.0, 1.0);
	return FVector::Dist(Place, At(OutShare));
}

double FCabRouteNetwork::BendDeg(const FCabLaneWay& A, const FCabLaneWay& B) const
{
	FVector Out, Into;
	const FCabPath& First = LineList[A.Line].Path;
	const FCabPath& Then = LineList[B.Line].Path;
	First.At(A.bForwards ? First.LengthM() : 0, &Out);
	Then.At(B.bForwards ? 0 : Then.LengthM(), &Into);
	return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A.bForwards ? Out : -Out, B.bForwards ? Into : -Into), -1.0, 1.0)));
}

bool FCabRouteNetwork::IsHard(const FCabLaneWay& A, const FCabLaneWay& B) const { return Closed.Contains(CabLane::TurnKey(A, B)) || BendDeg(A, B) > RampNumbers.SharpDeg; }

const FCabRamp& FCabRouteNetwork::Ramp(const FCabLaneWay& A, const FCabLaneWay& B) const
{
	static const FCabRamp None;
	if (!A.IsSet() || !B.IsSet() || A.Line == B.Line) { return None; }
	const int64 Key = CabLane::TurnKey(A, B);
	if (const FCabRamp* Known = Ramps.Find(Key)) { return *Known; }
	FVector Out, Into;
	const FCabPath& First = LineList[A.Line].Path;
	const FCabPath& Then = LineList[B.Line].Path;
	const FVector Corner = First.At(A.bForwards ? First.LengthM() : 0, &Out);
	Then.At(B.bForwards ? 0 : Then.LengthM(), &Into);
	auto Last = [](const FCabPath& Path, bool bEnd) { const int32 n = Path.Along.Num(); return bEnd ? Path.Along[n - 1] - Path.Along[n - 2] : Path.Along[1]; };
	const double Most = 0.45 * FMath::Min(Last(First, A.bForwards), Last(Then, !B.bForwards));
	auto Rise = [&](double CutM)
	{
		const FCabRouteLine& From = LineList[A.Line];
		const FCabRouteLine& Onto = LineList[B.Line];
		return TPair<double, double>(From.RiseM(A.bForwards, A.bForwards ? First.LengthM() - CutM : CutM), Onto.RiseM(B.bForwards, B.bForwards ? CutM : Then.LengthM() - CutM));
	};
	return Ramps.Add(Key, FCabRamp::Make(Corner, A.bForwards ? Out : -Out, B.bForwards ? Into : -Into, Most, RampNumbers, Air, Rise));
}

double FCabRouteNetwork::NearestRamp(const FVector& Place, double WithinM, FVector* OutWay) const
{
	double Best = UE_DOUBLE_BIG_NUMBER;
	for (const FCabRoutePoint& Point : PointList)
	{
		if (FVector::DistSquared(Point.Place, Place) > FMath::Square(WithinM)) { continue; }
		const int32 Its = &Point - PointList.GetData();
		for (const int32 a : Point.Lines)
		{
			for (const int32 b : Point.Lines)
			{
				if (a == b || !LineList[a].bOfficial || !LineList[b].bOfficial || !Open[a] || !Open[b]) { continue; }
				if ((LineList[a].bOneWay && LineList[a].To != Its) || (LineList[b].bOneWay && LineList[b].From != Its)) { continue; }
				const FCabRamp& One = Ramp({ a, LineList[a].To == Its }, { b, LineList[b].From == Its });
				if (!One.IsSet()) { continue; }
				double Share = 0;
				const double Away = One.Nearest(Place, Share);
				if (Away >= Best) { continue; }
				Best = Away;
				if (OutWay) { One.At(Share, OutWay); }
			}
		}
	}
	return Best;
}

double FCabRouteNetwork::NearestRampAlong(const FVector& Place, double WithinM, double Travel, double WithinDeg, TFunctionRef<bool(const FCabLaneWay&, const FCabLaneWay&)> Prefers, FCabLaneWay& OutFrom, FCabLaneWay& OutOnto, double& OutShare) const
{
	double Best = UE_DOUBLE_BIG_NUMBER;
	bool bBestPreferred = false;
	const double Reach = WithinM + 150;
	for (int32 Its = 0; Its < PointList.Num(); ++Its)
	{
		const FCabRoutePoint& Point = PointList[Its];
		if (FVector::DistSquared(Point.Place, Place) > Reach * Reach) { continue; }
		for (const int32 a : Point.Lines)
		{
			for (const int32 b : Point.Lines)
			{
				if (a == b || !LineList[a].bOfficial || !LineList[b].bOfficial || !Open[a] || !Open[b]) { continue; }
				const FCabLaneWay From{ a, LineList[a].To == Its }, Onto{ b, LineList[b].From == Its };
				if ((LineList[a].bOneWay && !From.bForwards) || (LineList[b].bOneWay && !Onto.bForwards)) { continue; }
				const FCabRamp& One = Ramp(From, Onto);
				if (!One.IsSet()) { continue; }
				double Share = 0;
				One.Nearest(Place, Share);
				if (Share <= 0 || Share >= 1) { continue; } // On one of the lines, not on the ramp
				FVector Way;
				const FVector There = One.At(Share, &Way);
				const double Away = FVector::Dist(Place, There + CabLane::Right(Way) * CabLane::AsideM(LineList[a]));
				const bool bPreferred = Prefers(From, Onto);
				if (Away > WithinM || (bBestPreferred && !bPreferred) || (bPreferred == bBestPreferred && Away >= Best)) { continue; }
				if (FMath::Abs(CabFlight::TurnBetween(Travel, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)))) > WithinDeg) { continue; }
				Best = Away;
				bBestPreferred = bPreferred;
				OutFrom = From;
				OutOnto = Onto;
				OutShare = Share;
			}
		}
	}
	return Best;
}

void CabLane::Round(FCabRoute& Route, const FCabRouteNetwork& Network, const FCabAirTest& Clear)
{
	const FCabPath Old = Route.Path;
	const int32 Count = Old.Places.Num();
	if (Count < 2) { return; }
	const FCabRampNumbers& Numbers = Network.RampTuning();
	const TArray<double> OldSeconds = Route.SecondsAt;
	const TArray<FCabRouteLeg> Legs = Route.Legs;
	auto WayOf = [&](int32 Leg) { return FCabLaneWay{ Legs[Leg].Line, Legs[Leg].bForwards }; };
	// How high the way is there, over the middle of its line
	auto OnLeg = [&](double OldAlong)
	{
		for (int32 i = 0; i < Legs.Num(); ++i)
		{
			const FCabRouteLeg& Leg = Legs[i];
			if (OldAlong < Leg.FromM || (OldAlong >= Leg.ToM && i + 1 < Legs.Num()) || OldAlong > Leg.ToM) { continue; }
			auto On = [&](int32 One, double Flown) { const FCabRouteLine& Line = Network.Lines()[Legs[One].Line]; return Line.RiseM(Legs[One].bForwards, Legs[One].bForwards ? Flown : Line.Path.LengthM() - Flown); };
			double Rise = On(i, Leg.StartM + OldAlong - Leg.FromM);
			// Where there is no ramp, one height still becomes the other. The same as in FCabLaneTrip
			if (i + 1 < Legs.Num() && Leg.ToM - OldAlong < JoinM && !Network.Ramp(WayOf(i), WayOf(i + 1)).IsSet())
			{
				Rise += (On(i + 1, 0) - On(i, Leg.StartM + Leg.ToM - Leg.FromM)) * FMath::SmoothStep(-JoinM, JoinM, OldAlong - Leg.ToM);
			}
			if (i > 0 && OldAlong - Leg.FromM < JoinM && !Network.Ramp(WayOf(i - 1), WayOf(i)).IsSet())
			{
				Rise += (On(i - 1, Legs[i - 1].StartM + Leg.FromM - Legs[i - 1].FromM) - On(i, 0)) * (1 - FMath::SmoothStep(-JoinM, JoinM, OldAlong - Leg.FromM));
			}
			return Rise;
		}
		return 0.0;
	};
	// The ways to and from the lanes stay as they were found between the buildings. The lanes rise and sink from there
	auto RiseAt = [&](double OldAlong)
	{
		if (Legs.IsEmpty()) { return 0.0; }
		const double From = Legs[0].FromM, To = Legs.Last().ToM;
		if (OldAlong < From || OldAlong > To) { return 0.0; }
		return OnLeg(OldAlong) * (From > 1 ? FMath::SmoothStep(0.0, SettleM, OldAlong - From) : 1) * FMath::SmoothStep(0.0, SettleM, To - OldAlong);
	};
	FCabPath New;
	TArray<double> Seconds, Was; // For each new place, where that was on the old way
	auto Add = [&](const FVector& Place, double OldAlong)
	{
		const int32 Before = New.Places.Num();
		New.Add(Place);
		if (New.Places.Num() == Before) { return; }
		const int32 After = FMath::Clamp(Algo::UpperBound(Old.Along, OldAlong), 1, Count - 1);
		Seconds.Add(FMath::Lerp(OldSeconds[After - 1], OldSeconds[After], FMath::Clamp((OldAlong - Old.Along[After - 1]) / (Old.Along[After] - Old.Along[After - 1]), 0.0, 1.0)));
		Was.Add(OldAlong);
	};
	// Straight on to there, with places on the way where it climbs or sinks
	auto Go = [&](double OldAlong)
	{
		constexpr double EveryM = 10;
		const double From = Was.Num() ? Was.Last() : 0, Far = OldAlong - From;
		for (int32 k = 1, n = FMath::CeilToInt(Far / EveryM); k < n; ++k)
		{
			const double Here = From + Far * k / n, Rise = RiseAt(Here);
			if (FMath::Abs(Rise - RiseAt(Here - EveryM)) + FMath::Abs(Rise - RiseAt(Here + EveryM)) > 0.05) { Add(Old.At(Here) + FVector(0, 0, Rise), Here); }
		}
		Add(Old.At(OldAlong) + FVector(0, 0, RiseAt(OldAlong)), OldAlong);
	};
	Go(0);
	for (int32 i = 1; i + 1 < Count; ++i)
	{
		const double In = Old.Along[i] - Old.Along[i - 1], Out = Old.Along[i + 1] - Old.Along[i], Most = 0.45 * FMath::Min(In, Out);
		const int32 Onto = Legs.IndexOfByPredicate([&](const FCabRouteLeg& One) { return FMath::Abs(One.FromM - Old.Along[i]) < 0.01; });
		FCabRamp Ramp;
		if (Onto > 0)
		{
			Ramp = Network.Ramp(WayOf(Onto - 1), WayOf(Onto));
			if (Ramp.CutM > Most + 0.1) { Ramp = FCabRamp(); } // The route begins or ends within it
		}
		if (!Ramp.IsSet() && !(Onto > 0 && Network.IsHard(WayOf(Onto - 1), WayOf(Onto))))
		{
			auto Rise = [&](double CutM) { return TPair<double, double>(RiseAt(Old.Along[i] - CutM), RiseAt(Old.Along[i] + CutM)); };
			Ramp = FCabRamp::Make(Old.Places[i], (Old.Places[i] - Old.Places[i - 1]) / In, (Old.Places[i + 1] - Old.Places[i]) / Out, Most, Numbers, Clear, Rise);
		}
		if (!Ramp.IsSet()) { Go(Old.Along[i]); continue; }
		const int32 Pieces = 2 * FMath::CeilToInt(FMath::RadiansToDegrees(Ramp.AngleRad) / 12); // Even, so that the middle is a place
		Go(Old.Along[i] - Ramp.CutM);
		for (int32 k = 1; k <= Pieces; ++k) { Add(Ramp.At(double(k) / Pieces), Old.Along[i] + (2.0 * k / Pieces - 1) * Ramp.CutM); }
	}
	Go(Old.LengthM());
	auto Moved = [&](double OldAlong)
	{
		const int32 After = FMath::Clamp(Algo::UpperBound(Was, OldAlong), 1, Was.Num() - 1);
		return FMath::Lerp(New.Along[After - 1], New.Along[After], FMath::Clamp((OldAlong - Was[After - 1]) / FMath::Max(1e-6, Was[After] - Was[After - 1]), 0.0, 1.0));
	};
	for (FCabRouteLeg& One : Route.Legs) { One.FromM = Moved(One.FromM); One.ToM = Moved(One.ToM); }
	for (FCabTurn& One : Route.Turns) { One.AtM = Moved(One.AtM); }
	Route.Path = MoveTemp(New);
	Route.SecondsAt = MoveTemp(Seconds);
}

// ---- One vehicle's way over the junctions

FVector FCabLaneTrip::At(const FCabRouteNetwork& Network, double AlongM, FVector& OutWay) const
{
	const double Length = Network.Lines()[Now.Line].Path.LengthM(), Rest = Length - AlongM;
	auto On = [&](const FCabLaneWay& One, double Along) { return CabLane::Spot(Network.Lines()[One.Line], One.bForwards, Along, &OutWay); };
	// Without a ramp between them, one way still climbs into the other
	auto Joined = [&](const FCabLaneWay& A, const FCabLaneWay& B, double PastM, bool bPast, const FVector& Place)
	{
		const FCabRouteLine& First = Network.Lines()[A.Line];
		const FCabRouteLine& Then = Network.Lines()[B.Line];
		const double From = First.RiseM(A.bForwards, A.bForwards ? First.Path.LengthM() : 0), To = Then.RiseM(B.bForwards, B.bForwards ? 0 : Then.Path.LengthM());
		const double Share = FMath::SmoothStep(-JoinM, JoinM, PastM);
		return Place + FVector(0, 0, !bPast ? (To - From) * Share : (From - To) * (1 - Share));
	};
	auto Over = [&](const FCabRamp& Ramp, const FCabLaneWay& A, const FCabLaneWay& B, double Share)
	{
		const FVector Place = Ramp.At(Share, &OutWay);
		return Place + CabLane::Right(OutWay) * FMath::Lerp(CabLane::AsideM(Network.Lines()[A.Line]), CabLane::AsideM(Network.Lines()[B.Line]), Share);
	};
	const FCabRamp& Ahead = Network.Ramp(Now, Next);
	if (Ahead.IsSet() && FMath::Abs(Rest) < Ahead.CutM) { return Over(Ahead, Now, Next, (Ahead.CutM - Rest) / (2 * Ahead.CutM)); }
	if (Rest < JoinM && Next.IsSet() && !Ahead.IsSet()) { return Joined(Now, Next, -Rest, Rest < 0, Rest < 0 ? On(Next, -Rest) : On(Now, AlongM)); }
	if (Rest < 0 && Next.IsSet()) { return On(Next, -Rest); }
	const FCabRamp& Behind = Network.Ramp(Last, Now);
	if (Behind.IsSet() && AlongM < Behind.CutM) { return Over(Behind, Last, Now, 0.5 + AlongM / (2 * Behind.CutM)); }
	if (Last.IsSet() && !Behind.IsSet() && AlongM < JoinM) { return Joined(Last, Now, AlongM, true, On(Now, AlongM)); }
	return On(Now, AlongM);
}

double FCabLaneTrip::AlongOf(const FCabRouteNetwork& Network, const FVector& Place) const
{
	const FCabPath& Path = Network.Lines()[Now.Line].Path;
	double Along = 0, Share = 0;
	double Away = Path.Nearest(Place, Along);
	Away = FVector::Dist(Place, Path.At(Along) + FVector(0, 0, Network.Lines()[Now.Line].RiseM(Now.bForwards, Along)));
	if (!Now.bForwards) { Along = Path.LengthM() - Along; }
	const FCabRamp& Ahead = Network.Ramp(Now, Next);
	const FCabRamp& Behind = Network.Ramp(Last, Now);
	if (Ahead.IsSet() && Path.LengthM() - Along < Ahead.CutM)
	{
		const double Its = Ahead.Nearest(Place, Share);
		if (Its < Away + 1) { Away = Its; Along = Path.LengthM() + (2 * Share - 1) * Ahead.CutM; }
	}
	else if (Behind.IsSet() && Along < Behind.CutM && Behind.Nearest(Place, Share) < Away + 1) { Along = FMath::Max(0.0, (2 * Share - 1) * Behind.CutM); }
	return Along;
}
