#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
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

		// The same with a foot on the pedal: never slower than this for long
		void Keep(double SpeedMs, double Seconds)
		{
			for (double T = 0; T < Seconds; T += 0.5)
			{
				Cab->Flight()->State.Speed = FMath::Max(Cab->Flight()->State.Speed, SpeedMs);
				Fly(0.5);
			}
		}

		FVector Where() const { return CabUnits::FromUnreal(Cab->GetActorLocation()); }
	};
}

// It flies in 60 steps a second, and pictures come when they come. What the player sees must still move evenly.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPawnEvenTest, "CabChase.CabFlight.Cab.MovesEvenlyAtAnyFrameRate", Flags)
bool FCabPawnEvenTest::RunTest(const FString&)
{
	FWallWorld Open(50, 180); // Away from the wall
	if (!TestTrue("A cab that can fly", Open.Cab && Open.Cab->Flight())) { return false; }
	Open.Cab->Script.Emplace();
	Open.Cab->Script->Accelerate = 1;
	Open.Fly(1);
	const UCameraComponent* Eye = Open.Cab->FindComponentByClass<UCameraComponent>();
	const USceneComponent* Seen = Open.Cab->FindComponentByClass<USpotLightComponent>();
	if (!TestTrue("With a camera and lamps", Eye && Seen)) { return false; }
	AActor* Flying = Open.Cab;
	double EyeWas = 0, SeenWas = 0, Worst = 0;
	FVector EyeAt = Eye->GetComponentLocation(), SeenPlace = Seen->GetComponentLocation();
	for (int32 i = 0; i < 400; ++i)
	{
		const double Frame = 1.0 / TArray<double>({ 144, 50, 75, 61, 240, 33 })[i % 6];
		Flying->Tick(Frame);
		const double EyeNow = FVector::Dist(EyeAt, Eye->GetComponentLocation()) / Frame, SeenNow = FVector::Dist(SeenPlace, Seen->GetComponentLocation()) / Frame;
		if (i > 1) { Worst = FMath::Max3(Worst, FMath::Abs(EyeNow / EyeWas - 1), FMath::Abs(SeenNow / SeenWas - 1)); }
		EyeWas = EyeNow, SeenWas = SeenNow;
		EyeAt = Eye->GetComponentLocation(), SeenPlace = Seen->GetComponentLocation();
	}
	TestTrue(FString::Printf(TEXT("From picture to picture its speed changes by %.1f%% at most"), Worst * 100), Worst < 0.05);
	return true;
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
		Glance.Keep(200 / 3.6, 6);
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
		TestTrue("Over 150 km/h costs 12 to 25%", Hurt.Health() <= 88 && Hurt.Health() >= 75);
		TestEqual("All of it at the front", Hurt.At(ECabArea::Front), 100 - Hurt.Health(), 0.01);
	}
	{
		FWallWorld Glance(200 / 3.6, 80);
		Glance.Keep(200 / 3.6, 6);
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

// flight-feel.md, Flying helpers: a rubbish chute is shorter than the cab is long, so it goes in nose first.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabChuteTest, "CabChase.CabFlight.Cab.GoesDownAChuteNoseFirst", Flags)
bool FCabChuteTest::RunTest(const FString&)
{
	auto Block = [](FWallWorld& In, const FVector& AtM, const FVector& SizeM)
	{
		AStaticMeshActor* One = In.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(In.Start + AtM), FRotator::ZeroRotator);
		One->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		One->SetActorScale3D(SizeM);
	};
	FCabFlightInput Down;
	Down.Climb = -1;
	{
		// 4.9 m from wall to wall and 160 m deep. The cab comes down a metre beside the middle, and pushes ahead too
		FWallWorld Chute(0, 20);
		for (const double Side : { -1.0, 1.0 })
		{
			Block(Chute, FVector(1 + Side * 2.6, 0, -100), FVector(0.3, 5.5, 160));
			Block(Chute, FVector(1, Side * 2.6, -100), FVector(4.9, 0.3, 160));
		}
		Down.Accelerate = 0.5;
		Chute.Cab->Script = Down;
		Chute.Fly(3);
		TestTrue("It is in the chute", Chute.Where().Z < Chute.Start.Z - 50 && FMath::Abs(Chute.Where().X - 1) < 1.5);
		TestTrue("nose down", Chute.Cab->Flight()->State.Pitch < -80);
		TestEqual("and unhurt", Chute.Cab->Damage()->Health(), 100.0);
		Chute.Fly(3);
		TestTrue("Out of it, level again", Chute.Where().Z < Chute.Start.Z - 185 && Chute.Cab->Flight()->State.Pitch > -80);
	}
	{
		// A roof has no hole
		FWallWorld Roof(0, 20);
		Block(Roof, FVector(0, 0, -20), FVector(60, 60, 2));
		Down.Accelerate = 0;
		Roof.Cab->Script = Down;
		double Lowest = 0;
		for (int32 i = 0; i < 30; ++i) { Roof.Fly(0.1); Lowest = FMath::Min(Lowest, Roof.Cab->Flight()->State.Pitch); }
		TestTrue("Over a roof it stays level", Lowest > -30 && Roof.Where().Z > Roof.Start.Z - 20);
	}
	return true;
}

// The developer nearly wrecked the cab at the opening of a chute, and could not keep to the middle of a pipe.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTubeTest, "CabChase.CabFlight.Cab.IsCarriedThroughChutesAndPipes", Flags)
bool FCabTubeTest::RunTest(const FString&)
{
	for (const FVector& From : { FVector::ZeroVector, FVector(-6, 12, -4), FVector(-2.8, 7, -10), FVector(3, 3, -14), FVector(4.5, 1, -17), FVector(0, 6, -12) })
	{
		// The opening is 20 m below, and beside the cab, which comes down as fast as it can
		FWallWorld In(0, 40);
		In.Cab->PutAt(In.Start + From, 60);
		for (const double Side : { -1.0, 1.0 })
		{
			for (const bool bX : { false, true })
			{
				AStaticMeshActor* One = In.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(In.Start + FVector(bX ? Side * 2.6 : 0, bX ? 6 : 6 + Side * 2.6, -100)), FRotator::ZeroRotator);
				One->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
				One->SetActorScale3D(bX ? FVector(0.3, 5.5, 160) : FVector(4.9, 0.3, 160));
			}
		}
		bool bShut = true;
		In.Cab->Tube = [&](const FVector& Place, double, bool bNose, FCabTube& Out)
		{
			const FVector Top = In.Start + FVector(0, 6, -21); // The walls stand up a little around it
			if (Place.Z < Top.Z - 165) { return false; }
			Out = FCabTube();
			Out.bChute = true;
			Out.Way = FVector(0, 0, -1);
			Out.AlongM = Top.Z - Place.Z;
			Out.Middle = FVector(Top.X, Top.Y, FMath::Min(Top.Z, Place.Z));
			Out.LeftM = 160 - Out.AlongM;
			if (bShut && Out.AlongM < 60) { Out.FreeM = 60 - Out.AlongM; }
			return true;
		};
		FCabFlightInput Down;
		Down.Climb = -1;
		In.Cab->Script = Down;
		In.Fly(8);
		TestTrue(FString::Printf(TEXT("It waits before what is shut: %.1f m down"), In.Start.Z - 21 - In.Where().Z), FMath::IsNearlyEqual(In.Start.Z - 21 - In.Where().Z, 51, 3));
		TestTrue("in the middle, nose down", FMath::Abs(In.Where().Y - 6) < 0.6 && FMath::Abs(In.Where().X) < 0.6 && In.Cab->Flight()->State.Pitch < -80);
		bShut = false;
		In.Fly(7);
		TestTrue("Then it goes through", In.Where().Z < In.Start.Z - 185);
		TestEqual("Not a scratch", In.Cab->Damage()->Health(), 100.0);
	}
	{
		// A chute that leans as Chute 7 does. The cab reappears level between its walls after an explosion, and would wedge there
		FWallWorld In(0, 60);
		const FVector Way = FVector(0.09, 0, -1).GetSafeNormal(), Top = In.Start + FVector(0, 0, 30);
		const FQuat Leans = FQuat::FindBetweenNormals(FVector::UpVector, CabUnits::ToUnreal(-Way).GetSafeNormal());
		for (const FVector& Side : { FVector(2.75, 0, 0), FVector(-2.75, 0, 0), FVector(0, 2.75, 0), FVector(0, -2.75, 0) })
		{
			AStaticMeshActor* One = In.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(Top + Way * 100) + Leans.RotateVector(CabUnits::ToUnreal(Side)), Leans.Rotator());
			One->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			One->SetActorScale3D(Side.X != 0 ? FVector(0.6, 6.1, 200) : FVector(6.1, 0.6, 200));
		}
		In.Cab->Tube = [&](const FVector& Place, double, bool, FCabTube& Out)
		{
			Out = FCabTube();
			Out.bChute = true;
			Out.Way = Way;
			Out.AlongM = (Place.Z - Top.Z) / Way.Z;
			Out.Middle = Top + Way * Out.AlongM;
			Out.LeftM = 213 - Out.AlongM;
			return Out.LeftM > 0;
		};
		for (const bool bDrop : { false, true })
		{
			In.Cab->PutAt(In.Start + FVector(3.5, 0.3, 0), 0);
			FCabFlightInput Down;
			Down.Climb = bDrop ? 0 : -1;
			Down.bHardDrop = bDrop;
			In.Cab->Script = Down;
			double Worst = 0, Least = 1e9;
			for (int32 i = 0; i < 150; ++i)
			{
				const FVector Was = In.Where();
				In.Fly(1.0 / 60);
				if (In.Where().Z < In.Start.Z - 130) { break; }
				if (i < 60) { continue; }
				const FVector Middle = Top + Way * ((In.Where().Z - Top.Z) / Way.Z);
				Worst = FMath::Max(Worst, FVector::Dist2D(In.Where(), Middle));
				Least = FMath::Min(Least, (Was.Z - In.Where().Z) * 60);
			}
			TestTrue(FString::Printf(TEXT("In the middle of a chute that leans: %.2f m beside it"), Worst), Worst < 0.3);
			TestTrue(FString::Printf(TEXT("It never stops on the way: at least %.1f m/s"), Least), Least > 20);
			TestTrue("nose down", In.Cab->Flight()->State.Pitch < -80);
		}
		TestEqual("Not a scratch there either", In.Cab->Damage()->Health(), 100.0);
	}
	{
		// The roof of the cab met the outside of the rim. It dives fast and low, straight at it
		FWallWorld In(0, 40);
		const FVector Top = In.Start + FVector(0, 0, -12);
		for (const double Side : { -1.0, 1.0 })
		{
			AStaticMeshActor* One = In.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(Top + FVector(Side * 2.75, 0, -49.1)), FRotator::ZeroRotator);
			One->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			One->SetActorScale3D(FVector(0.6, 6.1, 100));
		}
		In.Cab->Tube = [&](const FVector& Place, double, bool, FCabTube& Out)
		{
			Out = FCabTube();
			Out.bChute = true;
			Out.Way = FVector(0, 0, -1);
			Out.AlongM = Top.Z - Place.Z;
			Out.Middle = FVector(Top.X, Top.Y, FMath::Min(Top.Z, Place.Z));
			Out.LeftM = 100 - Out.AlongM;
			return Out.LeftM > 0;
		};
		for (const FVector& From : { FVector(14, 1, -4), FVector(9, -0.8, -5), FVector(6, 0, -7), FVector(-15, 0.5, -3), FVector(15, -0.8, 2), FVector(10, -0.8, 6), FVector(4.6, -0.8, -3), FVector(5.5, -0.8, 1), FVector(7, 0.8, 4) })
		for (const double Speed : { 12.0, 30.0, 50.0 })
		{
			for (const double Rise : { -15.0, -30.0, -45.0, -66.0 })
			{
				In.Cab->PutAt(In.Start + From, From.X > 0 ? 180 : 0);
				In.Cab->Flight()->State.Speed = Speed;
				In.Cab->Flight()->State.Rise = Rise;
				FCabFlightInput Down;
				Down.Climb = -1;
				In.Cab->Script = Down;
				In.Fly(4);
				TestTrue(FString::Printf(TEXT("From %.0f m beside it at %.0f m/s, falling at %.0f, it is in the chute, %.1f m down and %.1f m beside"), From.X, Speed, Rise, Top.Z - In.Where().Z, FVector::Dist2D(In.Where(), Top)), In.Where().Z < Top.Z - 5 && FVector::Dist2D(In.Where(), Top) < 1);
			}
		}
		TestEqual("and never bumped into the rim", In.Cab->Damage()->Health(), 100.0);
	}
	{
		// A chute with no pipe below it, 80 m long. The cab comes to rest at its end, level, and looks into the alley there
		FWallWorld In(0, 20);
		const FVector Top = In.Start + FVector(0, 0, -6);
		In.Cab->Tube = [&](const FVector& Place, double, bool, FCabTube& Out)
		{
			Out = FCabTube();
			Out.bChute = Out.bStops = true;
			Out.Way = FVector(0, 0, -1);
			Out.Out = FVector(0, 1, 0);
			Out.AlongM = Top.Z - Place.Z;
			Out.Middle = FVector(Top.X, Top.Y, FMath::Min(Top.Z, Place.Z));
			Out.LeftM = 80 - Out.AlongM;
			return Out.LeftM > 1;
		};
		FCabFlightInput Down;
		Down.Climb = -1;
		In.Cab->Script = Down;
		In.Fly(9); // They never let go of down
		const FCabFlightState& Its = In.Cab->Flight()->State;
		const double Below = Top.Z - 80 - In.Where().Z;
		TestTrue(FString::Printf(TEXT("It rests at the end of an open chute: %.1f m below it, at %.1f m/s"), Below, Its.Velocity().Size()), Below > -4 && Below < 3 && Its.Velocity().Size() < 1);
		TestTrue(FString::Printf(TEXT("level, and turned to the alley: nose %.0f, pitch %.0f"), Its.Nose, Its.Pitch), FMath::Abs(Its.Nose - 90) < 5 && FMath::Abs(Its.Pitch) < 10);
		In.Cab->Script = FCabFlightInput();
		In.Fly(0.2);
		In.Cab->Script = Down;
		In.Fly(1);
		TestTrue("Down counts again after they let go of it", Top.Z - 80 - In.Where().Z > Below + 5);
	}
	{
		// A pipe that goes down and turns 50 degrees after 100 m. The cab begins 4 m beside the middle and only accelerates
		FWallWorld In(20, 180);
		const FVector Bend = In.Start + FVector(-100, 0, -60), End = Bend + FVector(-64, 77, 0) * 1.5;
		double Worst = 0, Left = 0, Fastest = 0;
		In.Cab->Tube = [&](const FVector& Place, double, bool, FCabTube& Out)
		{
			const FVector First = Bend - In.Start, Second = End - Bend;
			const double Long = First.Size(), All = Long + Second.Size();
			auto At = [&](double M) { return M < Long ? In.Start + First * (M / Long) : Bend + Second * ((M - Long) / Second.Size()); };
			double Best = 1e9;
			Out = FCabTube();
			for (double M = 0; M <= All; M += 0.5) { if (const double Off = FVector::Dist(At(M), Place); Off < Best) { Best = Off; Out.AlongM = M; } }
			const FVector A = At(FMath::Max(0.0, Out.AlongM - 6)), B = At(FMath::Min(All, Out.AlongM + 6));
			Out.Middle = (A + B) / 2;
			Out.Way = (B - A).GetSafeNormal();
			Left = Out.LeftM = All - Out.AlongM;
			if (Out.AlongM > 40 && Left > 1) { Worst = FMath::Max(Worst, Best); }
			return Left > 1;
		};
		In.Cab->PutAt(In.Start + FVector(-5, 4, 0), 170);
		FCabFlightInput Ahead;
		Ahead.Accelerate = 1;
		In.Cab->Script = Ahead;
		In.Fly(12);
		TestTrue(FString::Printf(TEXT("Through it, %.0f m left"), Left), Left < 5);
		TestTrue(FString::Printf(TEXT("and never far from the middle: %.1f m"), Worst), Worst < 3.5);
		// The developer: a boost looked faster there and was not
		In.Cab->PutAt(In.Start + FVector(-5, 0, 0), 180);
		Ahead.bBoost = true;
		In.Cab->Script = Ahead;
		for (int32 i = 0; i < 180; ++i) { In.Fly(1.0 / 60); Fastest = FMath::Max(Fastest, In.Cab->Flight()->State.Speed); }
		TestTrue(FString::Printf(TEXT("A boost is really faster in a pipe: %.0f m/s"), Fastest), Fastest > 38);
		In.Cab->PutAt(In.Start + FVector(-5, 0, 0), 180);
		In.Cab->Flight()->State.BoostLeftS = 0;
		Fastest = 0;
		for (int32 i = 0; i < 120; ++i) { In.Fly(1.0 / 60); In.Cab->Flight()->State.BoostLeftS = FMath::Min(In.Cab->Flight()->State.BoostLeftS, 0.1); Fastest = FMath::Max(Fastest, In.Cab->Flight()->State.Speed); }
		TestTrue(FString::Printf(TEXT("but not with an empty bar: %.0f m/s"), Fastest), Fastest < 34.5);
	}
	{
		// A pipe with no chute above it, 150 m long, towards -X. Flown into from both ends, and past
		FWallWorld In(20, 180);
		const FVector Mouth = In.Start + FVector(-20, 0, 0), Way(-1, 0, 0);
		constexpr double LongM = 150;
		double Worst = 0;
		In.Cab->Tube = [&](const FVector& Place, double, bool, FCabTube& Out)
		{
			const double Along = FVector::DotProduct(Place - Mouth, Way);
			Out = FCabTube();
			Out.bUnderChute = false;
			Out.AlongM = FMath::Clamp(Along, 0.0, LongM);
			Out.Middle = Mouth + Way * Out.AlongM;
			Out.Way = Way;
			Out.LeftM = LongM - Out.AlongM;
			const double Off = FVector::Dist(Out.Middle, Place);
			if (Out.AlongM > 30 && Out.LeftM > 1) { Worst = FMath::Max(Worst, Off); }
			return Off < 5;
		};
		FCabFlightInput Ahead;
		Ahead.Accelerate = 1;
		In.Cab->PutAt(In.Start + FVector(0, 3, 1), 180);
		In.Cab->Flight()->State.Speed = 25;
		In.Cab->Script = Ahead;
		double Slowest = 1e9;
		for (int32 i = 0; i < 240; ++i) { In.Fly(1.0 / 60); Slowest = FMath::Min(Slowest, In.Cab->Flight()->State.Speed); }
		TestTrue(FString::Printf(TEXT("It goes in without a stop: %.0f m/s"), Slowest), Slowest > 16);
		TestTrue(FString::Printf(TEXT("and to the middle: %.1f m"), Worst), Worst < 1);
		TestTrue(TEXT("It is carried"), In.Cab->IsInTube() || FVector::DotProduct(In.Cab->Flight()->State.Place - Mouth, Way) > LongM - 5);
		In.Cab->PutAt(Mouth + Way * (LongM + 15), 0);
		In.Cab->Flight()->State.Speed = 20;
		In.Cab->Script = Ahead;
		In.Fly(11);
		TestTrue(FString::Printf(TEXT("And back out at the front: %.0f m"), FVector::DotProduct(In.Cab->Flight()->State.Place - Mouth, Way)), FVector::DotProduct(In.Cab->Flight()->State.Place - Mouth, Way) < 2);
		In.Cab->PutAt(Mouth + FVector(0, -15, 0), 90);
		In.Cab->Flight()->State.Speed = 15;
		In.Cab->Script = Ahead;
		bool bTaken = false;
		for (int32 i = 0; i < 120; ++i) { In.Fly(1.0 / 60); bTaken |= In.Cab->IsInTube(); }
		TestFalse(TEXT("Whoever flies past its mouth is left alone"), bTaken);
	}
	{
		// The linen chute: narrow, steep, with a funnel, and air that comes down it
		FWallWorld In(20, 180);
		const FVector Mouth = In.Start + FVector(-30, 0, 0), Way = FVector(-1, 0, -0.9).GetSafeNormal();
		constexpr double LongM = 200;
		double Worst = 0;
		In.Cab->Tube = [&](const FVector& Place, double, bool, FCabTube& Out)
		{
			const double Along = FVector::DotProduct(Place - Mouth, Way);
			Out = FCabTube();
			Out.bUnderChute = false;
			Out.bFunnel = true;
			Out.BlowsMs = 12;
			Out.AlongM = Along;
			Out.Middle = Mouth + Way * Along;
			Out.Way = Way;
			Out.LeftM = FMath::Max(0.0, LongM - Along);
			const double Off = FVector::Dist(Out.Middle, Place);
			if (Along > 0 && Out.LeftM > 1) { Worst = FMath::Max(Worst, Off); }
			return Along > -10 && Along < LongM + 5 && Off < 7;
		};
		FCabFlightInput Ahead;
		Ahead.Accelerate = 1;
		In.Cab->PutAt(Mouth - Way * 9 + FVector(0, 4, 2), 180);
		In.Cab->Flight()->State.Speed = 30;
		In.Cab->Script = Ahead;
		In.Fly(5);
		TestTrue(FString::Printf(TEXT("The funnel takes in whoever aims badly: %.1f m from the middle"), Worst), Worst < 1);
		TestTrue(TEXT("and on it goes"), FVector::DotProduct(In.Cab->Flight()->State.Place - Mouth, Way) > 60);
		In.Cab->PutAt(Mouth + Way * (LongM - 5), 0);
		In.Cab->Flight()->State.Speed = 30;
		double Highest = LongM;
		for (int32 i = 0; i < 360; ++i) { In.Fly(1.0 / 60); Highest = FMath::Min(Highest, FVector::DotProduct(In.Cab->Flight()->State.Place - Mouth, Way)); }
		TestTrue(FString::Printf(TEXT("Nobody gets up it: %.0f of %.0f m"), Highest, LongM), Highest > LongM - 50);
		TestTrue(TEXT("It blows them out"), FVector::DotProduct(In.Cab->Flight()->State.Place - Mouth, Way) > LongM - 15);
	}
	return true;
}

// The developer: banking with the shoulder buttons turns the cab faster and tighter.
// cabs-and-garage.md, Rank rewards: the wall clamp.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabClampTest, "CabChase.CabFlight.Cab.ClampsToWhatIsBesideIt", Flags)
bool FCabClampTest::RunTest(const FString&)
{
	FWallWorld Air(0, 90);
	TestFalse("Not in the open air", Air.Cab->CanClamp() || Air.Cab->Clamp(2));
	AStaticMeshActor* Hauler = Air.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(Air.Start + FVector(5, 0, 0)), FRotator::ZeroRotator);
	if (!Hauler) { return false; }
	Hauler->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Hauler->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Hauler->SetActorScale3D(FVector(4, 10, 4));
	Air.Cab->Flight()->State.Speed = 60 / 3.6;
	TestFalse("Not when flying past quickly", Air.Cab->CanClamp());
	Air.Cab->Flight()->State.Speed = 0;
	TestTrue("Beside it, slowly", Air.Cab->CanClamp() && Air.Cab->Clamp(2));
	Air.Fly(0.5);
	const FVector Off = Air.Where() - CabUnits::FromUnreal(Hauler->GetActorLocation());
	TestTrue("Right against it", FMath::IsNearlyEqual(-Off.X, 2 + Air.Cab->Flight()->Numbers().SizeM.Y / 2, 0.2));
	TestTrue("dark and still", Air.Cab->IsDark() && Air.Cab->Flight()->State.bPerched);
	for (int32 i = 0; i < 60; ++i)
	{
		Hauler->SetActorLocation(Hauler->GetActorLocation() + FVector(0, 30, 5));
		Air.Fly(1.0 / 60);
	}
	TestTrue("It goes along", FVector::Dist(Air.Where() - CabUnits::FromUnreal(Hauler->GetActorLocation()), Off) < 0.05);
	TestTrue("The button again lets go", Air.Cab->Clamp(2));
	Air.Fly(1.8);
	TestTrue("but not at once", Air.Cab->IsClamped());
	Air.Fly(0.4);
	TestTrue("After 2 seconds it is free", !Air.Cab->IsClamped() && !Air.Cab->IsDark() && !Air.Cab->Flight()->State.bPerched);
	return true;
}

// cabs-and-garage.md, Accessories: the grapple line.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGrappleTest, "CabChase.CabFlight.Cab.SwingsRoundACornerOnALine", Flags)
bool FCabGrappleTest::RunTest(const FString&)
{
	auto Block = [](FWallWorld& In, const FVector& Middle, const FVector& SizeM)
	{
		AStaticMeshActor* One = In.World->SpawnActor<AStaticMeshActor>(CabUnits::ToUnreal(In.Start + Middle), FRotator::ZeroRotator);
		One->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		One->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		One->SetActorScale3D(SizeM);
		return One;
	};
	for (const double Kmh : { 100.0, 200.0 })
	{
		FWallWorld City(Kmh / 3.6, 90);
		City.Cab->PutAt(City.Start + FVector(-60, 0, 0), 90);
		City.Cab->Flight()->State.Speed = Kmh / 3.6;
		// A tower 12 m to the left of the way north, whose north side is 40 m ahead. Beyond the side street 40 m of width, another
		Block(City, FVector(-60 - 12 - 50, 40 - 100, 0), FVector(100, 200, 200))->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		Block(City, FVector(-60 - 12 - 50, 80 + 100, 0), FVector(100, 200, 200))->GetStaticMeshComponent()->SetCollisionObjectType(ECC_WorldStatic);
		TestTrue("There is a corner to catch", City.Cab->CanGrapple(60) && City.Cab->Grapple(60, 0.2));
		if (!City.Cab->Rope()) { return false; }
		TestTrue("The near corner of the side street", FVector::Dist2D(City.Cab->Rope()->To, City.Start + FVector(-72, 40, 0)) < 3);
		City.Keep(Kmh / 3.6, 200 / Kmh * 1.8);
		TestTrue(FString::Printf(TEXT("At %.0f km/h it goes west into the side street, at %.0f degrees"), Kmh, City.Cab->Flight()->State.Travel), FMath::Abs(CabFlight::TurnBetween(City.Cab->Flight()->State.Travel, 180)) < 25);
		TestFalse("and lets go", City.Cab->HasLine());
		TestTrue("without a scratch", City.Cab->Damage()->Health() > 99.9);
	}
	FWallWorld Air(100 / 3.6, 90);
	Air.Cab->PutAt(Air.Start + FVector(-300, 0, 0), 90);
	Air.Cab->Flight()->State.Speed = 100 / 3.6;
	TestFalse("In the open air it catches nothing", Air.Cab->Grapple(60, 0.2));
	TestTrue("which costs a fifth of the speed", FMath::IsNearlyEqual(Air.Cab->Flight()->State.Speed, 80 / 3.6, 0.01));
	// What tows is only reckoned here, because a hauler needs the traffic
	FCabGrapple Rope;
	Rope.bTows = true;
	Rope.LeastM = 8;
	Rope.RopeM = 20;
	Rope.To = FVector(0, 20, 0);
	Rope.Moving = FVector(0, 11, 0);
	FCabFlightState State;
	FVector Drawn = FVector::ZeroVector;
	for (int32 i = 0; i < 600; ++i)
	{
		Rope.To += Rope.Moving / 60;
		Drawn += (Rope.Step(State, 1.0 / 60) - Drawn) * 0.1;
		State.Place += Drawn / 60;
	}
	TestTrue("It is pulled along as fast", FMath::IsNearlyEqual(Drawn.Y, 11, 0.5));
	TestTrue("and the line hardly stretches", FVector::Dist(Rope.To, State.Place) < 22);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabBankTest, "CabChase.CabFlight.Cab.BankingTurnsTighter", Flags)
bool FCabBankTest::RunTest(const FString&)
{
	FCabFlightNumbers Numbers;
	FString Why;
	if (!TestTrue("Numbers", FCabFlightNumbers::Read(*FCabContent::Current(), TEXT("hackney"), Numbers, Why))) { return false; }
	auto Turned = [&](double Steer, double Tilt)
	{
		FCabFlightModel Cab(Numbers);
		Cab.State.Speed = 150 / 3.6;
		FCabFlightInput In;
		In.Accelerate = 0.5;
		In.Tilt = Tilt;
		double Sum = 0;
		for (double T = 0; T < 2; T += Numbers.StepS)
		{
			const double Before = Cab.State.Travel;
			In.Steer = T < 0.5 ? 0 : Steer; // Banked first
			Cab.Moved(Cab.State.Place + Cab.Step(In));
			Sum += CabFlight::TurnBetween(Before, Cab.State.Travel);
		}
		return FMath::Abs(Sum);
	};
	for (const double Side : { -1.0, 1.0 })
	{
		TestTrue("Banked into the turn it turns much further", Turned(Side, Side) > Turned(Side, 0) * 1.6);
		TestEqual("Banked away from it, nothing changes", Turned(Side, -Side), Turned(Side, 0), 1.0);
		TestTrue("Banking alone does not turn", Turned(0, Side) < 0.1);
	}
	return true;
}

// Whatever can be fitted sits on every cab, and not beside it
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGearTest, "CabChase.CabFlight.Cab.WearsWhatIsFitted", Flags)
bool FCabGearTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACabPawn* Cab = World->SpawnActor<ACabPawn>();
	FString Why;
	auto Worn = [&](const FString& Id)
	{
		TArray<UStaticMeshComponent*> All;
		Cab->GetComponents(All);
		return All.FilterByPredicate([&](const UStaticMeshComponent* One) { return One->GetStaticMesh() && One->GetStaticMesh()->GetName() == TEXT("SM_gear_") + Id; });
	};
	for (const FCabCab& Kind : Content->Cabs())
	{
		FCabBuild Build = FCabBuild::Stock(Kind.Id);
		int32 Seen = 0;
		for (const FCabItem* One : Content->All(TEXT("accessories")))
		{
			const TSharedPtr<FJsonValue> Rows = Content->Value(TEXT("gear"), Kind.Id + TEXT(".") + One->Id);
			if (!Rows) { continue; } // A program, the bubble and the zapper have nothing to show
			++Seen;
			Build.Fitted = { One->Id };
			if (!Cab->UseCab(Build, Why)) { AddError(Why); continue; }
			const TArray<UStaticMeshComponent*> Its = Worn(One->Id);
			TestEqual(*FString::Printf(TEXT("%s on the %s"), *One->Id, *Kind.Id), Its.Num(), Rows->AsArray().Num());
			const FVector Half = FVector(Kind.LengthM, Kind.WidthM, Kind.HeightM) / 2 + FVector(0.6);
			for (const UStaticMeshComponent* Each : Its)
			{
				const FVector At = (Each->Bounds.Origin - Cab->GetActorLocation()) / CabUnits::CmPerM;
				TestTrue(*FString::Printf(TEXT("%s of the %s is on it, at %s"), *One->Id, *Kind.Id, *At.ToCompactString()), FMath::Abs(At.X) < Half.X && FMath::Abs(At.Y) < Half.Y && FMath::Abs(At.Z) < Half.Z);
			}
		}
		TestEqual(*(Kind.Id + TEXT(" shows all that have a model")), Seen, 18);
	}
	FCabBuild Two = FCabBuild::Stock(TEXT("hackney"));
	Two.Fitted = { TEXT("smoke_pot"), TEXT("long_burn_tank") };
	TestTrue("Two at the back", Cab->UseCab(Two, Why));
	const TArray<UStaticMeshComponent*> Pot = Worn(TEXT("smoke_pot")), Tank = Worn(TEXT("long_burn_tank"));
	TestTrue("sit side by side", Pot.Num() == 1 && Tank.Num() == 1 && FMath::Abs(Pot[0]->GetRelativeLocation().Y - Tank[0]->GetRelativeLocation().Y) > 40);
	Two.Fitted = { TEXT("decoy_sign") };
	TestTrue("The decoy", Cab->UseCab(Two, Why));
	const TArray<UStaticMeshComponent*> Decoy = Worn(TEXT("decoy_sign"));
	TestTrue("is the sign on the roof", Decoy.Num() == 1 && Decoy[0]->IsVisible());
	Cab->LoseSign(true);
	TestFalse("until it flies off", Decoy[0]->IsVisible());
	Cab->LoseSign(false);
	TestTrue("and then it is back", Decoy[0]->IsVisible());
	TestTrue("and come off again", Cab->UseCab(TEXT("hackney"), Why) && Worn(TEXT("smoke_pot")).IsEmpty());
	World->DestroyWorld(false);
	return true;
}

#endif
