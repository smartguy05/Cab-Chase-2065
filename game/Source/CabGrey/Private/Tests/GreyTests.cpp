#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabGreyDistrict.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
}

// tools/grey_district/README.md: multiply by 100, then change the sign of y and of the turn.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGreyCityTest, "CabChase.CabGrey.TheCityReachesTheGround", Flags)
bool FCabGreyCityTest::RunTest(const FString&)
{
	FString Json, Problem;
	TArray<FCabGreyBlock> City;
	if (!TestTrue("The file is there", FFileHelper::LoadFileToString(Json, *(FCabGreyDistrict::Folder() / TEXT("city.json"))))) { return false; }
	if (!TestTrue(TEXT("It reads. ") + Problem, FCabGreyDistrict::ReadCity(Json, City, Problem))) { return false; }
	TestTrue("It is large", City.Num() > 10000);
	int32 OnTheGround = 0;
	for (const FCabGreyBlock& One : City) { OnTheGround += One.Kind == "tower" && FMath::Abs(One.Centre.Z - One.Half.Z) < 0.1; }
	TestTrue("Many towers stand on the ground", OnTheGround > 1000);
	TestFalse("A row that is too short", FCabGreyDistrict::ReadCity(TEXT("{\"kinds\": [\"tower\"], \"blocks\": [[1, 2, 3]]}"), City, Problem));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGreyPlaceTest, "CabChase.CabGrey.BlocksAreWhereTheMapSays", Flags)
bool FCabGreyPlaceTest::RunTest(const FString&)
{
	const FString Json = TEXT(R"({"district": {"id": "test"}, "start": {"position": [10, 20, 1610], "heading": 90},
		"blocks": [{"centre": [100, 200, 1700], "half": [7, 8, 14], "yaw": 30, "kind": "tower"}]})");
	FCabGreyDistrict District;
	FString Problem;
	if (!TestTrue(TEXT("It reads. ") + Problem, FCabGreyDistrict::Read(Json, District, Problem))) { return false; }
	const FTransform Place = ACabGreyTowers::Place(District.Blocks[0]);
	TestEqual("North is minus Y", Place.GetLocation(), FVector(10000, -20000, 170000));
	TestEqual("A turn towards north is the other way", Place.Rotator().Yaw, -30.0);
	TestEqual("The cube is 1 metre across, so it is twice the half size", Place.GetScale3D(), FVector(14, 16, 28));
	// Facing north, the next player stands to the east
	TestTrue("Players start side by side", District.StartFor(1).X > District.StartFor(0).X && FMath::IsNearlyEqual(District.StartFor(1).Y, 20.0, 1e-6));

	TestFalse("A block without a size", FCabGreyDistrict::Read(Json.Replace(TEXT("[7, 8, 14]"), TEXT("[7, 0, 14]")), District, Problem));
	TestFalse("Not JSON", FCabGreyDistrict::Read(TEXT("towers"), District, Problem));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGreyFileTest, "CabChase.CabGrey.TheDistrictIsThere", Flags)
bool FCabGreyFileTest::RunTest(const FString&)
{
	const FCabGreyDistrict* District = FCabGreyDistrict::Current();
	if (!TestNotNull("game/Grey/noodle_heights.json reads", District)) { return false; }
	TestEqual("It is Noodle Heights", District->Id, FString(TEXT("noodle_heights")));
	TestTrue("It has towers", District->Blocks.Num() > 1000);
	TestEqual("and its three landmarks, the garage and its office", District->Models.Num(), 5);
	const FCabGreyModel* Garage = District->Models.FindByPredicate([](const FCabGreyModel& One) { return One.Id == "last_call_garage"; });
	TestTrue("The garage has walls of its own", Garage && Garage->bSolid && Garage->Solids.Num() > 5);
	return true;
}

#endif
