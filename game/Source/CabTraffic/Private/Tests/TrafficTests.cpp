#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabDrones.h"
#include "CabLaneAssist.h"
#include "CabFreightWay.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabTrams.h"
#include "CabFacing.h"
#include "CabGaps.h"
#include "CabSights.h"
#include "CabGlows.h"
#include "CabEdge.h"
#include "CabEdgeWall.h"
#include "CabHarbor.h"
#include "CabLifts.h"
#include "CabPress.h"
#include "CabCity.h"
#include "CabCrowds.h"
#include "CabDens.h"
#include "CabHides.h"
#include "CabRooms.h"
#include "CabUnits.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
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
// traffic-police-and-gps.md, Giants: drones stream off the depots to nearby windows and back, and dodge you.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDronesTest, "CabChase.CabTraffic.Giants.DronesDeliverAndDodge", Flags)
bool FCabDronesTest::RunTest(const FString&)
{
	FCabDroneNumbers Numbers;
	FString Why;
	if (!FCabDroneNumbers::Read(*FCabContent::Current(), Numbers, Why)) { AddError(Why); return false; }
	FCabDroneSwarm Swarm(Numbers, 5);
	TestEqual("Twelve for each depot", Swarm.Drones().Num(), 12);
	FCabDroneSwarm::FShip Ship;
	Ship.Way = FVector(1, 0, 0);
	Ship.Velocity = Ship.Way * 40 / 3.6;
	Ship.SizeM = FVector(42, 14, 15);
	// A street 100 m wide with the ship in the middle
	auto Look = [](const FVector& From, const FVector& To, FVector& Wall)
	{
		if (FMath::Abs(To.Y) < 50) { return false; }
		Wall = FMath::Lerp(From, To, (50 * FMath::Sign(To.Y) - From.Y) / (To.Y - From.Y));
		return true;
	};
	using EDoes = FCabDroneSwarm::EDoes;
	TSet<int32> AtWindow, Home;
	double Widest = 0, Furthest = 0;
	auto Go = [&](double Seconds, const TArray<FVector>& Cabs)
	{
		for (double T = 0; T < Seconds; T += 1.0 / 60)
		{
			Ship.Place += Ship.Velocity / 60;
			Swarm.Fly(Ship, Cabs, 1.0 / 60, Look);
			for (int32 i = 0; i < 12; ++i)
			{
				const FCabDroneSwarm::FDrone& One = Swarm.Drones()[i];
				if (One.Does == EDoes::AtWindow) { AtWindow.Add(i); }
				if (One.Does == EDoes::Aboard && AtWindow.Contains(i)) { Home.Add(i); }
				Widest = FMath::Max(Widest, FMath::Abs(One.Place.Y));
				Furthest = FMath::Max(Furthest, FVector::Dist(One.Place, Ship.Place));
			}
		}
	};
	Go(120, {});
	TestEqual("Every one has been to a window", AtWindow.Num(), 12);
	TestEqual("and come home to the ship, which flew on", Home.Num(), 12);
	TestTrue("None went into the wall", Widest < 50);
	TestTrue("None was left behind", Furthest < 300);
	// Somebody stands in the way of one
	int32 Which = INDEX_NONE;
	for (int32 Try = 0; Try < 600 && Which == INDEX_NONE; ++Try) { Go(1.0 / 60, {}); Which = Swarm.Drones().IndexOfByPredicate([](const auto& One) { return One.Does == EDoes::Out && FMath::Abs(One.Place.Y) > 12 && FMath::Abs(One.Place.Y) < 20; }); }
	if (!TestTrue("One is on its way", Which != INDEX_NONE)) { return false; }
	const FCabDroneSwarm::FDrone Met = Swarm.Drones()[Which];
	const FVector Cab = Met.Place + (Met.To - Met.Place).GetSafeNormal() * 15 + FVector(1.5, 0, 0);
	double Nearest = 1e9;
	for (int32 i = 0; i < 240; ++i) { Go(1.0 / 60, { Cab }); Nearest = FMath::Min(Nearest, FVector::Dist(Swarm.Drones()[Which].Place, Cab)); }
	TestTrue("It keeps out of the way", Nearest > Numbers.HitM);
	for (int32 Try = 0; Try < 1200 && Swarm.Drones()[Which].Does == EDoes::Aboard; ++Try) { Go(1.0 / 60, {}); }
	TestTrue("But a cab that is quicker knocks it down", Swarm.Hit(Swarm.Drones()[Which].Place, FVector(60, 0, 0), Numbers.HitM) >= 1 && Swarm.Drones()[Which].Does == EDoes::Down);
	Go(Numbers.DownS + 0.1, {});
	TestTrue("and there is a new one", Swarm.Drones()[Which].Does != EDoes::Down);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficFlowTest, "CabChase.CabTraffic.Traffic.KeepsToItsLanesAndApart", Flags)
bool FCabTrafficFlowTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	FCabTrafficModel Model(Street.Numbers, 1);
	TArray<FCabTrafficEvent> Events;
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")) };
	int32 Overlaps = 0, Astray = 0, Checked = 0, OneWay = 0, Start = 0, End = 0, Between = 0;
	for (int32 i = 0; i < 60 * 60; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 60, Events);
		if (i % 60 != 59) { continue; }
		for (int32 a = 0; a < Model.Vehicles().Num(); ++a)
		{
			const FCabTrafficVehicle& A = Model.Vehicles()[a];
			++Checked;
			if (FMath::Min(Street.Network.NearestOfficial(A.Place).AwayM, Street.Network.NearestRamp(A.Place, 150)) > 9 + Street.Network.Lines()[A.Line].RowAside(A.Row)) { ++Astray; }
			for (int32 b = a + 1; b < Model.Vehicles().Num(); ++b)
			{
				const FCabTrafficVehicle& B = Model.Vehicles()[b];
				if (A.Line == B.Line && A.Row == B.Row && A.bForwards == B.bForwards && FVector::Dist(A.Place, B.Place) < (Street.Numbers.Kinds[A.Kind].SizeM.X + Street.Numbers.Kinds[B.Kind].SizeM.X) / 2) { ++Overlaps; (Street.Network.Lines()[A.Line].bOneWay ? OneWay : A.AlongM < 120 ? Start : A.AlongM > Street.Network.Lines()[A.Line].Path.LengthM() - 120 ? End : Between)++; }
			}
		}
	}
	AddInfo(FString::Printf(TEXT("%d vehicles at the end, %d checks, %d overlaps, %d astray"), Model.Vehicles().Num(), Checked, Overlaps, Astray));
	TestTrue("There is traffic", Model.Vehicles().Num() > 40);
	TestTrue("and not too much", Model.Vehicles().Num() <= Street.Numbers.MostFull + Street.Numbers.MostSimple);
	TestTrue(FString::Printf(TEXT("Hardly any overlap: %d of %d. One way %d, at the start %d, at the end %d, between %d"), Overlaps, Checked, OneWay, Start, End, Between), Overlaps < Checked / 200);
	TestTrue("Hardly any leave the lane", Astray < Checked / 100);
	return true;
}

// traffic-police-and-gps.md, Traffic: the Middles are the fullest, the Halo is nearly empty, people work less and go out more the higher they live,
// and nobody goes where their kind of vehicle does not belong.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficTripsTest, "CabChase.CabTraffic.Traffic.HasReasonsToFly", Flags)
bool FCabTrafficTripsTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	const FCabRouteNetwork& Net = Street.Network;
	TArray<FCabTrafficEvent> Events;
	TMap<FString, int32> Lines, Homes, Works;
	int32 Astray = 0, All = 0;
	for (const TCHAR* Point : { TEXT("halo_ring_e"), TEXT("noodle_heights_hub") })
	{
		FCabTrafficModel Model(Street.Numbers, 3);
		const TArray<FCabTrafficWatcher> Players = { Street.Player(Point) };
		for (int32 i = 0; i < 30 * 40; ++i)
		{
			Model.Step(Net, Players, 1.0 / 30, Events);
			if (i == 0)
			{
				for (const FCabTrafficVehicle& One : Model.Vehicles())
				{
					if (!TestTrue("Everybody lives somewhere and goes somewhere", One.Home != INDEX_NONE && One.Goal != INDEX_NONE)) { return false; }
					const FString& Lives = Net.Points()[One.Home].Layer;
					++Lines.FindOrAdd(Net.Lines()[One.Line].Layer);
					if (One.Purpose != ECabTrip::Work && One.Purpose != ECabTrip::Leisure) { continue; }
					++Homes.FindOrAdd(Lives);
					Works.FindOrAdd(Lives) += One.Purpose == ECabTrip::Work;
				}
			}
		}
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			++All;
			const FString& Layer = Net.Lines()[One.Line].Layer;
			const auto* Mix = Street.Numbers.Mix.Find(Layer);
			Astray += !Mix || !Mix->ContainsByPredicate([&](const TPair<int32, double>& Kind) { return Kind.Key == One.Kind; });
		}
	}
	AddInfo(FString::Printf(TEXT("Vehicles: Halo %d, Middles %d. To work: Halo %d of %d, Middles %d of %d. %d of %d where they do not belong"), Lines.FindRef(TEXT("halo")), Lines.FindRef(TEXT("middles")),
		Works.FindRef(TEXT("halo")), Homes.FindRef(TEXT("halo")), Works.FindRef(TEXT("middles")), Homes.FindRef(TEXT("middles")), Astray, All));
	TestTrue("The Middles are much fuller than the Halo", Lines.FindRef(TEXT("middles")) > Lines.FindRef(TEXT("halo")) * 3);
	TestTrue("They work more in the Middles", double(Works.FindRef(TEXT("middles"))) / FMath::Max(1, Homes.FindRef(TEXT("middles"))) > double(Works.FindRef(TEXT("halo"))) / FMath::Max(1, Homes.FindRef(TEXT("halo"))));
	TestTrue("Hardly any where they do not belong", Astray * 20 < All);
	return true;
}

// The developer: a lane up or down takes you there faster than your own cab. So nobody may queue in one
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficShaftTest, "CabChase.CabTraffic.Traffic.LanesUpAndDownKeepMoving", Flags)
bool FCabTrafficShaftTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	TArray<FCabTrafficEvent> Events;
	double Worst = UE_DOUBLE_BIG_NUMBER;
	int32 Jams = 0, All = 0;
	for (const FCabRouteLine& Line : Street.Network.Lines())
	{
		if (!Line.IsColumn()) { continue; }
		FCabTrafficModel Model(Street.Numbers, 7);
		FCabTrafficWatcher One;
		One.Place = Line.Path.At(Line.ColumnToM) + FVector(60, 60, 0);
		const TArray<FCabTrafficWatcher> Players = { One };
		const int32 Its = int32(&Line - Street.Network.Lines().GetData());
		double Sum = 0, Count = 0, RoadSum = 0, RoadCount = 0;
		constexpr int32 PerS = 15, ForS = 150, FromS = 90;
		for (int32 i = 0; i < PerS * ForS; ++i)
		{
			Model.Step(Street.Network, Players, 1.0 / PerS, Events);
			if (i < PerS * FromS || i % PerS) { continue; }
			for (const FCabTrafficVehicle& V : Model.Vehicles())
			{
				if (V.Line == Its && V.AlongM > Line.ColumnFromM && V.AlongM < Line.ColumnToM) { Sum += V.SpeedMs; ++Count; }
				else if (V.Line != INDEX_NONE && V.Line != Its) { RoadSum += V.SpeedMs; ++RoadCount; }
			}
		}
		const double Ms = Count > 0 ? Sum / Count : Line.ColumnMs;
		++All;
		Jams += Ms < 15;
		Worst = FMath::Min(Worst, Ms);
		AddInfo(FString::Printf(TEXT("%s: %.1f m/s, %.1f vehicles in it, %.1f m/s elsewhere, %.0f vehicles"), *Line.Id, Ms, Count / (ForS - FromS), RoadSum / FMath::Max(1.0, RoadCount), RoadCount / (ForS - FromS)));
	}
	TestEqual(FString::Printf(TEXT("Lanes of %d where people queue, the slowest at %.1f m/s"), All, Worst), Jams, 0);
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

// flight-feel.md, Crashes: whatever drives into a cab that stands still hits it, and does not go through it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficRunsIntoTest, "CabChase.CabTraffic.Traffic.CannotDriveThroughAStandingCab", Flags)
bool FCabTrafficRunsIntoTest::RunTest(const FString&)
{
	FStreet Street(*this);
	if (!Street.bReady) { return false; }
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	ACabPawn* Cab = World->SpawnActor<ACabPawn>();
	if (Cab && !Cab->HasActorBegunPlay()) { Cab->DispatchBeginPlay(); }
	ACabTraffic* Traffic = World->SpawnActor<ACabTraffic>();
	FString Problem;
	if (TestTrue("A cab and traffic", Cab && Cab->Flight() && Traffic && Traffic->Start(Problem)))
	{
		const int32 Line = Street.Network.FindLine(TEXT("MID_NH_L005"));
		const int32 Truck = Traffic->Model()->Tuned().Kinds.IndexOfByPredicate([](const FCabTrafficKind& Kind) { return Kind.Id == TEXT("baler"); });
		if (TestTrue("There is a garbage truck", Truck != INDEX_NONE))
		{
			// Too close to stop, as when a cab drops in front of it
			const int32 Id = Traffic->Model()->Put(Street.Network, Truck, Line, true, 300);
			const FVector From = Traffic->Model()->Find(Id)->Place, Way = Traffic->Model()->Find(Id)->Way;
			const FVector Start = From + Way * 14;
			Cab->PutAt(Start, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)) + 90);
			AActor* Flying = Cab;
			for (int32 i = 0; i < 60 * 3; ++i)
			{
				Traffic->Fly(Street.Network, 1.0f / 60);
				Flying->Tick(1.0f / 60);
			}
			const FCabTrafficVehicle* After = Traffic->Model()->Find(Id);
			TestTrue("The cab felt it", Cab->Crashes() > 0);
			TestTrue("and was pushed along", FVector::DotProduct(CabUnits::FromUnreal(Cab->GetActorLocation()) - Start, Way) > 0.5);
			TestTrue("The truck did not go through", After && FVector::DotProduct(CabUnits::FromUnreal(Cab->GetActorLocation()) - After->Place, Way) > 2);
		}
	}
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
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
		// Parked in the middle of a bend, where it is not straight ahead
		int32 Bends = 0, Touched = 0;
		for (int32 a = 0; a < Street.Network.Lines().Num(); ++a)
		{
			const FCabRouteLine& Its = Street.Network.Lines()[a];
			if (!Its.bOfficial || Its.SpeedMs <= 0 || Its.Path.LengthM() < 400) { continue; }
			FCabTrafficModel Model(Street.Numbers, a);
			const int32 Id = Model.Put(Street.Network, 0, a, true, Its.Path.LengthM() - 200);
			const FCabTrafficVehicle First = *Model.Find(Id);
			const FCabRamp& Ramp = Street.Network.Ramp({ a, true }, { First.Next, First.bNextForwards });
			if (!Ramp.IsSet() || Ramp.CutM < 30) { continue; }
			++Bends;
			FVector There;
			FCabTrafficWatcher Parked;
			Parked.Place = First.Trip().At(Street.Network, Its.Path.LengthM(), There);
			Parked.Ahead = There;
			Parked.SizeM = FVector(5, 2, 1.7);
			double Nearest = 1000;
			for (int32 i = 0; i < 60 * 14; ++i)
			{
				Model.Step(Street.Network, { Parked }, 1.0 / 60, Events);
				if (const FCabTrafficVehicle* One = Model.Find(Id)) { Nearest = FMath::Min(Nearest, FVector::Dist(One->Place, Parked.Place)); }
			}
			Touched += Nearest < 5;
		}
		UE_LOG(LogTemp, Display, TEXT("%d vehicles came round a bend with a cab parked in it, %d touched it"), Bends, Touched);
		TestTrue("They stop in time for a cab in a bend", Bends > 50 && Touched == 0);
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

// The developer: crash into cars on purpose, and knock them into buildings.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficKnockTest, "CabChase.CabTraffic.Traffic.CanBeKnockedIntoBuildings", Flags)
bool FCabTrafficKnockTest::RunTest(const FString&)
{
	FStreet Street(*this);
	if (!Street.bReady) { return false; }
	Street.Numbers.Fill = 0;
	const int32 Line = Street.Network.FindLine(TEXT("MID_NH_L005"));
	for (const double Kmh : { 40.0, 150.0 })
	{
		FCabTrafficModel Model(Street.Numbers, 6);
		const int32 Id = Model.Put(Street.Network, 0, Line, true, 200);
		const FVector From = Model.Find(Id)->Place, Right = CabLane::Right(Model.Find(Id)->Way);
		// A wall 12 m to the right
		Model.Sweep = [&](const FVector& A, const FVector& B, const FVector& Size, const FVector&, FVector& Normal)
		{
			const double Now = FVector::DotProduct(A - From, Right), Then = FVector::DotProduct(B - From, Right), Wall = 12 - Size.Y / 2;
			Normal = -Right;
			return Then <= Wall ? 1.0 : FMath::Clamp((Wall - Now) / (Then - Now), 0.0, 1.0);
		};
		FCabTrafficWatcher Me;
		Me.Place = From - Right * 40;
		TArray<FCabTrafficEvent> Events;
		Model.Step(Street.Network, { Me }, 1.0 / 60, Events);
		Model.Hit(Id, Right * Kmh / 3.6, 0.5);
		double Most = 0;
		for (int32 i = 0; i < 120 && Model.Find(Id); ++i)
		{
			Model.Step(Street.Network, { Me }, 1.0 / 60, Events);
			if (const FCabTrafficVehicle* One = Model.Find(Id)) { Most = FMath::Max(Most, FVector::DotProduct(One->Place - From, Right)); }
		}
		const bool bWreck = Events.ContainsByPredicate([](const FCabTrafficEvent& One) { return One.Kind == FCabTrafficEvent::EKind::Wreck; });
		TestTrue("It never goes through the wall", Most < 12);
		TestEqual(FString::Printf(TEXT("Wrecked at %.0f km/h"), Kmh), bWreck, Kmh > 100);
		if (bWreck)
		{
			for (int32 i = 0; i < 60 * 6; ++i) { Model.Step(Street.Network, { Me }, 1.0 / 60, Events); }
			TestNull("A wreck is gone soon", Model.Find(Id));
		}
	}
	return true;
}

// cabs-and-garage.md, Pulse horn: engines nearby stop for a moment, and then go on.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficStallTest, "CabChase.CabTraffic.Traffic.StopsForAPulse", Flags)
bool FCabTrafficStallTest::RunTest(const FString&)
{
	FStreet Street(*this);
	if (!Street.bReady) { return false; }
	Street.Numbers.Fill = 0;
	const int32 Line = Street.Network.FindLine(TEXT("MID_NH_L005"));
	FCabTrafficModel Model(Street.Numbers, 5);
	const int32 Near = Model.Put(Street.Network, 0, Line, true, 150), Far = Model.Put(Street.Network, 0, Line, true, 260);
	const double Before = Model.Find(Near)->SpeedMs, FarBefore = Model.Find(Far)->SpeedMs;
	TestEqual("One is close enough", Model.Stall(Model.Find(Near)->Place, 40, 2), 1);
	TArray<FCabTrafficEvent> Events;
	FCabTrafficWatcher Me;
	Me.Place = Model.Find(Near)->Place + FVector(0, 0, 60);
	for (int32 i = 0; i < 90; ++i) { Model.Step(Street.Network, { Me }, 1.0 / 60, Events); }
	TestTrue("It stands", Model.Find(Near)->SpeedMs < 0.1);
	TestTrue("and the other flies on", Model.Find(Far) && Model.Find(Far)->SpeedMs > FarBefore * 0.5);
	for (int32 i = 0; i < 240; ++i) { Model.Step(Street.Network, { Me }, 1.0 / 60, Events); }
	TestTrue("Then it goes on", Model.Find(Near) && Model.Find(Near)->SpeedMs > Before * 0.5);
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
		TestTrue("It changed to the free lane and stays there", FMath::IsNearlyEqual(Model.Find(Same)->Aside, bHonks ? Street.Network.Lines()[Line].RowAside(1) : 0, 0.3));
	}

	// "When I honk at big trucks they turn sideways, preventing me from getting around and causing a traffic jam."
	int32 Long = 0;
	for (int32 i = 0; i < Street.Numbers.Kinds.Num(); ++i) { if (Street.Numbers.Kinds[i].SizeM.X > Street.Numbers.Kinds[Long].SizeM.X) { Long = i; } }
	FCabTrafficNumbers Trucks = Street.Numbers;
	Trucks.Kinds[Long].SizeM = FVector(14, 4, 4);
	const double LongM = 14;
	for (const bool bBeside : { false, true })
	{
		FCabTrafficModel Model(Trucks, 5);
		const int32 Truck = Model.Put(Street.Network, Long, Line, true, 200), Other = bBeside ? Model.Put(Street.Network, Long, Line, true, 200, 1) : INDEX_NONE;
		const FVector Way = Model.Find(Truck)->Way, Right = CabLane::Right(Way);
		const double Nose = Model.Find(Truck)->Heading;
		// Something stands in both lanes ahead, so nobody gets on
		FCabTrafficWatcher Wall, Me;
		Wall.Place = Model.Find(Truck)->Place + Way * (LongM / 2 + 60) + Right * 2.6;
		Wall.Ahead = Right;
		Wall.SizeM = FVector(4, 12, 4);
		Me.Place = Model.Find(Truck)->Place - Way * (LongM / 2 + 12);
		Me.Ahead = Way;
		Me.SizeM = FVector(5, 2, 1.5);
		TArray<FCabTrafficEvent> Events;
		double Turned = 0, FastestAside = 0;
		for (int32 i = 0; i < 60 * 14; ++i)
		{
			Me.bHonks = i > 420 && i < 600;
			Me.Place = Model.Find(Truck)->Place - Way * (LongM / 2 + 12);
			const FVector Was = Model.Find(Truck)->Place;
			Model.Step(Street.Network, { Wall, Me }, 1.0 / 60, Events);
			Turned = FMath::Max(Turned, FMath::Abs(FMath::FindDeltaAngleDegrees(Nose, Model.Find(Truck)->Heading)));
			FastestAside = FMath::Max(FastestAside, FMath::Abs(FVector::DotProduct(Model.Find(Truck)->Place - Was, Right)) * 60);
		}
		const FCabTrafficVehicle& It = *Model.Find(Truck);
		TestTrue(FString::Printf(TEXT("A standing truck of %.0f m keeps its nose straight, turned %.1f"), LongM, Turned), It.SpeedMs < 1 && Turned < 3);
		TestTrue(FString::Printf(TEXT("It moves over without a jump, %.1f m/s"), FastestAside), FastestAside < Street.Numbers.SlideMs * 1.3);
		TestTrue(bBeside ? TEXT("It stays where it is while somebody is beside it") : TEXT("It clears the lane"), FMath::IsNearlyEqual(It.Aside, bBeside ? 0 : Street.Network.Lines()[Line].RowAside(1), 0.3));
		if (bBeside) { TestTrue("The one beside it stays too", FMath::Abs(FVector::DotProduct(Model.Find(Other)->Place - It.Place, Right)) > 4.5); }
	}
	return true;
}

// On film a truck came head-on into the cab's lane. Whoever comes the other way keeps to their side, whether somebody honks or not
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficOncomingTest, "CabChase.CabTraffic.Traffic.StaysOnItsSide", Flags)
bool FCabTrafficOncomingTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	const int32 Line = Street.Network.FindLine(TEXT("MID_NH_L001"));
	int32 Seen = 0, Across = 0;
	FString First;
	for (int32 Seed = 0; Seed < 12; ++Seed)
	{
		FCabTrafficModel Model(Street.Numbers, 20 + Seed);
		TArray<FCabTrafficEvent> Events;
		FCabTrafficWatcher Me;
		Me.Ahead = FVector(0.67, 0.74, 0).GetSafeNormal();
		Me.Place = FVector(-550, -451, 1611);
		Me.SizeM = FVector(5, 2, 1.5);
		Me.bPlayer = true;
		for (int32 i = 0; i < 60 * 12; ++i)
		{
			Me.Velocity = Me.Ahead * 20;
			Me.Place += Me.Velocity / 60;
			Me.bHonks = Seed % 2 && i > 120;
			Model.Step(Street.Network, { Me }, 1.0 / 60, Events);
			for (const FCabTrafficVehicle& One : Model.Vehicles())
			{
				if (One.Line != Line || One.Driver != ECabDriver::Flying || FVector::DotProduct(One.Way, Me.Ahead) > -0.5 || FVector::Dist(One.Place, Me.Place) > 120) { continue; }
				++Seen;
				const double Side = FVector::DotProduct(One.Place - Me.Place, CabLane::Right(Me.Ahead));
				if (Side > -3) { ++Across; if (First.IsEmpty()) { First = FString::Printf(TEXT("seed %d at %.1f s, number %d, %.1f m beside, row %d, aside %.1f, honked %.1f side %.0f, along %.0f, forwards %d, %s"), Seed, i / 60.0, One.Id, Side, One.Row, One.Aside, One.HonkedS, One.HonkSide, One.AlongM, One.bForwards, *One.Place.ToCompactString()); } }
			}
		}
	}
	TestTrue("There is traffic the other way", Seen > 1000);
	// As on film: a long truck that is just changing lanes
	FCabTrafficNumbers Long = Street.Numbers;
	Long.Fill = 0;
	Long.Kinds[0].SizeM = FVector(14, 4, 4);
	const FCabRouteLine& Road = Street.Network.Lines()[Line];
	for (const int32 Row : { 0, 1 })
	{
		for (double Gap = 70; Gap < 170; Gap += 10)
		{
			FCabTrafficModel Model(Long, 7);
			const int32 Truck = Model.Put(Street.Network, 0, Line, false, Road.Path.LengthM() / 2 - Gap / 2, Row);
			const FVector Way = Model.Find(Truck)->Way, Right = CabLane::Right(Way), From = Model.Find(Truck)->Place;
			FCabTrafficWatcher Me;
			Me.Ahead = -Way;
			Me.Place = From + Way * Gap - Right * (6 + Road.RowAside(Row));
			Me.SizeM = FVector(5, 2, 1.5);
			Me.Velocity = -Way * 32;
			Me.bPlayer = true;
			TArray<FCabTrafficEvent> Events;
			double Least = 0;
			for (int32 i = 0; i < 60 * 5; ++i)
			{
				Me.Place += Me.Velocity / 60;
				Me.bHonks = i > 10;
				Model.Step(Street.Network, { Me }, 1.0 / 60, Events);
				if (const FCabTrafficVehicle* One = Model.Find(Truck)) { Least = FMath::Min(Least, One->Aside); }
			}
			TestTrue(FString::Printf(TEXT("The truck in lane %d, %.0f m away, goes %.1f m towards the other way"), Row, Gap, Least), Least > -1);
		}
	}
	TestEqual(FString::Printf(TEXT("Nobody comes across: %s"), *First), Across, 0);
	return true;
}

// The developer met jams on 1 January 2027. Nobody may cause them but the players. Left alone, a quarter of those around the first place
// stood for good after five minutes, and the second is beside the roundabout of the Middles. At the third, whoever let those out of the lift
// go first stood for two and a half minutes
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficFlowsTest, "CabChase.CabTraffic.Traffic.DoesNotJamByItself", Flags)
bool FCabTrafficFlowsTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	for (const FVector& Where : { FVector(1187, 320, 1650), FVector(-600, -500, 1650), FVector(1250, 0, 2480) })
	{
		const bool bHigh = Where.Z > 2000;
		FCabTrafficModel Model(Street.Numbers, bHigh ? 12 : 11);
		TArray<FCabTrafficEvent> Events;
		FCabTrafficWatcher Me;
		Me.Place = Where;
		Me.bPlayer = true;
		TMap<int32, double> Still;
		double Longest = 0, Seen = 0, Crept = 0;
		constexpr double Dt = 1.0 / 30;
		for (int32 i = 0; i < 30 * 240; ++i)
		{
			Model.Step(Street.Network, { Me }, Dt, Events);
			for (const FCabTrafficVehicle& One : Model.Vehicles()) { double& S = Still.FindOrAdd(One.Id); S = One.Driver == ECabDriver::Flying && One.Line != INDEX_NONE && One.SpeedMs < 1 ? S + Dt : 0; }
			if (i < 30 * 60 || i % 150 != 0) { continue; }
			for (const FCabTrafficVehicle& One : Model.Vehicles())
			{
				if (One.Line == INDEX_NONE || FVector::Dist(One.Place, Where) > 500) { continue; }
				++Seen;
				Crept += One.SpeedMs < 4;
				Longest = FMath::Max(Longest, Still.FindRef(One.Id));
			}
		}
		int32 Near = 0, Stuck = 0;
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			if (One.Line == INDEX_NONE || FVector::Dist(One.Place, Where) > 500) { continue; }
			++Near;
			Stuck += Still.FindRef(One.Id) > 20;
		}
		const FString Said = FString::Printf(TEXT("around %s: %d vehicles, %.0f%% slow, %d stuck, the longest wait %.0f s"), *Where.ToCompactString(), Near, Crept / FMath::Max(1.0, Seen) * 100, Stuck, Longest);
		UE_LOG(LogTemp, Display, TEXT("%s"), *Said);
		TestTrue("There is a lot of traffic " + Said, Near > (bHigh ? 200 : 400));
		TestTrue("Most of it moves " + Said, Crept < Seen * 0.5);
		TestTrue("Nobody stands for good " + Said, Stuck < Near / 50);
		TestTrue("or for long " + Said, Longest < 60);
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

	// Up a whole column, with its nose level and turned round to the way out
	FCabTrafficModel Alone(Street.Numbers, 4);
	const int32 Climb = Street.Network.FindLine(TEXT("SHA_XX_L029"));
	const int32 Id = Alone.Put(Street.Network, 0, Climb, true, 40);
	const double Began = Alone.Find(Id)->Heading;
	double Steepest = 0, Turned = 0;
	FCabTrafficWatcher Near;
	Near.Place = Street.Network.Points()[Street.Network.Lines()[Climb].From].Place + FVector(0, 0, 60);
	double Highest = 0, Astray = 0;
	for (int32 i = 0; i < 60 * 60; ++i)
	{
		Alone.Step(Street.Network, { Near }, 1.0 / 60, Events);
		const FCabTrafficVehicle* One = Alone.Find(Id);
		if (!One) { break; }
		double Along = 0;
		Highest = FMath::Max(Highest, One->Place.Z);
		if (One->Line == Climb)
		{
			if (One->Way.Z > 0.99) { Steepest = FMath::Max(Steepest, FMath::Abs(One->Nose().Z)); Turned = FMath::Abs(CabFlight::TurnBetween(Began, One->Heading)); }
			const FCabRouteLine& Line = Street.Network.Lines()[Climb];
			Line.Path.Nearest(One->Place, Along);
			Astray = FMath::Max(Astray, FVector::Dist(One->Place, Line.Path.At(Along) + FVector(0, 0, Line.RiseM(true, Along))));
		}
	}
	TestTrue("Traffic climbs from level to level", Highest > Near.Place.Z + 100);
	TestTrue("in its lane", Astray < 9);
	TestTrue("with its nose level", Steepest < 0.15);
	TestTrue("and it turns round on the way", Turned > 170);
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

// Each car follows the one before it, the two tracks never touch, and no train runs into the next.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrainsTest, "CabChase.CabTraffic.Trains.CarsFollowEachOther", Flags)
bool FCabTrainsTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACabTrains* Trains = World->SpawnActor<ACabTrains>();
	FString Problem;
	TestTrue(TEXT("Trains run ") + Problem, Trains->Start(Problem));
	TestTrue("Many of them", Trains->Count() > 30 && Trains->Cars() > 300);
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double CarM = Content->Tuning(TEXT("trains.car_m")).Get(0), WideM = Content->TuningList(TEXT("trains.kinds.metro.size_m"))[1];
	double Shortest = 1e9, Longest = 0, Sharpest = 1, Nearest = 1e9;
	for (double Clock = 0; Clock < 300; Clock += 7)
	{
		TArray<FVector> Heads, Tails;
		for (int32 t = 0; t < Trains->Count(); ++t)
		{
			TArray<ACabTrains::FCar> Its;
			Trains->CarsOf(t, Clock, Its);
			Heads.Add(Its[0].Place);
			for (int32 k = 1; k < Its.Num(); ++k)
			{
				Shortest = FMath::Min(Shortest, FVector::Dist(Its[k - 1].Place, Its[k].Place));
				Longest = FMath::Max(Longest, FVector::Dist(Its[k - 1].Place, Its[k].Place));
				Sharpest = FMath::Min(Sharpest, FVector::DotProduct(Its[k - 1].Facing, Its[k].Facing));
			}
			Tails.Add(Its.Last().Place);
		}
		for (int32 a = 0; a < Heads.Num(); ++a) { for (int32 b = 0; b < Tails.Num(); ++b) { if (a != b) { Nearest = FMath::Min(Nearest, FVector::Dist(Heads[a], Tails[b])); } } }
	}
	AddInfo(FString::Printf(TEXT("Between cars %.1f to %.1f m, sharpest %.0f degrees, nearest other train %.1f m"), Shortest, Longest, FMath::RadiansToDegrees(FMath::Acos(Sharpest)), Nearest));
	TestTrue(FString::Printf(TEXT("Cars neither overlap nor come apart: %.2f to %.2f m"), Shortest, Longest), Shortest > CarM - 0.3 && Longest < CarM + 0.3);
	TestTrue("and bend a little at a time", Sharpest > 0.85);
	TestTrue("Trains pass each other with air between", Nearest > WideM + 2);
	// Every platform sees a train stand still behind it
	TestEqual("Nine stations with two sides", CabLedges::Platforms().Num(), 18);
	TArray<double> StoodS;
	StoodS.SetNumZeroed(CabLedges::Platforms().Num());
	for (double Clock = 0; Clock < 200; Clock += 1)
	{
		for (int32 t = 0; t < Trains->Count(); ++t)
		{
			TArray<ACabTrains::FCar> Its;
			if (Trains->CarsOf(t, Clock, Its) > 0) { continue; }
			const FVector Middle = (Its[(Its.Num() - 1) / 2].Place + Its[Its.Num() / 2].Place) / 2;
			for (int32 i = 0; i < StoodS.Num(); ++i) { StoodS[i] += FVector::Dist2D(Middle, CabLedges::Platforms()[i].Edge.At(0, 8.99, 0)) < 1 ? 1 : 0; }
		}
	}
	for (int32 i = 0; i < StoodS.Num(); ++i) { TestTrue(FString::Printf(TEXT("%s: a train stood there for %.0f s"), *CabLedges::Platforms()[i].Name, StoodS[i]), StoodS[i] > 15); }
	World->DestroyWorld(false);
	return true;
}

// traffic-police-and-gps.md, Outside the lanes: some fly between the lanes and the buildings, never through a wall, and swap with those in the lanes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficLocalTest, "CabChase.CabTraffic.Traffic.GoesToAndFromBuildings", Flags)
bool FCabTrafficLocalTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady) { return false; }
	FCabTrafficModel Model(Street.Numbers, 5);
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")) };
	// Upright round towers of 20 m, 160 m apart
	auto Off = [](const FVector& P) { return FVector(P.X - FMath::GridSnap(P.X, 160.0), P.Y - FMath::GridSnap(P.Y, 160.0), 0); };
	Model.Sweep = [&](const FVector& From, const FVector& To, const FVector& SizeM, const FVector&, FVector& OutNormal)
	{
		const double Long = FVector::Dist(From, To);
		for (double At = 0; At <= Long; At += 0.5)
		{
			const FVector P = Off(From + (To - From) * (At / FMath::Max(0.01, Long)));
			if (P.Size() < 20 + SizeM.Y / 2) { OutNormal = P.GetSafeNormal(); return FMath::Max(0.0, At - 0.5) / FMath::Max(0.01, Long); }
		}
		return 1.0;
	};
	TArray<FCabTrafficEvent> Events;
	TMap<int32, ECabDriver> Was;
	TMap<int32, FVector> At;
	int32 Left = 0, Joined = 0, Jumps = 0, Inside = 0, Checked = 0, Moving = 0;
	for (int32 i = 0; i < 30 * 60; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 30, Events);
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			if (const ECabDriver* Before = Was.Find(One.Id))
			{
				Left += *Before == ECabDriver::Flying && One.Driver == ECabDriver::Local;
				Joined += *Before == ECabDriver::Local && One.Driver == ECabDriver::Flying;
				if (*Before == ECabDriver::Local || One.Driver == ECabDriver::Local) { Jumps += FVector::Dist(At[One.Id], One.Place) > 3; }
			}
			Was.Add(One.Id, One.Driver);
			At.Add(One.Id, One.Place);
			if (One.Driver != ECabDriver::Local) { continue; }
			++Checked;
			Moving += One.SpeedMs > 2;
			Inside += Off(One.Place).Size() < 20;
		}
	}
	int32 Now = 0;
	for (const FCabTrafficVehicle& One : Model.Vehicles()) { Now += One.Driver == ECabDriver::Local; }
	AddInfo(FString::Printf(TEXT("%d outside the lanes of %d, %d%% of the time moving. %d left a lane and %d joined one. %d jumps, %d inside a wall of %d"), Now, Model.Vehicles().Num(), Moving * 100 / FMath::Max(1, Checked), Left, Joined, Jumps, Inside, Checked));
	TestTrue("There are some", Now > Street.Numbers.MostLocal / 2 && Now <= Street.Numbers.MostLocal * 1.3 + 1);
	TestTrue("They move", Moving * 4 > Checked);
	TestTrue("Some leave a lane", Left > 10);
	TestTrue("Some join one", Joined > 5);
	TestEqual("Nobody jumps", Jumps, 0);
	TestEqual("or flies through a wall", Inside, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTrafficGarageTest, "CabChase.CabTraffic.Traffic.UsesParkingGarages", Flags)
bool FCabTrafficGarageTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady || !TestTrue("The city has garages", CabMouths::All().Num() > 500)) { return false; }
	FCabTrafficModel Model(Street.Numbers, 5);
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")) };
	Model.Sweep = [](const FVector&, const FVector&, const FVector&, const FVector&, FVector&) { return 1.0; };
	Model.Mouths = CabMouths::All();
	auto InMouth = [&](const FVector& At) { return Model.Mouths.ContainsByPredicate([&](const FCabMouth& One) { return FVector::DistSquared(One.Place, At) < 15 * 15; }); };
	TArray<FCabTrafficEvent> Events;
	TMap<int32, FVector> At;
	int32 CameOut = 0, WentIn = 0, Lost = 0, Jumps = 0;
	for (int32 i = 0; i < 30 * 40; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 30, Events);
		TMap<int32, FVector> Now;
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			if (One.AwayM > 500) { continue; }
			Now.Add(One.Id, One.Place);
			const FVector* Before = At.Find(One.Id);
			CameOut += i > 0 && !Before && InMouth(One.Place);
			Jumps += Before && FVector::Dist(*Before, One.Place) > 4;
		}
		for (const TPair<int32, FVector>& One : At) { if (!Model.Find(One.Key)) { (InMouth(One.Value) ? WentIn : Lost)++; } }
		At = MoveTemp(Now);
	}
	TestTrue(FString::Printf(TEXT("Many come out in 40 s: %d"), CameOut), CameOut > 40);
	TestTrue(FString::Printf(TEXT("and many go in: %d"), WentIn), WentIn > 40);
	TestTrue(FString::Printf(TEXT("Nobody vanishes elsewhere: %d"), Lost), Lost == 0);
	TestTrue(FString::Printf(TEXT("or jumps: %d"), Jumps), Jumps == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabOpenGarageTest, "CabChase.CabTraffic.Garages.OpenOnesHideYou", Flags)
bool FCabOpenGarageTest::RunTest(const FString&)
{
	const TArray<double> Room = FCabContent::Current()->TuningList(TEXT("traffic.garages.room_m"));
	if (!TestEqual("The size of a room", Room.Num(), 3)) { return false; }
	const FVector RoomM(Room[0], Room[1], Room[2]);
	int32 Open = 0, Wrong = 0;
	for (const FCabMouth& One : CabMouths::All())
	{
		Open += One.bOpen;
		Wrong += CabMouths::IsInside(One.Place - One.Out * 6, RoomM) != One.bOpen || CabMouths::IsInside(One.Place + One.Out * 2, RoomM);
	}
	TestTrue("Many are open", Open > 200);
	TestTrue("Most are not", Open < CabMouths::All().Num() / 3);
	TestEqual("Inside is only behind the wall of an open one", Wrong, 0);
	return true;
}

// Drop-off places: cars stop beside them, one at a time, and each pier reaches out to its own stop.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDropOffTest, "CabChase.CabTraffic.DropOffs.CarsStopBesideThem", Flags)
bool FCabDropOffTest::RunTest(const FString&)
{
	const FStreet Street(*this);
	if (!Street.bReady || !TestTrue("The city has them", CabLedges::All().Num() > 1000)) { return false; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double GapM = Content->Tuning(TEXT("dropoffs.gap_m")).Get(0), BelowM = Content->Tuning(TEXT("dropoffs.below_m")).Get(0);
	int32 Piers = 0;
	for (const FCabLedge& One : CabLedges::All())
	{
		if (One.Stop.IsEmpty()) { continue; }
		++Piers;
		const FCabItem* Stop = Content->Find(TEXT("map/places/places"), One.Stop);
		if (!TestNotNull(*One.Stop, Stop)) { continue; }
		const FVector Place(Stop->Number(TEXT("x")).Get(0), Stop->Number(TEXT("y")).Get(0), Stop->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		TestTrue(One.Stop + TEXT(": a cab fits before it"), One.At(0, -GapM, BelowM).Equals(Place, 0.1));
		TestTrue("and is found", CabLedges::OfStop(One.Stop) == &One);
	}
	TestTrue("Most stops have a pier", Piers > 50);

	FCabTrafficModel Model(Street.Numbers, 5);
	const TArray<FCabTrafficWatcher> Players = { Street.Player(TEXT("noodle_heights_hub")) };
	Model.Sweep = [](const FVector&, const FVector&, const FVector&, const FVector&, FVector&) { return 1.0; };
	Model.Ledges = CabLedges::All();
	TArray<FCabTrafficEvent> Events;
	TSet<int32> Stopped;
	int32 OnDeck = 0, Close = 0;
	for (int32 i = 0; i < 30 * 40; ++i)
	{
		Model.Step(Street.Network, Players, 1.0 / 30, Events);
		if (i % 15) { continue; }
		TArray<FVector> Here;
		for (const FCabTrafficVehicle& One : Model.Vehicles())
		{
			if (One.Driver != ECabDriver::Local || One.Done < 1) { continue; }
			const FCabLedge* Its = Model.Ledges.FindByPredicate([&](const FCabLedge& Ledge) { return FVector::DistSquared(Ledge.Place, One.Place) < 9; });
			if (!Its) { continue; }
			Stopped.Add(One.Id);
			const double WideM = Street.Numbers.Kinds[One.Kind].SizeM.Y;
			OnDeck += FVector::DotProduct(One.Place - Its->Place, Its->Out) < WideM / 2 + 0.3;
			Close += Here.ContainsByPredicate([&](const FVector& Other) { return FVector::DistSquared(Other, One.Place) < 64; });
			Here.Add(One.Place);
		}
	}
	TestTrue(FString::Printf(TEXT("Many stop there in 40 s: %d"), Stopped.Num()), Stopped.Num() > 20);
	TestEqual("beside the deck and not in it", OnDeck, 0);
	TestEqual("and never two at one", Close, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGapsTest, "CabChase.CabTraffic.Gaps.OnlyWhoFliesThrough", Flags)
bool FCabGapsTest::RunTest(const FString&)
{
	TestTrue("Through the middle", CabGaps::ThroughSlot(FVector(-1, 0, 0), FVector(1, 0.5, 0), 8, 7));
	TestTrue("and back", CabGaps::ThroughSlot(FVector(1, 0, 0), FVector(-1, 0, 0), 8, 7));
	TestFalse("Past the side", CabGaps::ThroughSlot(FVector(-1, 5, 0), FVector(1, 5, 0), 8, 7));
	TestFalse("Over it", CabGaps::ThroughSlot(FVector(-1, 0, 4), FVector(1, 0, 4), 8, 7));
	TestFalse("Up to it only", CabGaps::ThroughSlot(FVector(-3, 0, 0), FVector(-1, 0, 0), 8, 7));
	auto Wheel = [](double Deg, double Far) { const double A = FMath::DegreesToRadians(Deg); const FVector At(0, Far * FMath::Cos(A), Far * FMath::Sin(A)); return CabGaps::BetweenSpokes(At - FVector(1, 0, 0), At + FVector(1, 0, 0), 10, 1, 22, 1.1); };
	const FCabPress Press;
	TestTrue("A compactor is open, shuts and opens again", Press.Shut(3) == 0 && Press.Shut(6) == 1 && Press.Shut(11) == 0);
	TestTrue("It warns before it shuts", !Press.Warns(3.9) && Press.Warns(4.1) && Press.Shut(4.9) == 0 && Press.Warns(7.9) && !Press.Warns(8.1));
	{
		FCabRubbish Falls;
		double PressS = 3, At = 0, First = 0;
		int32 Times = 0;
		bool bWarned = false, bThroughShut = false;
		for (; At < 200; At += 0.05, PressS += 0.05)
		{
			const bool bWas = Falls.Warns();
			if (Falls.Step(0.05, Press, PressS, 54, 680)) { ++Times; bWarned |= bWas; First = Times == 1 ? At : First; }
			if (!Falls.Falls()) { continue; }
			for (const double After : { 0.0, Falls.SpreadS })
			{
				const double Down = Falls.Fell(Falls.FallS - After);
				bThroughShut |= Down > 53.5 && Down < 54.5 && Press.Shut(PressS) > 0.3;
			}
		}
		TestTrue(FString::Printf(TEXT("Rubbish falls every minute or so: %d times, first after %.0f s"), Times, First), Times == 3 && First > 59.8 && First < 69);
		TestTrue("with a warning, and never through a compactor that is shut", bWarned && !bThroughShut);
		FCabRubbish Early;
		for (At = 0; At < 200; At += 0.05) { Early.Wait(0.05); Early.Step(0.05, Press, At, 54, 680); }
		TestTrue("With nobody there it waits", !Early.Falls() && !Early.Warns() && Early.Hurry(15) && Early.Warns());
		Early.SinceS = 10;
		TestFalse("Not again a moment after it fell, so whoever waits asks again", Early.Hurry(15) || Early.Warns());
		Early.SinceS = 20;
		TestTrue("It warns when somebody arrives", Early.Hurry(15) && Early.Warns());
		for (At = 0; At < 20 && !Early.Step(0.05, Press, 3 + At, 54, 680); At += 0.05) {}
		TestTrue(FString::Printf(TEXT("and falls soon after: %.1f s"), At), At > 4.8 && At < 14);
		TestTrue("It takes as long as it falls", FMath::IsNearlyEqual(Falls.Fell(Falls.ReachS(20)), 20, 0.01) && FMath::IsNearlyEqual(Falls.Fell(Falls.ReachS(600)), 600, 0.01));
	}
	TestTrue("Between two spokes", Wheel(18, 14) && Wheel(-162, 14));
	TestFalse("Into a spoke", Wheel(36, 14) || Wheel(38, 14));
	TestFalse("Round the wheel", Wheel(18, 24));
	TestFalse("Near the hub there is no room", Wheel(18, 3));
	CabGaps::FWeave Weave;
	// Eleven openings, from one of the first three to one of the last three, leaving out at most two
	auto Flown = [&](std::initializer_list<int32> Openings, bool bSides = true) { Weave.Leave(); bool bFront = false, bDone = false; for (const int32 One : Openings) { bDone |= Weave.Step(One, bFront, 11, 3, 2); if (bSides) { bFront = !bFront; } } return bDone; };
	TestTrue("In and out along the whole row", Flown({ 1, 4, 6, 9 }));
	TestTrue("and the other way", Flown({ 10, 8, 5, 2 }));
	TestFalse("Not by leaving out three", Flown({ 1, 5, 8, 10 }));
	TestFalse("Not from the middle", Flown({ 5, 7, 9 }));
	TestFalse("Not always from the same side", Flown({ 1, 4, 6, 9 }, false));
	TestFalse("Not back and forth", Flown({ 1, 3, 2, 4, 3, 5 }));
	TestTrue("A mistake, and then again from the start", Flown({ 1, 4, 9, 2, 4, 7, 9 }));
	TestTrue("Between two that go opposite ways", CabGaps::BetweenTwo(FVector(2, -3.5, 0), FVector(-2, -3.5, 0), 18, 3, 7.1));
	TestFalse("Beside both", CabGaps::BetweenTwo(FVector(2, -3.5, 0), FVector(-2, 10, 0), 18, 3, 7.1));
	TestFalse("After they have passed", CabGaps::BetweenTwo(FVector(-12, -3.5, 0), FVector(-12, -3.5, 0), 18, 3, 7.1));
	auto Whole = [](double SlowAtM, double ToM)
	{
		CabGaps::FRun Run;
		bool bDone = false;
		for (double M = 0; M <= ToM; M += 5) { bDone |= Run.Step(M, 500, 0.8, FMath::Abs(M - SlowAtM) > 1); }
		return bDone;
	};
	TestTrue("A whole way without slowing down", Whole(-100, 500));
	TestFalse("Slow in the middle of it", Whole(250, 500));
	TestFalse("Only half of it", Whole(-100, 250));
	auto Into = [](double FromM, double ToM, double SlowAtM)
	{
		// A way of 600 m, and then the next
		CabGaps::FRun Run;
		bool bDone = false;
		for (double M = FromM; M <= ToM; M += 3) { bDone |= Run.Step(CabGaps::Joined(M > 600, M > 600 ? M - 600 : M, 600, 60), 120, 1, FMath::Abs(M - SlowAtM) > 2) && M > 600; }
		return bDone;
	};
	TestTrue("Out of one and into the next", Into(500, 700, -9));
	TestFalse("Only down the first", Into(0, 600, -9));
	TestFalse("Only along the second", Into(601, 900, -9));
	TestFalse("Braking at the bend", Into(500, 700, 602));
	// Every one in the data is a gap of the map
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabRouteNetwork Network;
	FString Why;
	if (!FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	for (const TCHAR* Id : { TEXT("hidden_middles_11"), TEXT("hidden_middles_22"), TEXT("hidden_middles_23"), TEXT("hidden_glassline_08"), TEXT("hidden_shade_06"), TEXT("hidden_shade_07"), TEXT("hidden_shade_13"), TEXT("hidden_sump_18"), TEXT("hidden_halo_12"), TEXT("hidden_glassline_07"), TEXT("hidden_glassline_22"), TEXT("hidden_shade_19"), TEXT("hidden_shade_20") })
	{
		const FCabItem* Item = Content->Find(TEXT("map/places/places"), Id);
		TestTrue(FString(Id) + TEXT(" is a gap"), Item && Item->Text(TEXT("set")) == TEXT("gaps") && TArray<FString>{ TEXT("slot"), TEXT("wheel"), TEXT("spokes"), TEXT("trams"), TEXT("way"), TEXT("into") }.Contains(CabGaps::Word(*Content, Id, TEXT("kind"))));
		if (CabGaps::Word(*Content, Id, TEXT("kind")) == TEXT("into"))
		{
			for (const TCHAR* Which : { TEXT("from"), TEXT("route") })
			{
				const FString Way = CabGaps::Word(*Content, Id, Which);
				TestTrue(FString(Id) + TEXT(" joins two ways of the map"), Network.Lines().ContainsByPredicate([&](const FCabRouteLine& One) { return One.Id == Way; }));
			}
		}
		if (CabGaps::Word(*Content, Id, TEXT("kind")) == TEXT("way"))
		{
			const FString Way = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabRouteLine* Line = Network.Lines().FindByPredicate([&](const FCabRouteLine& One) { return One.Id == Way; });
			TestTrue(FString(Id) + TEXT(" is on a way of the map, long enough to be a dare"), Line && Line->Path.LengthM() > 300 && Content->Tuning(FString(TEXT("gaps.those.")) + Id + TEXT(".from_kmh")).Get(0) > 40);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabAlleyDoorTest, "CabChase.CabTraffic.Alleys.EveryDoorHasItsParts", Flags)
bool FCabAlleyDoorTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> Alleys;
	if (!TestTrue("The file of the alleys is there", FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/alleys.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Alleys) && Alleys)) { return false; }
	TMap<FString, int32> Many;
	auto Mesh = [&](const FString& Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name)); };
	for (const TSharedPtr<FJsonValue>& One : Alleys->GetArrayField(TEXT("doors")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const bool bTram = Row[0]->AsString() == TEXT("tram");
		const FString Name = bTram ? FString(TEXT("gate_loading")) : TEXT("gate_") + Row[0]->AsString(), Alley = Row[1]->AsString();
		++Many.FindOrAdd(Alley);
		TestTrue(Alley + " has room for a cab", Row[6]->AsNumber() > 0.95 && Row[6]->AsNumber() < 1.25);
		TestTrue(Alley + " is open for longer than a cab needs", Row[7]->AsNumber() >= 4 && Row[8]->AsNumber() > 0);
		const UStaticMesh* Frame = Mesh(Name);
		if (!TestNotNull(*(Name + " has a frame"), Frame)) { continue; }
		TestTrue(Name + " has lamps", Frame->GetStaticMaterials().ContainsByPredicate([](const FStaticMaterial& Slot) { return Slot.MaterialSlotName == "Clear"; }));
		TestTrue(Name + " has leaves", Mesh(Name + TEXT("_up")) || (Mesh(Name + TEXT("_left")) && Mesh(Name + TEXT("_right"))));
	}
	TestEqual("A tram between the trams", Many.FindRef(TEXT("MID_TC_A01")), 1);
	TestEqual("Two windows in the Louvres, for the gap", Many.FindRef(TEXT("HAL_AV_A04")), 2);
	TestTrue("Washing in the Laundry Line", Alleys->GetArrayField(TEXT("washing")).Num() > 40);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDensTest, "CabChase.CabTraffic.Hides.HiddenGaragesOpenForFriends", Flags)
bool FCabDensTest::RunTest(const FString&)
{
	using EAnswer = ACabDens::EAnswer;
	TestTrue("A friend with money gets in", ACabDens::Answer(60, 60, false, false, 100, 100) == EAnswer::Opens);
	TestTrue("A stranger does not", ACabDens::Answer(59, 60, false, false, 5000, 100) == EAnswer::NotKnown);
	TestTrue("Nor does anybody the police see", ACabDens::Answer(80, 60, true, true, 5000, 100) == EAnswer::Seen);
	TestTrue("Nor anybody without money", ACabDens::Answer(80, 60, false, false, 99, 100) == EAnswer::Poor);
	TestTrue("Who has paid can come back in", ACabDens::Answer(80, 60, false, true, 0, 100) == EAnswer::Opens);
	FString Text;
	TSharedPtr<FJsonObject> All;
	if (!TestTrue("The file of the hiding places is there", FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/hides.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), All) && All)) { return false; }
	int32 OnMap = 0;
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places"))) { OnMap += One->Text(TEXT("hiding")) == TEXT("garage"); }
	TestEqual("Every one on the map is built", All->GetArrayField(TEXT("rooms")).Num(), OnMap);
	const double OutM = FCabContent::Current()->Tuning(TEXT("dens.out_m")).Get(0);
	for (const TSharedPtr<FJsonValue>& Value : All->GetArrayField(TEXT("rooms")))
	{
		const TSharedPtr<FJsonObject>& One = Value->AsObject();
		const FString Id = One->GetStringField(TEXT("id")), Name = One->GetStringField(TEXT("model"));
		const FCabItem* Its = FCabContent::Current()->Find(TEXT("map/places/places"), Id);
		TestTrue(*(Id + " belongs to who the map says"), Its && Its->Text(TEXT("faction")) == One->GetStringField(TEXT("faction")));
		TestTrue(*(Id + " has somebody it belongs to by name"), FCabContent::Current()->Text(TEXT("faction.") + One->GetStringField(TEXT("faction"))).IsSet());
		for (const TCHAR* Part : { TEXT(""), TEXT("_left"), TEXT("_right") }) { TestNotNull(*(Name + Part), LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s%s/SM_%s%s.SM_%s%s"), *Name, Part, *Name, Part, *Name, Part))); }
		TestTrue("There is room behind where the door stays open", One->GetArrayField(TEXT("size"))[1]->AsNumber() > OutM + 8);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabHidesTest, "CabChase.CabTraffic.Hides.EachHasItsShapeAndASpot", Flags)
bool FCabHidesTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> All;
	if (!TestTrue("The file of the hiding places is there", FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/hides.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), All) && All)) { return false; }
	const TSharedPtr<FJsonObject>& Places = All->GetObjectField(TEXT("places"));
	const TSharedPtr<FJsonObject>& Inside = All->GetObjectField(TEXT("inside"));
	for (const TSharedPtr<FJsonValue>& One : All->GetArrayField(TEXT("models")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FString Name = Row[0]->AsString(), Id = Row[5]->AsString();
		TestNotNull(*(Name + " has a model"), LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/hide_%s/SM_hide_%s.SM_hide_%s"), *Name, *Name, *Name)));
		const FCabItem* Its = FCabContent::Current()->Find(TEXT("map/places/places"), Id);
		if (!TestNotNull(*(Id + " is on the map"), Its) || !TestTrue(*(Id + " has a spot"), Places->HasField(Id))) { continue; }
		const TArray<TSharedPtr<FJsonValue>>& At = Places->GetArrayField(Id);
		const FVector Spot(At[0]->AsNumber(), At[1]->AsNumber(), At[2]->AsNumber()), OnMap(Its->Number(TEXT("x")).Get(0), Its->Number(TEXT("y")).Get(0), Its->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		TestTrue(*FString::Printf(TEXT("%s is %.0f m from its mark on the map"), *Id, FVector::Dist(Spot, OnMap)), FVector::Dist(Spot, OnMap) < 20);
	}
	int32 Towers = 0;
	for (const auto& One : Inside->Values)
	{
		const FCabItem* Place = FCabContent::Current()->Find(TEXT("map/places/places"), FString(*One.Key));
		if (Place && Place->Text(TEXT("hiding")) == TEXT("garage")) { continue; }
		const TArray<TSharedPtr<FJsonValue>>& In = One.Value->AsArray();
		auto N = [&](int32 i) { return In[i]->AsNumber(); };
		FCabHideSpot Its;
		Its.Middle = FVector(N(0), N(1), N(2)), Its.Half = FVector(N(3), N(4), N(5)), Its.Yaw = N(6);
		const FVector Way = FRotator(0, Its.Yaw, 0).Vector();
		TestTrue("In the middle of a tower nobody sees you", Its.Holds(Its.Middle));
		TestTrue("Nor in its last bay", Its.Holds(Its.Middle + Way * 5 + FVector(0, 0, 16)));
		TestFalse("In front of it they do", Its.Holds(Its.Middle - Way * 20));
		++Towers;
	}
	TestEqual("Eight parking towers", Towers, 8);
	TestEqual("Four crowds", All->GetArrayField(TEXT("crowds")).Num(), 4);
	// A crowd makes room, and comes back to where it stood
	const FVector2D Half(13, 10), Cab(1, 0);
	TestEqual("Left alone they stay", ACabCrowds::Wants(FVector2D(2, 1), Half, false, nullptr, 3.4), FVector2D(2, 1));
	TestEqual("They make room for a cab", FVector2D::Distance(ACabCrowds::Wants(FVector2D(2, 1), Half, false, &Cab, 3.4), Cab), 3.4, 0.01);
	TestTrue("They run to the edge", ACabCrowds::Wants(FVector2D(2, 1), Half, true, nullptr, 3.4).X > 10);
	TestTrue("Nobody runs over the edge", FMath::Abs(ACabCrowds::Wants(FVector2D(12.9, 9.9), Half, true, &Cab, 30).X) <= 13);
	// Steam comes and goes without a jump
	TestEqual("A new puff is clear", ACabHides::Puff(0, 15, 2, 8).Z, 0.0);
	TestEqual("And so is an old one", ACabHides::Puff(1, 15, 2, 8).Z, 0.0, 0.001);
	TestTrue("It grows as it rises", ACabHides::Puff(0.6, 15, 2, 8).X > ACabHides::Puff(0.3, 15, 2, 8).X && ACabHides::Puff(0.6, 15, 2, 8).Y > ACabHides::Puff(0.3, 15, 2, 8).Y);
	return true;
}

// docs/world/districts/sump.md, Behind the Falls: nobody sees or scans through the water, and a cab can fly through it
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabCurtainTest, "CabChase.CabTraffic.Alleys.NobodySeesThroughTheFalls", Flags)
bool FCabCurtainTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	World->SpawnActor<ACabGlows>()->Build();
	auto Blocked = [&](const FVector& A, const FVector& B, ECollisionChannel By) { return World->LineTraceTestByChannel(CabUnits::ToUnreal(A), CabUnits::ToUnreal(B), By); };
	const FVector In(-1250, -117, 78), Outside(-1262, -137, 80);
	TestTrue("The water hides who is behind it", Blocked(In, Outside, ECC_Visibility) && Blocked(Outside, In, ECC_Visibility));
	TestTrue("as high as it falls from", Blocked(In + FVector(0, 0, 900), Outside + FVector(0, 0, 900), ECC_Visibility));
	TestFalse("It stops no cab", Blocked(In, Outside, ECC_Pawn));
	// And down the whole Overflow, where a cab has room between the water and the wall
	for (const double Z : { 60.0, 500.0, 1100.0 }) { TestTrue(FString::Printf(TEXT("The great fall hides whoever dives behind it, at %.0f m"), Z), Blocked(FVector(-1170.5, -150, Z), FVector(-1200, -160, Z + 5), ECC_Visibility)); }
	TestFalse("Along the alley the view is free", Blocked(FVector(-1205, -147, 73), FVector(-1285, -93, 83), ECC_Visibility));
	World->DestroyWorld(false);
	return true;
}

// The fronts of the side streets leave room for a cab, and every one of them has its model
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabStreetTest, "CabChase.CabTraffic.Alleys.StreetsHaveTheirFronts", Flags)
bool FCabStreetTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> Streets;
	if (!TestTrue("The file of the streets is there", FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/streets.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Streets) && Streets)) { return false; }
	TSet<FString> Kinds;
	int32 Boxed = 0; // The places of the stops are solid themselves, and the locks have more boxes than pieces or fewer
	for (const TSharedPtr<FJsonValue>& One : Streets->GetArrayField(TEXT("models")))
	{
		const FString Kind = One->AsArray()[0]->AsString();
		Kinds.Add(Kind);
		if (!Kind.StartsWith(TEXT("scene_")) && !Kind.StartsWith(TEXT("stop_")) && !Kind.StartsWith(TEXT("market_")) && !Kind.StartsWith(TEXT("lock_"))) { ++Boxed; }
	}
	TestTrue("Every street has its own sign", Kinds.Num() > 17);
	for (const FString& Kind : Kinds) { TestNotNull(*Kind, LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/alley_%s/SM_alley_%s.SM_alley_%s"), *Kind, *Kind, *Kind))); }
	// The locks, the landmarks, the Drop and the freight lifts have boxes of their own
	int32 Theirs = 0;
	for (const TCHAR* File : { TEXT("locks"), TEXT("sights"), TEXT("drop"), TEXT("lifts"), TEXT("shafts"), TEXT("curtain") })
	{
		TSharedPtr<FJsonObject> Its;
		if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey") / File + TEXT(".json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Its) && Its) { Theirs += Its->GetArrayField(TEXT("solid")).Num(); }
	}
	TestEqual("All are solid", Streets->GetArrayField(TEXT("solid")).Num(), Boxed + Theirs);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSightsTest, "CabChase.CabTraffic.Sights.StandAndCanBeDared", Flags)
bool FCabSightsTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> Streets;
	if (!TestTrue("The file of the streets is there", FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/streets.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Streets) && Streets)) { return false; }
	TMap<FString, FTransform> Stands;
	for (const TSharedPtr<FJsonValue>& One : Streets->GetArrayField(TEXT("sights")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FString Name = Row[0]->AsString();
		FTransform Where = CabFacing(FVector(Row[1]->AsNumber(), Row[2]->AsNumber(), Row[3]->AsNumber()), Row[4]->AsNumber(), 0);
		Where.SetScale3D(FVector(Row[5]->AsNumber()));
		Stands.Add(Name, Where);
		// These two are made in the game
		if (Name != TEXT("ticker") && Name != TEXT("soap")) { TestNotNull(*(Name + TEXT(" has a model")), LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/sight_%s/SM_sight_%s.SM_sight_%s"), *Name, *Name, *Name))); }
	}
	TestEqual("All of them", Stands.Num(), 19);
	// docs/world/city-map.md, Shortcuts between layers: a ring every 50 floors in the Drop, and its name at the top
	TMap<FString, int32> Many;
	for (const TSharedPtr<FJsonValue>& One : Streets->GetArrayField(TEXT("many"))) { ++Many.FindOrAdd(One->AsArray()[0]->AsString()); }
	for (const TPair<FString, int32>& One : Many) { TestNotNull(*(One.Key + TEXT(" has a model")), LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/sight_%s/SM_sight_%s.SM_sight_%s"), *One.Key, *One.Key, *One.Key))); }
	TestEqual("Rings in the Drop", Many.FindRef(TEXT("drop_glass")) + Many.FindRef(TEXT("drop_mid")) + Many.FindRef(TEXT("drop_shade")) + Many.FindRef(TEXT("drop_sump")) + Many.FindRef(TEXT("drop_broken")), 13);
	// A cab fits through the middle of each opening: nothing solid within two metres, from 12 m before it to 12 m behind
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	for (const TCHAR* Id : { TEXT("hidden_halo_12"), TEXT("hidden_glassline_07"), TEXT("hidden_shade_20") })
	{
		const FTransform* Its = Stands.Find(CabGaps::Word(*Content, Id, TEXT("model")));
		const TArray<double> Slot = Content->TuningList(FString(TEXT("gaps.those.")) + Id + TEXT(".opening_m"));
		if (!TestTrue(FString(Id) + TEXT(" has its landmark"), Its && Slot.Num() == 5)) { continue; }
		for (double Far = -12; Far <= 12; Far += 1)
		{
			const FVector At = Its->TransformPosition(FVector(Slot[0], -Slot[1] + Far, Slot[2]) * CabUnits::CmPerM);
			for (const TSharedPtr<FJsonValue>& One : Streets->GetArrayField(TEXT("solid")))
			{
				const TArray<TSharedPtr<FJsonValue>>& N = One->AsArray();
				const FTransform Box(FRotator(0, -N[6]->AsNumber(), 0), CabUnits::ToUnreal(FVector(N[0]->AsNumber(), N[1]->AsNumber(), N[2]->AsNumber())));
				const FVector In = Box.InverseTransformPosition(At) / CabUnits::CmPerM;
				if (FMath::Abs(In.X) < N[3]->AsNumber() + 2 && FMath::Abs(In.Y) < N[4]->AsNumber() + 2 && FMath::Abs(In.Z) < N[5]->AsNumber() + 1.2) { AddError(FString::Printf(TEXT("%s: something solid stands in the way, %.0f m from its middle"), Id, Far)); break; }
			}
		}
	}
	TestEqual("The Needle is dark between two beats", ACabSights::Beat(0, 3, 30), 0.0, 0.001);
	TestEqual("and bright in the middle of one", ACabSights::Beat(1.5, 3, 30), 1.0, 0.001);
	TestTrue("Now and then it misses one", ACabSights::Beat(28.5, 3, 30) < 0.5);
	TestEqual("She turns no faster than this", ACabSights::Turned(0, 60, 78, 2), 2.0, 0.001);
	TestEqual("no further than this", ACabSights::Turned(77, 170, 78, 5), 78.0, 0.001);
	TestEqual("and stops when she looks at you", ACabSights::Turned(10, 11, 78, 5), 11.0, 0.001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRoomTest, "CabChase.CabTraffic.Alleys.RoomsLetACabThrough", Flags)
bool FCabRoomTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> All;
	if (!TestTrue("The file of the rooms is there", FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/rooms.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), All) && All)) { return false; }
	TestEqual("Seven rooms", All->GetArrayField(TEXT("rooms")).Num(), 7);
	for (const TSharedPtr<FJsonValue>& One : All->GetArrayField(TEXT("rooms")))
	{
		const FJsonObject& Its = *One->AsObject();
		const FString Name = Its.GetStringField(TEXT("model"));
		TestNotNull(*(Name + " has a model"), LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/room_%s/SM_room_%s.SM_room_%s"), *Name, *Name, *Name)));
		const TArray<TSharedPtr<FJsonValue>>& Size = Its.GetArrayField(TEXT("size"));
		const double Middle = Its.GetNumberField(TEXT("aside")), Up = Size[3]->AsNumber(), Half = Size[4]->AsNumber() / 2 - 0.01;
		for (const TSharedPtr<FJsonValue>& Value : Its.GetArrayField(TEXT("solid")))
		{
			auto N = [&](int32 i) { return Value->AsArray()[i]->AsNumber(); };
			if (FMath::Abs(N(0) - Middle) < Half + N(3) / 2 && FMath::Abs(N(2) - Up) < 1.2 + N(5) / 2) { AddError(FString::Printf(TEXT("%s: something solid stands in the way at %.1f, %.1f"), *Name, N(0), N(1))); }
		}
	}
	// They turn their heads to the left and the right, and not behind them
	TestEqual("Looks along the way at a cab ahead", ACabRooms::Look(0, FVector2D(0, 0), FVector2D(0, 5), 20, 80), 0.0, 0.01);
	TestEqual("To the left", ACabRooms::Look(0, FVector2D(0, 0), FVector2D(-5, 5), 20, 80), 45.0, 0.01);
	TestEqual("No further than this", ACabRooms::Look(0, FVector2D(0, 0), FVector2D(5, -5), 20, 80), -80.0, 0.01);
	TestEqual("Not at one far away", ACabRooms::Look(30, FVector2D(0, 0), FVector2D(50, 0), 20, 80), 30.0, 0.01);
	TestEqual("Stays for a cab far away", ACabRooms::Aside(20, 16), 0.0, 0.001);
	TestEqual("Is out of the way in time", ACabRooms::Aside(7, 16), 1.0, 0.001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTramTest, "CabChase.CabTraffic.Trams.MeetInTheStarAndNowhereElse", Flags)
bool FCabTramTest::RunTest(const FString&)
{
	FCabTramTracks Tracks;
	FString Why;
	if (!FCabTramTracks::Read(Tracks, Why)) { AddError(Why); return false; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("trams.")) + Name).Get(0); };
	const double ApartM = G(TEXT("apart_m")), HalfM = G(TEXT("star.half_m"));
	const int32 Together = FMath::RoundToInt32(G(TEXT("together")));
	TestEqual("Six lines of the map, two and two", Tracks.Lines.Num(), 3);
	TArray<int32> Names;
	for (FCabTramLine& Line : Tracks.Lines)
	{
		Names.Append(Line.Names);
		Line.Plan(G(TEXT("speed_kmh")) / 3.6, G(TEXT("star_kmh")) / 3.6, HalfM, G(TEXT("faster_ms2")), G(TEXT("bend_ms2")), G(TEXT("stop_s")), (Together - 1) * ApartM + 18);
		double Nearest = 1e9, Fastest = 0, Jump = 0, Off = 1e9;
		int32 Met = 0;
		bool bWasMet = false;
		int32 Bells = 0;
		double Braked = 0;
		FVector Last[2] = {};
		for (double Clock = 0; Clock < 4 * Line.HalfS; Clock += 0.25)
		{
			double Along[2], Way[2], Ms[2];
			for (int32 g = 0; g < 2; ++g)
			{
				Along[g] = Line.At(Clock, g, Way[g], Ms[g]);
				Fastest = FMath::Max(Fastest, Ms[g]);
				Bells += Clock > 0 && Line.Rings(Clock - 0.25, Clock, g, 110);
				Braked = FMath::Max(Braked, Line.Brakes(Clock, g, G(TEXT("faster_ms2"))));
				FVector To;
				const FVector At = Line.Where(Along[g], Way[g], To);
				if (Clock > 0) { Jump = FMath::Max(Jump, FVector::Dist(At, Last[g])); }
				Last[g] = At;
				Off = FMath::Min(Off, FMath::Min(Along[g], Line.LengthM() - Along[g]) - (Together - 1) * ApartM / 2 - 7);
			}
			for (int32 a = 0; a < Together; ++a)
			{
				for (int32 b = 0; b < Together; ++b)
				{
					FVector A, B;
					const double Mid = (Together - 1) / 2.0;
					Nearest = FMath::Min(Nearest, FVector::Dist(Line.Where(Along[0] + (a - Mid) * ApartM, Way[0], A), Line.Where(Along[1] + (b - Mid) * ApartM, Way[1], B)));
				}
			}
			const bool bMet = FMath::Abs(Along[0] - Along[1]) < 6;
			if (bMet)
			{
				Met += !bWasMet;
				TestTrue("They pass each other between the double rails of the Star", FMath::Abs(Along[0] - Line.Star * Line.StepM) < HalfM);
			}
			bWasMet = bMet;
		}
		AddInfo(FString::Printf(TEXT("Lines %d and %d: every %.0f s, nearest %.1f m, fastest %.0f km/h"), Line.Names[0], Line.Names[1], Line.HalfS, Nearest, Fastest * 3.6));
		TestTrue("Room between two that pass", Nearest > 6.9);
		TestTrue("Never faster than allowed", Fastest * 3.6 < G(TEXT("speed_kmh")) + 0.1);
		TestTrue("They never jump, except from one rail to the other at an end, where there is one", Jump < 6);
		TestTrue("They stay on the rails", Off > -0.1);
		TestTrue("They meet each time", Met >= 4);
		TestEqual("Each rings before the Star and as it sets off again", Bells, 16);
		TestTrue("They brake", Braked > 0.8);
	}
	Names.Sort();
	TestTrue("The lines of the map", Names == TArray<int32>{ 2, 3, 4, 6, 7, 8 });
	return true;
}

// docs/world/districts/halo.md, The Long Goodbye.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabAirshipTest, "CabChase.CabTraffic.Airships.LeaveAndComeBack", Flags)
bool FCabAirshipTest::RunTest(const FString&)
{
	FCabAirshipTrip Trip;
	FString Why;
	if (!FCabAirshipTrip::Read(*FCabContent::Current(), Trip, Why)) { AddError(Why); return false; }
	FCabAirshipTrip::FAt Was = Trip.At(0);
	TestTrue("It begins at its gate", Was.OutM < 0.01 && Was.TurnDeg == 0);
	double Furthest = 0;
	bool bGone = false, bSteps = true, bTurnsFree = true, bBowFirst = true;
	for (double T = 0.5; T <= Trip.EveryS; T += 0.5)
	{
		const FCabAirshipTrip::FAt Now = Trip.At(T);
		// Out of sight it turns round at once
		if (!Was.bGone && !Now.bGone)
		{
			bSteps &= FMath::Abs(Now.OutM - Was.OutM) <= Trip.CruiseMs * 0.5 + 0.01 && FMath::Abs(Now.TurnDeg - Was.TurnDeg) < 4 && FMath::Abs(Now.UpM - Was.UpM) < 1;
			bSteps &= FMath::Abs((Now.OutM - Was.OutM) / 0.5 - Now.OutMs) < 0.5;
		}
		// Half of a ship and half of the next, when it swings round
		if (Now.TurnDeg > 1) { bTurnsFree &= Now.OutM > 300; }
		if (Now.OutMs < 0) { bBowFirst &= Now.TurnDeg == 0; }
		bGone |= Now.bGone;
		Furthest = FMath::Max(Furthest, Now.OutM);
		Was = Now;
	}
	TestTrue("It moves without a jump, as fast as it says", bSteps);
	TestTrue("It turns only where there is room", bTurnsFree);
	TestTrue("It comes back with its bow first", bBowFirst);
	TestTrue("It was gone", bGone && FMath::IsNearlyEqual(Furthest, Trip.GoneM, 1.0));
	TestTrue("It is back", Trip.At(Trip.EveryS - 1).bMoored && Trip.At(Trip.AwayS() - 0.01).OutM < 0.1);
	// Three to seven at once, as the developer asked. At times two
	double Sum = 0;
	for (int32 k = 0; k < 200; ++k) { for (int32 i = 0; i < 6; ++i) { Sum += Trip.At(Trip.EveryS * (k / 200.0 + FMath::Frac(i * 0.382))).bMoored; } }
	TestTrue(FString::Printf(TEXT("About three of six are at their gates: %.1f"), Sum / 200), Sum / 200 > 2.8);
	return true;
}

// docs/gameplay/systems-reference.md, Freight lifts
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLiftTest, "CabChase.CabTraffic.Lifts.ComeShutAndGo", Flags)
bool FCabLiftTest::RunTest(const FString&)
{
	const FCabLiftNumbers N = FCabLiftNumbers::Read(*FCabContent::Current());
	FCabLiftCar Car;
	Car.Stops = { 857.5, 1627.5, 2467.5 };
	Car.Z = Car.Stops[0];
	constexpr double Dt = 0.02;
	// For as long as it takes, or a hundred seconds
	auto Until = [&](int32 Called, bool bIn, TFunctionRef<bool()> bDone) { double S = 0; for (; S < 100 && !bDone(); S += Dt) { Car.Step(N, Called, true, bIn, false, Dt); } return S; };
	const double Came = Until(2, false, [&] { return Car.At == 2 && !Car.bGoes && Car.Z == Car.Stops[2]; });
	TestTrue(FString::Printf(TEXT("From anywhere it is there in time, %.1f s"), Came), Came <= N.ArrivesS);
	TestTrue("Its doors open for whoever waits", Until(2, false, [&] { return Car.Open >= 1; }) < 3);
	const double Shut = Until(INDEX_NONE, true, [&] { return Car.bGoes; });
	TestTrue(FString::Printf(TEXT("Three seconds, and then the doors, %.1f s"), Shut), Shut > N.ShutsS && Shut < N.ShutsS + N.SlideS + 0.3);
	TestTrue("They are shut on the way", Car.IsShut());
	const double Took = Until(INDEX_NONE, true, [&] { return !Car.bGoes; });
	TestEqual("It stops at the middle", Car.At, 1);
	TestTrue(FString::Printf(TEXT("After 67 seconds, %.1f"), Took), FMath::Abs(Took - 67.2) < 4);
	TestEqual("and goes on down", Car.Next(), 0);
	TestTrue("unless somebody honks", Car.Change());
	TestEqual("Then it goes up again", Car.Next(), 2);
	Car.Change();
	// Whoever stays gets time to leave, and rides on if they do not
	TestTrue("It waits at the stop", Until(INDEX_NONE, true, [&] { return Car.bGoes; }) > N.StaysS);
	Until(INDEX_NONE, true, [&] { return !Car.bGoes; });
	TestEqual("The bottom", Car.At, 0);
	TestFalse("There is nothing to choose there", Car.Change());
	// From the bottom up, past the middle
	Until(INDEX_NONE, true, [&] { return Car.bGoes; });
	TestTrue("On through the next stop", Car.Change());
	Until(INDEX_NONE, true, [&] { return !Car.bGoes; });
	TestEqual("to the top", Car.At, 2);
	// Nobody is shut in the doors
	Until(2, false, [&] { return Car.Open >= 1; });
	for (int32 i = 0; i < 500; ++i) { Car.Step(N, INDEX_NONE, false, true, true, Dt); }
	TestTrue("Somebody between the doors keeps them open", Car.Open >= 1);
	// The developer's cab stopped with its tail in the doorway, and nothing happened
	constexpr double LongM = 5;
	auto Draws = [&](double InM, double Ahead, double Ms) { return FCabLiftCar::DrawsIn(N, InM, LongM, Ahead, Ms); };
	TestTrue("It draws in whoever stops in the doorway", Draws(0, 1, 0) && Draws(2, 1, 3) && Draws(FCabLiftCar::FarInM(LongM) - 0.1, 1, 0));
	TestFalse("but nobody outside", Draws(-3, 1, 0));
	TestFalse("nobody who backs out", Draws(2, 1, -1));
	TestFalse("nobody who leaves", Draws(2, -1, 0));
	TestFalse("and nobody who is in", Draws(FCabLiftCar::FarInM(LongM), 1, 0));
	return true;
}

// The cab goes with it, and nobody sees it in there
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLiftRideTest, "CabChase.CabTraffic.Lifts.TakeACabAlong", Flags)
bool FCabLiftRideTest::RunTest(const FString&)
{
	FString Text;
	TSharedPtr<FJsonObject> Streets;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/streets.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Streets)) { AddError(TEXT("There are no streets")); return false; }
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACabLifts* Lifts = World->SpawnActor<ACabLifts>();
	Lifts->Build(*Streets);
	TestEqual("Four lifts", Lifts->All().Num(), 4);
	for (const ACabLifts::FLift& One : Lifts->All())
	{
		TestEqual("Six leaves", One.Leaves.Num(), 6);
		for (const TPair<UStaticMeshComponent*, double>& Leaf : One.Leaves)
		{
			const double X = Leaf.Key->GetStaticMesh()->GetBoundingBox().GetCenter().X;
			TestTrue("Open, it leaves the way free", FMath::Abs(X) > 700);
			TestTrue("Shut, it is in the way", FMath::Abs(X + Leaf.Value) < 700);
		}
	}
	double Heading;
	const int32 Stop = Lifts->All()[0].Car.At;
	const FVector Inside = Lifts->Before(0, Stop, -7, Heading);
	ACabPawn* Cab = World->SpawnActor<ACabPawn>();
	FString Why;
	if (!Cab->UseCab(TEXT("hackney"), Why)) { AddError(Why); World->DestroyWorld(false); return false; }
	Cab->PutAt(Inside, Heading);
	TestEqual("It is in", Lifts->In(Inside), 0);
	FVector Out;
	TestTrue("The police stay out", Lifts->KeepsOut(Inside, 5, Out) && FVector::DotProduct(Out, Inside - Lifts->Before(0, Stop, 8, Heading)) < 0);
	TestFalse("but may wait outside", Lifts->KeepsOut(Lifts->Before(0, Stop, 8, Heading), 5, Out));
	TestEqual("In front of it, it is not", Lifts->In(Lifts->Before(0, Stop, 8, Heading)), (int32)INDEX_NONE);
	for (int32 i = 0; i < 60 * 20; ++i) { Lifts->Tick(1 / 60.f); }
	const FVector Now = Cab->Flight()->State.Place;
	TestTrue("It went along", FMath::Abs(Now.Z - Inside.Z) > 100);
	TestTrue("It looks out now", FMath::Abs(FMath::FindDeltaAngleDegrees(Cab->Flight()->State.Nose, Heading)) > 175);
	TestTrue("and is still in there", Lifts->In(Now) == 0 && Lifts->Hides(Now));
	// Only its nose is in, at every lift
	for (int32 i = 1; i < Lifts->All().Num(); ++i)
	{
		const int32 Its = Lifts->All()[i].Car.At;
		Cab->PutAt(Lifts->Before(i, Its, 0, Heading), Heading);
		for (int32 k = 0; k < 60 * 20; ++k) { Lifts->Tick(1 / 60.f); }
		TestTrue(FString::Printf(TEXT("%s draws it in and goes"), *Lifts->All()[i].Name), Lifts->Hides(Cab->Flight()->State.Place));
	}
	World->DestroyWorld(false);
	return true;
}

// One whose first step was left out, because nobody was near, lay at the bottom of the Drop for ever
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabHarborTest, "CabChase.CabTraffic.Airships.AreWhereTheyShouldBe", Flags)
bool FCabHarborTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACabHarbor* Harbor = World->SpawnActor<ACabHarbor>();
	FString Why;
	if (!Harbor->Start(Why)) { AddError(Why); World->DestroyWorld(false); return false; }
	Harbor->Fly(0);
	TArray<UStaticMeshComponent*> Hulls;
	Harbor->GetComponents(Hulls);
	int32 Lost = 0;
	for (const UStaticMeshComponent* One : Hulls) { Lost += One->GetComponentLocation().Size() < 50000; }
	TestTrue("There are some", Harbor->Count() > 0 && Hulls.Num() >= Harbor->Count());
	TestEqual("None lies in the middle of the city", Lost, 0);
	World->DestroyWorld(false);
	return true;
}

// docs/world/city.md, The edge of the city: the sign hangs in the air wherever somebody comes, and stays where it is.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabEdgeSignTest, "CabChase.CabTraffic.Edge.ASignForEveryWayOut", Flags)
bool FCabEdgeSignTest::RunTest(const FString&)
{
	ACabEdgeWall::FLattice Lattice;
	Lattice.AtM = CabEdge::Numbers().FullM;
	TestEqual("None in the middle", Lattice.Near(FVector(0, 0, 900)).Num(), 0);
	bool bAlways = true, bClose = true;
	for (double At = -2500; At <= 2500; At += 37)
	{
		for (const double Up : { 5.0, 240.0, 1500.0, 3500.0 })
		{
			for (const FVector& Place : { FVector(2400, At, Up), FVector(-2400, At, Up), FVector(At, 2400, Up), FVector(At, -2400, Up) })
			{
				const TArray<ACabEdgeWall::FSpot> Near = Lattice.Near(Place);
				bAlways &= Near.Num() > 0;
				double Best = 1e9;
				for (const ACabEdgeWall::FSpot& One : Near) { Best = FMath::Min(Best, FVector::Dist(Lattice.PlaceOf(One), Place)); }
				bClose &= Best < 190;
			}
		}
	}
	TestTrue("At every height and all along", bAlways);
	TestTrue("One of them is straight ahead", bClose);
	return true;
}

#endif
