#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabGuide.h"
#include "CabLaneAssist.h"
#include "CabRoadSign.h"
#include "CabUnits.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FMap
	{
		FCabRouteNetwork Network;
		FCabRouteFinder Finder;
		FCabGuideNumbers Guide;
		FCabLaneAssistNumbers Assist;
		FCabFlightNumbers Flight;
		bool bReady = false;

		explicit FMap(FAutomationTestBase& Test)
		{
			const TSharedRef<const FCabContent> Content = FCabContent::Current();
			FString Why;
			bReady = FCabRouteNetwork::Read(*Content, Network, Why) && FCabRouteFinder::Read(*Content, Finder, Why) && FCabGuideNumbers::Read(*Content, Guide, Why)
				&& FCabLaneAssistNumbers::Read(*Content, Assist, Why) && FCabFlightNumbers::Read(*Content, TEXT("hackney"), Flight, Why);
			if (!bReady) { Test.AddError(Why); }
		}
		FVector Point(const TCHAR* Id) const { return Network.Points()[Network.FindPoint(Id)].Place; }
	};

	bool Has(const TArray<FCabGuideLine>& Lines, const char* Say) { return Lines.ContainsByPredicate([Say](const FCabGuideLine& One) { return One.Say == Say; }); }
}

// traffic-police-and-gps.md, Rules: official lines form one connected network, so the GPS always finds a way.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRoutesConnectedTest, "CabChase.CabRoutes.Find.ReachesEveryOfficialPoint", Flags)
bool FCabRoutesConnectedTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	const FVector From = Map.Point(TEXT("noodle_heights_hub"));
	int32 Tried = 0;
	for (const FCabRoutePoint& One : Map.Network.Points())
	{
		if (!One.Lines.ContainsByPredicate([&](int32 Line) { return Map.Network.Lines()[Line].bOfficial; })) { continue; }
		++Tried;
		const FCabRoute Route = Map.Finder.Find(Map.Network, From, {}, One.Place);
		if (One.Place.Equals(From, 1)) { continue; }
		if (!TestTrue(FString::Printf(TEXT("There is a way to %s"), *One.Id), Route.IsSet())) { return false; }
		TestTrue("It ends there", Route.Path.Places.Last().Equals(One.Place, 1));
		for (const FCabRouteLeg& Leg : Route.Legs) { TestTrue("Only official lines", Map.Network.Lines()[Leg.Line].bOfficial); }
		for (int32 i = 1; i < Route.Legs.Num(); ++i) { TestEqual("The legs join", Route.Legs[i].FromM, Route.Legs[i - 1].ToM, 0.01); }
	}
	TestTrue("There are many points", Tried > 50);
	return true;
}

// The quickest way, and another one when a line on it shuts.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRoutesShutTest, "CabChase.CabRoutes.Find.GoesRoundWhatIsShut", Flags)
bool FCabRoutesShutTest::RunTest(const FString&)
{
	FMap Map(*this);
	if (!Map.bReady) { return false; }
	const FVector From = Map.Point(TEXT("noodle_heights_hub")), To = Map.Point(TEXT("middles_junction_2"));
	const FCabRoute First = Map.Finder.Find(Map.Network, From, {}, To);
	if (!TestTrue("A way", First.IsSet())) { return false; }
	TestEqual("Straight there takes its length at 110 km/h", First.Seconds(), First.Path.LengthM() / (110 / 3.6), 1.0);
	const int32 Shut = First.Legs[0].Line;
	Map.Network.SetOpen(Shut, false);
	const FCabRoute Second = Map.Finder.Find(Map.Network, From, {}, To);
	TestTrue("Another way", Second.IsSet());
	TestFalse("not through what is shut", Second.Legs.ContainsByPredicate([Shut](const FCabRouteLeg& Leg) { return Leg.Line == Shut; }));
	TestTrue("and it takes longer", Second.Seconds() > First.Seconds());
	return true;
}

// exploration-and-progress.md, GPS: follow it, ignore it and be rerouted, and lose it off the roads and in the Sump.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGuideTest, "CabChase.CabRoutes.Guide.ReroutesWhoeverIgnoresIt", Flags)
bool FCabGuideTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	FCabGuide Guide(Map.Finder, Map.Guide);
	Guide.GoTo(Map.Point(TEXT("middles_junction_2")), TEXT("There"));
	TArray<FCabGuideLine> Lines;
	const FVector Start = Map.Point(TEXT("noodle_heights_hub"));
	Guide.Update(Map.Network, Start, 0, 0, 0.1, Lines);
	TestTrue("It is on the route", Guide.State() == ECabGuideState::OnRoute && Guide.Route().IsSet());

	// Along the ribbon to the end
	const FCabPath Path = Guide.Route().Path;
	bool bArrived = false;
	for (double Along = 0; Along <= Path.LengthM(); Along += 3)
	{
		FVector Way;
		const FVector At = Path.At(Along, &Way);
		Lines.Reset();
		Guide.Update(Map.Network, At, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), 30, 0.1, Lines);
		bArrived |= Has(Lines, "arrived");
		TestFalse("Nobody left the route", Has(Lines, "off_route"));
	}
	TestTrue("It says when you are there", bArrived);

	// The way was behind the cab and nothing showed it, 1 January 2027
	Guide.GoTo(Map.Point(TEXT("middles_junction_2")), TEXT("There"));
	Guide.Update(Map.Network, Start, 0, 0, 0.1, Lines);
	const FVector On = Guide.Route().Path.At(40);
	const double Towards = FMath::RadiansToDegrees(FMath::Atan2((On - Start).Y, (On - Start).X));
	auto Shown = [&](double Nose, double Seconds) { for (double T = 0; T < Seconds; T += 0.1) { Guide.Point(Start, Nose, 0, 0.1); } return Guide.Sign().IsSet() && Guide.Sign()->Say == "u_turn"; };
	TestFalse("With the way ahead there is nothing to turn for", Shown(Towards, 2));
	TestFalse("A glance back is no reason either", Shown(Towards + 170, 0.5));
	TestTrue("A way that leads back is shown", Shown(Towards + 170, 1));
	TestFalse("by the shorter way round", Guide.Sign()->bLeft);
	TestTrue("for as long as it is not ahead", Shown(Towards + 90, 20));
	TestTrue("and the other way round from the other side", Shown(Towards - 170, 1) && Guide.Sign()->bLeft);
	TestFalse("Then it goes", Shown(Towards + 30, 0.2));

	// 40 m beside it for more than 3 seconds
	Guide.GoTo(Map.Point(TEXT("middles_junction_2")), TEXT("There"));
	Guide.Update(Map.Network, Start, 0, 30, 0.1, Lines);
	FVector Way;
	const FVector Beside = Guide.Route().Path.At(400, &Way) + CabLane::Right(Way) * 40;
	const int32 Before = Guide.NewRoutes();
	Lines.Reset();
	for (int32 i = 0; i < 28; ++i) { Guide.Update(Map.Network, Beside, 0, 30, 0.1, Lines); }
	TestFalse("2.8 seconds is nothing", Has(Lines, "off_route"));
	for (int32 i = 0; i < 5; ++i) { Guide.Update(Map.Network, Beside, 0, 30, 0.1, Lines); }
	TestTrue("Then it says so", Has(Lines, "off_route"));
	TestEqual("and has a new route", Guide.NewRoutes(), Before + 1);
	// The developer heard it four times in ten seconds, 1 January 2027
	auto Count = [&Lines](FName What) { int32 Many = 0; for (const FCabGuideLine& One : Lines) { Many += One.Say == What; } return Many; };
	for (int32 Time = 0; Time < 4; ++Time)
	{
		FVector Along;
		const FVector Off = Guide.Route().Path.At(20, &Along) + CabLane::Right(Along) * 40;
		for (int32 i = 0; i < 33; ++i) { Guide.Update(Map.Network, Off, 0, 30, 0.1, Lines); }
	}
	TestTrue("It finds more routes", Guide.NewRoutes() > Before + 2);
	TestEqual("but says so once", Count("off_route"), 1);
	TestTrue("and a U-turn at most once", Count("u_turn") <= 1);
	// Back on it for a while, and then off again
	const double Settled = Map.Guide.SettledS;
	const FCabPath Back = Guide.Route().Path;
	for (double T = 0; T <= Settled + 1; T += 0.1) { Guide.Update(Map.Network, Back.At(FMath::Min(T * 10, 60.0)), 0, 10, 0.1, Lines); }
	Lines.Reset();
	const FVector Again = Back.At(100, &Way) + CabLane::Right(Way) * 40;
	for (int32 i = 0; i < 33; ++i) { Guide.Update(Map.Network, Again, 0, 30, 0.1, Lines); }
	TestTrue(FString::Printf(TEXT("Close to the end it would be no matter: %.0f m, lanes from %.0f m"), FVector::Dist(Again, Guide.TargetPlace()), Guide.Route().Legs.Num() ? Guide.Route().Legs[0].FromM : -1), FVector::Dist(Again, Guide.TargetPlace()) > Map.Guide.NoRoadM);
	TestEqual("The next time it speaks again", Count("off_route"), 1);

	Lines.Reset();
	const FCabRouteLine* Hidden = Map.Network.Lines().FindByPredicate([&](const FCabRouteLine& One) { return !One.bOfficial && Map.Network.LayerAt(One.Path.At(One.Path.LengthM() / 2).Z) != TEXT("sump") && Map.Network.NearestOfficial(One.Path.At(One.Path.LengthM() / 2)).AwayM > 40; });
	if (!TestNotNull("A way that is not on the map", Hidden)) { return false; }
	Guide.Update(Map.Network, Hidden->Path.At(Hidden->Path.LengthM() / 2), 0, 30, 0.1, Lines);
	TestTrue("Crossing one is nothing", Guide.State() == ECabGuideState::OnRoute);
	for (int32 i = 0; i < 10; ++i) { Guide.Update(Map.Network, Hidden->Path.At(Hidden->Path.LengthM() / 2), 0, 30, 0.1, Lines); }
	TestTrue("On a way the GPS does not know", Guide.State() == ECabGuideState::NoRoadData && Has(Lines, "no_road_data"));
	Lines.Reset();
	Guide.Update(Map.Network, FVector(0, 0, 60 * CabUnits::FloorM), 0, 30, 0.1, Lines);
	TestTrue("In the Sump", Guide.State() == ECabGuideState::NoCoverage && Has(Lines, "no_coverage"));
	return true;
}

// traffic-police-and-gps.md: a turn is said 8 seconds before, and again 3 seconds before.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGuideTurnTest, "CabChase.CabRoutes.Guide.SaysEachTurnTwice", Flags)
bool FCabGuideTurnTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	// Any long trip with turns
	FCabGuide Guide(Map.Finder, Map.Guide);
	Guide.GoTo(Map.Point(TEXT("halo_ring_e")), TEXT("Up there"));
	TArray<FCabGuideLine> Lines;
	Guide.Update(Map.Network, Map.Point(TEXT("noodle_heights_hub")), 0, 30, 0.1, Lines);
	const FCabRoute Route = Guide.Route();
	if (!TestTrue("The trip has turns", Route.Turns.Num() > 2)) { return false; }
	Lines.Reset();
	for (double Along = 0; Along < Route.Path.LengthM(); Along += 3)
	{
		FVector Way;
		const FVector At = Route.Path.At(Along, &Way);
		Guide.Update(Map.Network, At, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), 30, 0.1, Lines);
	}
	int32 Early = 0, Late = 0;
	for (const FCabGuideLine& One : Lines) { if (One.Say.ToString().StartsWith(TEXT("turn_")) || One.Floor > 0) { (One.Metres > 0 ? Early : Late)++; } }
	TestTrue("Climbing is said with its floor", Lines.ContainsByPredicate([](const FCabGuideLine& One) { return One.Say == "climb_to" && One.Floor > 460; }));
	TestTrue("Turns are said at the turn", Late >= Route.Turns.Num() - 1);
	TestTrue("and before it", Early > 0 && Early <= Late);
	return true;
}

// flight-feel.md, Lane assist: joins, holds through bends, and lets go when pushed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLaneAssistTest, "CabChase.CabRoutes.LaneAssist.HoldsTheLaneUntilPushed", Flags)
bool FCabLaneAssistTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	const FCabRouteLine& Lane = Map.Network.Lines()[Map.Network.FindLine(TEXT("MID_NH_L005"))];
	FVector Way;
	const FVector Middle = Lane.Path.At(100, &Way);
	const double Heading = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));

	FCabFlightModel Cab(Map.Flight);
	Cab.State.Place = Middle + CabLane::Right(Way) * 5; // Further out is the second lane
	Cab.State.Nose = Cab.State.Travel = Heading + 15;
	Cab.State.Speed = 100 / 3.6;
	FCabLaneAssist Assist(Map.Assist);
	auto Fly = [&](double Seconds, double Steer, bool bBoost = false)
	{
		for (double T = 0; T < Seconds; T += Map.Flight.StepS)
		{
			FCabFlightInput In;
			In.Accelerate = 0.6;
			In.Steer = Steer;
			In.bBoost = bBoost;
			Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, In);
			Cab.Moved(Cab.State.Place + Cab.Step(In));
		}
	};
	Fly(8, 0);
	TestTrue("It joined", Assist.IsHolding());
	double Along = 0;
	Lane.Path.Nearest(Cab.State.Place, Along);
	const double Away = FVector::Dist2D(Cab.State.Place, Lane.Path.At(Along)); // Its height changes near a junction
	TestEqual("On its own side of the lane", Away, CabLane::AsideM(Lane), 1.0);
	TestTrue("Going the right way", FMath::Abs(CabFlight::TurnBetween(Cab.State.Travel, Heading)) < 5);
	// To the left, because on the right is another lane to change to
	Fly(0.3, -1);
	TestTrue("A short push is not leaving", Assist.IsHolding());
	Fly(0.3, -1);
	TestFalse("A longer one is", Assist.IsHolding());
	Fly(1, 0);
	TestFalse("It does not grab again at once", Assist.IsHolding());

	// Put somewhere else while it holds, as after an explosion
	Cab.State.Place = Middle + CabLane::Right(Way) * 3;
	Cab.State.Nose = Cab.State.Travel = Heading;
	Fly(3, 0);
	TestTrue("It joined again", Assist.IsHolding());
	const int32 Other = Map.Network.FindLine(TEXT("MID_TC_L001"));
	Cab.State.Place = CabLane::Spot(Map.Network.Lines()[Other], true, 200, &Way);
	Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	Fly(0.2, 0);
	TestEqual("It holds the lane that is there", Assist.HeldLine(), Other);

	Assist.Setting = ECabAssist::Off;
	Cab.State.Place = Middle + CabLane::Right(Way) * 3;
	Cab.State.Nose = Cab.State.Travel = Heading;
	Fly(3, 0);
	TestFalse("Off is off", Assist.IsHolding());
	return true;
}

// flight-feel.md, Lane assist: at junctions it takes the turn of the GPS, or the one that the player pushes towards, at any speed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLaneAssistTurnTest, "CabChase.CabRoutes.LaneAssist.TakesTurns", Flags)
bool FCabLaneAssistTurnTest::RunTest(const FString&)
{
	FMap Map(*this);
	if (!Map.bReady) { return false; }
	Map.Network.SetAir([](const FVector&, const FVector&) { return true; }); // Bends as wide as where there is room
	const TArray<FCabRouteLine>& Lines = Map.Network.Lines();
	int32 Tried[4] = {}, Took[4] = {}, Held[4] = {};
	double Furthest = 0;
	for (int32 a = 0; a < Lines.Num(); ++a)
	{
		if (!Lines[a].bOfficial || Lines[a].Path.LengthM() < 400 || Lines[a].Path.Places.Num() > 2) { continue; }
		for (const int32 b : Map.Network.Points()[Lines[a].To].Lines)
		{
			const FCabLaneWay From{ a, true }, Onto{ b, Lines[b].From == Lines[a].To };
			if (a == b || !Lines[b].bOfficial || Lines[b].Path.LengthM() < 400 || (Lines[b].bOneWay && !Onto.bForwards) || Map.Network.IsHard(From, Onto) || !Map.Network.Ramp(From, Onto).IsSet() || Map.Network.BendDeg(From, Onto) < 40) { continue; }
			const FCabRamp& Ramp = Map.Network.Ramp(From, Onto);
			const double Side = FVector::DotProduct(Ramp.Side, CabLane::Right(Ramp.In)) > 0 ? 1 : -1;
			// 0 with the GPS, 1 with the stick held over from 1.5 seconds before, 2 the GPS against a light push, 3 a bend joined halfway
			for (int32 How = 0; How < 4; ++How)
			{
				FCabFlightModel Cab(Map.Flight);
				FCabLaneAssist Assist(Map.Assist);
				FCabRoute Route;
				FCabRouteLeg Leg;
				Leg.Line = a;
				Leg.bForwards = true;
				Route.Legs.Add(Leg);
				Leg.Line = b;
				Leg.bForwards = Onto.bForwards;
				Route.Legs.Add(Leg);
				const FCabLaneTrip Trip{ {}, From, Onto };
				const double Length = Lines[a].Path.LengthM();
				FVector Way;
				Cab.State.Speed = 150 / 3.6;
				Cab.State.Place = Trip.At(Map.Network, How == 3 ? Length - Ramp.CutM * 0.5 : Length - 280, Way) + CabLane::Right(Way) * (How == 3 ? 2 : 0);
				Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
				bool bHeld = false, bAlways = true;
				double Wide = 0;
				for (int32 i = 0; i < 60 * 14; ++i)
				{
					const double Before = Length - Ramp.CutM - Trip.AlongOf(Map.Network, Cab.State.Place);
					FCabFlightInput In;
					In.Accelerate = 1;
					if (How == 1 && Before < Cab.State.Speed * 1.5) { In.Steer = Assist.HeldLine() == b && Before < -Ramp.CutM * 2.5 ? 0 : Side; }
					if (How == 2) { In.Steer = Before < 60 && Before > 20 ? -Side * 0.3 : 0; }
					Assist.Step(Map.Network, Cab.State, Map.Flight, How == 1 ? nullptr : &Route, In);
					Cab.Moved(Cab.State.Place + Cab.Step(In));
					if (bHeld && !Assist.IsHolding()) { bAlways = false; break; }
					bHeld |= Assist.IsHolding();
					if (bHeld && Assist.HeldLine() == a) 
					{
						// The player's own pushes are not looked at
						const double Off = How == 0 ? FVector::Dist(Cab.State.Place, Trip.At(Map.Network, Trip.AlongOf(Map.Network, Cab.State.Place), Way)) : 0;
						Wide = FMath::Max(Wide, Off);
					}
					if (Assist.HeldLine() == b && FVector::Dist(Cab.State.Place, Ramp.Corner) > Ramp.CutM + 40) { break; }
				}
				Furthest = FMath::Max(Furthest, Wide);
				++Tried[How];
				Took[How] += Assist.HeldLine() == b;
				Held[How] += bHeld && bAlways;
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Turns at 150 km/h and up: GPS %d of %d, stick %d of %d, GPS with a light push the other way %d of %d, joined halfway %d of %d. Furthest from the way %.1f m"), Took[0], Tried[0], Took[1], Tried[1], Took[2], Tried[2], Took[3], Tried[3], Furthest);
	TestTrue("There are turns", Tried[0] > 100);
	TestTrue("It takes the turn of the GPS", Took[0] == Tried[0] && Held[0] == Tried[0]);
	TestTrue("It takes the turn that the player pushes towards", Took[1] >= Tried[1] * 0.75);
	TestTrue("and does not let go", Held[1] == Tried[1]);
	TestTrue("A light push does not change the way of the GPS", Took[2] == Tried[2]);
	TestTrue("It joins in the middle of a bend", Took[3] >= Tried[3] * 0.95);
	TestTrue("It stays close to the bend", Furthest < 9);
	return true;
}

// cabs-and-garage.md, Upgrades: each tier of the lane keeper takes curves faster, no wider, and the last one holds on in a boost.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLaneKeeperTest, "CabChase.CabRoutes.LaneAssist.ItsUpgradeHoldsAtHigherSpeed", Flags)
bool FCabLaneKeeperTest::RunTest(const FString&)
{
	FMap Map(*this);
	if (!Map.bReady) { return false; }
	// Bends as tight as where there is no room, which is where it matters
	const TArray<FCabRouteLine>& Lines = Map.Network.Lines();
	double Before = 0;
	for (int32 Tier = 0; Tier <= 3; ++Tier)
	{
		FCabBuild Build = FCabBuild::Stock(TEXT("hackney"));
		Build.Tiers[FCabBuild::LaneKeeper] = Tier;
		FCabBuilt Built;
		FCabFlightNumbers Flight;
		FString Why;
		if (!FCabBuilt::Read(*FCabContent::Current(), Build, Built, Why) || !FCabFlightNumbers::Read(*FCabContent::Current(), Built, Flight, Why)) { AddError(Why); return false; }
		int32 Tried = 0, Held[2] = {};
		double Slowest = 0, Wide = 0, WideBoost = 0, High[2] = {};
		for (int32 a = 0; a < Lines.Num(); ++a)
		{
			if (!Lines[a].bOfficial || Lines[a].Path.LengthM() < 400 || Lines[a].Path.Places.Num() > 2) { continue; }
			for (const int32 b : Map.Network.Points()[Lines[a].To].Lines)
			{
				const FCabLaneWay From{ a, true }, Onto{ b, Lines[b].From == Lines[a].To };
				if (a == b || !Lines[b].bOfficial || Lines[b].Path.LengthM() < 400 || (Lines[b].bOneWay && !Onto.bForwards) || Map.Network.IsHard(From, Onto) || !Map.Network.Ramp(From, Onto).IsSet() || Map.Network.BendDeg(From, Onto) < 40) { continue; }
				FCabRoute Route;
				FCabRouteLeg Leg;
				Leg.Line = a;
				Leg.bForwards = true;
				Route.Legs.Add(Leg);
				Leg.Line = b;
				Leg.bForwards = Onto.bForwards;
				Route.Legs.Add(Leg);
				const FCabRamp& Ramp = Map.Network.Ramp(From, Onto);
				const FCabLaneTrip Trip{ {}, From, Onto };
				++Tried;
				for (int32 Boosts = 0; Boosts < 2; ++Boosts)
				{
					FCabFlightModel Cab(Flight);
					FCabLaneAssist Assist(Map.Assist);
					FVector Way;
					Cab.State.Speed = Flight.TopMs;
					Cab.State.Place = Trip.At(Map.Network, Lines[a].Path.LengthM() - 280, Way);
					Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
					bool bHeld = false, bAlways = true;
					double Least = 1e9;
					for (int32 i = 0; i < 60 * 14; ++i)
					{
						FCabFlightInput In;
						In.Accelerate = 1;
						In.bBoost = Boosts && i > 60;
						Assist.Step(Map.Network, Cab.State, Flight, &Route, In);
						Cab.Moved(Cab.State.Place + Cab.Step(In));
						if (bHeld && !Assist.IsHolding()) { bAlways = false; break; }
						bHeld |= Assist.IsHolding();
						Least = FMath::Min(Least, Cab.State.Speed);
						if (bHeld && Assist.HeldLine() == a)
						{
							const FVector Off = Cab.State.Place - Trip.At(Map.Network, Trip.AlongOf(Map.Network, Cab.State.Place), Way);
							double& Most = Boosts ? WideBoost : Wide;
							Most = FMath::Max(Most, Off.Size2D());
							High[Boosts] = FMath::Max(High[Boosts], FMath::Abs(Off.Z));
						}
						if (Assist.HeldLine() == b && FVector::Dist(Cab.State.Place, Ramp.Corner) > Ramp.CutM + 40) { break; }
					}
					Held[Boosts] += bHeld && bAlways && Assist.HeldLine() == b;
					if (!Boosts) { Slowest += Least; }
				}
			}
		}
		Slowest *= 3.6 / FMath::Max(1, Tried);
		UE_LOG(LogTemp, Display, TEXT("Lane keeper %d: held %d of %d, in a boost %d. Slowest in a curve %.0f km/h on average. Furthest from the way %.1f m, in a boost %.1f m. In height %.1f and %.1f m"), Tier, Held[0], Tried, Held[1], Slowest, Wide, WideBoost, High[0], High[1]);
		TestEqual("It holds every curve", Held[0], Tried);
		TestTrue("No wider", Wide < 9);
		TestTrue("Faster than the tier before", Slowest > Before + (Tier ? 3 : 0));
		TestEqual("A boost lets go until the last tier", Held[1], Tier < 3 ? 0 : Tried);
		if (Tier == 3) { TestTrue("It stays close in a boost too", WideBoost < 9 && High[1] < High[0] + 3); }
		Before = Slowest;
	}
	return true;
}

// cabs-and-garage.md, Cousin Vik's Shortcuts.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabShortcutTest, "CabChase.CabRoutes.Guide.ShortcutsTakeNoNoticeOfRoads", Flags)
bool FCabShortcutTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	const FVector From = Map.Point(TEXT("noodle_heights_hub")), To = From + FVector(1500, 900, 200);
	// A wall in the way, open at its sides
	const FBox Wall(From + FVector(600, -200, -2000), From + FVector(640, 900, 2000));
	double WrongAt = -1; // How far from the real place it noticed its mistake
	auto Trip = [&](double Wrong, bool bWall, TArray<FCabGuideLine>& Said)
	{
		FCabGuideNumbers Numbers = Map.Guide;
		Numbers.WrongShare = Wrong;
		FCabGuide Guide(Map.Finder, Numbers);
		if (bWall) { Guide.Clear = [Wall](const FVector& A, const FVector& B) { return !FMath::LineBoxIntersection(Wall.ExpandBy(5), A, B, B - A) && !Wall.ExpandBy(5).IsInside(A); }; }
		else { Guide.Clear = [](const FVector&, const FVector&) { return true; }; }
		Guide.Shortcut(true);
		Guide.GoTo(To, TEXT("There"));
		FVector Here = From;
		double Flown = 0;
		for (int32 i = 0; i < 3000 && !Has(Said, "arrived"); ++i)
		{
			Guide.Update(Map.Network, Here, 0, 40, 0.1, Said);
			if (WrongAt < 0 && Has(Said, "wrong")) { WrongAt = FVector::Dist(Here, To); }
			if (bWall && Wall.IsInside(Here)) { AddError(TEXT("It leads through a wall")); break; }
			const FVector Next = Guide.Route().Path.At(Guide.AlongM() + 6);
			const FVector Step = (Next - Here).GetClampedToMaxSize(4);
			Here += Step;
			Flown += Step.Size();
			TestTrue("Never along a road", Guide.Route().Legs.IsEmpty() && Guide.Route().Turns.IsEmpty());
		}
		return Flown;
	};
	const double Straight = FVector::Dist(From, To);
	TArray<FCabGuideLine> Said;
	const double Open = Trip(0, false, Said);
	TestTrue(FString::Printf(TEXT("Straight there: %.0f of %.0f m"), Open, Straight), Has(Said, "arrived") && Open < Straight * 1.05 && !Has(Said, "off_route"));
	Said.Reset();
	const double Round = Trip(0, true, Said);
	TestTrue(FString::Printf(TEXT("Round a wall: %.0f m"), Round), Has(Said, "arrived") && Round < Straight * 1.8);
	// From a place with its nose against the wall, where the cab itself has no room
	{
		FCabGuideNumbers Numbers = Map.Guide;
		Numbers.WrongShare = 0;
		FCabGuide Guide(Map.Finder, Numbers);
		Guide.Clear = [Wall](const FVector& A, const FVector& B) { return !Wall.ExpandBy(5).IsInside(A) && (A.Equals(B) || !FMath::LineBoxIntersection(Wall.ExpandBy(5), A, B, B - A)); };
		Guide.Shortcut(true);
		Guide.GoTo(To, TEXT("There"));
		TArray<FCabGuideLine> None;
		Guide.Update(Map.Network, FVector(Wall.Min.X - 2, From.Y + 300, From.Z), 0, 0, 0.1, None);
		for (double At = 0; At < 120; At += 5) { TestFalse("Not through the wall in front of it", Wall.IsInside(Guide.Route().Path.At(At))); }
	}
	// The wrong place lies in any direction. Just behind the real one, the cab arrives before anybody notices, so that it takes a few trips
	double Wrong = 0;
	for (int32 i = 0; i < 12 && WrongAt < 0; ++i)
	{
		Said.Reset();
		Wrong = Trip(1, false, Said);
		TestTrue(TEXT("There in the end, wherever he sent it"), Has(Said, "arrived"));
	}
	TestTrue(FString::Printf(TEXT("Wrong first, and then there: %.0f m"), Wrong), Has(Said, "wrong") && Has(Said, "arrived"));
	TestTrue(FString::Printf(TEXT("It was wrong by as much as it should be: %.0f m"), WrongAt), FMath::Abs(WrongAt - Map.Guide.WrongM) <= Map.Guide.SeesWrongM + 1);
	return true;
}

// flight-feel.md, Speed colours: whoever stays in the green keeps to the lane.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSpeedSignTest, "CabChase.CabRoutes.LaneAssist.KnowsTheRightSpeed", Flags)
bool FCabSpeedSignTest::RunTest(const FString&)
{
	FMap Map(*this);
	if (!Map.bReady) { return false; }
	Map.Network.SetAir([](const FVector&, const FVector&) { return true; });
	const TArray<FCabRouteLine>& Lines = Map.Network.Lines();
	int32 Tried = 0, Curves = 0, Green = 0;
	double Slowed = 0, Furthest = 0, Slowest = 1000;
	for (const TCHAR* Which : { TEXT("brick"), TEXT("hackney"), TEXT("comet") })
	{
		FCabFlightNumbers Flight;
		FString Why;
		if (!TestTrue(Why, FCabFlightNumbers::Read(*FCabContent::Current(), Which, Flight, Why))) { return false; }
		for (int32 a = 0; a < Lines.Num(); ++a) for (const int32 b : Map.Network.Points()[Lines[a].To].Lines)
		{
			// Every turn at a junction, as tight as it is
			const FCabLaneWay From{ a, true }, Onto{ b, Lines[b].From == Lines[a].To };
			if (a == b || !Lines[a].bOfficial || !Lines[b].bOfficial || Lines[a].Path.LengthM() < 300 || (Lines[b].bOneWay && !Onto.bForwards) || Map.Network.IsHard(From, Onto) || !Map.Network.Ramp(From, Onto).IsSet()) { continue; }
			FCabRoute Route;
			FCabRouteLeg Leg;
			Leg.Line = a;
			Leg.bForwards = true;
			Route.Legs.Add(Leg);
			Leg.Line = b;
			Leg.bForwards = Onto.bForwards;
			Route.Legs.Add(Leg);
			FCabFlightModel Cab(Flight);
			FCabLaneAssist Assist(Map.Assist);
			const FCabLaneTrip Trip{ {}, From, Onto };
			FVector Way;
			Cab.State.Place = Trip.At(Map.Network, Lines[a].Path.LengthM() - 250, Way);
			if (Way.Size2D() < 0.7) { continue; }
			Cab.State.Speed = Lines[a].SpeedMs;
			Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
			++Tried;
			double Now = 0, Sign = 0;
			bool bCurve = false, bAny = false;
			for (int32 i = 0; i < 60 * 12; ++i)
			{
				// It speeds up in the green, and brakes above it
				if (i % 6 == 0 && !Assist.SafeSpeed(Map.Network, Cab.State, Flight, &Route, Now, Sign, bCurve)) { break; }
				bAny |= bCurve;
				FCabFlightInput In;
				In.Accelerate = Cab.State.Speed < Now ? 1 : 0;
				In.Brake = Cab.State.Speed > Now ? 1 : 0;
				Assist.Step(Map.Network, Cab.State, Flight, &Route, In);
				if (In.MostTurnMs > 0) { Slowed = FMath::Max(Slowed, Cab.State.Speed - In.MostTurnMs); }
				Cab.Moved(Cab.State.Place + Cab.Step(In));
				if (Assist.IsHolding() && i > 60)
				{
					// The closest place of the way. Beside a bend, counting along the lines gives another one
					const double Along = Assist.Trip().AlongOf(Map.Network, Cab.State.Place);
					double Off = 1000;
					for (double M = FMath::Max(0.0, Along - 24); M <= Along + 24; M += 2) { Off = FMath::Min(Off, FVector::Dist2D(Cab.State.Place, Assist.Trip().At(Map.Network, M, Way))); }
					Furthest = FMath::Max(Furthest, Off);
				}
				Slowest = FMath::Min(Slowest, Now);
				Green += Cab.State.Speed <= Now + 0.3;
			}
			Curves += bAny;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Speed sign: %d flights, a curve sign in %d. Lane assist had to take off %.0f km/h at most, slowest sign %.0f km/h, furthest from the lane %.1f m, green %.0f%% of the time"), Tried, Curves, Slowed * 3.6, Slowest * 3.6, Furthest, 100.0 * Green / FMath::Max(1, Tried * 720));
	TestTrue("There are flights and curves", Tried > 50 && Curves > 0);
	TestTrue("In the green, lane assist hardly has to slow the cab", Slowed * 3.6 < 15);
	TestTrue("and it stays in the lane", Furthest < 8);
	return true;
}

// flight-feel.md, Lane assist: where many lanes meet it picks one and keeps to it. Whoever lets go of the stick there is not thrown about.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLaneAssistBusyTest, "CabChase.CabRoutes.LaneAssist.PicksOneLaneWhereManyMeet", Flags)
bool FCabLaneAssistBusyTest::RunTest(const FString&)
{
	FMap Map(*this);
	if (!Map.bReady) { return false; }
	Map.Network.SetAir([](const FVector&, const FVector&) { return true; });
	const TArray<FCabRouteLine>& Lines = Map.Network.Lines();
	FRandomStream Dice(11);
	for (int32 How = 0; How < 5; ++How) // Hands off, with the GPS, with a push after 3 seconds, and hands off in the slowest and the fastest cab
	{
		FCabFlightNumbers Flight = Map.Flight;
		FString Why;
		if (How > 2 && !TestTrue(Why, FCabFlightNumbers::Read(*FCabContent::Current(), How == 3 ? TEXT("brick") : TEXT("comet"), Flight, Why))) { return false; }
		int32 Trips = 0, Joined = 0, Again = 0, Thrown = 0, Jumped = 0;
		double Waste = 0, Worst = 0;
		for (int32 p = 0; p < Map.Network.Points().Num(); ++p)
		{
			const FCabRoutePoint& Point = Map.Network.Points()[p];
			TArray<int32> Near;
			for (const int32 One : Point.Lines) { if (Lines[One].bOfficial && Lines[One].Path.LengthM() > 200) { Near.Add(One); } }
			if (Near.Num() < 3) { continue; }
			for (int32 Try = 0; Try < 4; ++Try)
			{
				const FCabRouteLine& On = Lines[Near[Dice.RandHelper(Near.Num())]];
				const bool bTo = On.To == p;
				FVector Way;
				const double Back = Dice.FRandRange(10, 90);
				FVector Place = On.Path.At(bTo ? On.Path.LengthM() - Back : Back, &Way);
				if (!bTo) { Way = -Way; }
				if (Way.Size2D() < 0.7) { continue; }
				Place += CabLane::Right(Way) * Dice.FRandRange(-6, 14) + FVector(0, 0, Dice.FRandRange(-12, 12));
				FCabFlightModel Cab(Flight);
				Cab.State.Place = Place;
				Cab.State.Speed = Dice.FRandRange(60, 200) / 3.6;
				Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)) + Dice.FRandRange(-35, 35);
				FCabLaneAssist Assist(Map.Assist);
				FCabGuide Guide(Map.Finder, Map.Guide);
				const FVector Goal = Map.Network.Points()[Dice.RandHelper(Map.Network.Points().Num())].Place;
				if (How == 1) { Guide.GoTo(Goal, TEXT("There")); }
				int32 Was = INDEX_NONE, Holds = 0, Swings = 0;
				double Side = 0, SideAt = -10, Turned = 0, Net = 0;
				for (int32 i = 0; i < 60 * 9; ++i)
				{
					const double T = i / 60.0;
					TArray<FCabGuideLine> Words;
					if (How == 1 && i % 6 == 0) { Guide.Update(Map.Network, Cab.State.Place, Cab.State.Travel, Cab.State.Speed, 0.1, Words); }
					FCabFlightInput In;
					In.Accelerate = Cab.State.Speed < 40 ? 0.7 : 0.3;
					const bool bPushes = How == 2 && T > 3 && T < 3.6;
					if (bPushes) { In.Steer = Try % 2 ? 0.8 : -0.8; }
					const double Nose = Cab.State.Nose;
					Assist.Step(Map.Network, Cab.State, Flight, How == 1 && Guide.Route().IsSet() ? &Guide.Route() : nullptr, In);
					Cab.Moved(Cab.State.Place + Cab.Step(In));
					const int32 Is = Assist.HeldLine();
					if (Is != INDEX_NONE && Was == INDEX_NONE) { ++Holds; }
					Was = Is;
					const double Turn = CabFlight::TurnBetween(Nose, Cab.State.Nose);
					if (!bPushes) { Turned += FMath::Abs(Turn); Net += Turn; }
					if (FMath::Abs(In.Steer) > 0.5 && !bPushes)
					{
						if (Side * In.Steer < 0 && T - SideAt < 1.5) { ++Swings; }
						Side = In.Steer;
						SideAt = T;
					}
				}
				++Trips;
				Joined += Holds > 0;
				Again += Holds > (How == 2 ? 2 : 1);
				Thrown += Swings > 1;
				const double Lost = Turned - FMath::Abs(Net);
				Waste += Lost;
				Jumped += Lost > 60;
				Worst = FMath::Max(Worst, Lost);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("Where lanes meet, case %d: %d trips, %d joined, %d let go and joined again, %d swung more than once, %d turned over 60 degrees for nothing, mean %.0f, worst %.0f"), How, Trips, Joined, Again, Thrown, Jumped, Waste / FMath::Max(1, Trips), Worst);
		TestTrue("There are trips, and most join a lane", Trips > 200 && Joined > Trips * 0.45);
		TestEqual("It never lets go and grabs another lane by itself", Again, 0);
		TestTrue("It does not swing to and fro", Thrown <= Trips * 0.01);
		TestTrue("It hardly ever turns the cab for nothing", Jumped <= Trips * 0.03);
	}
	return true;
}

// flight-feel.md, Lane assist: small moves of the mouse stay in the lane, and a clear swing leaves it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLaneAssistMouseTest, "CabChase.CabRoutes.LaneAssist.HoldsAPointingPlayerUntilTheySwing", Flags)
bool FCabLaneAssistMouseTest::RunTest(const FString&)
{
	const FMap Map(*this);
	FCabPointNumbers Point;
	FString Why;
	if (!Map.bReady || !TestTrue("The mouse has numbers", FCabPointNumbers::Read(*FCabContent::Current(), Point, Why))) { return false; }
	const FCabRouteLine& Lane = Map.Network.Lines()[Map.Network.FindLine(TEXT("MID_NH_L005"))];
	FVector Way;
	const FVector Middle = Lane.Path.At(300, &Way); // Level here, away from the junctions
	const double Heading = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));

	FCabFlightModel Cab(Map.Flight);
	FCabPointer Mouse;
	FCabLaneAssist Assist(Map.Assist);
	auto Start = [&](double AsideM, double Turned)
	{
		Cab.State = FCabFlightState();
		Cab.State.Place = Middle + CabLane::Right(Way) * AsideM;
		Cab.State.Nose = Cab.State.Travel = Heading + Turned;
		Cab.State.Speed = 80 / 3.6;
		Mouse.Reset(Cab.State);
		Assist = FCabLaneAssist(Map.Assist);
	};
	// As ACabPawn does it. The mouse turns the view by so many degrees a second, left and up positive
	auto Fly = [&](double Seconds, FVector2D DegS = FVector2D::ZeroVector)
	{
		for (double T = 0; T < Seconds; T += Map.Flight.StepS)
		{
			Mouse.Move(FVector2D(-DegS.X, DegS.Y) * Map.Flight.StepS / Point.DegPerPixel, false, Cab.State, Point);
			FCabFlightInput In;
			In.Accelerate = 0.5;
			Mouse.Fly(In, false, false, Cab.State, Map.Flight, Point);
			FCabFlightInput Held = In;
			const bool bHeld = Assist.StepPointed(Map.Network, Cab.State, Map.Flight, nullptr, Mouse, DegS.IsZero(), Held);
			const double Off = CabFlight::TurnBetween(Cab.State.Nose, Mouse.Heading);
			Cab.Moved(Cab.State.Place + Cab.Step(bHeld ? Held : In));
			if (bHeld) { Mouse.Heading = FMath::UnwindDegrees(Cab.State.Nose + Off); }
		}
	};
	auto Aside = [&] { double Along = 0; Lane.Path.Nearest(Cab.State.Place, Along); return FVector::Dist2D(Cab.State.Place, Lane.Path.At(Along)); };
	auto Pointed = [&] { return FMath::Abs(CabFlight::TurnBetween(Cab.State.Nose, Mouse.Heading)); };

	Start(5, 12); // Further out is the second lane
	Fly(5);
	TestTrue("It joined from the side", Assist.IsHolding());
	TestEqual("On its own side of the lane", Aside(), CabLane::AsideM(Lane), 1.0);

	Start(CabLane::AsideM(Lane), 0);
	Fly(1);
	for (int32 i = 0; i < 4; ++i)
	{
		Fly(0.1, FVector2D(i % 2 ? 80 : -80, 30));
		Fly(0.2);
	}
	TestTrue("A restless hand stays in the lane", Assist.IsHolding());
	Fly(2.5);
	TestTrue("Still held", Assist.IsHolding());
	TestTrue("And points ahead again", Pointed() < 1 && FMath::Abs(Mouse.Pitch) < 1);
	TestEqual("Back in its place", Aside(), CabLane::AsideM(Lane), 1.0);

	Fly(0.2, FVector2D(150, 0)); // To the left, where there is no lane to change to
	TestFalse("A clear swing leaves at once", Assist.IsHolding());
	const double Wanted = Mouse.Heading;
	Fly(1);
	TestFalse("It does not grab again at once", Assist.IsHolding());
	TestEqual("The cab went where the player pointed", CabFlight::TurnBetween(Wanted, Cab.State.Nose), 0.0, 2.0);

	// The developer: "I am unable to stick to the outer lane so it makes overtaking difficult."
	Start(CabLane::AsideM(Lane), 0);
	Fly(1);
	Fly(0.2, FVector2D(-120, 0));
	Fly(4);
	TestTrue("A swing to the lane beside changes to it", Assist.IsHolding() && Assist.HeldRow() == 1);
	TestEqual("and stays there", Aside(), CabLane::AsideM(Lane) + Lane.RowAside(1), 1.0);
	Fly(0.2, FVector2D(120, 0));
	Fly(4);
	TestTrue("And back", Assist.IsHolding() && Assist.HeldRow() == 0);

	Start(CabLane::AsideM(Lane), 0);
	Fly(1);
	Fly(0.25, FVector2D(0, -150));
	TestFalse("Diving out of it works too", Assist.IsHolding());

	Start(CabLane::AsideM(Lane), 0);
	Fly(1);
	Fly(2, FVector2D(12, 0));
	TestFalse("So does a slow turn that goes on", Assist.IsHolding());

	// Before a junction, a swing towards an exit takes it, with the mouse and with the right stick
	int32 Tried = 0, Took = 0;
	for (int32 a = 0; a < Map.Network.Lines().Num() && Tried < 60; ++a)
	{
		const FCabRouteLine& Its = Map.Network.Lines()[a];
		if (!Its.bOfficial || Its.Path.LengthM() < 400 || Its.Path.Places.Num() > 2) { continue; }
		for (const int32 b : Map.Network.Points()[Its.To].Lines)
		{
			const FCabLaneWay From{ a, true }, Onto{ b, Map.Network.Lines()[b].From == Its.To };
			if (a == b || !Map.Network.Lines()[b].bOfficial || Map.Network.Lines()[b].Path.LengthM() < 400 || (Map.Network.Lines()[b].bOneWay && !Onto.bForwards) || Map.Network.IsHard(From, Onto)) { continue; }
			const FCabRamp& Ramp = Map.Network.Ramp(From, Onto);
			if (!Ramp.IsSet() || Map.Network.BendDeg(From, Onto) < 50) { continue; }
			const double Left = FVector::DotProduct(Ramp.Side, CabLane::Right(Ramp.In)) > 0 ? -1 : 1;
			FVector On;
			Start(0, 0);
			Cab.State.Speed = 100 / 3.6;
			Cab.State.Place = FCabLaneTrip{ {}, From, Onto }.At(Map.Network, Its.Path.LengthM() - Ramp.CutM - 80, On);
			Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(On.Y, On.X));
			Mouse.Reset(Cab.State);
			Fly(1.2);
			Fly(0.5, FVector2D(90 * Left, 0));
			Fly(5);
			++Tried;
			const double Turned = CabFlight::TurnBetween(FMath::RadiansToDegrees(FMath::Atan2(On.Y, On.X)), Cab.State.Travel) * Left;
			Took += Assist.IsHolding() && Assist.HeldLine() != a && Turned > 15;
			break;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("A swing took the exit %d of %d times"), Took, Tried);
	TestTrue("A swing before a junction takes the exit", Tried > 20 && Took >= Tried * 0.95);
	return true;
}

// The developer: "There should not be sharp turns, the vehicles don't work that way." Every bend is a curve now.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRampTest, "CabChase.CabRoutes.Ramps.NoRouteHasACorner", Flags)
bool FCabRampTest::RunTest(const FString&)
{
	FMap Map(*this);
	if (!Map.bReady) { return false; }
	const FCabRampNumbers& Tuned = Map.Network.RampTuning();
	const FCabRamp Wide = FCabRamp::Make(FVector::ZeroVector, FVector(1, 0, 0), FVector(0, 1, 0), 500, Tuned, [](const FVector&, const FVector&) { return true; });
	FVector Way;
	TestTrue("It begins on the one road", Wide.At(0, &Way).Equals(FVector(-Wide.CutM, 0, 0), 0.01) && Way.Equals(FVector(1, 0, 0), 0.001));
	TestTrue("and ends on the other", Wide.At(1, &Way).Equals(FVector(0, Wide.CutM, 0), 0.01) && Way.Equals(FVector(0, 1, 0), 0.001));
	TestEqual("As wide as it should be", Wide.RadiusM, FMath::Max(Tuned.RadiusM, Tuned.GentleM), 0.01);
	TestTrue("Without a look at the buildings it stays about in the lane", FCabRamp::Make(FVector::ZeroVector, FVector(1, 0, 0), FVector(0, 1, 0), 500, Tuned, nullptr).At(0.5).Size() <= Tuned.LooseM + 0.01);

	int32 Corners = 0, Bends = 0, Sharp = 0, Trips = 0;
	Map.Network.SetAir([](const FVector&, const FVector&) { return true; });
	const FVector From = Map.Point(TEXT("noodle_heights_hub"));
	for (const FCabRoutePoint& One : Map.Network.Points())
	{
		if (One.Place.Equals(From, 1) || !One.Lines.ContainsByPredicate([&](int32 Line) { return Map.Network.Lines()[Line].bOfficial; })) { continue; }
		const FCabRoute Route = Map.Finder.Find(Map.Network, From, {}, One.Place);
		++Trips;
		for (int32 i = 2; i < Route.Path.Places.Num(); ++i)
		{
			const FVector A = (Route.Path.Places[i - 1] - Route.Path.Places[i - 2]).GetSafeNormal(), B = (Route.Path.Places[i] - Route.Path.Places[i - 1]).GetSafeNormal();
			const double Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1.0, 1.0)));
			++Bends;
			if (Deg <= 20) { continue; } // Climbing gently counts too
			// At a turn too sharp for a ramp, for want of any other way
			bool bHard = Deg > Tuned.SharpDeg;
			for (int32 k = 1; k < Route.Legs.Num(); ++k)
			{
				const FCabRouteLeg& Before = Route.Legs[k - 1];
				const FCabRouteLeg& Then = Route.Legs[k];
				bHard |= FMath::Abs(Route.Path.Along[i - 1] - Then.FromM) < 40 && Map.Network.BendDeg({ Before.Line, Before.bForwards }, { Then.Line, Then.bForwards }) > Tuned.SharpDeg;
			}
			Corners += !bHard;
			if (!bHard) { UE_LOG(LogTemp, Display, TEXT("CORNER to %s: %.0f deg at %s, %s, %s"), *One.Id, Deg, *Route.Path.Places[i - 2].ToCompactString(), *Route.Path.Places[i - 1].ToCompactString(), *Route.Path.Places[i].ToCompactString()); }
		}
		for (int32 k = 1; k < Route.Legs.Num(); ++k) { if (FMath::Min(Route.Legs[k - 1].ToM - Route.Legs[k - 1].FromM, Route.Legs[k].ToM - Route.Legs[k].FromM) < 1) { continue; } const FCabLaneWay A{ Route.Legs[k - 1].Line, Route.Legs[k - 1].bForwards }, B{ Route.Legs[k].Line, Route.Legs[k].bForwards }; if (Map.Network.BendDeg(A, B) > Tuned.SharpDeg) { ++Sharp; UE_LOG(LogTemp, Display, TEXT("SHARP to %s: %s to %s"), *One.Id, *Map.Network.Lines()[A.Line].Id, *Map.Network.Lines()[B.Line].Id); } }
		TestTrue("There is a time for every place", Route.SecondsAt.Num() == Route.Path.Places.Num());
		for (int32 i = 1; i < Route.SecondsAt.Num(); ++i) { if (Route.SecondsAt[i] < Route.SecondsAt[i - 1] - 1e-6) { AddError(TEXT("Time runs backwards")); break; } }
	}
	UE_LOG(LogTemp, Display, TEXT("%d trips, %d small bends, %d corners, %d too sharp for a ramp"), Trips, Bends, Corners, Sharp);
	TestEqual("No corners", Corners, 0);
	TestTrue("Hardly any that are too sharp", Sharp <= Trips / 10);
	return true;
}

// The cab stuttered before a lift's exit: it braked for the road below and for whoever had just turned out, 1 January 2027
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLiftExitTest, "CabChase.CabRoutes.Columns.LeaveWithoutAStutter", Flags)
bool FCabLiftExitTest::RunTest(const FString&)
{
	const FVector Down(0, 0, -1);
	auto Most = [&](const FVector& To, const FVector& Velocity, double UntilM = 200) { return FCabLaneAssist::Behind(To, Velocity, Down, UntilM, 25); };
	TestEqual("Somebody in the lift is followed", Most({ 0, 0, -36 }, { 0, 0, -20 }), 30.0);
	TestEqual("and somebody who stands there stopped for", Most({ 2, 0, -11 }, FVector::ZeroVector), 0.0);
	TestTrue("A small swing aside is not leaving", Most({ 1, 0, -36 }, { 1, 0, -20 }) < 100);
	TestTrue("Crossing traffic is gone in time", Most({ 0, 0, -50 }, { 20, 0, 0 }) > 1000);
	TestTrue("but not if it is right there", Most({ 0, 0, -11 }, { 20, 0, 0 }) < 1);
	TestTrue("Nobody below the exit counts", Most({ 0, 0, -54 }, FVector::ZeroVector, 39) > 1000);

	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	const FCabRouteLine* Line = Map.Network.Lines().FindByPredicate([](const FCabRouteLine& One) { return One.Id == TEXT("GLA_XX_L037"); });
	if (!TestNotNull("The lift", Line)) { return false; }
	FVector Way;
	FCabFlightModel Cab(Map.Flight);
	Cab.State.Place = CabLane::Spot(*Line, true, 10, &Way);
	Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	Cab.State.Speed = 80 / 3.6;
	FCabLaneAssist Assist(Map.Assist);
	// Somebody ahead goes slowly until 45 m before the exit, and turns out
	double Left = 1000, Lowest = 1000, Gained = 0;
	Assist.MostBehind = [&](const FVector&, const FVector&, double UntilM, double) { Left = UntilM; return UntilM > 57 && UntilM < 150 ? 20.0 : UE_DOUBLE_BIG_NUMBER; };
	bool bOut = false;
	for (double T = 0; T < 80 && !bOut; T += Map.Flight.StepS)
	{
		FCabFlightInput In;
		double Along = 0;
		Line->Path.Nearest(Cab.State.Place, Along);
		In.Accelerate = Cab.State.Speed < 80 / 3.6 && Along < Line->ColumnFromM - 60 ? 0.6 : 0;
		Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, In);
		Cab.Moved(Cab.State.Place + Cab.Step(In));
		const double Has = FMath::Abs(Cab.State.Rise);
		if (Left < 57 && In.bLift) { Lowest = FMath::Min(Lowest, Has); Gained = FMath::Max(Gained, Has - Lowest); }
		bOut = Along > Line->ColumnToM && FVector::Dist2D(Cab.State.Place, Line->Path.At(Line->ColumnToM)) > 40;
	}
	TestTrue("It comes out", bOut);
	TestTrue(FString::Printf(TEXT("and only slows down before that: it gained %.1f m/s"), Gained), Lowest < 100 && Gained < 1);
	return true;
}

// city-map.md, Official ways between layers: a lane straight up and one straight down, and lane assist carries the cab from level to level.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabClimbTest, "CabChase.CabRoutes.Columns.CarryBetweenTheLevels", Flags)
bool FCabClimbTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	int32 Up = 0, Down = 0;
	for (int32 i = 0; i < Map.Network.Lines().Num(); ++i)
	{
		const FCabRouteLine& Line = Map.Network.Lines()[i];
		if (Line.Kind != TEXT("ramp")) { continue; }
		TestTrue(Line.Id + TEXT(" is a column for one way"), Line.IsColumn() && Line.bOneWay);
		FVector Way;
		Line.Path.At((Line.ColumnFromM + Line.ColumnToM) / 2, &Way);
		TestTrue(Line.Id + TEXT(" is upright"), FMath::Abs(Way.Z) > 0.999);
		const bool bUp = Way.Z > 0;
		(bUp ? Up : Down)++;

		// The player accelerates only on the way there. In the second round they brake in the column, and in the third somebody ahead goes slowly
		// Then they come in from the side, near its edge, and let go of everything or hold the way it goes. In the last they stand at its very beginning
		for (int32 Round = 0; Round < 6; ++Round)
		{
			FCabFlightModel Cab(Map.Flight);
			Cab.State.Place = CabLane::Spot(Line, true, 10, &Way);
			Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
			Cab.State.Speed = 80 / 3.6;
			if (Round > 2)
			{
				Cab.State.Place = Line.Path.At(FMath::Lerp(Line.ColumnFromM, Line.ColumnToM, 0.3)) + FVector(5, 5, 0);
				if (Round == 5) { Cab.State.Place.Z = CabLane::Spot(Line, true, 100).Z; }
				Cab.State.Nose = Cab.State.Travel = Cab.State.Nose + 90;
				Cab.State.Speed = Round == 4 ? 30 / 3.6 : 0;
			}
			FCabLaneAssist Assist(Map.Assist);
			if (Round == 2) { Assist.MostBehind = [](const FVector&, const FVector&, double, double) { return 9.0; }; }
			double Furthest = 0, Fastest = 0, Before = 0, Took = 0;
			for (double T = 0; T < 80 && !Took; T += Map.Flight.StepS)
			{
				FCabFlightInput In;
				double Along = 0;
				Line.Path.Nearest(Cab.State.Place, Along);
				const bool bIn = Along > Line.ColumnFromM && Along < Line.ColumnToM;
				In.Accelerate = Cab.State.Speed < 80 / 3.6 && Along < Line.ColumnFromM - 60 ? 0.6 : 0;
				In.Brake = Round == 1 && bIn && Along > FMath::Lerp(Line.ColumnFromM, Line.ColumnToM, 0.25) ? 1 : 0;
				if (Round == 4 && bIn && T < 10) { In.Climb = bUp ? 1 : -1; }
				Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, In);
				Cab.Moved(Cab.State.Place + Cab.Step(In));
				const double Off = FVector::Dist(Cab.State.Place, Line.Path.At(Along) + FVector(0, 0, Line.RiseM(true, Along)));
				if (T > 2 && bIn) { Furthest = FMath::Max(Furthest, FVector::Dist2D(Cab.State.Place, Line.Path.At(Along))); }
				else if (T > 2) { Before = FMath::Max(Before, Off); }
				Fastest = FMath::Max(Fastest, FMath::Abs(Cab.State.Rise));
				if (Along > Line.ColumnToM && FVector::Dist2D(Cab.State.Place, Line.Path.At(Line.ColumnToM)) > 55) { Took = T; }
			}
			if (Round == 1)
			{
				TestTrue(Line.Id + TEXT(": the brake stops it in the column"), !Took && FMath::Abs(Cab.State.Rise) < 1 && FMath::Abs(Cab.State.Speed) < 1);
				continue;
			}
			if (Round == 2)
			{
				TestTrue(Line.Id + TEXT(": it stays behind whoever is ahead"), Fastest < 9.5 && Fastest > 8);
				continue;
			}
			if (!Took) { double Along = 0; Line.Path.Nearest(Cab.State.Place, Along); UE_LOG(LogTemp, Display, TEXT("%s ends at %.0f of %.0f to %.0f of %.0f m, %s, %.0f m/s, holds %d which is %s, rides %.0f"), *Line.Id, Along, Line.ColumnFromM, Line.ColumnToM, Line.Path.LengthM(), *Cab.State.Place.ToString(), Cab.State.Speed, Assist.HeldLine(), Assist.IsHolding() ? *Map.Network.Lines()[Assist.HeldLine()].Id : TEXT("none"), Cab.State.Rise); }
			UE_LOG(LogTemp, Display, TEXT("%s: %s in %.0f s, at most %.1f m from its middle and %.1f m outside it, %.0f m/s"), *Line.Id, bUp ? TEXT("up") : TEXT("down"), Took, Furthest, Before, Fastest);
			TestTrue(Line.Id + TEXT(" carries the cab to the other level"), Took > 0);
			TestTrue(Line.Id + TEXT(": it stays inside"), Furthest < Line.WidthM / 2);
			TestTrue(Line.Id + TEXT(": lawfully"), Fastest < Line.ColumnMs * 1.02);
		}
	}
	{
		// Whoever crosses one fast is not stopped, and whoever pushes the other way is not carried
		const FCabRouteLine& Line = *Map.Network.Lines().FindByPredicate([](const FCabRouteLine& One) { return One.IsColumn(); });
		const FVector Middle = Line.Path.At((Line.ColumnFromM + Line.ColumnToM) / 2);
		for (const bool bFast : { true, false })
		{
			FCabFlightModel Cab(Map.Flight);
			Cab.State.Place = Middle - FVector(bFast ? 12 : 0, 0, 0);
			Cab.State.Speed = bFast ? 120 / 3.6 : 0;
			FCabFlightInput In;
			In.Accelerate = bFast ? 1 : 0;
			In.Climb = bFast ? 0 : Line.Path.Places.Last().Z > Middle.Z ? -1 : 1;
			FCabLaneAssist Assist(Map.Assist);
			for (int32 i = 0; i < 30; ++i) { FCabFlightInput Now = In; Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, Now); Cab.Moved(Cab.State.Place + Cab.Step(Now)); TestFalse(bFast ? TEXT("Crossing fast") : TEXT("Pushing the other way"), Assist.IsHolding()); }
		}
	}
	{
		// The developer: they are hard to enter unless you get just the right angle. So from anywhere, at the speed of the traffic, while turning and looking elsewhere
		FCabPointNumbers Point;
		FString Why;
		TestTrue("The numbers of the mouse", FCabPointNumbers::Read(*FCabContent::Current(), Point, Why));
		int32 Tried = 0, Carried = 0;
		double Widest = 0;
		for (const FCabRouteLine& Line : Map.Network.Lines())
		{
			if (!Line.IsColumn()) { continue; }
			const double Goes = Line.Path.Places.Last().Z > Line.Path.Places[0].Z ? 1 : -1;
			for (int32 From = 0; From < 360; From += 45)
			{
				for (const double Kmh : { 20.0, 60.0, 95.0 })
				{
					for (const bool bMouse : { true, false })
					{
						FCabFlightModel Cab(Map.Flight);
						const double Turn = FMath::DegreesToRadians(From + 0.0);
						const FVector Way(FMath::Cos(Turn), FMath::Sin(Turn), 0), Middle = Line.Path.At(FMath::Lerp(Line.ColumnFromM, Line.ColumnToM, 0.15));
						Cab.State.Place = Middle - Way * 30 + FVector(-Way.Y, Way.X, 0) * 12;
						Cab.State.Nose = Cab.State.Travel = From;
						Cab.State.Speed = Kmh / 3.6;
						FCabPointer Mouse;
						Mouse.Reset(Cab.State);
						Mouse.Heading = FMath::UnwindDegrees(From - 25.0);
						Mouse.Pitch = -Goes * 10;
						FCabLaneAssist Assist(Map.Assist);
						const double Start = Cab.State.Place.Z;
						for (double T = 0; T < 12; T += Map.Flight.StepS)
						{
							FCabFlightInput In;
							if (bMouse) { Mouse.Fly(In, false, false, Cab.State, Map.Flight, Point); }
							else { In.Steer = T < 1.5 ? 0.7 : 0; }
							In.Accelerate = FVector::Dist2D(Cab.State.Place, Middle) > 15 && !Assist.IsHolding() ? 0.4 : 0;
							FCabFlightInput Held = In;
							bool bHeld = true;
							if (bMouse) { bHeld = Assist.StepPointed(Map.Network, Cab.State, Map.Flight, nullptr, Mouse, false, Held); }
							else { Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, Held); }
							Cab.Moved(Cab.State.Place + Cab.Step(bHeld ? Held : In));
							// A short one has carried it out at the other end by now
							const bool bInside = Cab.State.Place.Z > FMath::Min(Line.Path.Places[0].Z, Line.Path.Places.Last().Z) + 40 && Cab.State.Place.Z < FMath::Max(Line.Path.Places[0].Z, Line.Path.Places.Last().Z) - 40;
							if (Assist.IsHolding() && bInside) { Widest = FMath::Max(Widest, FVector::Dist2D(Cab.State.Place, Middle)); }
						}
						++Tried;
						const bool bUp = (Cab.State.Place.Z - Start) * Goes > 60;
						Carried += bUp;
						if (!bUp && Tried - Carried < 12) { UE_LOG(LogTemp, Display, TEXT("%s from %d at %.0f by %s: %.0f m, %.0f m away"), *Line.Id, From, Kmh, bMouse ? TEXT("mouse") : TEXT("stick"), (Cab.State.Place.Z - Start) * Goes, FVector::Dist2D(Cab.State.Place, Middle)); }
					}
				}
			}
		}
		UE_LOG(LogTemp, Display, TEXT("Entering lifts: %d of %d carried, never further than %.0f m from the middle"), Carried, Tried, Widest);
		TestTrue("From any side they carry the cab", Carried >= Tried * 0.95);
		TestTrue("in the room that is kept free", Widest < 24);
	}
	{
		// The developer: looking around in the lift must not stop it, because they need to see where they are
		const FCabRouteLine& Line = *Map.Network.Lines().FindByPredicate([](const FCabRouteLine& One) { return One.IsColumn(); });
		FCabPointNumbers Point;
		FString Why;
		TestTrue("The numbers of the mouse", FCabPointNumbers::Read(*FCabContent::Current(), Point, Why));
		FCabFlightModel Cab(Map.Flight);
		Cab.State.Place = Line.Path.At(FMath::Lerp(Line.ColumnFromM, Line.ColumnToM, 0.1));
		FCabPointer Mouse;
		Mouse.Reset(Cab.State);
		FCabLaneAssist Assist(Map.Assist);
		double Slowest = 1e9, Turned = 0, WasNose = 0, Steepest = 0, Out = 0, WasView = Cab.State.Nose, CabTurned = 0, Astray = 0;
		FVector OutWay;
		Line.Path.At(Line.Path.LengthM(), &OutWay);
		const double OutDeg = FMath::RadiansToDegrees(FMath::Atan2(OutWay.Y, OutWay.X));
		for (double T = 0; T < 80 && !Out; T += Map.Flight.StepS)
		{
			// All the way round, a rest, and then up and down
			const FVector2D DegS(T > 1 && T < 7 ? 80 : 0, T > 7.5 && T < 8.5 ? 40 : T > 8.5 && T < 9.5 ? -70 : 0);
			Mouse.Move(FVector2D(-DegS.X, DegS.Y) * Map.Flight.StepS / Point.DegPerPixel, false, Cab.State, Point);
			FCabFlightInput In;
			Mouse.Fly(In, false, false, Cab.State, Map.Flight, Point);
			FCabFlightInput Held = In;
			const bool bHeld = Assist.StepPointed(Map.Network, Cab.State, Map.Flight, nullptr, Mouse, DegS.IsZero(), Held);
			const double Off = CabFlight::TurnBetween(Cab.State.Nose, Mouse.Heading);
			const double WasHeading = Mouse.Heading;
			WasNose = Cab.State.Nose;
			Cab.Moved(Cab.State.Place + Cab.Step(bHeld ? Held : In));
			if (bHeld && !Mouse.bLooks) { Mouse.Heading = FMath::UnwindDegrees(Cab.State.Nose + Off); }
			if (T > 1 && T < 7) { Turned += CabFlight::TurnBetween(WasView, WasHeading); }
			WasView = WasHeading;
			if (T > 4.5 && T < 10.5)
			{
				Slowest = FMath::Min(Slowest, FMath::Abs(Cab.State.Rise));
				CabTurned = FMath::Max(CabTurned, FMath::Abs(CabFlight::TurnBetween(WasNose, Cab.State.Nose)) / Map.Flight.StepS);
				Astray = FMath::Max(Astray, FMath::Abs(CabFlight::TurnBetween(Cab.State.Nose, OutDeg)));
				Steepest = FMath::Max(Steepest, FMath::Abs(Mouse.Pitch));
			}
			if (FVector::Dist2D(Cab.State.Place, Map.Network.Points()[Line.To].Place) < 80) { Out = T; }
		}
		UE_LOG(LogTemp, Display, TEXT("Looking around in a lift: turned %.0f degrees, never slower than %.1f m/s, out after %.0f s"), Turned, Slowest, Out);
		TestTrue("The view turns", FMath::Abs(Turned) > 270 && Steepest > 25);
		TestTrue("and the cab does not, but faces the way out", CabTurned < 5 && Astray < 5);
		TestTrue("Faster than any cab by itself", Line.ColumnMs > Map.Flight.BoostClimbMs && Line.ColumnMs > Map.Flight.DiveMs);
		TestTrue("and the lift goes on", Slowest > Line.ColumnMs * 0.8);
		TestTrue("and lets the cab out at the end", Out > 0);
	}
	TestEqual("Five between the layers and eight to the other levels of the Middles, up", Up, 13);
	TestEqual("and as many down", Down, 13);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabNoCrossingsTest, "CabChase.CabRoutes.Junctions.NothingCrossesOnTheLevel", Flags)
bool FCabNoCrossingsTest::RunTest(const FString&)
{
	FCabRouteNetwork Network;
	FString Problem;
	if (!TestTrue("The map is read", FCabRouteNetwork::Read(*FCabContent::Current(), Network, Problem))) { AddError(Problem); return false; }
	Network.SetAir([](const FVector&, const FVector&) { return true; });
	constexpr double ReachM = 90, StepM = 3, BesideM = 4.5, AboveM = 4;
	int32 Pairs = 0, Meet = 0, Jumps = 0;
	double Steepest = 0;
	for (int32 p = 0; p < Network.Points().Num(); ++p)
	{
		struct FMove { FCabLaneWay A, B; TArray<FVector> Places; };
		TArray<FMove> Moves;
		for (const int32 a : Network.Points()[p].Lines)
		{
			for (const int32 b : Network.Points()[p].Lines)
			{
				const FCabRouteLine& A = Network.Lines()[a];
				const FCabRouteLine& B = Network.Lines()[b];
				if (a == b || !A.bOfficial || !B.bOfficial || (A.bOneWay && A.To != p) || (B.bOneWay && B.From != p)) { continue; }
				FMove Move{ { a, A.To == p }, { b, B.From == p } };
				if (Network.IsHard(Move.A, Move.B)) { continue; }
				const FCabLaneTrip Trip{ FCabLaneWay(), Move.A, Move.B };
				FVector Way;
				for (double M = -ReachM; M <= ReachM; M += StepM)
				{
					Move.Places.Add(Trip.At(Network, A.Path.LengthM() + M, Way));
					Steepest = FMath::Max(Steepest, FMath::Abs(Way.Z));
					if (Move.Places.Num() > 1 && FVector::Dist(Move.Places.Last(), Move.Places.Last(1)) > StepM * 2.5 && ++Jumps < 8)
					{
						UE_LOG(LogTemp, Display, TEXT("MEET %s: %s to %s jumps %.1f m, %.0f m past it"), *Network.Points()[p].Id, *A.Id, *B.Id, FVector::Dist(Move.Places.Last(), Move.Places.Last(1)), M);
					}
				}
				Moves.Add(Move);
			}
		}
		for (int32 i = 0; i < Moves.Num(); ++i)
		{
			for (int32 k = 0; k < i; ++k)
			{
				if (Moves[i].A.Line == Moves[k].A.Line || Moves[i].B.Line == Moves[k].B.Line) { continue; } // These part or merge
				++Pairs;
				bool bMeet = false;
				for (const FVector& One : Moves[i].Places) { for (const FVector& Two : Moves[k].Places) { bMeet |= FMath::Abs(One.Z - Two.Z) < AboveM && FVector::DistSquared2D(One, Two) < BesideM * BesideM; } }
				if (bMeet && ++Meet <= 8)
				{
					UE_LOG(LogTemp, Display, TEXT("MEET %s: %s to %s meets %s to %s"), *Network.Points()[p].Id, *Network.Lines()[Moves[i].A.Line].Id, *Network.Lines()[Moves[i].B.Line].Id, *Network.Lines()[Moves[k].A.Line].Id, *Network.Lines()[Moves[k].B.Line].Id);
				}
			}
		}
	}
	UE_LOG(LogTemp, Display, TEXT("%d pairs of ways, %d meet, %d jumps, steepest %.2f"), Pairs, Meet, Jumps, Steepest);
	TestTrue("There is something to look at", Pairs > 1000);
	TestEqual("No two ways over a junction meet", Meet, 0);
	TestEqual("and no way jumps", Jumps, 0);
	return true;
}

// flight-feel.md, Lane assist: it holds whichever of two lanes the cab is in.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSecondLaneTest, "CabChase.CabRoutes.LaneAssist.HoldsTheOuterLaneToo", Flags)
bool FCabSecondLaneTest::RunTest(const FString&)
{
	const FMap Map(*this);
	if (!Map.bReady) { return false; }
	int32 Tried = 0;
	for (int32 i = 0; i < Map.Network.Lines().Num() && Tried < 6; ++i)
	{
		const FCabRouteLine& Line = Map.Network.Lines()[i];
		if (Line.Rows < 2 || Line.Path.LengthM() < 700) { continue; }
		++Tried;
		for (const int32 Row : { 0, 1 })
		{
			FVector Way;
			FCabFlightModel Cab(Map.Flight);
			Cab.State.Place = CabLane::Spot(Line, true, 250, &Way) + CabLane::Right(Way) * (Line.RowAside(Row) + 1);
			Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
			Cab.State.Speed = 20;
			FCabLaneAssist Assist(Map.Assist);
			for (int32 k = 0; k < 8 / Map.Flight.StepS; ++k)
			{
				FCabFlightInput In;
				In.Accelerate = Cab.State.Speed < 22 ? 0.6 : 0;
				Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, In);
				Cab.Moved(Cab.State.Place + Cab.Step(In));
			}
			TestTrue(Line.Id + TEXT(" is held"), Assist.IsHolding() && Assist.HeldRow() == Row);
			const FCabLaneSpot At = Map.Network.Nearest(Cab.State.Place, [i](int32 One) { return One == i; });
			const double Off = FVector::DotProduct(Cab.State.Place - CabLane::Spot(Line, true, At.AlongM, &Way), CabLane::Right(Way)) - Line.RowAside(Row);
			TestTrue(FString::Printf(TEXT("%s, lane %d: %.1f m beside its middle"), *Line.Id, Row + 1, Off), FMath::Abs(Off) < 1);
		}
	}
	TestTrue("There are roads with two lanes", Tried == 6);
	// With the stick or a key: across, stays there, back, and holding on leaves
	for (const double Push : { 0.4, 1.0 })
	{
		const FCabRouteLine& Line = Map.Network.Lines()[Map.Network.FindLine(TEXT("MID_NH_L005"))];
		FVector Way;
		FCabFlightModel Cab(Map.Flight);
		Cab.State.Place = CabLane::Spot(Line, true, 210, &Way);
		Cab.State.Nose = Cab.State.Travel = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
		Cab.State.Speed = 22;
		FCabLaneAssist Assist(Map.Assist);
		auto Fly = [&](double Seconds, double Steer)
		{
			for (double T = 0; T < Seconds; T += Map.Flight.StepS)
			{
				FCabFlightInput In;
				In.Accelerate = Cab.State.Speed < 24 ? 0.6 : 0;
				In.Steer = Steer;
				Assist.Step(Map.Network, Cab.State, Map.Flight, nullptr, In);
				Cab.Moved(Cab.State.Place + Cab.Step(In));
			}
		};
		Fly(1, 0);
		Fly(0.5, Push);
		Fly(4, 0);
		double Along = 0;
		Line.Path.Nearest(Cab.State.Place, Along);
		TestTrue("A push changes lanes", Assist.IsHolding() && Assist.HeldRow() == 1);
		TestEqual("and the cab stays there", FVector::Dist2D(Cab.State.Place, Line.Path.At(Along)), CabLane::AsideM(Line) + Line.RowAside(1), 1.0);
		TestEqual("The lines on the road show that lane", Assist.HeldAside(Map.Network, Along + 30), Line.RowAside(1), 0.01);
		Fly(0.5, -Push);
		Fly(3, 0);
		TestEqual("and then the inner one", Assist.HeldAside(Map.Network, Along + 30), 0.0, 0.01);
		TestTrue("And back", Assist.IsHolding() && Assist.HeldRow() == 0);
		if (Push == 1) { Fly(1.8, 1); TestFalse("Holding on leaves the road", Assist.IsHolding()); }
	}
	return true;
}

#endif

// traffic-police-and-gps.md, Lane markers: junction signs.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRoadSignTest, "CabChase.CabRoutes.Signs.TellWhereWaysLead", Flags)
bool FCabRoadSignTest::RunTest(const FString&)
{
	FCabRouteNetwork Network;
	FString Why;
	if (!FCabRouteNetwork::Read(*FCabContent::Current(), Network, Why)) { AddError(Why); return false; }
	int32 Signs = 0, Known = 0, Plain = 0, Lifts = 0;
	for (int32 i = 0; i < Network.Lines().Num() * 2; ++i)
	{
		const FCabLaneWay Way{ i / 2, i % 2 == 0 };
		const FCabRouteLine& Line = Network.Lines()[Way.Line];
		if (!Line.IsRoad() || Line.IsColumn() || (Line.bOneWay && !Way.bForwards)) { continue; }
		const FCabRoadSign Sign = FCabRoadSign::Before(Network, Way, 1800, 4);
		if (Sign.Rows.IsEmpty()) { continue; }
		++Signs;
		TSet<FString> Names;
		FString Says;
		for (const FCabRoadSign::FRow& One : Sign.Rows)
		{
			TestFalse(Line.Id + TEXT(": every row has a name"), One.District.IsEmpty() && One.Place.IsEmpty() && !One.Climbs);
			if (!One.District.IsEmpty()) { TestFalse(Line.Id + TEXT(": a district only once"), Names.Contains(One.District)); Names.Add(One.District); }
			Known += !One.District.IsEmpty();
			Plain += One.District.IsEmpty() && !One.Climbs;
			Lifts += One.Climbs != 0;
			Says += FString::Printf(TEXT(" | %.0f %s"), One.TurnDeg, One.Climbs ? *FString::Printf(TEXT("%s to %d"), One.Climbs > 0 ? TEXT("up") : TEXT("down"), One.Floor) : One.District.IsEmpty() ? *One.Place : *One.District);
		}
		for (int32 r = 1; r < Sign.Rows.Num(); ++r) { TestTrue(TEXT("From left to right"), Sign.Rows[r - 1].TurnDeg >= Sign.Rows[r].TurnDeg); }
		if (Signs % 25 == 1) { UE_LOG(LogTemp, Display, TEXT("%s%s"), *Line.Id, *Says); }
	}
	UE_LOG(LogTemp, Display, TEXT("%d signs: %d districts, %d places, %d up or down"), Signs, Known, Plain, Lifts);
	TestTrue("Most junctions have one", Signs > 200);
	TestTrue("and many name a district", Known > Signs / 2);
	return true;
}

// A stop is on a ledge or in the mouth of a garage, closer to the wall than the test for free air allows
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabAirFromStopTest, "CabChase.CabRoutes.Find.LeavesAStopBesideAWall", Flags)
bool FCabAirFromStopTest::RunTest(const FString&)
{
	constexpr double BallM = 5;
	const FBox Wall(FVector(-60, -40, -200), FVector(0, 40, 200));
	const FCabAirTest Clear = [Wall](const FVector& A, const FVector& B) { return !Wall.ExpandBy(BallM).IsInside(A) && (A.Equals(B) || !FMath::LineBoxIntersection(Wall.ExpandBy(BallM), A, B, B - A)); };
	const FVector Stop(2, 0, 0);
	TestFalse("The stop itself is not clear", Clear(Stop, Stop));
	for (const FVector& To : { FVector(50, 30, -35), FVector(-120, 20, -35) })
	{
		const TArray<FVector> Way = CabFindAirWay(Stop, To, Clear);
		if (!TestTrue("There is a way", Way.Num() > 2)) { return false; }
		TestTrue("from the stop", Way[0].Equals(Stop));
		TestTrue("to where it should", Way.Last().Equals(To));
		TestTrue("first away from the wall", Way[1].X > Stop.X);
		for (int32 i = 1; i + 2 < Way.Num(); ++i) { TestTrue("and never through it", Clear(Way[i], Way[i + 1])); }
	}
	// The party terrace is 315 m above its lane, with a roof and a wall on the way
	const FBox Roof(FVector(-60, -60, 120), FVector(40, 60, 130));
	const FCabAirTest Between = [Clear, Roof](const FVector& A, const FVector& B) { return Clear(A, B) && !Roof.ExpandBy(BallM).IsInside(A) && (A.Equals(B) || !FMath::LineBoxIntersection(Roof.ExpandBy(BallM), A, B, B - A)); };
	const TArray<FVector> Up = CabFindAirWay(FVector(70, 60, -100), FVector(2, 0, 215), Between);
	TestTrue("A stop far above is found too", Up.Num() > 2 && Up.Last().Equals(FVector(2, 0, 215)));
	return true;
}
