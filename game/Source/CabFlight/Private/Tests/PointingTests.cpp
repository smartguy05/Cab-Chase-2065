#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabPawn.h"

// docs/gameplay/gameplay-systems.md, "Flying with the mouse".

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	// A cab in the Middles, flown with the mouse
	struct FMouseFlight
	{
		FCabFlightNumbers N;
		FCabCameraNumbers C;
		FCabPointNumbers P;
		TUniquePtr<FCabFlightModel> Cab;
		FCabPointer Mouse;
		double FastestTurn = 0; // Degrees a second
		double MostClimb = 0;

		bool Begin(FAutomationTestBase& Test, double SpeedMs)
		{
			FCabContentOptions Ours;
			Ours.GameFolder = FCabContent::GameFolder();
			const TSharedRef<const FCabContent> Content = FCabContent::Load(Ours);
			FString Problem;
			const bool bRead = FCabFlightNumbers::Read(*Content, TEXT("hackney"), N, Problem) && FCabCameraNumbers::Read(*Content, C, Problem) && FCabPointNumbers::Read(*Content, P, Problem);
			if (!Test.TestTrue(TEXT("The numbers are there. ") + Problem, bRead)) { return false; }
			Cab = MakeUnique<FCabFlightModel>(N);
			Cab->State.Place = FVector(0, 0, 1610);
			Cab->State.Nose = Cab->State.Travel = 170; // So that turning left goes past 180
			Cab->State.Speed = SpeedMs;
			Mouse.Reset(Cab->State);
			return true;
		}

		// Degrees, left and up positive
		FVector2D Point(double Left, double Up, bool bLookAround = false)
		{
			return Mouse.Move(FVector2D(-Left, Up) / P.DegPerPixel, bLookAround, Cab->State, P);
		}

		// Holds the speed, so that only the turning and climbing are measured
		void Fly(double Seconds, double SteerKey = 0, double ClimbKey = 0, bool bDrop = false)
		{
			const double Speed = Cab->State.Speed;
			for (double T = 0; T < Seconds; T += N.StepS)
			{
				FCabFlightInput In;
				In.Steer = SteerKey;
				In.Climb = ClimbKey;
				In.bHardDrop = bDrop;
				Mouse.Fly(In, SteerKey != 0, ClimbKey != 0, Cab->State, N, P);
				const double Before = Cab->State.Nose;
				Cab->State.Speed = Speed;
				Cab->Moved(Cab->State.Place + Cab->Step(In));
				FastestTurn = FMath::Max(FastestTurn, FMath::Abs(CabFlight::TurnBetween(Before, Cab->State.Nose)) / N.StepS);
				MostClimb = FMath::Max(MostClimb, Cab->State.Rise);
			}
			Cab->State.Speed = Speed;
		}
		double Side() const { return CabFlight::TurnBetween(Cab->State.Nose, Mouse.Heading); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPointTurnTest, "CabChase.CabFlight.Mouse.TheCabTurnsToWhereYouPoint", Flags)
bool FCabPointTurnTest::RunTest(const FString&)
{
	for (const double Left : { 40.0, -40.0, 3.0 })
	{
		for (const double Speed : { 0.0, 20.0, 70.0 })
		{
			FMouseFlight F;
			if (!F.Begin(*this, Speed)) { return false; }
			const FString What = FString::Printf(TEXT("%.0f degrees at %.0f m/s: "), Left, Speed);
			F.Point(Left, 0);
			double Past = 0;
			for (int32 i = 0; i < 180; ++i)
			{
				F.Fly(F.N.StepS);
				Past = FMath::Max(Past, -F.Side() * FMath::Sign(Left));
			}
			TestNearlyEqual(What + TEXT("it faces that way"), CabFlight::TurnBetween(170, F.Cab->State.Nose), Left, 0.1);
			TestTrue(What + TEXT("without swinging past"), Past < 0.01);
			TestTrue(What + TEXT("no faster than a stick"), F.FastestTurn <= F.N.TurnRate(FMath::Max(0.0, Speed - F.N.CoastMs2 * F.N.StepS)) + 0.1); // It slows a little inside each step
			TestNearlyEqual(What + TEXT("and level"), F.Cab->State.Rise, 0.0, 0.01);
		}
	}
	FMouseFlight Far;
	if (!Far.Begin(*this, 30)) { return false; }
	const FVector2D Turned = Far.Point(500, 500);
	TestTrue("At most 60 to the side and 45 up, and the view goes no further", Turned.Equals(FVector2D(60, 45), 1e-6));
	TestNearlyEqual("Heading", Far.Side(), 60.0, 1e-6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPointClimbTest, "CabChase.CabFlight.Mouse.PointingUpNeedsSpeed", Flags)
bool FCabPointClimbTest::RunTest(const FString&)
{
	FMouseFlight Slow, Still, Fast, Down;
	if (!Slow.Begin(*this, 20) || !Still.Begin(*this, 0) || !Fast.Begin(*this, 70) || !Down.Begin(*this, 20)) { return false; }
	for (FMouseFlight* F : { &Slow, &Still, &Fast }) { F->Point(0, 30); F->Fly(2); }
	Down.Point(0, -30);
	Down.Fly(2);
	TestNearlyEqual("It climbs at the angle", Slow.Cab->State.Rise, 20 * FMath::Tan(FMath::DegreesToRadians(30.0)), 0.1);
	TestNearlyEqual("It dives at the angle", Down.Cab->State.Rise, -20 * FMath::Tan(FMath::DegreesToRadians(30.0)), 0.1);
	TestNearlyEqual("At a hover it only turns", Still.Cab->State.Rise, 0.0, 1e-6);
	TestTrue("Never faster than the climb keys", Fast.MostClimb <= Fast.N.ClimbMs * Fast.N.Lift(1610) + 0.01 && Fast.MostClimb > 15);
	Still.Fly(1, 0, 1);
	TestTrue("Space goes straight up at a hover", Still.Cab->State.Rise > 15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPointDiveTest, "CabChase.CabFlight.Mouse.SteepDivesAndStraightUp", Flags)
bool FCabPointDiveTest::RunTest(const FString&)
{
	for (const bool bBoost : { false, true })
	{
		FMouseFlight F;
		if (!F.Begin(*this, 70)) { return false; }
		F.Point(0, -500);
		TestNearlyEqual("The mouse points almost straight down", F.Mouse.Pitch, -80.0, 1e-6);
		for (double T = 0; T < 4; T += F.N.StepS)
		{
			FCabFlightInput In;
			In.Accelerate = 1;
			In.bBoost = bBoost;
			F.Mouse.Fly(In, false, false, F.Cab->State, F.N, F.P);
			F.Cab->Moved(F.Cab->State.Place + F.Cab->Step(In));
		}
		const double Angle = FMath::RadiansToDegrees(FMath::Atan2(-F.Cab->State.Rise, F.Cab->State.Speed));
		TestNearlyEqual("and the cab goes down at that angle, from full speed", Angle, 80.0, 1.0);
		TestTrue("no faster than a dive", -F.Cab->State.Rise <= F.N.DiveMs + 0.01);
		F.Mouse.Reset(F.Cab->State);
		F.Point(0, -45);
		FCabFlightInput In;
		F.Mouse.Fly(In, false, false, F.Cab->State, F.N, F.P);
		TestEqual("An ordinary dive costs no speed", In.MostForwardMs, 0.0);
	}

	// Space, from 200 km/h. Alone it only rises, and with W it goes forward too
	for (const bool bAccelerate : { false, true })
	{
		FMouseFlight F;
		if (!F.Begin(*this, 200 / 3.6)) { return false; }
		FCabFlightInput In;
		In.Climb = 1;
		In.bStraightUp = true;
		In.Accelerate = bAccelerate ? 1 : 0;
		F.Cab->Run(In, 5);
		TestTrue("It climbs", F.Cab->State.Rise > 15);
		if (bAccelerate) { TestTrue("With W it goes on forwards", F.Cab->State.Speed > 200 / 3.6); }
		else { TestEqual("Alone it goes straight up, and never backwards", F.Cab->State.Speed, 0.0); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPointKeysTest, "CabChase.CabFlight.Mouse.KeysAndDropsWin", Flags)
bool FCabPointKeysTest::RunTest(const FString&)
{
	FMouseFlight F;
	if (!F.Begin(*this, 20)) { return false; }
	F.Point(50, 20);
	F.Fly(0.5, 1); // D, away from where the mouse points
	const double Nose = F.Cab->State.Nose;
	TestTrue("The key turns it right", CabFlight::TurnBetween(170, Nose) < -10);
	F.Fly(1);
	TestNearlyEqual("Let go, and it carries on the way it faces", F.Cab->State.Nose, Nose, 1.5);
	TestTrue("Steering by key leaves the climb to the mouse", F.Cab->State.Rise > 5);
	F.Fly(0.5, 0, -1);
	F.Fly(1.5);
	TestNearlyEqual("After a climb key it is level", F.Cab->State.Rise, 0.0, 0.1);

	F.Fly(0.5, 0, 0, true);
	const FVector2D Turned = F.Point(20, 20);
	TestTrue("In a hard drop the mouse only steers", FMath::IsNearlyEqual(Turned.X, 20.0, 1e-6) && Turned.Y == 0);
	F.Fly(1, 0, 0, true);
	TestTrue("It falls and turns", F.Cab->State.Rise < -60 && FMath::Abs(F.Side()) < 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPointLookTest, "CabChase.CabFlight.Mouse.TheViewKeepsTheCab", Flags)
bool FCabPointLookTest::RunTest(const FString&)
{
	FMouseFlight F;
	if (!F.Begin(*this, 20)) { return false; }
	auto View = [&F] { return FCabCameraAim::For(F.Cab->State, F.N, F.C, FVector2D::ZeroVector, 0, &F.Mouse); };
	// How far below the middle of the view the cab is, in degrees
	auto CabBelow = [](const FCabCameraAim& Aim)
	{
		const FVector Way = -Aim.Offset;
		return Aim.Pitch - FMath::RadiansToDegrees(FMath::Atan2(Way.Z, FVector2D(Way.X, Way.Y).Size()));
	};
	const double Usual = CabBelow(View());
	for (const FVector2D& To : { FVector2D(60, 45), FVector2D(-120, -90), FVector2D(60, 45) })
	{
		FCabCameraAim Swung = View();
		Swung.Swing(F.Point(To.X, To.Y));
		const FCabCameraAim Want = View();
		TestNearlyEqual("The view faces a little below where you point", FMath::Abs(CabFlight::TurnBetween(Want.Yaw, F.Mouse.Heading)) + FMath::Abs(Want.Pitch + F.C.LookDownDeg - F.Mouse.Pitch), 0.0, 1e-6);
		TestNearlyEqual("The cab stays at its place in it", CabBelow(Want), Usual, 1e-6);
		TestTrue("Swinging there at once is the same", Swung.Offset.Equals(Want.Offset, 1e-6) && FMath::IsNearlyEqual(Swung.Pitch, Want.Pitch, 1e-6));
	}

	// Right click
	F.Mouse.Reset(F.Cab->State);
	const double Nose = F.Cab->State.Nose;
	F.Point(90, 10, true);
	F.Fly(1);
	TestNearlyEqual("Looking around does not turn the cab", F.Cab->State.Nose, Nose, 1e-6);
	TestNearlyEqual("but it turns the view", CabFlight::TurnBetween(Nose, View().Yaw), 90.0, 1e-6);
	F.Point(0, 0);
	TestNearlyEqual("Let go, and the view is back", CabFlight::TurnBetween(Nose, View().Yaw), 0.0, 1e-6);
	return true;
}

// The developer, twice: the view sprang back to the middle with the stick, and then it went so far ahead that nobody could see the way.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabStickPointsTest, "CabChase.CabFlight.Pointing.TheRightStickKeepsTheWayInView", Flags)
bool FCabStickPointsTest::RunTest(const FString&)
{
	FMouseFlight Cab;
	if (!Cab.Begin(*this, 30)) { return false; }
	const double Frame = 1.0 / 60;
	double MostAhead = 0;
	auto Hold = [&](FVector2D Stick, double Seconds)
	{
		for (double T = 0; T < Seconds; T += Frame)
		{
			Cab.Mouse.Stick(Stick, Frame, Cab.Cab->State, Cab.N, Cab.P);
			Cab.Fly(Frame);
			MostAhead = FMath::Max(MostAhead, FMath::Abs(CabFlight::TurnBetween(Cab.Cab->State.Nose, Cab.Mouse.Heading)));
		}
	};
	const double Before = Cab.Cab->State.Nose;
	Hold(FVector2D(-1, 0.2), 1);
	const double Turned = CabFlight::TurnBetween(Before, Cab.Cab->State.Nose);
	TestTrue("A second to the left turns the cab well round", Turned > 25);
	TestTrue(FString::Printf(TEXT("and the view stays close to the nose: %.0f degrees"), MostAhead), MostAhead < 25);
	TestEqual("A crooked thumb does not tip it", Cab.Mouse.Pitch, 0.0, 0.001);
	Hold(FVector2D::ZeroVector, 2);
	const double Rest = CabFlight::TurnBetween(Before, Cab.Cab->State.Nose);
	TestTrue("Letting go does not turn it back", Rest >= Turned - 0.5 && Rest < Turned + 25);
	TestEqual("and it flies where the view is", CabFlight::TurnBetween(Cab.Cab->State.Nose, Cab.Mouse.Heading), 0.0, 1.0);
	Hold(FVector2D(0, 1), 5);
	TestEqual("Up goes only so far", Cab.Mouse.Pitch, Cab.P.StickUpDeg, 0.001);
	Hold(FVector2D::ZeroVector, 1);
	TestEqual("and stays there", Cab.Mouse.Pitch, Cab.P.StickUpDeg, 0.001);
	return true;
}

#endif
