#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabGreyDistrict.h"
#include "CabGuide.h"
#include "CabNavigator.h"
#include "CabUnits.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

// The developer: the route was strange, did not follow roads and led nowhere. It ran straight through buildings to and from the lanes.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabNavigatorWayTest, "CabChase.CabHud.Route.GoesRoundBuildingsToEveryStop", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabNavigatorWayTest::RunTest(const FString&)
{
	const FCabContent& Content = *FCabContent::Current();
	const FCabGreyDistrict* District = FCabGreyDistrict::Current();
	FCabRouteNetwork Network;
	FCabRouteFinder Finder;
	FString Why;
	if (!TestNotNull("A district", District) || !TestTrue("A map", FCabRouteNetwork::Read(Content, Network, Why) && FCabRouteFinder::Read(Content, Finder, Why))) { return false; }
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	ACabGreyTowers* Towers = World->SpawnActor<ACabGreyTowers>();
	Towers->Build(*District);
	AActor* Somebody = World->SpawnActor<AActor>();
	const FCabAirTest Clear = UCabNavigator::ClearAir(Somebody, Content.Tuning(TEXT("gps.clear_m")).Get(0));
	const FCabAirTest Thin = UCabNavigator::ClearAir(Somebody, 1);

	FBox Around(ForceInit);
	for (const FCabGreyBlock& One : District->Blocks) { Around += One.Centre; }
	TArray<FVector> Stops;
	for (const FCabItem* One : Content.All(TEXT("map/places/places")))
	{
		const FString Kind = One->Text(TEXT("kind"));
		const FVector Place(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		if ((Kind == TEXT("stop") || Kind == TEXT("passenger_stop")) && Around.IsInside(Place)) { Stops.Add(Place); }
	}
	TestTrue("There are stops here", Stops.Num() > 2);

	FRandomStream Dice(7);
	int32 Trips = 0, NoStart = 0, NoEnd = 0, Through = 0, Behind = 0, Ahead = 0;
	double Slowest = 0, Before = 0;
	while (Trips < 200 && Stops.Num())
	{
		const FVector From(Dice.FRandRange(Around.Min.X, Around.Max.X), Dice.FRandRange(Around.Min.Y, Around.Max.Y), District->Start.Z + Dice.FRandRange(-60, 60));
		if (!Clear(From, From)) { continue; }
		const FVector To = Stops[Trips++ % Stops.Num()];
		const double Heading = Dice.FRandRange(-180, 180);
		const double Began = FPlatformTime::Seconds();
		const FCabRoute Route = Finder.Find(Network, From, Heading, To, Clear);
		Slowest = FMath::Max(Slowest, FPlatformTime::Seconds() - Began);
		const TArray<FVector>& Path = Route.Path.Places;
		if (Path.Num() < 2) { ++NoStart; continue; }
		NoStart += FVector::Dist(Path[0], From) > 13;
		if (!Path.Last().Equals(To, 1))
		{
			++NoEnd;
			UE_LOG(LogTemp, Display, TEXT("NO END: %s is not reached from %s"), *To.ToCompactString(), *Path.Last().ToCompactString());
		}
		for (int32 i = 1; i < Path.Num(); ++i)
		{
			// The stop itself is on a ledge
			const FVector End = i == Path.Num() - 1 ? Path[i] - (Path[i] - Path[i - 1]).GetClampedToMaxSize(19) : Path[i];
			if (!Thin(Path[i - 1], End)) { ++Through; UE_LOG(LogTemp, Display, TEXT("THROUGH %d of %d, legs %.0f to %.0f: %s to %s"), i, Path.Num(), Route.Legs.Num() ? Route.Legs[0].FromM : -1, Route.Legs.Num() ? Route.Legs.Last().ToM - Route.Path.Along[i] : -1, *Path[i - 1].ToCompactString(), *End.ToCompactString()); break; }
		}
		// Somewhere behind the cab is reached by turning round, and that is right
		if (FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, FMath::RadiansToDegrees(FMath::Atan2(To.Y - From.Y, To.X - From.X)))) > 90) { continue; }
		++Ahead;
		const FVector Way = Path[1] - Path[0];
		Behind += Way.Size2D() > 1 && FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)))) > 90;
		// How it was before
		const FCabRoute Old = Finder.Find(Network, From, Heading, To);
		const FVector Join = Old.Path.Places[0] - From;
		Before += Join.Size2D() > 1 && FMath::Abs(FMath::FindDeltaAngleDegrees(Heading, FMath::RadiansToDegrees(FMath::Atan2(Join.Y, Join.X)))) > 90;
	}
	UE_LOG(LogTemp, Display, TEXT("%s"), *FString::Printf(TEXT("%d trips to %d stops: %d do not start at the cab, %d do not end at the stop, %d meet a building, of %d with the stop ahead %d start behind (before: %.0f). Slowest %.0f ms"), Trips, Stops.Num(), NoStart, NoEnd, Through, Ahead, Behind, Before, Slowest * 1000));
	TestTrue("Nearly all start at the cab", NoStart <= Trips / 20);
	TestTrue("Nearly all end at the stop", NoEnd <= Trips / 20);
	TestEqual("None goes through a building", Through, 0);
	TestTrue("Few start behind the cab", Behind <= Ahead / 4);
	TestTrue("It is found without a hitch", Slowest < 0.05);

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
