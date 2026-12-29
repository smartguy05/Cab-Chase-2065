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
}

void FCabGuide::Stop()
{
	Target.Reset();
	Name.Reset();
	Now = ECabGuideState::Off;
	Way = FCabRoute();
	Along = AwayS = OnS = LostS = 0;
	InARow = Found = 0;
	bArriving = bArrived = false;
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

	// The nearest line of any kind says whether this is a road
	const FCabLaneSpot Road = Network.NearestOfficial(Place);
	const FCabLaneSpot Hidden = Network.Nearest(Place, [&](int32 One) { return !Network.Lines()[One].bOfficial; }, Road.AwayM);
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
		if (OnS >= Numbers.SettledS) { InARow = 0; }
	}
	else
	{
		OnS = 0;
		AwayS += Seconds;
		if (AwayS >= Numbers.OffRouteS)
		{
			// Between buildings there are many ways, so another one is no mistake
			const bool bLeft = IsOnLanes() && !bNear;
			if (bLeft)
			{
				++InARow;
				if (!IsQuiet()) { Lines.Add({ "off_route" }); }
			}
			Plan(Network, Place, Heading);
			// A way that starts behind the cab is the only one left
			FVector First;
			if (bLeft && Way.Legs.Num() && Way.Legs[0].FromM < 1 && !IsQuiet())
			{
				Way.Path.At(1, &First);
				const FVector Ahead(FMath::Cos(FMath::DegreesToRadians(Heading)), FMath::Sin(FMath::DegreesToRadians(Heading)), 0);
				if (FVector::DotProduct(First, Ahead) < -0.3) { Lines.Add({ "u_turn" }); }
			}
		}
	}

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
