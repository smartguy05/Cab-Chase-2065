#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabSmog.h"
#include "CabDeadZones.h"
#include "CabEdge.h"
#include "CabFlightModel.h"
#include "CabPawn.h"

// Every number here is from docs/gameplay/flight-feel.md, worked out by content/tuning.json and cabs.csv.

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	constexpr double Kmh = 1 / 3.6;
	// In the Middles, where the doc says to tune first
	const FVector Middles(0, 0, 460 * 3.5);

	FCabContentOptions Ours()
	{
		FCabContentOptions Options;
		Options.GameFolder = FCabContent::GameFolder();
		return Options;
	}

	bool Numbers(FAutomationTestBase& Test, const TCHAR* Cab, FCabFlightNumbers& Out)
	{
		FString Problem;
		const bool bRead = FCabFlightNumbers::Read(*FCabContent::Load(Ours()), Cab, Out, Problem);
		Test.TestTrue(FString::Printf(TEXT("The %s can fly. %s"), Cab, *Problem), bRead);
		return bRead;
	}

	FCabFlightModel Flying(const FCabFlightNumbers& N, double SpeedMs = 0)
	{
		FCabFlightModel Model(N);
		Model.State.Place = Middles;
		Model.State.Speed = SpeedMs;
		return Model;
	}

	FCabFlightInput Pressing(double Accelerate, double Steer = 0, double Brake = 0)
	{
		FCabFlightInput In;
		In.Accelerate = Accelerate;
		In.Steer = Steer;
		In.Brake = Brake;
		return In;
	}

	// Seconds until Done, or -1 if it never happens within Most
	double TimeUntil(FCabFlightModel& Model, const FCabFlightInput& In, TFunction<bool(const FCabFlightState&)> Done, double Most = 60)
	{
		for (double T = 0; T < Most; T += Model.Numbers().StepS)
		{
			if (Done(Model.State)) { return T; }
			Model.Run(In, Model.Numbers().StepS);
		}
		return -1;
	}

	// The radius of a steady turn, from how far the heading moves in a second at that speed
	double TurnRadius(const FCabFlightNumbers& N, double SpeedMs, bool bDrift)
	{
		FCabFlightModel Model = Flying(N, SpeedMs);
		FCabFlightInput In = Pressing(0, 1);
		In.bDrift = bDrift;
		Model.Run(In, 1); // Settle into it
		// Hold the speed, so that only the turning is measured
		const double Before = Model.State.Travel;
		Model.State.Speed = SpeedMs;
		double Turned = 0, Last = Before;
		for (int32 i = 0; i < 60; ++i)
		{
			Model.State.Speed = SpeedMs;
			Model.Run(In, N.StepS);
			Turned += FMath::Abs(CabFlight::TurnBetween(Last, Model.State.Travel));
			Last = Model.State.Travel;
		}
		const double Rate = FMath::DegreesToRadians(Turned) / (60 * N.StepS);
		return SpeedMs / Rate;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabCameraSwingTest, "CabChase.CabFlight.Camera.SwingsOutOfTheWayOfACeiling", Flags)
bool FCabCameraSwingTest::RunTest(const FString&)
{
	TestEqual("With room behind it stays", CabFlight::SwingCamera([](double) { return 1.0; }), 0.0);
	TestEqual("A wall behind is in the way from everywhere", CabFlight::SwingCamera([](double) { return 0.4; }), 0.0);
	// A ceiling that slopes: the lower, the more room
	TestTrue("Under a sloping ceiling lower", CabFlight::SwingCamera([](double Deg) { return Deg <= -24 ? 1.0 : 0.3; }) == -24);
	TestTrue("Over a sloping floor higher", CabFlight::SwingCamera([](double Deg) { return Deg >= 12 ? 1.0 : 0.3; }) == 12);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabWeightTest, "CabChase.CabFlight.Weight.HeavyClimbsSlowerAndTurnsWider", Flags)
bool FCabWeightTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	if (!Numbers(*this, TEXT("hackney"), N)) { return false; }
	auto Climbs = [&](FCabFlightModel Model) { FCabFlightInput In; In.Climb = 1; Model.Run(In, 2); return Model.State.Rise; };
	auto Turns = [&](FCabFlightModel Model) { Model.Run(Pressing(0.5, 1), 2); return Model.Numbers().TurnRate(Model.State.Speed) / FMath::Max(1.0, Model.State.Speed); };
	FCabFlightModel Light = Flying(N, 15), Heavy = Flying(N, 15);
	Heavy.Carry({ 0.7, 1.2, 1.3 });
	TestTrue("30% slower up", FMath::IsNearlyEqual(Climbs(Heavy), Climbs(Light) * 0.7, 0.2));
	TestTrue("The bend is a fifth wider", FMath::IsNearlyEqual(Turns(Light) / Turns(Heavy), 1.2, 0.03));
	Heavy.SetNumbers(N); // As after a change in the settings
	TestTrue("Still heavy", Climbs(Heavy) < Climbs(Light) * 0.8);
	Heavy.Carry({});
	TestEqual("As before once they are out", Climbs(Heavy), Climbs(Light));
	return true;
}

// systems-reference.md, Smog.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSmogTest, "CabChase.CabFlight.Smog.ItClogsTheCab", Flags)
bool FCabSmogTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	if (!Numbers(*this, TEXT("hackney"), N)) { return false; }
	FCabFlightModel Model(N);
	Model.State.Speed = N.TopMs;
	FCabFlightInput In;
	In.Accelerate = 1;
	In.bSmog = true;
	Model.Run(In, 2.5);
	TestTrue("Half clogged after 2.5 seconds", FMath::IsNearlyEqual(Model.State.Clogged, 0.5, 0.01));
	Model.Run(In, 25);
	TestTrue(FString::Printf(TEXT("182 km/h instead of 260: %.0f"), Model.State.Kmh()), FMath::IsNearlyEqual(Model.State.Kmh(), 182.0, 2.0));
	In.bSmog = false;
	Model.Run(In, 4);
	TestTrue("It wears off evenly over 8 seconds", FMath::IsNearlyEqual(Model.State.Clogged, 0.5, 0.01));
	Model.Run(In, 60);
	TestTrue("and then it is as fast as ever", Model.State.Kmh() > 250);
	TestTrue("No trail below 40 km/h", CabSmog::Trail(39 / 3.6) < 0);
	TestTrue("Half a trail at 95", FMath::IsNearlyEqual(CabSmog::Trail(95 / 3.6), 0.5, 0.001));
	TestTrue("All of it from 150", CabSmog::Trail(200 / 3.6) == 1);
	return true;
}

// systems-reference.md, Dead zones: the faster you cross, the less you fall.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDeadZoneTest, "CabChase.CabFlight.DeadZones.TheCabFallsAsTheDocSays", Flags)
bool FCabDeadZoneTest::RunTest(const FString&)
{
	FCabFlightNumbers N, Steady;
	FString Why;
	FCabBuild Build = FCabBuild::Stock(TEXT("hackney"));
	Build.Fitted.Add(TEXT("lift_stabiliser"));
	FCabBuilt Built;
	if (!Numbers(*this, TEXT("hackney"), N) || !FCabBuilt::Read(*FCabContent::Current(), Build, Built, Why) || !FCabFlightNumbers::Read(*FCabContent::Current(), Built, Steady, Why)) { AddError(Why); return false; }
	auto Falls = [](const FCabFlightNumbers& Its, double KmhNow, double Climb, FCabFlightState& Out)
	{
		FCabFlightModel Model(Its);
		Model.State.Speed = KmhNow / 3.6;
		FCabFlightInput In;
		In.bDead = true;
		In.Climb = Climb;
		Model.Run(In, 60 / (KmhNow / 3.6));
		Out = Model.State;
		return -Model.State.Place.Z;
	};
	FCabFlightState After;
	TestTrue("80 km/h: 29 m down", FMath::IsNearlyEqual(Falls(N, 80, 0, After), 29.0, 1.0));
	TestTrue("Climbing helps a little", Falls(N, 80, 1, After) < 28 && After.Rise < -2);
	TestTrue("With the stabiliser it hardly falls", Falls(Steady, 80, 0, After) < 4);
	TestTrue("and it can climb", Falls(Steady, 80, 1, After) < 0);
	TestTrue("130 km/h: 11 m down", FMath::IsNearlyEqual(Falls(N, 130, 0, After), 11.0, 0.5));
	FCabFlightModel Out(N);
	Out.State = After;
	Out.Run(FCabFlightInput(), 2);
	TestTrue("Behind it the cab catches itself", FMath::Abs(Out.State.Rise) < 0.1 && !Out.State.bFalling);
	TestTrue("in a few metres", After.Place.Z - Out.State.Place.Z < 5);
	TestEqual("The map has four of them", CabDeadZones::All().Num(), 4);
	const FCabDeadZone& One = CabDeadZones::All()[0];
	TestTrue("Inside", CabDeadZones::At(One.Middle) == &One);
	TestTrue("Over the top there is lift", CabDeadZones::At(One.Middle + FVector(0, 0, 31)) == nullptr);
	TestTrue("It is seen coming", CabDeadZones::Near(One.Middle + FVector(One.RadiusM + 50, 0, 0), 60) == &One && !CabDeadZones::Near(One.Middle + FVector(One.RadiusM + 70, 0, 0), 60));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightSpeedsTest, "CabChase.CabFlight.Model.SpeedsMatchTheDoc", Flags)
bool FCabFlightSpeedsTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	if (!Numbers(*this, TEXT("hackney"), N)) { return false; }
	TestNearlyEqual("Top speed is 260 km/h", N.TopMs / Kmh, 260.0, 0.01);
	TestNearlyEqual("With boost, 364 km/h", N.BoostTopMs / Kmh, 364.0, 0.01);
	TestEqual("60 steps a second", FMath::RoundToInt(1 / N.StepS), 60);

	FCabFlightModel Model = Flying(N);
	const double To100 = TimeUntil(Model, Pressing(1), [](const FCabFlightState& S) { return S.Speed >= 100 * Kmh; });
	TestNearlyEqual("0 to 100 km/h in 3.0 s", To100, 3.0, 0.05);
	Model.Run(Pressing(1), 60);
	TestTrue("Close to top speed after a minute", Model.State.Speed > 0.99 * N.TopMs);
	TestTrue("Never over it without boost", Model.State.Speed <= N.TopMs + 1e-6);

	FCabFlightModel Braking = Flying(N, 200 * Kmh);
	const FVector From = Braking.State.Place;
	const double Stop = TimeUntil(Braking, Pressing(0, 0, 1), [](const FCabFlightState& S) { return S.Speed <= 0; });
	TestNearlyEqual("Brake, 200 to 0 in 2.5 s", Stop, 2.5, 0.05);
	TestNearlyEqual("in about 70 m", FVector::Dist2D(From, Braking.State.Place), 70.0, 2.0);
	Braking.Run(Pressing(0, 0, 1), 10);
	TestNearlyEqual("Holding the brake at a standstill reverses at 40 km/h", -Braking.State.Speed / Kmh, 40.0, 0.5);

	FCabFlightModel Boosted = Flying(N, N.TopMs);
	FCabFlightInput Boost = Pressing(1);
	Boost.bBoost = true;
	Boosted.Run(Boost, 1.5);
	TestNearlyEqual("Boost reaches 364 km/h", Boosted.State.Speed / Kmh, 364.0, 0.5);
	TestTrue("and is still going", Boosted.State.bBoosting);
	Boosted.Run(Boost, 2);
	TestFalse("It lasts 3 seconds", Boosted.State.bBoosting);
	Boosted.Run(Boost, 2);
	TestFalse("Still holding the button does not start it again", Boosted.State.bBoosting);
	TestNearlyEqual("and soon it is back at its own top speed", Boosted.State.Speed / Kmh, 260.0, 0.5);

	FCabFlightModel Short = Flying(N, N.TopMs);
	Boost.bBoost = true;
	Short.Run(Boost, 1);
	Boost.bBoost = false;
	Short.Run(Boost, N.StepS);
	TestFalse("Letting go ends it", Short.State.bBoosting);
	TestNearlyEqual("and keeps the rest", Short.State.BoostLeftS, 2.0, 0.05);
	Boost.bBoost = true;
	Short.Run(Boost, N.StepS);
	TestTrue("for the next press", Short.State.bBoosting);
	FCabFlightModel Lane = Flying(N, 0), Air = Flying(N, 0);
	Lane.State.BoostLeftS = Air.State.BoostLeftS = 0;
	FCabFlightInput Rests;
	Air.Run(Rests, 4);
	Rests.BoostRefillTimes = 0.5;
	Lane.Run(Rests, 4);
	TestNearlyEqual("In a lane it comes back twice as fast", Lane.State.BoostLeftS, Air.State.BoostLeftS * 2, 0.02);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightTurnsTest, "CabChase.CabFlight.Model.TurningSizesMatchTheDoc", Flags)
bool FCabFlightTurnsTest::RunTest(const FString&)
{
	// flight-feel.md: turn at 110 km/h, and drifting, in metres
	const TCHAR* Cabs[] = { TEXT("hackney"), TEXT("wasp"), TEXT("brick"), TEXT("longboat"), TEXT("comet"), TEXT("plumbers_special"), TEXT("niner") };
	const double Turn[] = { 22, 16, 30, 30, 20, 22, 22 };
	const double Drift[] = { 14, 10, 19, 19, 12, 14, 14 };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Cabs); ++i)
	{
		FCabFlightNumbers N;
		if (!Numbers(*this, Cabs[i], N)) { continue; }
		TestNearlyEqual(FString::Printf(TEXT("%s turns in %.0f m at 110 km/h"), Cabs[i], Turn[i]), TurnRadius(N, 110 * Kmh, false), Turn[i], 1.0);
		TestNearlyEqual(FString::Printf(TEXT("%s drifts in %.0f m"), Cabs[i], Drift[i]), TurnRadius(N, 110 * Kmh, true), Drift[i], 1.0);
	}
	FCabFlightNumbers Hackney;
	if (Numbers(*this, TEXT("hackney"), Hackney))
	{
		TestNearlyEqual("At 260 km/h a Hackney needs about 86 m", TurnRadius(Hackney, Hackney.TopMs, false), 86.0, 2.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightWeightTest, "CabChase.CabFlight.Model.TheCabFollowsItsNose", Flags)
bool FCabFlightWeightTest::RunTest(const FString&)
{
	FCabFlightNumbers N, Wasp;
	if (!Numbers(*this, TEXT("hackney"), N) || !Numbers(*this, TEXT("wasp"), Wasp)) { return false; }
	FCabFlightModel Model = Flying(N, 110 * Kmh);
	Model.Run(Pressing(0, 1), 0.2);
	Model.Run(Pressing(0, 0), N.StepS);
	const double Gap = CabFlight::TurnBetween(Model.State.Travel, Model.State.Nose);
	TestTrue("The nose moves first", Gap < -1);
	// It closes most of the way in about a third of a second, a little slower with the Middles' lift
	const double Lift = N.Lift(Middles.Z);
	TestNearlyEqual("Lift in the Middles", Lift, 0.9, 1e-9);
	Model.Run(Pressing(0, 0), N.FollowDelayS / Lift);
	const double Left = CabFlight::TurnBetween(Model.State.Travel, Model.State.Nose) / Gap;
	TestNearlyEqual("and the cab follows a third of a second later", Left, FMath::Exp(-1.0), 0.03);
	TestTrue("Better handling follows sooner", Wasp.FollowDelayS < N.FollowDelayS);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightHeightTest, "CabChase.CabFlight.Model.ClimbDiveAndDrop", Flags)
bool FCabFlightHeightTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	if (!Numbers(*this, TEXT("hackney"), N)) { return false; }
	FCabFlightInput Up;
	Up.Climb = 1;
	FCabFlightModel Climbing = Flying(N);
	Climbing.Run(Up, 2);
	TestNearlyEqual("Climbs at 25 m/s, times the Middles' lift", Climbing.State.Rise, 25 * 0.9, 0.1);
	FCabFlightInput Down;
	Down.Climb = -1;
	FCabFlightModel Diving = Flying(N);
	Diving.Run(Down, 2);
	TestNearlyEqual("Dives at 40 m/s", Diving.State.Rise, -40.0, 0.1);

	FCabFlightInput Drop;
	Drop.bHardDrop = true;
	FCabFlightModel Falling = Flying(N, 50);
	const double Full = TimeUntil(Falling, Drop, [](const FCabFlightState& S) { return S.Rise <= -90 + 1e-6; });
	TestNearlyEqual("A hard drop reaches 90 m/s in 1.5 s", Full, 1.5, 0.05);
	Falling.Run(Drop, 1);
	const double Before = Falling.State.Place.Z;
	TimeUntil(Falling, FCabFlightInput(), [](const FCabFlightState& S) { return S.Rise >= 0; });
	TestTrue("and catches itself within about 50 m", Before - Falling.State.Place.Z <= 51);
	TestTrue("You can steer while falling", Falling.State.Speed > 0);
	FCabFlightModel Tapped = Flying(N, 50);
	Tapped.Run(Drop, 0.05);
	TestTrue("A short tap drops it a little", Tapped.State.Rise < -1);
	Tapped.Run(Up, 2);
	TestTrue("and two seconds later it climbs as ever", Tapped.State.Rise > 20);

	FCabFlightInput Dark;
	Dark.bDark = true;
	Dark.Accelerate = 1;
	FCabFlightModel Gliding = Flying(N, 100 * Kmh);
	Gliding.Run(Dark, 3);
	TestNearlyEqual("Dark, it sinks at 4 m/s", Gliding.State.Rise, -4.0, 0.05);
	TestTrue("and glides, with the engine off", Gliding.State.Speed < 100 * Kmh);
	Gliding.State.Speed = 30 * Kmh;
	Gliding.LedgeBelow(4);
	TestTrue("Slow, near a ledge, it settles on it", Gliding.State.bPerched);
	Gliding.Run(FCabFlightInput(), N.StepS);
	TestFalse("and leaves it with the lights on", Gliding.State.bPerched);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightCrashTest, "CabChase.CabFlight.Model.GlancingHitsSlide", Flags)
bool FCabFlightCrashTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	if (!Numbers(*this, TEXT("hackney"), N)) { return false; }
	// A wall to the north, met at an angle, at 200 km/h
	auto Into = [&N](double AngleDeg, double AfterS = 0)
	{
		FCabFlightModel Model = Flying(N, 200 * Kmh);
		Model.State.Nose = Model.State.Travel = AngleDeg;
		const FCabFlightHit Hit = Model.Hit(FVector(0, -1, 0));
		if (AfterS > 0) { Model.Run(Pressing(1, 0), AfterS); }
		return TPair<FCabFlightHit, FCabFlightState>(Hit, Model.State);
	};
	const auto Glance = Into(15);
	TestFalse("Under 20 degrees it is not a crash", Glance.Key.bCrash);
	TestTrue("and it slides along the wall", Glance.Value.Speed > 0.95 * 200 * Kmh && FMath::Abs(Glance.Value.Velocity().Y) < 1e-6);
	const auto Hard = Into(60);
	TestTrue("Steeper is a crash", Hard.Key.bCrash);
	TestNearlyEqual("Only the speed into the wall counts", Hard.Key.IntoKmh, 200 * FMath::Sin(FMath::DegreesToRadians(60.0)), 0.01);
	TestTrue("The wall takes all of it at once", FMath::Abs(Hard.Value.Velocity().Y) < 1e-6);
	const FCabFlightState Crushed = Into(90, N.CrushS * 0.8).Value, Off = Into(90, N.CrushS + N.StepS).Value;
	TestTrue("It crumples first, and pushing on does not help", Crushed.Crush > 0.1 && FMath::Abs(Crushed.Velocity().Y) < 1e-6);
	TestTrue("then comes off the wall, but only a little", Off.Velocity().Y < -0.5 && Off.Velocity().Y > -N.BounceMostMs - 0.01);
	TestTrue("and springs back into shape", Into(90, 2).Value.Crush < 0.02);
	TestTrue("The cab steadies itself within a second", Hard.Value.SteadyS > 0 && Hard.Value.SteadyS <= 1);
	const auto Slow = Into(90);
	FCabFlightModel Creeping = Flying(N, 20 * Kmh);
	Creeping.State.Nose = Creeping.State.Travel = 90;
	FCabFlightModel Ramming = Flying(N, 40);
	Ramming.State.Nose = Ramming.State.Travel = 90;
	Ramming.Hit(FVector(0, -1, 0), FVector::ZeroVector, 0.5);
	TestTrue("Against something as heavy as the cab it goes on with half its speed", FMath::IsNearlyEqual(Ramming.State.Velocity().Y, 20, 0.5));
	TestFalse("Under 30 km/h is not a crash", Creeping.Hit(FVector(0, -1, 0)).bCrash);
	TestTrue("Head on at 200 is", Slow.Key.bCrash);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightStepsTest, "CabChase.CabFlight.Model.SameAtAnyFrameRate", Flags)
bool FCabFlightStepsTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	if (!Numbers(*this, TEXT("hackney"), N)) { return false; }
	// Two seconds of flying, at 30 and at 144 frames a second
	auto Fly = [&N](double FrameS)
	{
		FCabFlightModel Model = Flying(N);
		double Carry = 0;
		for (double T = 0; T < 2 - 1e-9; T += FrameS)
		{
			const int32 Steps = FCabFlightModel::StepsFor(FrameS, N.StepS, Carry);
			for (int32 i = 0; i < Steps; ++i) { Model.Run(Pressing(1, 0.5), N.StepS); }
		}
		return Model.State;
	};
	const FCabFlightState Slow = Fly(1.0 / 30), Fast = Fly(1.0 / 144);
	TestTrue("The same place", FVector::Dist(Slow.Place, Fast.Place) < 0.5);
	TestNearlyEqual("The same speed", Slow.Speed, Fast.Speed, 0.2);
	double Carry = 0;
	TestTrue("A long pause does not catch up all at once", FCabFlightModel::StepsFor(5, N.StepS, Carry) <= 15);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightRefusesTest, "CabChase.CabFlight.Numbers.MissingOnesAreRefused", Flags)
bool FCabFlightRefusesTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	FString Problem;
	TestFalse("A cab that does not exist", FCabFlightNumbers::Read(*FCabContent::Load(Ours()), TEXT("pumpkin"), N, Problem));
	TestTrue("says which", Problem.Contains(TEXT("pumpkin")));
	FCabCameraNumbers Camera;
	TestTrue("The camera's numbers are there", FCabCameraNumbers::Read(*FCabContent::Load(Ours()), Camera, Problem));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFlightCameraTest, "CabChase.CabFlight.Camera.FollowsAsTheDocSays", Flags)
bool FCabFlightCameraTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	FCabCameraNumbers C;
	FString Problem;
	if (!Numbers(*this, TEXT("hackney"), N) || !FCabCameraNumbers::Read(*FCabContent::Load(Ours()), C, Problem)) { return false; }
	FCabFlightState Cab;
	Cab.Nose = 90; // North
	Cab.Roll = 20;
	const FCabCameraAim Aim = FCabCameraAim::For(Cab, N, C, FVector2D::ZeroVector, 0);
	TestTrue("11 m behind", Aim.Offset.Equals(FVector(0, -11, 3), 1e-6));
	// The developer: the cab higher up on the screen, and the speed below it
	{
		const double High = FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Aim.ViewDeg / 2)) * 9 / 16));
		auto Down = [&](double Along, double Up) { return FMath::Tan(FMath::DegreesToRadians(Aim.Pitch - FMath::RadiansToDegrees(FMath::Atan2(Up - Aim.Offset.Z, Along - Aim.Offset.Y)))) / FMath::Tan(FMath::DegreesToRadians(High)); };
		TestTrue(FString::Printf(TEXT("The cab ends %.2f of the way to the lower edge"), Down(-N.SizeM.X / 2, -N.SizeM.Z / 2)), Down(-N.SizeM.X / 2, -N.SizeM.Z / 2) < 0.68);
		TestTrue("and its roof does not hide the middle", Down(0, N.SizeM.Z / 2) > 0);
	}
	TestNearlyEqual("A fifth of the lean", Aim.Roll, 4.0, 1e-9);
	TestNearlyEqual("A 75 degree view", Aim.ViewDeg, 75.0, 1e-9);
	// Straight up with a trigger or key, and with the view already pointed up: every corner of the cab stays on a 16:9 screen
	for (const double Pointed : { 0.0, 30.0 })
	{
		FCabFlightState Up;
		Up.Nose = 90;
		Up.Rise = N.ClimbMs;
		FCabPointer Pointer;
		Pointer.Heading = 90;
		Pointer.Pitch = Pointed;
		Pointer.bClimbsByKey = true;
		const FCabCameraAim View = FCabCameraAim::For(Up, N, C, FVector2D::ZeroVector, 0, &Pointer);
		const double Half = FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(View.ViewDeg / 2)) * 9 / 16));
		for (const double Along : { -0.5, 0.5 })
		{
			for (const double High : { -0.5, 0.5 })
			{
				const FVector To = FVector(0, Along * N.SizeM.X, High * N.SizeM.Z) - View.Offset;
				const double Off = FMath::RadiansToDegrees(FMath::Atan2(To.Z, To.Y)) - View.Pitch;
				TestTrue(FString::Printf(TEXT("On the screen, pointing %.0f up: %.1f of %.1f degrees"), Pointed, Off, Half), FMath::Abs(Off) < Half);
			}
		}
	}
	Cab.bBoosting = true;
	Cab.Speed = N.BoostTopMs;
	TestNearlyEqual("90 with boost", FCabCameraAim::For(Cab, N, C, FVector2D::ZeroVector, 0).ViewDeg, 90.0, 1e-9);
	Cab.bDropping = true;
	const FCabCameraAim Drop = FCabCameraAim::For(Cab, N, C, FVector2D::ZeroVector, 0);
	TestNearlyEqual("A hard drop pulls back to 17 m", FVector2D(Drop.Offset.X, Drop.Offset.Y).Size(), 17.0, 1e-6);
	TestTrue("and looks down", Drop.Pitch < 0);
	TestNearlyEqual("Looking behind", FMath::Abs(CabFlight::TurnBetween(Cab.Nose, FCabCameraAim::For(Cab, N, C, FVector2D::ZeroVector, 180).Yaw)), 180.0, 1e-6);
	return true;
}

// The developer: the nose tilts up and down with the cab, except straight up or down, unless that is a dive.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabNoseTest, "CabChase.CabFlight.Model.TheNosePointsWhereItGoes", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabNoseTest::RunTest(const FString&)
{
	FCabFlightNumbers N;
	FString Why;
	if (!TestTrue("Numbers", FCabFlightNumbers::Read(*FCabContent::Current(), TEXT("hackney"), N, Why))) { return false; }
	auto Fly = [&N](double SpeedMs, TFunctionRef<void(FCabFlightInput&)> Ask)
	{
		FCabFlightModel Cab(N);
		Cab.State.Place = FVector(0, 0, 1610);
		Cab.State.Speed = SpeedMs;
		FCabFlightInput In;
		Ask(In);
		for (double T = 0; T < 1.5; T += N.StepS) { Cab.Moved(Cab.State.Place + Cab.Step(In)); }
		return Cab.State;
	};
	for (const double Climb : { -1.0, 1.0 })
	{
		const FCabFlightState S = Fly(25, [Climb](FCabFlightInput& In) { In.Climb = Climb; In.Accelerate = 0.5; });
		TestEqual("Moving, it points along its way", S.Pitch, FMath::RadiansToDegrees(FMath::Atan2(S.Rise, S.Speed)), 4.0);
		TestTrue("and that can be seen", S.Pitch * Climb > 10);
		TestEqual("Straight up or down it stays level", Fly(0, [Climb](FCabFlightInput& In) { In.Climb = Climb; In.bStraightUp = Climb > 0; }).Pitch, 0.0, 1.0);
	}
	TestEqual("With a trigger, not too steep", Fly(8, [](FCabFlightInput& In) { In.Climb = 1; In.bLift = true; In.Accelerate = 0.3; }).Pitch, 35.0, 2.0);
	TestTrue("A hard drop is nose first", Fly(0, [](FCabFlightInput& In) { In.bHardDrop = true; }).Pitch < -70);
	TestTrue("So is a steep dive", Fly(3, [](FCabFlightInput& In) { In.Climb = -1; In.Accelerate = 1; In.MostForwardMs = 2; }).Pitch < -70);
	TestEqual("Level flight is level", Fly(25, [](FCabFlightInput& In) { In.Accelerate = 0.5; }).Pitch, 0.0, 1.0);
	return true;
}

// docs/world/city.md, The edge of the city: you are warned in time, and can still pull back.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabEdgeTest, "CabChase.CabFlight.Edge.TurningBackInTimeWorks", Flags)
bool FCabEdgeTest::RunTest(const FString&)
{
	const CabEdge::FNumbers& Edge = CabEdge::Numbers();
	TestEqual("All of the lift inside", CabEdge::Grid(FVector(Edge.FullM - 1, -900, 500)), 1.0);
	TestEqual("None outside, on any side", CabEdge::Grid(FVector(40, -Edge.NoneM - 1, 500)), 0.0);
	TestEqual("Home is west of the east side", CabEdge::Inward(FVector(Edge.FullM, 30, 0)), 180.0);
	TestTrue("The police stay inside", CabEdge::Grid(CabEdge::Inside(FVector(4000, -4000, 900), Edge.PoliceStopM)) == 1);
	const double SeenM = FCabContent::Current()->Tuning(TEXT("edge.sign.seen_m")).Get(0);
	for (const TCHAR* Cab : { TEXT("hackney"), TEXT("brick"), TEXT("longboat"), TEXT("wasp"), TEXT("comet"), TEXT("plumbers_special"), TEXT("niner") })
	{
		FCabFlightNumbers N;
		if (!FCabContent::Current()->Find(TEXT("cabs"), Cab) || !Numbers(*this, Cab, N)) { continue; }
		// How far out it gets and how far it falls, if the player turns round so many metres before the lift begins to fade
		auto Fly = [&](double BeforeM, bool bTurns, double Kmh3, double& OutMost, double& Fell)
		{
			FCabFlightModel Model(N);
			Model.State.Place = FVector(Edge.FullM - SeenM, 0, 3000);
			Model.State.Speed = Kmh3 / 3.6;
			OutMost = Fell = 0;
			for (double T = 0; T < 40; T += N.StepS)
			{
				FCabFlightInput In;
				const bool bNow = bTurns && Model.State.Place.X > Edge.FullM - BeforeM;
				const bool bHome = FMath::Abs(Model.State.Nose) > 150;
				In.Accelerate = bNow && !bHome ? 0 : 1;
				In.Brake = bNow && !bHome && Model.State.Speed > 15 ? 1 : 0;
				In.Steer = bNow && !bHome ? 1 : 0;
				In.Grid = CabEdge::Grid(Model.State.Place);
				Model.Run(In, N.StepS);
				OutMost = FMath::Max(OutMost, Model.State.Place.X);
				Fell = FMath::Max(Fell, 3000 - Model.State.Place.Z);
				if (bHome && Model.State.Place.X < Edge.FullM - 20) { return true; }
			}
			return false;
		};
		double OutMost = 0, Fell = 0;
		const double Top = N.BoostTopMs * 3.6;
		TestTrue(FString::Printf(TEXT("The %s turns at the sign, at the speed of a boost"), Cab), Fly(SeenM * 0.6, true, Top, OutMost, Fell));
		TestTrue(FString::Printf(TEXT("and hardly feels it: %.0f m out, %.0f m down"), OutMost - Edge.FullM, Fell), Fell < 15);
		TestTrue(FString::Printf(TEXT("The %s turns when the lift begins to fade"), Cab), Fly(0, true, N.TopMs * 3.6, OutMost, Fell));
		TestTrue(FString::Printf(TEXT("and is back: %.0f m out, %.0f m down"), OutMost - Edge.FullM, Fell), OutMost < Edge.WallM && Fell > 1 && Fell < 250);
		TestFalse(FString::Printf(TEXT("The %s that goes on does not come back"), Cab), Fly(0, false, N.TopMs * 3.6, OutMost, Fell));
		TestTrue(FString::Printf(TEXT("and falls: %.0f m"), Fell), Fell > 1000);
	}
	return true;
}

#endif
