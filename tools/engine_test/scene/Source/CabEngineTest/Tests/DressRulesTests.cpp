#include "../DressRules.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CabDressChecks
{
	using namespace CabTest;

	struct FLoaded
	{
		FSettings Settings;
		FSceneSettings Scene;
		FLookSettings Look;
		FDressSettings Dress;
		FString Error;
		bool bGood;

		FLoaded()
		{
			const FString Path = FPaths::ProjectConfigDir() / TEXT("scene.json");
			bGood = LoadSettings(Path, Settings, Error) && LoadSceneSettings(Path, Scene, Error) && LoadLookSettings(Path, Look, Error) && LoadDressSettings(Path, Dress, Error);
		}
	};
}

using namespace CabDressChecks;

#define DRESS_TEST(Class, Name) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "CabTest.Dress." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::EngineFilter)

DRESS_TEST(FDressSettingsTest, "Settings")
bool FDressSettingsTest::RunTest(const FString&)
{
	FLoaded L;
	TestTrue(TEXT("scene.json loads: ") + L.Error, L.bGood);
	const FString Path = FPaths::ProjectIntermediateDir() / TEXT("DressTest.json");
	FString Text;
	FFileHelper::LoadFileToString(Text, *(FPaths::ProjectConfigDir() / TEXT("scene.json")));
	FFileHelper::SaveStringToFile(Text.Replace(TEXT("\"puff_m\""), TEXT("\"puffm\"")), *Path);
	FDressSettings D;
	FString Error;
	TestFalse(TEXT("a missing key fails"), LoadDressSettings(Path, D, Error));
	TestTrue(TEXT("and is named"), Error.Contains(TEXT("puff_m")));
	IFileManager::Get().Delete(*Path);
	return true;
}

DRESS_TEST(FDressDetailsTest, "Building detail stays inside its tower and never touches a flight or the Drop")
bool FDressDetailsTest::RunTest(const FString&)
{
	const FLoaded L;
	int32 Counts[DetailKindCount] = {};
	int32 Outside = 0, Overlaps = 0, Deep = 0, Changed = 0;
	for (int32 X = -4; X < 4; ++X)
	{
		for (int32 Y = -4; Y < 4; ++Y)
		{
			for (int32 Z = 0; Z < 20; ++Z)
			{
				const FBlock Block{X, Y, Z};
				const TArray<FDetail> Details = DetailsIn(Block, L.Settings, L.Look, L.Dress);
				const TArray<FDetail> Again = DetailsIn(Block, L.Settings, L.Look, L.Dress);
				Changed += Details.Num() != Again.Num();
				const TArray<FTower> Towers = TowersIn(Block, L.Settings);
				for (int32 I = 0; I < Details.Num(); ++I)
				{
					const FDetail& D = Details[I];
					++Counts[int32(D.Kind)];
					// A ledge is above the lower piece, so only its place on the ground plan counts there.
					Outside += !Towers.ContainsByPredicate([&](const FTower& T)
					{
						FBox Box(T.Centre - T.Size / 2, T.Centre + T.Size / 2);
						if (D.Kind == EDetailKind::Ledge)
						{
							Box.Max.Z += T.Size.Z * 10;
						}
						return Box.ExpandBy(0.01).IsInside(D.Box);
					});
					const int32 Axis = D.Facing.X != 0 ? 0 : 1;
					Deep += D.Box.GetSize()[Axis] > 4.1;
					for (int32 J = I + 1; J < Details.Num(); ++J)
					{
						Overlaps += D.Box.Intersect(Details[J].Box);
					}
				}
			}
		}
	}
	TestEqual(TEXT("outside a tower"), Outside, 0);
	TestEqual(TEXT("too deep"), Deep, 0);
	TestEqual(TEXT("overlaps"), Overlaps, 0);
	TestEqual(TEXT("not repeatable"), Changed, 0);
	for (int32 Kind = 0; Kind < DetailKindCount; ++Kind)
	{
		TestTrue(FString::Printf(TEXT("kind %d is used"), Kind), Counts[Kind] > 50);
	}
	return true;
}

DRESS_TEST(FDressHomesTest, "Small homes fill the walls of Billboard Gorge")
bool FDressHomesTest::RunTest(const FString&)
{
	const FLoaded L;
	const FBlock Gorge = BlockAt(FVector(L.Look.GorgeX, L.Look.GorgeY, 2500), L.Settings);
	int32 Homes = 0;
	for (const FDetail& D : DetailsIn(Gorge, L.Settings, L.Look, L.Dress))
	{
		Homes += D.Kind == EDetailKind::Homes;
	}
	TestTrue(TEXT("at least 10 groups of homes in one block"), Homes >= 10);
	return true;
}

DRESS_TEST(FDressSeenTest, "Only what can be seen through the fog is drawn")
bool FDressSeenTest::RunTest(const FString&)
{
	const FLoaded L;
	const auto Count = [&](double Height, double Fall) { return SeenBlocks({{FVector(5, 5, Height), FVector(0, 0, -Fall)}}, 1000, L.Settings, L.Look, L.Dress); };
	const TArray<FBlock> Sump = Count(200, 0);
	const TArray<FBlock> High = Count(2500, 0);
	TestTrue(TEXT("few in the Sump"), Sump.Num() > 0 && Sump.Num() < 60);
	TestTrue(TEXT("many in clear air"), High.Num() > 200);
	TestTrue(TEXT("nearest first"), High[0] == BlockAt(FVector(5, 5, 2500), L.Settings));
	TestTrue(TEXT("a fall looks ahead"), Count(2000, 90).Num() > Count(2000, 0).Num());
	for (const double Height : {200.0, 450.0, 900.0, 2500.0})
	{
		const FVector Eye(5, 5, Height);
		const TSet<FBlock> Seen(Count(Height, 0));
		int32 Wrong = 0;
		for (int32 X = -10; X < 10; ++X)
			for (int32 Y = -10; Y < 10; ++Y)
				for (int32 Z = 0; Z < 20; ++Z)
				{
					const FVector Low(X * 250.0, Y * 250.0, Z * 175.0);
					const FVector Nearest = FBox(Low, Low + FVector(250, 250, 175)).GetClosestPointTo(Eye);
					Wrong += Seen.Contains({X, Y, Z}) != (FVector::Distance(Eye, Nearest) <= 1000 && SeenThrough(Eye, Nearest, L.Look) >= L.Dress.Hidden);
				}
		TestEqual(FString::Printf(TEXT("wrong blocks from %.0f m"), Height), Wrong, 0);
	}
	TSet<FBlock> Once(Count(2000, 90));
	TestEqual(TEXT("each block once"), Once.Num(), Count(2000, 90).Num());
	return true;
}

DRESS_TEST(FDressMoodTest, "Fog, daylight and built-in light strips by layer")
bool FDressMoodTest::RunTest(const FString&)
{
	const FLoaded L;
	TestEqual(TEXT("the haze is full in the Sump"), Haze(100, L.Look), 1.0);
	TestTrue(TEXT("and almost gone in the Halo"), Haze(3200, L.Look) < 0.02);
	TestTrue(TEXT("less daylight lower down"), MoodAt(200, L.Look, L.Dress).Daylight < MoodAt(1600, L.Look, L.Dress).Daylight && MoodAt(1600, L.Look, L.Dress).Daylight < MoodAt(3300, L.Look, L.Dress).Daylight);
	double Before = MoodAt(0, L.Look, L.Dress).Red;
	double Jump = 0;
	for (double Height = 5; Height < 3500; Height += 5)
	{
		const double Now = MoodAt(Height, L.Look, L.Dress).Red;
		Jump = FMath::Max(Jump, FMath::Abs(Now - Before));
		Before = Now;
	}
	TestTrue(TEXT("no sudden change"), Jump < 0.02);
	int32 High = 0, Low = 0;
	for (int32 I = 0; I < L.Settings.TowerVariants; ++I)
	{
		High += StripsWork(9 * L.Settings.TowerVariants + I, L.Settings, L.Scene, L.Look) + StripsWork(7 * L.Settings.TowerVariants + I, L.Settings, L.Scene, L.Look);
		Low += StripsWork(4 * L.Settings.TowerVariants + I, L.Settings, L.Scene, L.Look);
	}
	TestEqual(TEXT("no strips in the Halo or the Glassline"), High, 0);
	TestTrue(TEXT("strips in the Middles"), Low > 0);
	return true;
}

DRESS_TEST(FDressRateTest, "A slow computer dresses the city as quickly as a fast one")
bool FDressRateTest::RunTest(const FString&)
{
	const FLoaded L;
	TestEqual(TEXT("at least a few at 1000 frames a second"), BlocksToDress(0.001, L.Dress), 2);
	const double Fast = BlocksToDress(1.0 / 120, L.Dress) * 120;
	const double Slow = BlocksToDress(1.0 / 25, L.Dress) * 25;
	TestTrue(FString::Printf(TEXT("%.0f and %.0f in a second"), Fast, Slow), Slow > 0.8 * Fast && Slow < 1.5 * Fast);
	TestTrue(TEXT("a long stop is not followed by another"), BlocksToDress(5, L.Dress) <= 30);
	return true;
}

DRESS_TEST(FDressLateTest, "Late adverts and detail are reported by name")
bool FDressLateTest::RunTest(const FString&)
{
	FLateBlocks Late;
	Late.Update(1, {{1, 2, 3}});
	Late.Update(1.5, {});
	const FString Line = Late.Summary(TEXT("adverts"));
	TestTrue(TEXT("what: ") + Line, Line.Contains(TEXT("CabTest late adverts")));
	TestTrue(TEXT("how often and how long: ") + Line, Line.Contains(TEXT("1 times")) && Line.Contains(TEXT("0.500 s")));
	return true;
}

DRESS_TEST(FDressWindowTest, "A window of the wrong size is noticed")
bool FDressWindowTest::RunTest(const FString&)
{
	const FLoaded L;
	FRunOptions O;
	FString Error;
	TestTrue(TEXT("read"), ReadRunOptions(TEXT("-CabTest=busy -windowed -ResX=1920 -ResY=1080"), L.Settings, L.Scene, O, Error));
	TestTrue(TEXT("right"), WindowProblem(1920, 1080, O).IsEmpty());
	const FString Line = WindowProblem(1920, 1048, O);
	TestTrue(TEXT("too small: ") + Line, Line.Contains(TEXT("1920 x 1048")) && Line.Contains(TEXT("1920 x 1080")));
	TestTrue(TEXT("read"), ReadRunOptions(TEXT("-CabTest=busy"), L.Settings, L.Scene, O, Error));
	TestTrue(TEXT("no size asked for"), WindowProblem(1600, 900, O).IsEmpty());
	return true;
}

DRESS_TEST(FDressShotsTest, "More than one picture")
bool FDressShotsTest::RunTest(const FString&)
{
	const FLoaded L;
	FRunOptions O;
	FString Error;
	TestTrue(TEXT("read"), ReadRunOptions(TEXT("-CabTest=busy -ShotAt=5 -ShotEvery=1"), L.Settings, L.Scene, O, Error));
	TestEqual(TEXT("every second"), O.ShotEvery, 1.0);
	TestTrue(TEXT("one by default"), ReadRunOptions(TEXT("-CabTest=busy -ShotAt=5"), L.Settings, L.Scene, O, Error) && O.ShotEvery < 0);
	TestFalse(TEXT("needs a first one"), ReadRunOptions(TEXT("-CabTest=busy -ShotEvery=1"), L.Settings, L.Scene, O, Error));
	TestTrue(TEXT("and says so"), Error.Contains(TEXT("-ShotAt")));
	return true;
}

#undef DRESS_TEST

#endif
