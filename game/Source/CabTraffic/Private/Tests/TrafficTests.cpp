#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabLaneAssist.h"
#include "CabFreightWay.h"
#include "CabTrafficModel.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FStreet
	{
		FCabRouteNetwork Network;
		FCabTrafficNumbers Numbers;
		bool bReady = false;

		explicit FStreet(FAutomationTestBase& Test)
		{
			FString Why;
			bReady = FCabRouteNetwork::Read(*FCabContent::Current(), Network, Why) && FCabTrafficNumbers::Read(*FCabContent::Current(), false, Numbers, Why);
			if (!bReady) { Test.AddError(Why); }
		}
		FCabTrafficWatcher Player(const TCHAR* Point) const
		{
			FCabTrafficWatcher One;
			One.Place = Network.Points()[Network.FindPoint(Point)].Place + FVector(0, 0, 30);
			return One;
		}
	};
}

// traffic-police-and-gps.md, Traffic: around every player, within the numbers, in lanes and apart.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficFlowTest, "CabChase.CabTraffic.Traffic.KeepsToItsLanesAndApart", Flags)
bool FCabTrafficFlowTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	FCabTrafficModel Model(Street.Numbers, 1);
	TArray<FCabTrafficEvent> Events;
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")) };
	int32 Overlaps = 0, Astray = 0, Checked = 0;
	for (int32 i = 0; i < 60 * 60; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 60, Events);
		if (i % 60 != 59) { continue; }
		for (int32 a = 0; a < Model.Vehicles().Num(); ++a)
		{
			const FCabTrafficVehicle& A = Model.Vehicles()[a];
			++Checked;
			if (FMath::Min(Street.Network.NearestOfficial(A.Place).AwayM, Street.Network.NearestRamp(A.Place, 150)) > 9) { ++Astray; }
			for (int32 b = a + 1; b < Model.Vehicles().Num(); ++b)
			{
				const FCabTrafficVehicle& B = Model.Vehicles()[b];
				if (A.Line == B.Line && A.bForwards == B.bForwards && FVector::Dist(A.Place, B.Place) < (Street.Numbers.Kinds[A.Kind].SizeM.X + Street.Numbers.Kinds[B.Kind].SizeM.X) / 2) { ++Overlaps; }
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d vehicles at the end, %d checks, %d overlaps, %d astray"), Model.Vehicles().Num(), Checked, Overlaps, Astray));
	TestTrue("There is traffic", Model.Vehicles().Num() > 40);
	TestTrue("and not too much", Model.Vehicles().Num() <= Street.Numbers.MostFull + Street.Numbers.MostSimple);
	TestTrue("Hardly any overlap", Overlaps < Checked / 200);
	TestTrue("Hardly any leave the lane", Astray < Checked / 100);
	return true;
}

// Traffic appears only beyond 800 m once the game has begun, and each player has some.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficFarTest, "CabChase.CabTraffic.Traffic.AppearsFarAwayFromEveryPlayer", Flags)
bool FCabTrafficFarTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	FCabTrafficModel Model(Street.Numbers, 2);
	TArray<FCabTrafficEvent> Events;
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")), Street.Player(TEXT("halo_ring_e")) };
	Model.Step(Street.Network, Players, 1.0 / 60, Events);
	TSet<int32> Known;
	int32 Near[2] = {};
	for (const FCabTrafficVehicle& One : Model.Vehicles())
	{
		Known.Add(One.Id);
		for (int32 p = 0; p < 2; ++p) { Near[p] += FVector::Dist(One.Place, Players[p].Place) < 900; }
	}
	TestTrue("Both players have traffic", Near[0] > 10 && Near[1] > 10);
	for (int32 i = 0; i < 60 * 20; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 60, Events);
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			if (Known.Contains(One.Id)) { continue; }
			Known.Add(One.Id);
			for (const FCabTrafficWatcher& Player : Players)
			{
				if (!TestTrue("A new one is far from everybody", FVector::Dist(One.Place, Player.Place) > Street.Numbers.SimpleM - 10)) { return false; }
			}
		}
	}
	return true;
}

// It brakes for a cab in the way, sounds its horn when nearly hit, and stops after a hit.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficReactsTest, "CabChase.CabTraffic.Traffic.MindsThePlayer", Flags)
bool FCabTrafficReactsTest::RunTest(const FString&)
{
	FStreet Street(*this);
	if (!Street.bReady) { return false; }
	Street.Numbers.Fill = 0; // Only the ones put here
	const int32 Line = Street.Network.FindLine(TEXT("MID_NH_L005"));
	FVector Way;
	const FVector Ahead = Street.Network.Lines()[Line].Path.At(300, &Way);
	TArray<FCabTrafficEvent> Events;
	{
		FCabTrafficModel Model(Street.Numbers, 3);
		FCabTrafficWatcher Parked;
		Parked.Place = Ahead + CabLane::Right(Way) * CabLane::AsideM(Street.Network.Lines()[Line]);
		Parked.Ahead = Way;
		const int32 Id = Model.Put(Street.Network, 0, Line, true, 100);
		for (int32 i = 0; i < 60 * 15; ++i) { Model.Step(Street.Network, { Parked }, 1.0 / 60, Events); }
		const FCabTrafficVehicle* One = Model.Find(Id);
		if (!TestNotNull("It is still there", One)) { return false; }
		TestTrue("It stopped behind the cab", FVector::Dist(One->Place, Parked.Place) > 5 && FVector::Dist(One->Place, Parked.Place) < 30 && One->SpeedMs < 1);
	}
	{
		FCabTrafficModel Model(Street.Numbers, 4);
		FCabTrafficWatcher Rude;
		Rude.Velocity = -Way * 45;
		const int32 Id = Model.Put(Street.Network, 0, Line, true, 200);
		Rude.Place = Model.Find(Id)->Place + Way * 90 + CabLane::Right(Way) * 1;
		Events.Reset();
		double Most = 0;
		for (int32 i = 0; i < 70; ++i)
		{
			Model.Step(Street.Network, { Rude }, 1.0 / 60, Events);
			Rude.Place += Rude.Velocity / 60;
			Most = FMath::Max(Most, FMath::Abs(Model.Find(Id)->Aside));
		}
		TestTrue("It sounds its horn", Events.ContainsByPredicate([](const FCabTrafficEvent& One) { return One.Kind == FCabTrafficEvent::EKind::Horn; }));
		TestTrue("and swerves", Most > 0.8);
		Model.Hit(Id, Way * -30);
		TestTrue("A hit does not throw it far", Model.Find(Id)->Thrown.Size() < 25);
		for (int32 i = 0; i < 9; ++i) { Model.Step(Street.Network, { Rude }, 1.0 / 60, Events); }
		const double Crumpled = Model.Find(Id) ? Model.CrumpledNow(*Model.Find(Id)) : 0;
		TestTrue("It crumples", Crumpled > 0.1);
		for (int32 i = 0; i < 60 * 4; ++i) { Model.Step(Street.Network, { Rude }, 1.0 / 60, Events); }
		TestTrue("After a hit it stops with its hazard lights on", Model.Find(Id) && Model.Find(Id)->Driver == ECabDriver::Stopped);
		TestTrue("and stays a little crumpled", Model.Find(Id) && Model.CrumpledNow(*Model.Find(Id)) > 0.02 && Model.CrumpledNow(*Model.Find(Id)) < Crumpled);
	}
	return true;
}

// The developer: honking at cars should have some effect.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficHonkTest, "CabChase.CabTraffic.Traffic.MakesRoomForTheHorn", Flags)
bool FCabTrafficHonkTest::RunTest(const FString&)
{
	FStreet Street(*this);
	if (!Street.bReady) { return false; }
	Street.Numbers.Fill = 0;
	Street.Numbers.HonkAnswers = 1;
	const int32 Line = Street.Network.FindLine(TEXT("MID_NH_L005"));
	for (const bool bHonks : { false, true })
	{
		FCabTrafficModel Model(Street.Numbers, 5);
		const int32 Same = Model.Put(Street.Network, 0, Line, true, 240), Behind = Model.Put(Street.Network, 0, Line, true, 150), Far = Model.Put(Street.Network, 0, Line, true, 400);
		const FVector Way = Model.Find(Same)->Way;
		FCabTrafficWatcher Me;
		Me.Place = Model.Find(Same)->Place - Way * 30;
		Me.Ahead = Way;
		Me.Velocity = Model.Find(Same)->Velocity();
		TArray<FCabTrafficEvent> Events;
		double Before = Model.Find(Same)->SpeedMs, Aside = 0, Fastest = 0;
		for (int32 i = 0; i < 60 * 8; ++i)
		{
			Me.bHonks = bHonks && i < 20;
			Model.Step(Street.Network, { Me }, 1.0 / 60, Events);
			Me.Place += Me.Velocity / 60;
			if (i > 120) { continue; }
			Aside = FMath::Max(Aside, FMath::Abs(Model.Find(Same)->Aside));
			Fastest = FMath::Max(Fastest, Model.Find(Same)->SpeedMs);
			TestTrue("Whoever is behind or far away takes no notice", FMath::Abs(Model.Find(Behind)->Aside) < 0.1 && FMath::Abs(Model.Find(Far)->Aside) < 0.1);
		}
		TestEqual("It makes room only for the horn", Aside > 2, bHonks);
		TestEqual("and hurries", Fastest > Before * 1.1, bHonks);
		TestEqual("It answers once", Events.Num(), bHonks ? 1 : 0);
		TestTrue("and then goes back to its lane", FMath::Abs(Model.Find(Same)->Aside) < 0.3);
	}
	return true;
}

// The developer: "There should not be sharp turns, the vehicles don't work that way."
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficBendTest, "CabChase.CabTraffic.Traffic.TakesBendsAsCurves", Flags)
bool FCabTrafficBendTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	FCabTrafficModel Model(Street.Numbers, 4);
	TArray<FCabTrafficEvent> Events;
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")) };
	TMap<int32, FCabTrafficVehicle> Before;
	int32 Frames = 0, Snaps = 0, Jumps = 0;
	double Hardest = 0;
	for (int32 i = 0; i < 60 * 60; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 60, Events);
		TMap<int32, FCabTrafficVehicle> Now;
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			Now.Add(One.Id, One);
			const FCabTrafficVehicle* Was = Before.Find(One.Id);
			if (!Was) { continue; }
			++Frames;
			const double Deg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Was->Way, One.Way), -1.0, 1.0)));
			Snaps += Deg > 2.5;
			Jumps += FVector::Dist(Was->Place, One.Place) > One.SpeedMs / 60 * 1.6 + 0.2;
			if (Deg <= 3) { Hardest = FMath::Max(Hardest, FMath::DegreesToRadians(Deg) * 60 * One.SpeedMs); }
		}
		Before = MoveTemp(Now);
	}
	UE_LOG(LogTemp, Display, TEXT("%d frames of vehicles, %d snap round, %d jump, hardest turn %.0f m/s2"), Frames, Snaps, Jumps, Hardest);
	TestTrue("None snaps round", Snaps < Frames / 20000);
	TestTrue("None jumps", Jumps < Frames / 20000);

	// Up a whole spiral
	FCabTrafficModel Alone(Street.Numbers, 4);
	const int32 Climb = Street.Network.FindLine(TEXT("SHA_XX_L029"));
	const int32 Id = Alone.Put(Street.Network, 0, Climb, true, 40);
	FCabTrafficWatcher Near;
	Near.Place = Street.Network.Points()[Street.Network.Lines()[Climb].From].Place + FVector(0, 0, 60);
	double Highest = 0, Astray = 0;
	for (int32 i = 0; i < 40 * 60; ++i)
	{
		Alone.Step(Street.Network, { Near }, 1.0 / 60, Events);
		const FCabTrafficVehicle* One = Alone.Find(Id);
		if (!One) { break; }
		double Along = 0;
		Highest = FMath::Max(Highest, One->Place.Z);
		if (One->Line == Climb)
		{
			const FCabRouteLine& Line = Street.Network.Lines()[Climb];
			Line.Path.Nearest(One->Place, Along);
			Astray = FMath::Max(Astray, FVector::Dist(One->Place, Line.Path.At(Along) + FVector(0, 0, Line.RiseM(true, Along))));
		}
	}
	TestTrue("Traffic climbs from level to level", Highest > Near.Place.Z + 100);
	TestTrue("in its lane", Astray < 9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLocksTest, "CabChase.CabTraffic.Giants.LocksLiftShipsStraightUp", Flags)
bool FCabLocksTest::RunTest(const FString&)
{
	int32 Locks = 0;
	for (const FCabItem* Item : FCabContent::Current()->All(TEXT("map/freight_ways/ways")))
	{
		FCabFreightWay Way;
		FString Problem;
		if (!TestTrue("The way is read", FCabFreightWay::Read(*FCabContent::Current(), *Item, Way, Problem))) { AddError(Problem); return false; }
		Locks += Way.Locks().Num();
		constexpr double Dt = 0.25;
		FVector Facing, Velocity, Before = FVector::ZeroVector;
		int32 Lock = INDEX_NONE;
		TSet<int32> Used;
		double Apart = 0, Aside = 0;
		for (double T = 0; T <= Way.PeriodS() + 1; T += Dt)
		{
			const FVector Place = Way.At(T, Facing, Velocity, Lock);
			if (T > 0) { Apart = FMath::Max(Apart, FVector::Dist(Place - Before, Velocity * Dt)); }
			if (Lock != INDEX_NONE)
			{
				Used.Add(Lock);
				Aside = FMath::Max(Aside, FVector::Dist2D(Place, Way.Locks()[Lock].Place));
			}
			Before = Place;
		}
		// A rounded bend is a little shorter
		TestTrue(Item->Id + TEXT(": moves about as fast as it says, without a jump"), Apart < 1.5);
		TestTrue(TEXT("and straight up and down in its locks"), Aside < 0.1);
		TestEqual(TEXT("It uses all of them"), Used.Num(), Way.Locks().Num());
	}
	TestEqual("Two locks with two chambers each", Locks, 4);
	return true;
}

#endif
