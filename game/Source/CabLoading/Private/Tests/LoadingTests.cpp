#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabBlockLoader.h"
#include "CabContent.h"

// technical-plan.md, City loading: down as well as across, 4 seconds ahead, and for every player.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLoadingTest, "CabChase.CabLoading.NothingIsLateInAFall", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabLoadingTest::RunTest(const FString&)
{
	FCabLoadNumbers N;
	FString Why;
	if (!FCabLoadNumbers::Read(*FCabContent::Current(), N, Why)) { AddError(Why); return false; }
	FCabBlockLoader City(N);
	TArray<FVector> Middles;
	for (double X = -1000; X < 1000; X += N.BlockM.X) { for (double Y = -1000; Y < 1000; Y += N.BlockM.Y) { for (double Z = 0; Z < 3500; Z += N.BlockM.Z)
	{
		const FBox Block(FVector(X, Y, Z), FVector(X, Y, Z) + N.BlockM);
		City.Add(Block, N.FullM);
		Middles.Add(Block.GetCenter());
	} } }
	auto All = [&] { while (City.Next()) {} };
	TArray<FCabLoadSource> Us = { { FVector(0, 0, 2450), FVector::ZeroVector } };
	City.Think(Us);
	TestTrue("At first nothing is there", City.Late() > 0);
	All();
	City.Think(Us);
	TestEqual("Then all that is near", City.Late(), 0);
	TestTrue("and not the whole city", City.LoadedCount() < City.Count() / 2);

	// Down the Drop, with one block in every third frame
	Us[0].Velocity = FVector(0, 0, -90);
	City.Think(Us);
	const TOptional<FCabBlockLoader::FJob> First = City.Next();
	TestTrue("What is below comes first", First && First->bLoad && Middles[First->Part].Z < 2450 - N.FullM + N.BlockM.Z);
	int32 Late = 0, Most = 0;
	for (int32 i = 0; i < 60 * 18; ++i)
	{
		Us[0].Place.Z -= 90.0 / 60;
		if (i % 6 == 0) { City.Think(Us); Late += City.Late(); }
		if (i % 3 == 0) { City.Next(); }
		Most = FMath::Max(Most, City.LoadedCount());
	}
	TestEqual("Nothing was late", Late, 0);
	TestTrue("What is left behind goes", Most < City.Count() / 2);
	Us.Add({ FVector(900, 900, 3300), FVector::ZeroVector });
	City.Think(Us);
	All();
	City.Think(Us);
	TestEqual("The other player has their own surroundings", City.Late(), 0);
	return true;
}

#endif
