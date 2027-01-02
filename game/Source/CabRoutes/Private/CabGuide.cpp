#include "CabGuide.h"

#include "CabContent.h"

bool FCabGuideNumbers::Read(const FCabContent& Content, FCabGuideNumbers& Out, FString& OutProblem)
{
	FCabGuideNumbers T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const TOptional<double> Found = Content.Tuning(FString(TEXT("gps.")) + Name);
		if (!Found) { Missing.Add(FString(TEXT("gps.")) + Name); }
		return Found.Get(0);
	};
	T.OffRouteM = G(TEXT("off_route_m"));
	T.OffRouteS = G(TEXT("off_route_s"));
	T.NoRoadM = G(TEXT("no_road_m"));
	T.NoRoadS = G(TEXT("no_road_s"));
	T.QuietAfter = FMath::RoundToInt(G(TEXT("quiet_after")));
	T.SettledS = G(TEXT("settled_s"));
	T.ArrivingM = G(TEXT("arriving_m"));
	T.ArrivedM = G(TEXT("arrived_m"));
	T.BackAheadM = G(TEXT("turn_round.looks_ahead_m"));
	T.BackFromDeg = G(TEXT("turn_round.from_deg"));
	T.BackUntilDeg = G(TEXT("turn_round.until_deg"));
	T.BackAfterS = G(TEXT("turn_round.after_s"));
	T.ShortM = G(TEXT("shortcut.looks_ahead_m"));
	T.ShortAgainM = G(TEXT("shortcut.looks_again_m"));
	T.WrongShare = G(TEXT("shortcut.wrong_share"));
	T.WrongM = G(TEXT("shortcut.wrong_m"));
	T.SeesWrongM = G(TEXT("shortcut.sees_wrong_m"));
	T.SpeakBeforeS = Content.TuningList(TEXT("gps.speak_before_s"));
	if (T.SpeakBeforeS.Num() != 2) { Missing.Add(TEXT("gps.speak_before_s")); }
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

void FCabGuide::GoTo(const FVector& Place, const FString& InName)
{
	Stop();
	Target = Place;
	Name = InName;
	if (FMath::FRand() < Numbers.WrongShare)
	{
		const double Turn = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
		WrongBy = FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0) * Numbers.WrongM;
	}
}

void FCabGuide::Stop()
{
	Target.Reset();
	WrongBy.Reset();
	ShortKnownM = ShortWaitS = 0;
	Name.Reset();
	Now = ECabGuideState::Off;
	Way = FCabRoute();
	Along = AwayS = OnS = LostS = BackS = 0;
	Shows.Reset();
	InARow = Found = 0;
	bSaidBack = false;
	bArriving = bArrived = false;
}

void FCabGuide::Shortcut(bool bNow)
{
	if (bShort == bNow) { return; }
	bShort = bNow;
	Way = FCabRoute();
	Along = AwayS = ShortKnownM = ShortWaitS = 0;
	Now = ECabGuideState::Off;
}

// A way through the next few hundred metres, and then straight on, whatever is there.
void FCabGuide::PlanShort(const FVector& Place, const FVector& Aim)
{
	TArray<FVector> Air;
	// With its nose against a wall there is no way on. First a step back from it
	FVector Start = Place;
	if (Clear && !Clear(Place, Place))
	{
		for (int32 i = 0; i < 24 && Start.Equals(Place); ++i)
		{
			const FVector Step = Place + FVector(8 * (1 + i / 8), 0, 0).RotateAngleAxis(45 * (i % 8), FVector::UpVector);
			if (Clear(Step, Step)) { Start = Step; }
		}
	}
	const FVector To = Aim - Start;
	const double Far = To.Size();
	if (Far <= Numbers.ShortM) { Air = CabFindAirWay(Start, Aim, Clear); }
	else if (Clear)
	{
		// Straight ahead if it can, a little to one side if not
		TArray<FVector> Free;
		for (const double Share : { 1.0, 0.6, 0.3 })
		{
			for (const double Deg : { 0.0, 12.0, -12.0, 25.0, -25.0, 40.0, -40.0, 60.0, -60.0, 85.0, -85.0 })
			{
				const FVector There = Start + To.RotateAngleAxis(Deg, FVector::UpVector) / Far * Numbers.ShortM * Share;
				if (!Clear(There, There)) { continue; }
				if (Clear(Start, There)) { Air = { Start, There }; break; }
				Free.Add(There);
			}
			if (Air.Num()) { break; }
		}
		// Nothing in sight, so round the corner. Two tries, because each takes time
		for (int32 i = 0; i < FMath::Min(2, Free.Num()) && Air.IsEmpty(); ++i) { Air = CabFindAirWay(Start, Free[i], Clear); }
	}
	Way = FCabRoute();
	double Seconds = 0;
	auto Go = [&](const FVector& Next)
	{
		const double Before = Way.Path.LengthM();
		const int32 Count = Way.Path.Places.Num();
		Way.Path.Add(Next);
		if (Way.Path.Places.Num() == Count) { return; }
		Seconds += Finder.OffLaneMs > 0 ? (Way.Path.LengthM() - Before) / Finder.OffLaneMs : 0;
		Way.SecondsAt.Add(Seconds);
	};
	Go(Place);
	for (const FVector& One : Air) { Go(One); }
	ShortKnownM = Way.Path.LengthM();
	Go(Aim);
	Along = AwayS = 0;
	++Found;
}

void FCabGuide::GoShort(const FVector& Place, double SpeedMs, double Seconds, TArray<FCabGuideLine>& Lines)
{
	if (WrongBy)
	{
		// So near to it, nobody would believe it
		if (!Way.IsSet() && FVector::Dist(Place, *Target) < Numbers.WrongM * 3) { WrongBy.Reset(); }
		else if (FVector::Dist(Place, *Target + *WrongBy) < Numbers.SeesWrongM)
		{
			WrongBy.Reset();
			Way = FCabRoute();
			Lines.Add({ "wrong" });
		}
	}
	Now = ECabGuideState::OnRoute;
	double Near = 0;
	const double Away = Way.IsSet() ? Way.Path.Nearest(Place, Near, Along - 50, Along + FMath::Max(150.0, SpeedMs * 4)) : 0;
	if (Away <= Numbers.OffRouteM * 2) { Along = FMath::Max(Along, Near); }
	AwayS = Away <= Numbers.OffRouteM ? 0 : AwayS + Seconds;
	ShortWaitS -= Seconds;
	const bool bWhole = ShortKnownM >= Way.Path.LengthM() - 1;
	// He never complains. He only thinks again
	if (!Way.IsSet() || (ShortWaitS <= 0 && (AwayS >= 1 || (!bWhole && ShortKnownM - Along < Numbers.ShortAgainM))))
	{
		ShortWaitS = 1;
		PlanShort(Place, WrongBy ? *Target + *WrongBy : *Target);
	}
	Arrive(Place, Lines);
}

void FCabGuide::Plan(const FCabRouteNetwork& Network, const FVector& Place, double Heading)
{
	Way = Finder.Find(Network, Place, Heading, *Target, Clear);
	NetworkVersion = Network.Version();
	Along = AwayS = 0;
	Said = 0;
	SaidEarly = -1;
	++Found;
}

const FCabTurn* FCabGuide::NextTurn(double& OutAheadM) const
{
	for (const FCabTurn& One : Way.Turns)
	{
		if (One.AtM < Along) { continue; }
		OutAheadM = One.AtM - Along;
		return &One;
	}
	return nullptr;
}

void FCabGuide::Update(const FCabRouteNetwork& Network, const FVector& Place, double Heading, double SpeedMs, double Seconds, TArray<FCabGuideLine>& Lines)
{
	if (!Target) { return; }
	const ECabGuideState Before = Now;

	if (Network.LayerAt(Place.Z) == TEXT("sump"))
	{
		Now = ECabGuideState::NoCoverage;
		if (Before != Now) { Lines.Add({ "no_coverage" }); }
		Way = FCabRoute();
		return;
	}

	if (bShort)
	{
		if (Before == ECabGuideState::NoCoverage) { Lines.Add({ "coverage_restored" }); }
		GoShort(Place, SpeedMs, Seconds, Lines);
		return;
	}

	// The nearest line of any kind says whether this is a road
	const FCabLaneSpot Road = Network.NearestOfficial(Place);
	const FCabLaneSpot Hidden = Network.Nearest(Place, [&](int32 One) { return !Network.Lines()[One].IsRoad(); }, Road.AwayM);
	const bool bInside = Hidden.IsSet() && Hidden.AwayM < Network.Lines()[Hidden.Line].WidthM && Road.AwayM > (Road.IsSet() ? Network.Lines()[Road.Line].WidthM / 2 : 0);
	const bool bNear = FVector::Dist(Place, *Target) < Numbers.NoRoadM;
	// The way itself may lead between buildings, where a lane is far away
	double OnWayM = 0;
	const bool bOnWay = Now == ECabGuideState::OnRoute && Way.IsSet() && Way.Path.Nearest(Place, OnWayM, Along - 50, Along + 150) <= Numbers.OffRouteM;
	const bool bLost = (bInside || Road.AwayM > Numbers.NoRoadM) && !bNear && !bOnWay;
	LostS = bLost ? LostS + Seconds : 0;
	if (bLost && (LostS >= Numbers.NoRoadS || Now != ECabGuideState::OnRoute))
	{
		Now = ECabGuideState::NoRoadData;
		if (Before != Now && Before != ECabGuideState::Off) { Lines.Add({ "no_road_data" }); }
		if (Before != ECabGuideState::Off || Way.IsSet()) { return; }
		// A trip that starts off the road still shows where the road is
		Plan(Network, Place, Heading);
		return;
	}
	Now = ECabGuideState::OnRoute;
	if (Before == ECabGuideState::NoCoverage) { Lines.Add({ "coverage_restored" }); }
	if (Before != ECabGuideState::OnRoute || !Way.IsSet() || NetworkVersion != Network.Version())
	{
		Why = Before == ECabGuideState::Off ? TEXT("new goal") : Before != ECabGuideState::OnRoute ? TEXT("roads known again") : !Way.IsSet() ? TEXT("had none") : TEXT("roads changed");
		const bool bAgain = Found > 0 && Before == ECabGuideState::NoRoadData;
		Plan(Network, Place, Heading);
		if (bAgain && !IsQuiet()) { Lines.Add({ "new_route" }); }
	}

	// Only the part just behind and ahead counts, so a route that crosses itself is not cut short
	double Near = 0;
	const double Away = Way.Path.Nearest(Place, Near, Along - 50, Along + FMath::Max(150.0, SpeedMs * 4));
	// What is behind the cab is gone, even if it flies beside the route, and does not come back
	if (Away <= Numbers.OffRouteM * 2) { Along = FMath::Max(Along, Near); }
	if (Away <= Numbers.OffRouteM)
	{
		AwayS = 0;
		OnS += Seconds;
		if (OnS >= Numbers.SettledS) { InARow = 0; bSaidBack = false; }
	}
	else
	{
		OnS = 0;
		AwayS += Seconds;
		if (AwayS >= Numbers.OffRouteS)
		{
			// Between buildings there are many ways, so another one is no mistake
			const bool bLeft = IsOnLanes() && !bNear;
			Why = bLeft ? TEXT("left the lanes") : TEXT("left the way between buildings");
			if (bLeft)
			{
				// Once is enough. The new line on the map says the rest, until the cab has been back on it for a while
				if (++InARow == 1) { Lines.Add({ "off_route" }); }
			}
			Plan(Network, Place, Heading);
			// A way that starts behind the cab is the only one left
			FVector First;
			if (bLeft && Way.Legs.Num() && Way.Legs[0].FromM < 1 && !bSaidBack && !IsQuiet())
			{
				Way.Path.At(1, &First);
				const FVector Ahead(FMath::Cos(FMath::DegreesToRadians(Heading)), FMath::Sin(FMath::DegreesToRadians(Heading)), 0);
				if (FVector::DotProduct(First, Ahead) < -0.3) { Lines.Add({ "u_turn" }); bSaidBack = true; }
			}
		}
	}

	Arrive(Place, Lines);

	while (Way.Turns.IsValidIndex(Said) && Way.Turns[Said].AtM < Along) { ++Said; }
	if (!Way.Turns.IsValidIndex(Said) || SpeedMs < 1 || IsQuiet() || AwayS > 0) { return; }
	const FCabTurn& Turn = Way.Turns[Said];
	const double AheadM = Turn.AtM - Along, AheadS = AheadM / SpeedMs;
	if (AheadS <= Numbers.SpeakBeforeS[1])
	{
		Lines.Add({ Turn.Say, Turn.Floor, 0 });
		++Said;
	}
	else if (AheadS <= Numbers.SpeakBeforeS[0] && SaidEarly != Said)
	{
		// The voices have 50, 100, 200, 300 and 500 metres, and 1 kilometre
		int32 Round = 50;
		for (const int32 One : { 100, 200, 300, 500, 1000 }) { if (FMath::Abs(AheadM - One) < FMath::Abs(AheadM - Round)) { Round = One; } }
		Lines.Add({ Turn.Say, Turn.Floor, Round });
		SaidEarly = Said;
	}
}

void FCabGuide::Point(const FVector& Place, double Nose, double SpeedMs, double Seconds)
{
	const bool bWas = Shows.IsSet() && Shows->Say == "u_turn";
	Shows.Reset();
	if (!Target || Now != ECabGuideState::OnRoute || !Way.IsSet() || bArrived) { BackS = 0; return; }
	// In a lift the way is straight above or below, and that is neither ahead nor behind
	constexpr double LeastM = 10;
	const FVector2D To(Way.Path.At(FMath::Min(Along + Numbers.BackAheadM, Way.Path.LengthM())) - Place);
	const double Deg = To.Size() < LeastM ? 0 : FMath::UnwindDegrees(FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)) - Nose);
	BackS = FMath::Abs(Deg) > (bWas ? Numbers.BackUntilDeg : Numbers.BackFromDeg) ? BackS + Seconds : 0;
	if (BackS >= Numbers.BackAfterS && BackS > 0)
	{
		Shows = FCabTurnSign{ "u_turn", Deg > 0, 0 };
		return;
	}
	double AheadM = 0;
	const FCabTurn* Next = NextTurn(AheadM);
	constexpr double SlowestMs = 10; // Whoever stands before a turn still sees it
	if (Next && AheadM / FMath::Max(SlowestMs, SpeedMs) <= Numbers.SpeakBeforeS[0]) { Shows = FCabTurnSign{ Next->Say, Next->Say != "turn_right", AheadM }; }
}

void FCabGuide::Arrive(const FVector& Place, TArray<FCabGuideLine>& Lines)
{
	const double Left = FVector::Dist(Place, *Target);
	if (!bArrived && Left <= Numbers.ArrivedM)
	{
		bArrived = bArriving = true;
		Lines.Add({ "arrived" });
	}
	else if (!bArriving && MetresLeft() <= Numbers.ArrivingM && Left <= Numbers.ArrivingM)
	{
		bArriving = true;
		Lines.Add({ "arriving" });
	}
}
