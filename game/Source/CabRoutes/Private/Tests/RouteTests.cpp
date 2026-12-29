#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabGuide.h"
#include "CabLaneAssist.h"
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
	Cab.State.Place = Middle + CabLane::Right(Way) * 6;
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
	const double Away = Lane.Path.Nearest(Cab.State.Place, Along);
	TestEqual("On its own side of the lane", Away, CabLane::AsideM(Lane), 1.0);
	TestTrue("Going the right way", FMath::Abs(CabFlight::TurnBetween(Cab.State.Travel, Heading)) < 5);
	Fly(0.3, 1);
	TestTrue("A short push is not leaving", Assist.IsHolding());
	Fly(0.3, 1);
	TestFalse("A longer one is", Assist.IsHolding());
	Fly(1, 0);
	TestFalse("It does not grab again at once", Assist.IsHolding());

	Assist.Setting = ECabAssist::Off;
	Cab.State.Place = Middle + CabLane::Right(Way) * 3;
	Cab.State.Nose = Cab.State.Travel = Heading;
	Fly(3, 0);
	TestFalse("Off is off", Assist.IsHolding());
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
	const FVector Middle = Lane.Path.At(100, &Way);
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
	auto Aside = [&] { double Along = 0; return Lane.Path.Nearest(Cab.State.Place, Along); };
	auto Pointed = [&] { return FMath::Abs(CabFlight::TurnBetween(Cab.State.Nose, Mouse.Heading)); };

	Start(6, 12);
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

	Fly(0.2, FVector2D(-150, 0));
	TestFalse("A clear swing leaves at once", Assist.IsHolding());
	const double Wanted = Mouse.Heading;
	Fly(1);
	TestFalse("It does not grab again at once", Assist.IsHolding());
	TestEqual("The cab went where the player pointed", CabFlight::TurnBetween(Wanted, Cab.State.Nose), 0.0, 2.0);

	Start(CabLane::AsideM(Lane), 0);
	Fly(1);
	Fly(0.25, FVector2D(0, -150));
	TestFalse("Diving out of it works too", Assist.IsHolding());

	Start(CabLane::AsideM(Lane), 0);
	Fly(1);
	Fly(2, FVector2D(12, 0));
	TestFalse("So does a slow turn that goes on", Assist.IsHolding());
	return true;
}

#endif
