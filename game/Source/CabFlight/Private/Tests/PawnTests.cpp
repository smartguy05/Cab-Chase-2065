#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	// A world with one wall, 40 m east of a cab flying east. Metres, in data measurements
	struct FWallWorld
	{
		UWorld* World = nullptr;
		ACabPawn* Cab = nullptr;
		const FVector Start = FVector(0, 0, 1610);
		const double WallM = 40;

		FWallWorld(double SpeedMs, double HeadingDeg)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			// 2 m thick, 2 km long and 200 m tall, facing west
			if (AStaticMeshActor* Wall = World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(Start + FVector(WallM + 1, 0, 0)), FRotator::ZeroRotator))
			{
				Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				Wall->SetActorScale3D(FVector(2, 2000, 200));
			}
			Cab = World->SpawnActor<ACabPawn>(CabUnits::ToUnreal(Start), FRotator::ZeroRotator);
			// A world without a game never starts its actors by itself
			if (Cab && !Cab->HasActorBegunPlay()) { Cab->DispatchBeginPlay(); }
			if (Cab && Cab->Flight())
			{
				Cab->PutAt(Start, HeadingDeg);
				Cab->Flight()->State.Speed = SpeedMs;
			}
		}

		~FWallWorld()
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		void Fly(double Seconds)
		{
			AActor* Flying = Cab;
			for (double T = 0; T < Seconds; T += 1.0 / 60) { Flying->Tick(1.0f / 60); }
		}

		FVector Where() const { return CabUnits::FromUnreal(Cab->GetActorLocation()); }
	};
}

// flight-feel.md, Crashes: a cab never passes through a tower, and only the speed into the wall counts.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPawnWallTest, "CabChase.CabFlight.Cab.StopsAtAWall", Flags)
bool FCabPawnWallTest::RunTest(const FString&)
{
	{
		FWallWorld Head(200 / 3.6, 0); // Straight at it
		if (!TestTrue("A cab that can fly", Head.Cab && Head.Cab->Flight())) { return false; }
		Head.Fly(2);
		const double FrontM = Head.Where().X + Head.Cab->Flight()->Numbers().SizeM.X / 2;
		TestTrue("It did not pass through", FrontM <= Head.WallM + 0.05);
		TestEqual("A crash, counted once", Head.Cab->Crashes(), 1);
	}
	{
		FWallWorld Glance(200 / 3.6, 80); // Almost alongside, so it meets the wall at 10 degrees
		Glance.Fly(6);
		const double FrontM = Glance.Where().X + Glance.Cab->Flight()->Numbers().SizeM.Y / 2;
		TestTrue("It reached the wall", FrontM > Glance.WallM - 1.5);
		TestEqual("A glancing hit is no crash", Glance.Cab->Crashes(), 0);
		TestTrue("and the cab slides along the wall", Glance.Where().Y > 200 && FrontM <= Glance.WallM + 1);
	}
	return true;
}

// gameplay-systems.md, Visible damage: damage shows where the hit landed, and a wreck stops flying.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPawnDamageTest, "CabChase.CabFlight.Cab.IsHurtWhereItHits", Flags)
bool FCabPawnDamageTest::RunTest(const FString&)
{
	{
		FWallWorld Head(200 / 3.6, 0);
		if (!TestTrue("A cab with its damage", Head.Cab && Head.Cab->Damage())) { return false; }
		TestTrue("The Hackney has its own model", Head.Cab->HasModel());
		Head.Fly(2);
		const FCabDamageModel& Hurt = *Head.Cab->Damage();
		TestTrue("Over 150 km/h costs 20% or more", Hurt.Health() <= 80 && Hurt.Health() > 55);
		TestEqual("All of it at the front", Hurt.At(ECabArea::Front), 100 - Hurt.Health(), 0.01);
	}
	{
		FWallWorld Glance(200 / 3.6, 80);
		Glance.Fly(6);
		const FCabDamageModel& Hurt = *Glance.Cab->Damage();
		TestTrue("A scrape costs a little", Hurt.Health() < 100 && Hurt.Health() > 90);
		TestEqual("on the right, where the wall is", Hurt.At(ECabArea::Right), 100 - Hurt.Health(), 0.01);
	}
	{
		FWallWorld Wreck(100 / 3.6, 90);
		int32 Over = 0;
		Wreck.Cab->OnWreckOver.AddLambda([&Over](ACabPawn*) { ++Over; });
		Wreck.Cab->Damage()->Take(100, ECabArea::Roof);
		Wreck.Fly(5);
		TestEqual("A wreck is put back once", Over, 1);
		TestTrue("and does not fly on", FMath::Abs(Wreck.Cab->Flight()->State.Speed) < 1);
	}
	{
		// The developer: explode, then reappear where you were before it
		FWallWorld Again(100 / 3.6, 0);
		Again.Cab->OnWreckOver.AddLambda([this](ACabPawn* Cab) { TestTrue("There is room to come back", Cab->PutBack()); });
		Again.Fly(1.2);
		const FVector There = Again.Where();
		Again.Cab->Damage()->Take(100, ECabArea::Front);
		Again.Fly(2);
		TestTrue("It is still gone after 2 seconds", Again.Cab->Damage()->IsWrecked());
		TestTrue("and has not floated away", FVector::Dist(Again.Where(), There) < 1);
		Again.Fly(1.5);
		TestEqual("Whole again", Again.Cab->Damage()->Health(), 100.0);
		TestTrue("a second before where it exploded", Again.Where().X < There.X - 5 && Again.Where().X > There.X - 40);
		TestTrue("at the same height", FMath::Abs(Again.Where().Z - There.Z) < 2);
		TestTrue("and stopped", FMath::Abs(Again.Cab->Flight()->State.Speed) < 1);
	}
	return true;
}

// The developer: the shoulder buttons tilt the cab up to 90 degrees, to squeeze between vehicles and buildings.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPawnTiltTest, "CabChase.CabFlight.Cab.TiltsToSqueezeThrough", Flags)
bool FCabPawnTiltTest::RunTest(const FString&)
{
	for (const int32 Tilt : { 0, -1, 1 })
	{
		// Flying north, with the corner of a building 1.1 m to the right of the middle: too close flat, and room enough on its side
		FWallWorld Gap(100 / 3.6, 90);
		if (!TestTrue("A cab", Gap.Cab && Gap.Cab->Flight())) { return false; }
		AStaticMeshActor* Corner = Gap.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(Gap.Start + FVector(6.1, 60, 0)), FRotator::ZeroRotator);
		Corner->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Corner->SetActorScale3D(FVector(10, 60, 100)); // From 30 to 90 m ahead
		FCabFlightInput In;
		In.Accelerate = 1;
		In.Tilt = Tilt;
		Gap.Cab->Script = In;
		Gap.Fly(0.2);
		const double Early = Gap.Cab->Flight()->State.Tuck;
		Gap.Fly(1.4);
		const FCabFlightState& S = Gap.Cab->Flight()->State;
		TestTrue("Beside the building", Gap.Where().Y > 30 || Tilt == 0);
		if (Tilt == 0) { TestTrue("Flat, it hits", Gap.Cab->Damage()->Health() < 100); continue; }
		TestTrue("It tilts further the longer it is held", Early > 0.2 && Early < 0.9);
		TestTrue("All the way, to the side that was asked for", S.Tuck > 0.99 && S.TuckSide == Tilt);
		TestEqual("On its side, it touches nothing", Gap.Cab->Damage()->Health(), 100.0);
		// Letting go right beside the wall: it moves over, and is flat again without a crash
		In.Tilt = 0;
		Gap.Cab->Script = In;
		Gap.Fly(0.7);
		TestTrue("Level again", S.Tuck < 0.05);
		TestTrue("and not in the wall", Gap.Where().X + Gap.Cab->Flight()->Numbers().SizeM.Y / 2 <= 1.12);
		TestEqual("without a crash", Gap.Cab->Crashes(), 0);
		// Over to the other side
		In.Tilt = -Tilt;
		Gap.Cab->Script = In;
		Gap.Fly(1.2);
		TestTrue("and to the other side", S.Tuck > 0.99 && S.TuckSide == -Tilt);
	}
	{
		// Between two buildings with no room to be flat, letting go must not level it
		FWallWorld Slot(100 / 3.6, 90);
		for (const double Side : { -1.0, 1.0 })
		{
			AStaticMeshActor* One = Slot.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(Slot.Start + FVector(Side * 6.05, 200, 0)), FRotator::ZeroRotator);
			One->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			One->SetActorScale3D(FVector(10, 340, 100));
		}
		FCabFlightInput In;
		In.Tilt = 1;
		In.Accelerate = 1;
		Slot.Cab->Script = In;
		Slot.Fly(2);
		In.Tilt = 0;
		Slot.Cab->Script = In;
		Slot.Fly(1);
		TestTrue("In the slot", Slot.Where().Y > 40);
		TestTrue("It stays on its side", Slot.Cab->Flight()->State.Tuck > 0.9);
		TestEqual("unhurt", Slot.Cab->Damage()->Health(), 100.0);
	}
	return true;
}

#endif
