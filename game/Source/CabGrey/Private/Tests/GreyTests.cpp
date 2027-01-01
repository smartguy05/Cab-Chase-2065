#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabCityLook.h"
#include "CabContent.h"
#include "CabGreyDistrict.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"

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
	TestTrue("It has towers", District->Blocks.Num() > 400);
	TestEqual("and its three landmarks, the garage and its office", District->Models.Num(), 5);
	const FCabGreyModel* Garage = District->Models.FindByPredicate([](const FCabGreyModel& One) { return One.Id == "last_call_garage"; });
	TestTrue("The garage has walls of its own", Garage && Garage->bSolid && Garage->Solids.Num() > 5);
	return true;
}

// docs/world/city.md, How each layer looks
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabCityLookTest, "CabChase.CabGrey.WallsFitTheirLayer", Flags)
bool FCabCityLookTest::RunTest(const FString&)
{
	FCabCityLookNumbers Numbers;
	FString Problem;
	if (!TestTrue(TEXT("The numbers read. ") + Problem, FCabCityLookNumbers::Read(*FCabContent::Current(), Numbers, Problem))) { return false; }
	auto Tower = [](double X, double Half) { FCabGreyBlock B; B.Centre = FVector(X, 0, 1750); B.Half = FVector(Half, Half, 1750); B.Kind = "tower"; return B; };
	const TArray<FCabGreyBlock> Alone = { Tower(0, 30) }, Together = { Tower(0, 30), Tower(61, 30) };
	const FCabCityLook One(Numbers, Alone), Two(Numbers, Together);
	auto CountAt = [](const FCabCityLook& Look, double Low, double High)
	{
		TMap<FName, int32> Found;
		for (const TPair<FName, TArray<FTransform>>& Some : Look.PiecesIn(FBox(FVector(-40, -40, Low), FVector(40, 40, High)))) { Found.Add(Some.Key, Some.Value.Num()); }
		return Found;
	};
	const TMap<FName, int32> Home = CountAt(One, 1400, 1750), Ground = CountAt(One, 0, 350);
	TestTrue("Flats and balconies in the Middles", Home.FindRef("flat_clay") + Home.FindRef("flat_jade") + Home.FindRef("flat_lime") > 100 && Home.FindRef("balcony") > 20);
	TestFalse("and no walls of the Sump", Home.Contains("wall_sump"));
	TestFalse("No homes in the Sump", Ground.Contains("flat_clay"));
	TestTrue("but litter on the ground", Ground.FindRef("dustbin") + Ground.FindRef("slat_crate") > 5);
	// It is the same city each time, and in whatever parts it comes
	TestTrue("Always the same", CountAt(One, 1400, 1750).OrderIndependentCompareEqual(Home));
	int32 Halves = 0, Whole = 0;
	for (const TPair<FName, int32>& Some : CountAt(One, 1400, 1575)) { Halves += Some.Value; }
	for (const TPair<FName, int32>& Some : CountAt(One, 1575, 1750)) { Halves += Some.Value; }
	for (const TPair<FName, int32>& Some : Home) { Whole += Some.Value; }
	TestEqual("Nothing twice and nothing missing where two parts meet", Halves, Whole);
	int32 Between = 0;
	for (const TPair<FName, TArray<FTransform>>& Some : Two.PiecesIn(FBox(FVector(-40, -40, 1400), FVector(100, 40, 1750)))) { for (const FTransform& At : Some.Value) { Between += At.GetLocation().X > 2990 && At.GetLocation().X < 3110 && FMath::Abs(At.GetLocation().Y) < 2900; } }
	TestEqual("Nothing between two walls that almost touch", Between, 0);
	int32 Lowest = 0, Broken = 0;
	for (const FCabBillboard& Board : One.Billboards())
	{
		TestTrue("No adverts in the Halo", Board.Place.Z < 850 * 3.5);
		if (Board.Place.Z < 120 * 3.5) { ++Lowest; Broken += Board.State > 0; }
	}
	TestTrue("Most adverts in the Sump are broken", Broken * 2 >= Lowest);

	// Each district has walls of its own, in whatever parts it comes, and a model for all that hangs there
	TestEqual("Districts with a pattern", Numbers.Styles.Num(), 6);
	for (const FCabCityLookNumbers::FStyle& Style : Numbers.Styles)
	{
		FCabGreyBlock B = Tower(0, 30);
		B.Centre += FVector(FVector2D(Style.Around.GetCenter()), 0);
		const FCabCityLook Its(Numbers, { B });
		TMap<FName, int32> Here, Parts;
		const double Middle = Style.Around.GetCenter().Z;
		for (const auto& [Low, High, Into] : TArray<TTuple<double, double, TMap<FName, int32>*>>{ { Middle - 80, Middle + 80, &Here }, { Middle - 80, Middle + 7, &Parts }, { Middle + 7, Middle + 80, &Parts } })
		{
			for (const TPair<FName, TArray<FTransform>>& Some : Its.PiecesIn(FBox(FVector(FVector2D(B.Centre) - FVector2D(45, 45), Low), FVector(FVector2D(B.Centre) + FVector2D(45, 45), High)))) { Into->FindOrAdd(Some.Key) += Some.Value.Num(); }
		}
		TestTrue("The same in parts", Here.OrderIndependentCompareEqual(Parts));
		int32 Own = 0;
		for (const auto& Row : Style.Rows) { for (const auto& Bay : Row) { for (const auto& Hung : Bay) { for (const FName What : Hung) {
			if (What == "-") { continue; }
			Own += Here.Contains(What);
			TestTrue(*(What.ToString() + TEXT(" has a model")), FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s"), *What.ToString(), *What.ToString())));
		} } } }
		TestTrue("Its own walls", Own > 10);
	}

	// Every mural is on a wall, whole, with room to look at it
	TArray<FCabGreyBlock> City;
	FString Json;
	if (!TestTrue("The city", FFileHelper::LoadFileToString(Json, *(FCabGreyDistrict::Folder() / TEXT("city.json"))) && FCabGreyDistrict::ReadCity(Json, City, Problem))) { return false; }
	TestEqual("Nine murals", Numbers.Murals.Num(), 9);
	FCabCityLookNumbers Bare = Numbers;
	for (FCabLayerLook& Layer : Bare.Layers) { Layer.BoardShare = 0; }
	Bare.BoardsIn.Reset();
	const FCabCityLook Real(Bare, City);
	// Only those beside the lifts are left
	TestEqual("Every lane up or down", Bare.Lifts.Num(), 26);
	TestTrue("Every lift has something to look at", Real.Billboards().Num() > 120);
	int32 Backs = 0;
	for (int32 i = 1; i < Real.Billboards().Num(); ++i)
	{
		const FCabBillboard& A = Real.Billboards()[i - 1], & B = Real.Billboards()[i];
		if (FVector::Dist(A.Place, B.Place) < 1.3) { ++Backs; TestTrue("Another advert on the back", A.Advert != B.Advert && FMath::Abs(FRotator::NormalizeAxis(A.Yaw - B.Yaw)) > 179); }
	}
	TestEqual("Nobody leaves the back empty", Backs * 2, Real.Billboards().Num());
	for (const FCabBillboard& Board : Real.Billboards())
	{
		double Nearest = 1e9;
		for (const FCabCityLookNumbers::FLift& Lift : Bare.Lifts) { Nearest = FMath::Min(Nearest, FVector::Dist2D(Lift.Foot, Board.Place)); }
		TestTrue("Outside the shaft, and beside it", Nearest > 25 && Nearest < 40);
	}
	// Parks are held up by their towers, and what grows on them stands on them
	TArray<const FCabGreyBlock*> Parks, Towers;
	for (const FCabGreyBlock& Block : City) { if (Block.Kind == "park") { Parks.Add(&Block); } else if (Block.Kind == "tower") { Towers.Add(&Block); } }
	TestTrue("There are parks", Parks.Num() > 30);
	const TMap<FName, TArray<FTransform>> Green = Real.Greenery();
	int32 High = 0, Middle = 0, Low = 0;
	for (const FName Tree : { FName("oak"), FName("cherry"), FName("poplar"), FName("cloud_pine"), FName("palm") })
	{
		for (const FTransform& Plant : Green.FindRef(Tree)) { const double Floor = Plant.GetLocation().Z / 350; ++(Floor > 600 ? High : Floor > 350 ? Middle : Low); }
	}
	TestTrue(FString::Printf(TEXT("Most trees are in the two upper layers, some lower, none at the bottom: %d, %d, %d"), High, Middle, Low), High > Middle && Middle > 100 && Low == 0);
	for (const FTransform& Plant : Green.FindRef("oak")) { const FVector At = CabUnits::FromUnreal(Plant.GetLocation()); TestTrue("A tree stands on something and has air around it", Real.IsBlocked(At - FVector(0, 0, 0.6)) && !Real.IsBlocked(At + FVector(0, 0, 2))); }
	for (const FCabCityLookNumbers::FMural& Mural : Numbers.Murals)
	{
		const FVector Out = FRotator(0, Mural.Yaw, 0).Vector(), Across(-Out.Y, Out.X, 0);
		for (const double Side : { -0.48, 0.0, 0.48 })
		{
			for (const double Up : { -0.48, 0.0, 0.48 })
			{
				const FVector At = Mural.Place + (Across * Side + FVector::UpVector * Up) * Numbers.MuralM;
				TestTrue(FString::Printf(TEXT("Mural %d is on a wall that can be seen"), Mural.Picture + 1), Real.IsBlocked(At - Out * 0.4) && !Real.IsBlocked(At + Out * 0.3) && !Real.IsBlocked(At + Out * 6));
			}
		}
	}
	return true;
}

// Blocks that touch are painted alike, and others are not.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGreyPaintTest, "CabChase.CabGrey.OneBuildingHasOneColour", Flags)
bool FCabGreyPaintTest::RunTest(const FString&)
{
	auto Block = [](double X, double Y, FName Kind) { FCabGreyBlock One; One.Centre = FVector(X, Y, 1600); One.Half = FVector(3, 3, 30); One.Kind = Kind; return One; };
	TArray<FCabGreyBlock> All = { Block(0, 0, "wall"), Block(2, 5, "wall"), Block(4, 10, "wall"), Block(100, 0, "wall"), Block(5, 0, "tower") };
	FCabCityLook::PaintAlike(All);
	auto Colour = [&](int32 i) { return FCabCityLook::WallData(All[i])[2]; };
	TestEqual("Next to each other", Colour(0), Colour(1));
	TestEqual("and the one after that", Colour(0), Colour(2));
	TestNotEqual("One far away", Colour(0), Colour(3));
	TestNotEqual("A tower keeps its own", Colour(0), Colour(4));
	return true;
}

// Nobody sees through a tree, and cabs, traffic and the GPS do not notice it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGreyTreesTest, "CabChase.CabGrey.TreesOnlyStopALook", Flags)
bool FCabGreyTreesTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACabGreyTowers* Towers = World->SpawnActor<ACabGreyTowers>();
	Towers->Build(*FCabGreyDistrict::Current());
	TArray<UInstancedStaticMeshComponent*> Parts;
	Towers->GetComponents(Parts);
	UInstancedStaticMeshComponent** Crowns = Parts.FindByPredicate([](const UInstancedStaticMeshComponent* One) { return One->ComponentHasTag(CabGreyTags::Crown); });
	if (TestTrue("There are crowns", Crowns && (*Crowns)->GetInstanceCount() > 1000))
	{
		int32 Seen = 0, Felt = 0, Walls = 0, Many = 0;
		for (int32 i = 0; i < (*Crowns)->GetInstanceCount(); i += 97)
		{
			FTransform At;
			(*Crowns)->GetInstanceTransform(i, At, true);
			// From just above the tree into its middle
			const FVector To = At.GetLocation(), From = To + FVector(0, 0, At.GetScale3D().Z * 50 + 60);
			++Many;
			Seen += !World->LineTraceTestByChannel(From, To, ECC_Visibility);
			Felt += World->LineTraceTestByChannel(From, To, ECC_Pawn);
			Walls += World->LineTraceTestByObjectType(From, To, ECC_WorldStatic);
		}
		TestEqual(FString::Printf(TEXT("Seen through, of %d"), Many), Seen, 0);
		TestTrue("A building is felt here, so the rest means something", World->LineTraceTestByObjectType(CabUnits::ToUnreal(FCabGreyDistrict::Current()->Blocks[0].Centre + FVector(0, 0, 400)), CabUnits::ToUnreal(FCabGreyDistrict::Current()->Blocks[0].Centre), ECC_WorldStatic));
		// A twig may touch a wall
		TestTrue(FString::Printf(TEXT("Felt by a cab: %d of %d"), Felt, Many), Felt * 40 < Many);
		TestTrue(FString::Printf(TEXT("Taken for a building: %d"), Walls), Walls * 40 < Many);
	}
	World->DestroyWorld(false);
	return true;
}

#endif
