#include "../CityRules.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Containers/Map.h"
#include "Containers/Set.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Expected numbers are worked out by hand from docs 09, 11, 14, 16 and 18, not copied from the code.
namespace CabTestChecks
{
	using namespace CabTest;

	constexpr double Kmh = 1.0 / 3.6;
	constexpr double Frame = 1.0 / 60.0;

	// The city is 5000 m across and 3500 m high in blocks of 250 x 250 x 175 m.
	constexpr int32 FirstColumn = -10;
	constexpr int32 LastColumn = 9;
	constexpr int32 Floors = 20;
	constexpr int32 BlocksInCity = 20 * 20 * 20;

	// Written out here so that the other tests do not depend on reading the file.
	FSettings DocSettings()
	{
		FSettings S;
		S.Seed = 2165;
		S.CityHalfWidth = 2500;
		S.CityHeight = 3500;
		S.BlockSize = FVector(250, 250, 175);
		S.CanyonMin = 60;
		S.CanyonMax = 120;
		S.DropShaftWidth = 160;
		S.TowerVariants = 8;
		S.FullDetail = 400;
		S.SimpleDetail = 1500;
		S.LoadAhead = 4;
		S.BusyMinSpeedKmh = 110;
		S.BusyTopSpeedKmh = 260;
		S.BoostSpeedKmh = 364;
		S.BusyLoop = 60;
		S.TowerClearanceMin = 5;
		S.TowerClearanceMax = 90;
		S.DropStart = 3400;
		S.DropSpeed = 90;
		S.DropAccelerate = 1.5;
		S.DropRecord = 35;
		S.Fov = 75;
		S.FovBoost = 90;
		S.CameraBack = 9;
		S.CameraUp = 2.5;
		S.CameraDropBack = 14;
		S.NearTraffic = 150;
		S.SimpleTraffic = 800;
		S.TrafficMinSpeedKmh = 80;
		S.TrafficMaxSpeedKmh = 140;
		S.DesktopNearCars = 80;
		S.DesktopSimpleCars = 500;
		S.DeckNearCars = 40;
		S.DeckSimpleCars = 200;
		return S;
	}

	struct FSettingKey
	{
		const TCHAR* Name;
		double Value;
		const TCHAR* OutOfRange;
		bool bWhole;
		double (*Get)(const FSettings&);
	};

#define CAB_KEY(Name, Value, Bad, bWhole, Member) { TEXT(Name), Value, TEXT(Bad), bWhole, [](const FSettings& S) { return double(S.Member); } }
	const FSettingKey Keys[] = {
		CAB_KEY("seed", 2165, "3000000000", true, Seed), // More than an int32 can hold
		CAB_KEY("city_half_width_m", 2500, "-1", false, CityHalfWidth),
		CAB_KEY("city_height_m", 3500, "0", false, CityHeight),
		CAB_KEY("block_x_m", 250, "0", false, BlockSize.X),
		CAB_KEY("block_y_m", 250, "0", false, BlockSize.Y),
		CAB_KEY("block_z_m", 175, "-175", false, BlockSize.Z),
		CAB_KEY("canyon_min_m", 60, "-1", false, CanyonMin),
		CAB_KEY("canyon_max_m", 120, "-1", false, CanyonMax),
		CAB_KEY("drop_shaft_width_m", 160, "-1", false, DropShaftWidth),
		CAB_KEY("tower_variants", 8, "0", true, TowerVariants),
		CAB_KEY("full_detail_m", 400, "-1", false, FullDetail),
		CAB_KEY("simple_detail_m", 1500, "-1", false, SimpleDetail),
		CAB_KEY("load_ahead_s", 4, "-1", false, LoadAhead),
		CAB_KEY("busy_min_speed_kmh", 110, "-1", false, BusyMinSpeedKmh),
		CAB_KEY("busy_top_speed_kmh", 260, "-1", false, BusyTopSpeedKmh),
		CAB_KEY("boost_speed_kmh", 364, "-1", false, BoostSpeedKmh),
		CAB_KEY("busy_loop_s", 60, "0", false, BusyLoop),
		CAB_KEY("tower_clearance_min_m", 5, "-1", false, TowerClearanceMin),
		CAB_KEY("tower_clearance_max_m", 90, "-1", false, TowerClearanceMax),
		CAB_KEY("drop_start_m", 3400, "-1", false, DropStart),
		CAB_KEY("drop_speed_mps", 90, "-1", false, DropSpeed),
		CAB_KEY("drop_accelerate_s", 1.5, "-1", false, DropAccelerate),
		CAB_KEY("drop_record_s", 35, "0", false, DropRecord),
		CAB_KEY("fov_deg", 75, "180", false, Fov),
		CAB_KEY("fov_boost_deg", 90, "180", false, FovBoost),
		CAB_KEY("camera_back_m", 9, "-1", false, CameraBack),
		CAB_KEY("camera_up_m", 2.5, "-1", false, CameraUp),
		CAB_KEY("camera_drop_back_m", 14, "-1", false, CameraDropBack),
		CAB_KEY("near_traffic_m", 150, "-1", false, NearTraffic),
		CAB_KEY("simple_traffic_m", 800, "-1", false, SimpleTraffic),
		CAB_KEY("traffic_min_speed_kmh", 80, "-1", false, TrafficMinSpeedKmh),
		CAB_KEY("traffic_max_speed_kmh", 140, "-1", false, TrafficMaxSpeedKmh),
		CAB_KEY("desktop_near_cars", 80, "-1", true, DesktopNearCars),
		CAB_KEY("desktop_simple_cars", 500, "-1", true, DesktopSimpleCars),
		CAB_KEY("deck_near_cars", 40, "-1", true, DeckNearCars),
		CAB_KEY("deck_simple_cars", 200, "-1", true, DeckSimpleCars),
	};
#undef CAB_KEY

	// Settings text with some values replaced. An empty replacement leaves the key out.
	FString SettingsText(const TMap<FString, FString>& Changes = {})
	{
		TArray<FString> Lines;
		for (const FSettingKey& Key : Keys)
		{
			const FString* Change = Changes.Find(Key.Name);
			const FString Value = Change ? *Change : FString::SanitizeFloat(Key.Value, 0);
			if (!Value.IsEmpty())
			{
				Lines.Add(FString::Printf(TEXT("\"%s\": %s"), Key.Name, *Value));
			}
		}
		return TEXT("{") + FString::Join(Lines, TEXT(",\n")) + TEXT("}");
	}

	bool LoadText(const FString& Text, FSettings& Out, FString& Error)
	{
		const FString Path = FPaths::AutomationTransientDir() / TEXT("CabTestSettings.json");
		if (!FFileHelper::SaveStringToFile(Text, *Path))
		{
			Error = TEXT("the test could not write its own file");
			return false;
		}
		const bool bLoaded = LoadSettings(Path, Out, Error);
		IFileManager::Get().Delete(*Path);
		return bLoaded;
	}

	// Counts failures and prints only the first few, because some checks run thousands of times.
	struct FTally
	{
		FAutomationTestBase& Test;
		int32 Checks = 0;
		int32 Failures = 0;

		explicit FTally(FAutomationTestBase& InTest) : Test(InTest) {}

		void Fail(const FString& Message)
		{
			if (++Failures <= 5)
			{
				Test.AddError(Message);
			}
		}

		bool Finish()
		{
			if (Checks == 0)
			{
				Test.AddError(TEXT("Nothing was checked"));
			}
			if (Failures > 5)
			{
				Test.AddError(FString::Printf(TEXT("%d of %d checks failed"), Failures, Checks));
			}
			return Checks > 0 && Failures == 0;
		}
	};

#define CAB_CHECK(Tally, Condition, ...) \
	do { ++(Tally).Checks; if (!(Condition)) { (Tally).Fail(FString::Printf(__VA_ARGS__)); } } while (false)

	FString Text(const FBlock& B) { return FString::Printf(TEXT("(%d, %d, %d)"), B.X, B.Y, B.Z); }

	bool InCity(const FBlock& B)
	{
		return B.X >= FirstColumn && B.X <= LastColumn && B.Y >= FirstColumn && B.Y <= LastColumn && B.Z >= 0 && B.Z < Floors;
	}

	bool InCity(const FVector& P)
	{
		return FMath::Abs(P.X) <= 2500 && FMath::Abs(P.Y) <= 2500 && P.Z >= 0 && P.Z <= 3500;
	}

	FBox BoxOf(const FBlock& B)
	{
		const FVector Low(B.X * 250.0, B.Y * 250.0, B.Z * 175.0);
		return FBox(Low, Low + FVector(250, 250, 175));
	}

	FBox BoxOf(const FTower& T) { return FBox(T.Centre - T.Size / 2, T.Centre + T.Size / 2); }

	double Distance(const FBox& Box, const FVector& P) { return FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(P)); }

	void ForEachBlock(TFunctionRef<void(const FBlock&)> Do)
	{
		for (int32 X = FirstColumn; X <= LastColumn; ++X)
			for (int32 Y = FirstColumn; Y <= LastColumn; ++Y)
				for (int32 Z = 0; Z < Floors; ++Z)
					Do({X, Y, Z});
	}

	// The whole city, asked for once.
	struct FCity
	{
		TMap<FBlock, TArray<FTower>> Blocks;
		int32 Pieces = 0;

		explicit FCity(const FSettings& S)
		{
			ForEachBlock([&](const FBlock& B)
			{
				Pieces += Blocks.Add(B, TowersIn(B, S)).Num();
			});
		}

		// All pieces of one column, lowest first.
		TArray<FBox> Column(int32 X, int32 Y) const
		{
			TArray<FBox> Boxes;
			for (int32 Z = 0; Z < Floors; ++Z)
				for (const FTower& T : Blocks[{X, Y, Z}])
					Boxes.Add(BoxOf(T));
			Boxes.Sort([](const FBox& A, const FBox& B) { return A.Min.Z < B.Min.Z; });
			return Boxes;
		}

		// 0 means inside a tower. Looks one block each way, so it is right up to 175 m.
		double NearestTower(const FVector& P) const
		{
			double Best = 1e9;
			const FBlock At{FMath::FloorToInt32(P.X / 250), FMath::FloorToInt32(P.Y / 250), FMath::FloorToInt32(P.Z / 175)};
			for (int32 X = -1; X <= 1; ++X)
				for (int32 Y = -1; Y <= 1; ++Y)
					for (int32 Z = -1; Z <= 1; ++Z)
						if (const TArray<FTower>* Towers = Blocks.Find({At.X + X, At.Y + Y, At.Z + Z}))
							for (const FTower& T : *Towers)
								Best = FMath::Min(Best, Distance(BoxOf(T), P));
			return Best;
		}
	};

	bool SameTowers(const TArray<FTower>& A, const TArray<FTower>& B)
	{
		if (A.Num() != B.Num())
		{
			return false;
		}
		for (int32 I = 0; I < A.Num(); ++I)
		{
			if (A[I].Centre != B[I].Centre || A[I].Size != B[I].Size || A[I].Variant != B[I].Variant)
			{
				return false;
			}
		}
		return true;
	}

	TMap<FBlock, int32> PlacesInList(const TArray<FWantedBlock>& Wanted)
	{
		TMap<FBlock, int32> Places;
		for (int32 I = 0; I < Wanted.Num(); ++I)
		{
			Places.Add(Wanted[I].Block, I);
		}
		return Places;
	}

	// Position is continuous and Velocity is really how it moves. Checks both sides of each moment.
	void CheckSmooth(FTally& Tally, EMode Mode, int32 Player, double From, double To, const FSettings& S)
	{
		const double Half = Frame / 2;
		for (double Time = From + Half; Time <= To - Half; Time += Frame)
		{
			const FVector Moved = CameraAt(Mode, Time + Half, Player, S).Position - CameraAt(Mode, Time - Half, Player, S).Position;
			const FVector Velocity = CameraAt(Mode, Time, Player, S).Velocity;
			CAB_CHECK(Tally, (Moved / Frame - Velocity).Size() <= 2.0, TEXT("At %.3f s the camera moves at %s m/s but says %s"), Time, *(Moved / Frame).ToString(), *Velocity.ToString());
		}
	}

	// What busy and both split paths have in common.
	void CheckCanyonFlight(FTally& Tally, EMode Mode, int32 Player, double Seconds, const FCity& City, const FSettings& S)
	{
		for (double Time = 0; Time <= Seconds; Time += Frame)
		{
			const FCamera C = CameraAt(Mode, Time, Player, S);
			const double Speed = C.Velocity.Size();
			const double Clear = City.NearestTower(C.Position);
			CAB_CHECK(Tally, InCity(C.Position), TEXT("At %.2f s the camera is outside the city: %s"), Time, *C.Position.ToString());
			CAB_CHECK(Tally, Clear >= 5 && Clear <= 90, TEXT("At %.2f s the nearest tower is %.1f m away, not 5 to 90"), Time, Clear);
			CAB_CHECK(Tally, Speed >= 110 * Kmh - 0.1 && Speed <= 364 * Kmh + 0.1, TEXT("At %.2f s the speed is %.1f m/s, not 30.6 to 101.1"), Time, Speed);
			CAB_CHECK(Tally, FMath::IsNearlyEqual(C.Direction.Size(), 1.0, 1e-3), TEXT("At %.2f s the direction has length %.3f"), Time, C.Direction.Size());
			CAB_CHECK(Tally, C.Direction.Dot(C.Velocity) >= 0.7 * Speed && Speed > 0, TEXT("At %.2f s the camera does not look where it is going"), Time);
			CAB_CHECK(Tally, C.Fov >= 75 - 1e-3 && C.Fov <= 90 + 1e-3, TEXT("At %.2f s the field of view is %.1f"), Time, C.Fov);
		}
	}

	// Follows every car for a while. ViewerAt gives the viewer at each moment.
	void CheckTraffic(FTally& Tally, double From, double Seconds, double MostTripsPerSecond, const FTrafficCounts& Counts, const FCity& City, const FSettings& S, TFunctionRef<FViewer(double)> ViewerAt)
	{
		const int32 Cars = Counts.Near + Counts.Simple;
		TArray<FTrafficCar> Before;
		int32 Trips = 0;
		const int32 Frames = FMath::RoundToInt32(Seconds / Frame);
		for (int32 F = 0; F <= Frames; ++F)
		{
			const double Time = From + F * Frame;
			const FViewer Viewer = ViewerAt(Time);
			TArray<FTrafficCar> Now;
			for (int32 I = 0; I < Cars; ++I)
			{
				const FTrafficCar Car = TrafficAt(I, Time, Viewer, Counts, S);
				const double Away = FVector::Distance(Car.Position, Viewer.Position);
				const double Speed = Car.Velocity.Size();
				const bool bNear = I < Counts.Near;
				CAB_CHECK(Tally, bNear ? Away <= 150.5 : (Away >= 149.5 && Away <= 800.5), TEXT("Car %d (%s) is %.1f m away at %.2f s"), I, bNear ? TEXT("near") : TEXT("simple"), Away, Time);
				CAB_CHECK(Tally, InCity(Car.Position), TEXT("Car %d is outside the city at %s"), I, *Car.Position.ToString());
				// A cab is 2.4 m wide, so its middle stays at least 1.2 m from a wall.
				CAB_CHECK(Tally, City.NearestTower(Car.Position) >= 1.2, TEXT("Car %d is in a tower at %s, %.2f s"), I, *Car.Position.ToString(), Time);
				CAB_CHECK(Tally, Speed >= 80 * Kmh - 0.1 && Speed <= 140 * Kmh + 0.1, TEXT("Car %d flies at %.1f m/s, not 22.2 to 38.9"), I, Speed);
				if (F > 0)
				{
					if (Car.Trip != Before[I].Trip)
					{
						++Trips;
					}
					else
					{
						const FVector Expected = (Before[I].Velocity + Car.Velocity) / 2 * Frame;
						const FVector Moved = Car.Position - Before[I].Position;
						CAB_CHECK(Tally, (Moved - Expected).Size() <= 0.2, TEXT("Car %d jumps %.2f m in one frame at %.2f s, during one trip"), I, Moved.Size(), Time);
					}
				}
				Now.Add(Car);
			}
			Before = MoveTemp(Now);
		}
		CAB_CHECK(Tally, Trips <= MostTripsPerSecond * Seconds * Cars, TEXT("%d new trips in %.0f s for %d cars is too many"), Trips, Seconds, Cars);
	}
}

using namespace CabTestChecks;

#define CAB_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "CabTest.Rules." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

// ---- 1. Settings ----

CAB_TEST(FCabSettingsFile, "Settings.FileHoldsDocValues")
bool FCabSettingsFile::RunTest(const FString&)
{
	FSettings S;
	FString Error = TEXT("left over");
	TestTrue(TEXT("scene.json loads"), LoadSettings(FPaths::ProjectConfigDir() / TEXT("scene.json"), S, Error));
	TestEqual(TEXT("No error"), Error, FString());
	for (const FSettingKey& Key : Keys)
	{
		TestEqual(Key.Name, Key.Get(S), Key.Value);
	}
	return true;
}

CAB_TEST(FCabSettingsOtherValues, "Settings.ValuesComeFromTheFile")
bool FCabSettingsOtherValues::RunTest(const FString&)
{
	FSettings S;
	FString Error;
	TestTrue(TEXT("Loads"), LoadText(SettingsText({{TEXT("seed"), TEXT("-7")}, {TEXT("drop_speed_mps"), TEXT("80.5")}}), S, Error));
	TestEqual(TEXT("A negative seed is allowed"), S.Seed, -7);
	TestEqual(TEXT("drop_speed_mps"), S.DropSpeed, 80.5);
	return true;
}

CAB_TEST(FCabSettingsMissing, "Settings.MissingKeyIsNamed")
bool FCabSettingsMissing::RunTest(const FString&)
{
	for (const FSettingKey& Key : Keys)
	{
		FSettings S;
		FString Error;
		TestFalse(FString::Printf(TEXT("Loads without %s"), Key.Name), LoadText(SettingsText({{Key.Name, TEXT("")}}), S, Error));
		TestTrue(FString::Printf(TEXT("Error names the missing %s. It says '%s'"), Key.Name, *Error), Error.Contains(Key.Name));
	}
	return true;
}

CAB_TEST(FCabSettingsType, "Settings.WrongTypeIsNamed")
bool FCabSettingsType::RunTest(const FString&)
{
	for (const FSettingKey& Key : Keys)
	{
		// The right number in quotes is still the wrong type.
		TArray<FString> Wrong = {FString::Printf(TEXT("\"%s\""), *FString::SanitizeFloat(Key.Value, 0)), TEXT("true"), TEXT("null"), TEXT("[1]")};
		if (Key.bWhole)
		{
			Wrong.Add(TEXT("1.5"));
		}
		for (const FString& Value : Wrong)
		{
			FSettings S;
			FString Error;
			TestFalse(FString::Printf(TEXT("Loads with %s: %s"), Key.Name, *Value), LoadText(SettingsText({{Key.Name, Value}}), S, Error));
			TestTrue(FString::Printf(TEXT("Error names %s for %s. It says '%s'"), Key.Name, *Value, *Error), Error.Contains(Key.Name));
		}
	}
	return true;
}

CAB_TEST(FCabSettingsRange, "Settings.OutOfRangeIsNamed")
bool FCabSettingsRange::RunTest(const FString&)
{
	for (const FSettingKey& Key : Keys)
	{
		FSettings S;
		FString Error;
		TestFalse(FString::Printf(TEXT("Loads with %s: %s"), Key.Name, Key.OutOfRange), LoadText(SettingsText({{Key.Name, Key.OutOfRange}}), S, Error));
		TestTrue(FString::Printf(TEXT("Error names %s. It says '%s'"), Key.Name, *Error), Error.Contains(Key.Name));
	}

	// Each larger value is set below its smaller partner.
	const TCHAR* Pairs[][3] = {
		{TEXT("canyon_min_m"), TEXT("canyon_max_m"), TEXT("59")},
		{TEXT("full_detail_m"), TEXT("simple_detail_m"), TEXT("399")},
		{TEXT("busy_min_speed_kmh"), TEXT("busy_top_speed_kmh"), TEXT("109")},
		{TEXT("tower_clearance_min_m"), TEXT("tower_clearance_max_m"), TEXT("4")},
		{TEXT("fov_deg"), TEXT("fov_boost_deg"), TEXT("74")},
		{TEXT("near_traffic_m"), TEXT("simple_traffic_m"), TEXT("149")},
		{TEXT("traffic_min_speed_kmh"), TEXT("traffic_max_speed_kmh"), TEXT("79")},
	};
	for (const auto& Pair : Pairs)
	{
		FSettings S;
		FString Error;
		TestFalse(FString::Printf(TEXT("Loads with %s below %s"), Pair[1], Pair[0]), LoadText(SettingsText({{Pair[1], Pair[2]}}), S, Error));
		TestTrue(FString::Printf(TEXT("Error names %s or %s. It says '%s'"), Pair[0], Pair[1], *Error), Error.Contains(Pair[0]) || Error.Contains(Pair[1]));
	}
	return true;
}

CAB_TEST(FCabSettingsBadFile, "Settings.BadFileIsExplained")
bool FCabSettingsBadFile::RunTest(const FString&)
{
	FSettings S;
	FString Error;
	TestFalse(TEXT("Loads a file that is not there"), LoadSettings(FPaths::AutomationTransientDir() / TEXT("not_there.json"), S, Error));
	TestTrue(TEXT("The error names the missing file"), Error.Contains(TEXT("not_there.json")));
	Error.Reset();
	TestFalse(TEXT("Loads a file that is not JSON"), LoadText(TEXT("{ \"seed\": "), S, Error));
	TestFalse(TEXT("The error for bad JSON is empty"), Error.IsEmpty());
	return true;
}

// ---- 2. Blocks ----

CAB_TEST(FCabBlockAt, "Blocks.BlockAt")
bool FCabBlockAt::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const struct { FVector Position; FBlock Block; } Cases[] = {
		{{0, 0, 0}, {0, 0, 0}},
		{{249.999, 249.999, 174.999}, {0, 0, 0}},
		{{250, 250, 175}, {1, 1, 1}},
		{{-0.001, -0.001, 0}, {-1, -1, 0}},
		{{-250, -250, 350}, {-1, -1, 2}},
		{{-250.001, -249.999, 349.999}, {-2, -1, 1}},
		{{800, -300, 1500}, {3, -2, 8}},       // 800/250 = 3.2, -300/250 = -1.2, 1500/175 = 8.57
		{{-2500, 2499.999, 3499.999}, {-10, 9, 19}},
		{{2500, 0, -0.001}, {10, 0, -1}},      // Just outside the city
	};
	for (const auto& Case : Cases)
	{
		const FBlock B = BlockAt(Case.Position, S);
		TestTrue(FString::Printf(TEXT("%s is in block %s, not %s"), *Case.Position.ToString(), *CabTestChecks::Text(Case.Block), *CabTestChecks::Text(B)), B == Case.Block);
	}

	FTally Tally(*this);
	ForEachBlock([&](const FBlock& B)
	{
		const FBox Box = BoxOf(B);
		CAB_CHECK(Tally, BlockAt(Box.Min, S) == B, TEXT("The lowest corner of %s is not in it"), *CabTestChecks::Text(B));
		CAB_CHECK(Tally, BlockAt(Box.Max - FVector(0.001), S) == B, TEXT("The highest corner of %s is not in it"), *CabTestChecks::Text(B));
	});
	return Tally.Finish();
}

CAB_TEST(FCabBlockName, "Blocks.BlockName")
bool FCabBlockName::RunTest(const FString&)
{
	TestEqual(TEXT("The name in the technical plan"), BlockName({3, -2, 8}), FString(TEXT("B_+03_-02_08")));
	TestEqual(TEXT("The centre"), BlockName({0, 0, 0}), FString(TEXT("B_+00_+00_00")));
	TestEqual(TEXT("Two digits"), BlockName({-10, 9, 19}), FString(TEXT("B_-10_+09_19")));
	TSet<FString> Names;
	ForEachBlock([&](const FBlock& B) { Names.Add(BlockName(B)); });
	TestEqual(TEXT("Every block has its own name"), Names.Num(), BlocksInCity);
	return true;
}

// ---- 3. Layout ----

CAB_TEST(FCabTowersContinue, "Layout.TowersContinueWithoutGapsOrOverlaps")
bool FCabTowersContinue::RunTest(const FString&)
{
	const FCity City(DocSettings());
	FTally Tally(*this);
	for (int32 X = FirstColumn; X <= LastColumn; ++X)
	{
		for (int32 Y = FirstColumn; Y <= LastColumn; ++Y)
		{
			const TArray<FBox> Boxes = City.Column(X, Y);
			CAB_CHECK(Tally, Boxes.Num() > 0, TEXT("Column %d, %d has no tower"), X, Y);
			if (Boxes.IsEmpty())
			{
				continue;
			}
			CAB_CHECK(Tally, FMath::IsNearlyZero(Boxes[0].Min.Z, 0.001), TEXT("The tower in %d, %d starts at %.2f m"), X, Y, Boxes[0].Min.Z);
			CAB_CHECK(Tally, FMath::IsNearlyEqual(Boxes.Last().Max.Z, 3500.0, 0.001), TEXT("The tower in %d, %d ends at %.2f m"), X, Y, Boxes.Last().Max.Z);
			for (int32 I = 1; I < Boxes.Num(); ++I)
			{
				CAB_CHECK(Tally, FMath::IsNearlyEqual(Boxes[I].Min.Z, Boxes[I - 1].Max.Z, 0.001), TEXT("In %d, %d a piece ends at %.2f m and the next starts at %.2f m"), X, Y, Boxes[I - 1].Max.Z, Boxes[I].Min.Z);
				// The upper piece stands on the lower one.
				CAB_CHECK(Tally, Boxes[I - 1].IsInsideOrOnXY(Boxes[I].GetCenter()), TEXT("In %d, %d the piece at %.2f m hangs in the air"), X, Y, Boxes[I].Min.Z);
			}
		}
	}
	return Tally.Finish();
}

CAB_TEST(FCabTowersInOwnColumn, "Layout.TowersStayInTheirOwnColumn")
bool FCabTowersInOwnColumn::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	FTally Tally(*this);
	for (const auto& [Block, Towers] : City.Blocks)
	{
		// Half of the narrowest canyon, 30 m, is on each side of a column's edge.
		const FBox Allowed = BoxOf(Block).ExpandBy(FVector(-30 + 0.001, -30 + 0.001, 0.001));
		CAB_CHECK(Tally, Towers.Num() > 0, TEXT("Block %s is empty"), *CabTestChecks::Text(Block));
		for (const FTower& T : Towers)
		{
			CAB_CHECK(Tally, T.Size.GetMin() > 0, TEXT("A piece in %s has size %s"), *CabTestChecks::Text(Block), *T.Size.ToString());
			CAB_CHECK(Tally, Allowed.IsInsideOrOn(BoxOf(T).Min) && Allowed.IsInsideOrOn(BoxOf(T).Max), TEXT("A piece leaves its place in %s: %s"), *CabTestChecks::Text(Block), *BoxOf(T).ToString());
		}
	}
	for (const FBlock& Outside : {FBlock{10, 0, 0}, FBlock{-11, 0, 0}, FBlock{0, 10, 0}, FBlock{0, -11, 0}, FBlock{0, 0, 20}, FBlock{0, 0, -1}})
	{
		CAB_CHECK(Tally, TowersIn(Outside, S).IsEmpty(), TEXT("There is a tower outside the city, in %s"), *CabTestChecks::Text(Outside));
	}
	return Tally.Finish();
}

CAB_TEST(FCabCanyons, "Layout.CanyonsAre60To120mWide")
bool FCabCanyons::RunTest(const FString&)
{
	const FCity City(DocSettings());
	FTally Tally(*this);
	double Narrowest = 1e9;
	double Widest = 0;
	for (int32 X = FirstColumn; X <= LastColumn; ++X)
	{
		for (int32 Y = FirstColumn; Y <= LastColumn; ++Y)
		{
			for (int32 Axis = 0; Axis < 2; ++Axis)
			{
				const int32 NextX = X + (Axis == 0);
				const int32 NextY = Y + (Axis == 1);
				if (NextX > LastColumn || NextY > LastColumn)
				{
					continue;
				}
				int32 Facing = 0;
				const TArray<FBox> Next = City.Column(NextX, NextY);
				for (const FBox& A : City.Column(X, Y))
				{
					for (const FBox& B : Next)
					{
						// Only pieces that share some height face each other.
						if (FMath::Min(A.Max.Z, B.Max.Z) - FMath::Max(A.Min.Z, B.Min.Z) < 0.01)
						{
							continue;
						}
						++Facing;
						const double Width = B.Min[Axis] - A.Max[Axis];
						Narrowest = FMath::Min(Narrowest, Width);
						Widest = FMath::Max(Widest, Width);
						CAB_CHECK(Tally, Width >= 60 - 0.001 && Width <= 120 + 0.001, TEXT("The canyon between %d, %d and %d, %d is %.2f m wide at %.0f m"), X, Y, NextX, NextY, Width, FMath::Max(A.Min.Z, B.Min.Z));
					}
				}
				CAB_CHECK(Tally, Facing > 0, TEXT("No towers face each other across %d, %d and %d, %d"), X, Y, NextX, NextY);
			}
		}
	}
	CAB_CHECK(Tally, Widest - Narrowest > 10, TEXT("Canyon widths hardly vary: %.1f to %.1f m"), Narrowest, Widest);
	return Tally.Finish();
}

CAB_TEST(FCabDropEmpty, "Layout.TheDropIsEmpty")
bool FCabDropEmpty::RunTest(const FString&)
{
	const FCity City(DocSettings());
	FTally Tally(*this);
	for (double Z = 0.5; Z < 3500; Z += 1)
	{
		// The shaft is 160 m across. Its towers are close, so the drop really goes past something.
		// With canyons of at most 120 m the corners are at most 60 * sqrt(2) = 84.9 m away.
		const double Clear = City.NearestTower({0, 0, Z});
		CAB_CHECK(Tally, Clear >= 80 && Clear <= 90, TEXT("At %.1f m the nearest tower is %.1f m from the middle of the Drop, not 80 to 90"), Z, Clear);
	}
	return Tally.Finish();
}

CAB_TEST(FCabLayoutOrder, "Layout.SameWhateverTheOrder")
bool FCabLayoutOrder::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	FSettings Other = S;
	Other.Seed = 1;
	const FCity City(S);
	TArray<FBlock> Order;
	City.Blocks.GetKeys(Order);
	FRandomStream Random(99);
	for (int32 I = Order.Num() - 1; I > 0; --I)
	{
		Order.Swap(I, Random.RandRange(0, I));
	}
	FTally Tally(*this);
	for (const FBlock& B : Order)
	{
		TowersIn(B, Other); // A different city in between must not matter.
		const TArray<FTower> Again = TowersIn(B, S);
		CAB_CHECK(Tally, Again.Num() > 0 && SameTowers(Again, City.Blocks[B]), TEXT("Block %s is empty or changed when asked again"), *CabTestChecks::Text(B));
	}
	return Tally.Finish();
}

CAB_TEST(FCabLayoutSeed, "Layout.SeedAndVariants")
bool FCabLayoutSeed::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	FSettings Other = S;
	Other.Seed = 2166;
	const FCity City(S);
	const FCity OtherCity(Other);
	int32 Different = 0;
	TSet<int32> Variants;
	for (const auto& [Block, Towers] : City.Blocks)
	{
		Different += !SameTowers(Towers, OtherCity.Blocks[Block]);
		for (const FTower& T : Towers)
		{
			Variants.Add(T.Variant);
			if (T.Variant < 0 || T.Variant >= 8)
			{
				AddError(FString::Printf(TEXT("Variant %d does not exist"), T.Variant));
				return false;
			}
		}
	}
	TestTrue(FString::Printf(TEXT("Another seed changes most blocks. It changed %d of 8000"), Different), Different > BlocksInCity / 2);
	TestEqual(TEXT("All 8 variants are used"), Variants.Num(), 8);
	return true;
}

// ---- 4. Loading ----

CAB_TEST(FCabDetail, "Loading.DetailByDistanceInAllDirections")
bool FCabDetail::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FVector Middle(125, 125, 87.5); // The middle of block 0, 0, 0
	const TArray<FWantedBlock> Wanted = WantedBlocks({{Middle, FVector::ZeroVector}}, S);
	const TMap<FBlock, int32> Places = PlacesInList(Wanted);
	const struct { FBlock Block; EDetail Detail; } Cases[] = {
		{{0, 0, 0}, EDetail::Full},
		{{2, 0, 0}, EDetail::Full},     // 500 - 125 = 375 m
		{{3, 0, 0}, EDetail::Simple},   // 750 - 125 = 625
		{{-2, 0, 0}, EDetail::Full},    // 125 + 250 = 375
		{{0, -3, 0}, EDetail::Simple},  // 125 + 500 = 625
		{{6, 0, 0}, EDetail::Simple},   // 1500 - 125 = 1375
		{{7, 0, 0}, EDetail::Outline},  // 1750 - 125 = 1625
		{{2, 2, 0}, EDetail::Simple},   // 375 * sqrt(2) = 530
		{{0, 0, 2}, EDetail::Full},     // 350 - 87.5 = 262.5
		{{0, 0, 3}, EDetail::Simple},   // 525 - 87.5 = 437.5
		{{2, 0, 2}, EDetail::Simple},   // sqrt(375^2 + 262.5^2) = 457.8
		{{0, 0, 9}, EDetail::Simple},   // 1575 - 87.5 = 1487.5
		{{0, 0, 10}, EDetail::Outline}, // 1750 - 87.5 = 1662.5
	};
	for (const auto& Case : Cases)
	{
		const int32* Place = Places.Find(Case.Block);
		TestTrue(FString::Printf(TEXT("Block %s is wanted at detail %d"), *CabTestChecks::Text(Case.Block), int32(Case.Detail)), Place && Wanted[*Place].Detail == Case.Detail);
	}

	// Exactly 400 m, 500 - 100, is still full detail.
	const TArray<FWantedBlock> Edge = WantedBlocks({{FVector(100, 125, 87.5), FVector::ZeroVector}}, S);
	const int32* Place = PlacesInList(Edge).Find({2, 0, 0});
	TestTrue(TEXT("A block exactly 400 m away has full detail"), Place && Edge[*Place].Detail == EDetail::Full);

	FTally Tally(*this);
	CAB_CHECK(Tally, Wanted.Num() == BlocksInCity, TEXT("%d blocks are wanted, not all 8000"), Wanted.Num());
	for (const FWantedBlock& W : Wanted)
	{
		const double Away = Distance(BoxOf(W.Block), Middle);
		const EDetail Right = Away <= 400 ? EDetail::Full : Away <= 1500 ? EDetail::Simple : EDetail::Outline;
		CAB_CHECK(Tally, W.Detail == Right, TEXT("Block %s, %.1f m away, has detail %d"), *CabTestChecks::Text(W.Block), Away, int32(W.Detail));
	}
	return Tally.Finish();
}

CAB_TEST(FCabUrgent, "Loading.MostUrgentFirst")
bool FCabUrgent::RunTest(const FString&)
{
	const FViewer A{{125, 125, 1837.5}, FVector::ZeroVector};
	const FViewer B{{-1500, 700, 600}, FVector::ZeroVector};
	FTally Tally(*this);
	for (const TArray<FViewer>& Viewers : {TArray<FViewer>{A}, TArray<FViewer>{A, B}})
	{
		const TArray<FWantedBlock> Wanted = WantedBlocks(Viewers, DocSettings());
		CAB_CHECK(Tally, Wanted.Num() == BlocksInCity, TEXT("%d blocks are wanted, not all 8000"), Wanted.Num());
		double Before = 0;
		for (int32 I = 0; I < Wanted.Num(); ++I)
		{
			double Away = 1e9;
			for (const FViewer& V : Viewers)
			{
				Away = FMath::Min(Away, Distance(BoxOf(Wanted[I].Block), V.Position));
			}
			if (I > 0)
			{
				CAB_CHECK(Tally, Wanted[I].Detail >= Wanted[I - 1].Detail, TEXT("Place %d has better detail than the one before it"), I);
				CAB_CHECK(Tally, Away >= Before - 0.001, TEXT("Place %d is %.1f m away, after one at %.1f m"), I, Away, Before);
			}
			Before = Away;
		}
	}
	return Tally.Finish();
}

CAB_TEST(FCabFallingAhead, "Loading.FallingLoadsFourSecondsAhead")
bool FCabFallingAhead::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	// In the middle of block 0, 0, 10. After 4 s at 90 m/s it is 360 m lower, at 1477.5 m.
	const FViewer Falling{{125, 125, 1837.5}, {0, 0, -90}};
	const TArray<FWantedBlock> Wanted = WantedBlocks({Falling}, S);
	const TMap<FBlock, int32> Places = PlacesInList(Wanted);
	const struct { int32 Z; bool bFull; } Cases[] = {
		{6, true},   // Its top is at 1225 m, 252.5 m below the end of the path
		{5, false},  // Its top is at 1050 m, 427.5 m below the end
		{12, true},  // Its bottom is at 2100 m, 262.5 m above the viewer
		{13, false}, // Its bottom is at 2275 m, 437.5 m above the viewer
	};
	for (const auto& Case : Cases)
	{
		const int32* Place = Places.Find({0, 0, Case.Z});
		TestTrue(FString::Printf(TEXT("Block 0, 0, %d is %s at full detail"), Case.Z, Case.bFull ? TEXT("wanted") : TEXT("not wanted")), Place && (Wanted[*Place].Detail == EDetail::Full) == Case.bFull);
	}

	// Falling at a slant, near the edge of the city, and slowly.
	FTally Tally(*this);
	for (const FViewer& V : {Falling, FViewer{{10, -20, 3300}, {50, -30, -90}}, FViewer{{-2300, 2300, 500}, {-20, 20, -40}}, FViewer{{0, 0, 2000}, {0, 0, -4}}})
	{
		const TArray<FWantedBlock> List = WantedBlocks({V}, S);
		CAB_CHECK(Tally, List.Num() == BlocksInCity, TEXT("%d blocks are wanted, not all 8000"), List.Num());
		for (const FWantedBlock& W : List)
		{
			double Away = 1e9;
			for (int32 Step = 0; Step <= 40; ++Step)
			{
				Away = FMath::Min(Away, Distance(BoxOf(W.Block), V.Position + V.Velocity * (Step * 0.1)));
			}
			CAB_CHECK(Tally, Away > 400 || W.Detail == EDetail::Full, TEXT("Block %s comes within %.1f m of the fall but has detail %d"), *CabTestChecks::Text(W.Block), Away, int32(W.Detail));
		}
	}
	return Tally.Finish();
}

CAB_TEST(FCabBelowFirst, "Loading.FallingLoadsBelowFirst")
bool FCabBelowFirst::RunTest(const FString&)
{
	// From the middle of block 10, blocks 10 - N and 10 + N are equally far away.
	const TMap<FBlock, int32> Places = PlacesInList(WantedBlocks({{{125, 125, 1837.5}, {0, 0, -90}}}, DocSettings()));
	FTally Tally(*this);
	for (int32 X = FirstColumn; X <= LastColumn; ++X)
	{
		for (int32 Y = FirstColumn; Y <= LastColumn; ++Y)
		{
			for (int32 N = 1; N <= 9; ++N)
			{
				const int32* Below = Places.Find({X, Y, 10 - N});
				const int32* Above = Places.Find({X, Y, 10 + N});
				CAB_CHECK(Tally, Below && Above && *Below < *Above, TEXT("In column %d, %d the block %d below does not come before the one %d above"), X, Y, N, N);
			}
		}
	}
	return Tally.Finish();
}

CAB_TEST(FCabWholeDrop, "Loading.TheWholeDropIsLoadedAhead")
bool FCabWholeDrop::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	FTally Tally(*this);
	// From full speed to 4 s before the end of the recording.
	for (double Time = 1.5; Time <= 31; Time += 0.5)
	{
		const FCamera Now = CameraAt(EMode::Drop, Time, 0, S);
		const FVector Later = CameraAt(EMode::Drop, Time + 4, 0, S).Position;
		CAB_CHECK(Tally, Now.Position.Z - Later.Z > 350, TEXT("The camera falls only %.1f m in 4 s"), Now.Position.Z - Later.Z);
		const TArray<FWantedBlock> Wanted = WantedBlocks({{Now.Position, Now.Velocity}}, S);
		CAB_CHECK(Tally, Wanted.Num() == BlocksInCity, TEXT("%d blocks are wanted, not all 8000"), Wanted.Num());
		for (const FWantedBlock& W : Wanted)
		{
			// The 0.1 m allows for rounding along the path.
			CAB_CHECK(Tally, Distance(BoxOf(W.Block), Later) > 399.9 || W.Detail == EDetail::Full, TEXT("At %.1f s block %s is not wanted at full detail, but is close 4 s later"), Time, *CabTestChecks::Text(W.Block));
		}
	}
	return Tally.Finish();
}

CAB_TEST(FCabTwoViewers, "Loading.TwoViewersGiveTheUnion")
bool FCabTwoViewers::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FViewer A{{125, 125, 1837.5}, {0, 0, -90}};
	const FViewer B{{-1500, 700, 600}, {40, 0, 0}};
	FTally Tally(*this);
	TMap<FBlock, EDetail> Best;
	for (const FViewer& V : {A, B})
	{
		for (const FWantedBlock& W : WantedBlocks({V}, S))
		{
			EDetail& Detail = Best.FindOrAdd(W.Block, W.Detail);
			Detail = FMath::Min(Detail, W.Detail);
		}
	}
	const TArray<FWantedBlock> Both = WantedBlocks({A, B}, S);
	CAB_CHECK(Tally, Both.Num() == BlocksInCity, TEXT("%d blocks are wanted, not all 8000"), Both.Num());
	CAB_CHECK(Tally, PlacesInList(Both).Num() == Both.Num(), TEXT("A block is in the list twice"));
	for (const FWantedBlock& W : Both)
	{
		CAB_CHECK(Tally, Best.Contains(W.Block) && Best[W.Block] == W.Detail, TEXT("Block %s has detail %d, not the better of the two"), *CabTestChecks::Text(W.Block), int32(W.Detail));
	}
	// Each viewer's own block: -1500/250 = -6, 700/250 = 2.8, 600/175 = 3.4.
	const TMap<FBlock, int32> Places = PlacesInList(Both);
	for (const FBlock& Own : {FBlock{0, 0, 10}, FBlock{-6, 2, 3}})
	{
		const int32* Place = Places.Find(Own);
		CAB_CHECK(Tally, Place && Both[*Place].Detail == EDetail::Full, TEXT("A viewer's own block %s is not at full detail"), *CabTestChecks::Text(Own));
	}
	return Tally.Finish();
}

CAB_TEST(FCabOnlyCity, "Loading.OnlyBlocksInTheCity")
bool FCabOnlyCity::RunTest(const FString&)
{
	FTally Tally(*this);
	for (const FViewer& V : {FViewer{{2490, -2490, 100}, {0, 0, -90}}, FViewer{{-2490, 2490, 3490}, {-70, 70, 0}}, FViewer{{2700, 0, 3600}, {0, 0, -90}}})
	{
		const TArray<FWantedBlock> Wanted = WantedBlocks({V}, DocSettings());
		CAB_CHECK(Tally, Wanted.Num() == BlocksInCity, TEXT("%d blocks are wanted, not all 8000"), Wanted.Num());
		CAB_CHECK(Tally, PlacesInList(Wanted).Num() == Wanted.Num(), TEXT("A block is in the list twice"));
		for (const FWantedBlock& W : Wanted)
		{
			CAB_CHECK(Tally, InCity(W.Block), TEXT("Block %s is outside the city"), *CabTestChecks::Text(W.Block));
		}
	}
	return Tally.Finish();
}

// ---- 5. Camera paths ----

CAB_TEST(FCabBusy, "Camera.BusyFliesThroughCanyons")
bool FCabBusy::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	FTally Tally(*this);
	CheckCanyonFlight(Tally, EMode::Busy, 0, 60, City, S);
	CheckSmooth(Tally, EMode::Busy, 0, 0, 125, S); // Past the point where the loop starts again, twice

	double Slowest = 1e9, Fastest = 0, Narrowest = 1e9, Widest = 0, Travelled = 0;
	for (double Time = 0; Time < 60; Time += Frame)
	{
		const FCamera C = CameraAt(EMode::Busy, Time, 0, S);
		const double Speed = C.Velocity.Size();
		Slowest = FMath::Min(Slowest, Speed);
		Fastest = FMath::Max(Fastest, Speed);
		Narrowest = FMath::Min(Narrowest, C.Fov);
		Widest = FMath::Max(Widest, C.Fov);
		Travelled += Speed * Frame;
		// Only a boost goes above the normal top speed, 260 km/h, and a boost widens the view.
		CAB_CHECK(Tally, Speed <= 260 * Kmh + 0.1 || C.Fov > 75, TEXT("At %.2f s it boosts with the normal view"), Time);
	}
	CAB_CHECK(Tally, Slowest <= 260 * Kmh, TEXT("It never flies at normal speed"));
	CAB_CHECK(Tally, Fastest > 260 * Kmh, TEXT("It never boosts. The fastest is %.1f m/s"), Fastest);
	CAB_CHECK(Tally, FMath::IsNearlyEqual(Narrowest, 75, 0.01) && FMath::IsNearlyEqual(Widest, 90, 0.01), TEXT("The field of view goes from %.1f to %.1f, not 75 to 90"), Narrowest, Widest);
	CAB_CHECK(Tally, Travelled > 110 * Kmh * 60 - 1, TEXT("It travels only %.0f m in a minute"), Travelled);
	return Tally.Finish();
}

CAB_TEST(FCabBusyLoop, "Camera.BusyLoops")
bool FCabBusyLoop::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	FTally Tally(*this);
	double Furthest = 0;
	for (double Time = 0; Time < 60; Time += 0.25)
	{
		const FVector First = CameraAt(EMode::Busy, Time, 0, S).Position;
		const FVector Next = CameraAt(EMode::Busy, Time + 60, 0, S).Position;
		CAB_CHECK(Tally, FVector::Distance(First, Next) < 0.01, TEXT("At %.2f s the second loop is %.2f m from the first"), Time, FVector::Distance(First, Next));
		Furthest = FMath::Max(Furthest, FVector::Distance(First, CameraAt(EMode::Busy, 0, 0, S).Position));
	}
	CAB_CHECK(Tally, Furthest > 250, TEXT("The loop goes only %.0f m from its start, less than one block"), Furthest);
	return Tally.Finish();
}

CAB_TEST(FCabDropFall, "Camera.DropFallsAtTheDocSpeed")
bool FCabDropFall::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCamera Start = CameraAt(EMode::Drop, 0, 0, S);
	TestEqual(TEXT("It starts at 3400 m"), Start.Position.Z, 3400.0, 0.001);
	TestEqual(TEXT("It starts at rest"), Start.Velocity.Size(), 0.0, 0.001);
	TestEqual(TEXT("It falls at 90 m/s after 1.5 s"), CameraAt(EMode::Drop, 1.5, 0, S).Velocity.Z, -90.0, 0.001);
	const double Early = CameraAt(EMode::Drop, 0.75, 0, S).Velocity.Z;
	TestTrue(FString::Printf(TEXT("It is still speeding up at 0.75 s, at %.1f m/s"), Early), Early < 0 && Early > -90);
	const double Fallen = CameraAt(EMode::Drop, 1.5, 0, S).Position.Z - CameraAt(EMode::Drop, 11.5, 0, S).Position.Z;
	TestEqual(TEXT("It falls 900 m in the next 10 s"), Fallen, 900.0, 0.001);

	FTally Tally(*this);
	double Before = 0;
	for (double Time = 0; Time <= 35; Time += Frame)
	{
		const FVector V = CameraAt(EMode::Drop, Time, 0, S).Velocity;
		CAB_CHECK(Tally, -V.Z >= Before - 0.001 && -V.Z <= 90.001, TEXT("At %.2f s it falls at %.1f m/s after %.1f"), Time, -V.Z, Before);
		CAB_CHECK(Tally, Time < 1.5 || FMath::IsNearlyEqual(V.Z, -90, 0.001), TEXT("At %.2f s it falls at %.1f m/s, not 90"), Time, -V.Z);
		CAB_CHECK(Tally, V.Size2D() < 0.001, TEXT("At %.2f s it drifts sideways at %.2f m/s"), Time, V.Size2D());
		Before = -V.Z;
	}
	return Tally.Finish();
}

CAB_TEST(FCabDropPath, "Camera.DropStaysInTheShaft")
bool FCabDropPath::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	const FVector Start = CameraAt(EMode::Drop, 0, 0, S).Position;
	FTally Tally(*this);
	CheckSmooth(Tally, EMode::Drop, 0, 0, 35, S);
	for (double Time = 0; Time <= 35; Time += Frame)
	{
		const FCamera C = CameraAt(EMode::Drop, Time, 0, S);
		const double Clear = City.NearestTower(C.Position);
		CAB_CHECK(Tally, InCity(C.Position) && C.Position.Z > 0, TEXT("At %.2f s it is outside the city: %s"), Time, *C.Position.ToString());
		CAB_CHECK(Tally, C.Position.Size2D() < 80, TEXT("At %.2f s it is %.1f m from the middle of the Drop"), Time, C.Position.Size2D());
		CAB_CHECK(Tally, FVector::Dist2D(C.Position, Start) < 0.001, TEXT("At %.2f s it is not straight below the start"), Time);
		CAB_CHECK(Tally, Clear >= 5 && Clear <= 90, TEXT("At %.2f s the nearest tower is %.1f m away, not 5 to 90"), Time, Clear);
		CAB_CHECK(Tally, FMath::IsNearlyEqual(C.Direction.Size(), 1.0, 1e-3) && C.Direction.Z <= -0.7, TEXT("At %.2f s it does not look down: %s"), Time, *C.Direction.ToString());
		CAB_CHECK(Tally, C.Fov >= 75 - 1e-3 && C.Fov <= 90 + 1e-3, TEXT("At %.2f s the field of view is %.1f"), Time, C.Fov);
	}
	return Tally.Finish();
}

CAB_TEST(FCabSplit, "Camera.SplitPlayersFlyApart")
bool FCabSplit::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	FTally Tally(*this);
	for (int32 Player = 0; Player < 2; ++Player)
	{
		CheckCanyonFlight(Tally, EMode::Split, Player, 120, City, S);
		CheckSmooth(Tally, EMode::Split, Player, 0, 120, S);
	}
	for (double Time = 0; Time <= 120; Time += Frame)
	{
		// Further apart than full detail reaches, so each needs different blocks.
		const double Apart = FVector::Distance(CameraAt(EMode::Split, Time, 0, S).Position, CameraAt(EMode::Split, Time, 1, S).Position);
		CAB_CHECK(Tally, Apart > 400, TEXT("At %.2f s the players are only %.1f m apart"), Time, Apart);
	}
	return Tally.Finish();
}

// ---- 6. Traffic ----

CAB_TEST(FCabTrafficCounts, "Traffic.CountsAreSplitBetweenViewers")
bool FCabTrafficCounts::RunTest(const FString&)
{
	const struct { EMachine Machine; int32 Viewers; int32 Near; int32 Simple; } Cases[] = {
		{EMachine::Desktop, 1, 80, 500},
		{EMachine::Desktop, 2, 40, 250},
		{EMachine::SteamDeck, 1, 40, 200},
		{EMachine::SteamDeck, 2, 20, 100},
	};
	for (const auto& Case : Cases)
	{
		const FTrafficCounts Counts = TrafficCounts(Case.Machine, Case.Viewers, DocSettings());
		TestEqual(TEXT("Near cars"), Counts.Near, Case.Near);
		TestEqual(TEXT("Simple cars"), Counts.Simple, Case.Simple);
	}
	return true;
}

CAB_TEST(FCabTrafficStill, "Traffic.AroundAStillViewer")
bool FCabTrafficStill::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	FTally Tally(*this);
	// In the Drop, in the middle of a canyon, near its wall, and where two canyons cross.
	for (const FVector& Position : {FVector(0, 0, 2000), FVector(250, 125, 1500), FVector(270, 125, 1500), FVector(-500, 750, 900)})
	{
		// A near car crosses at most 300 m, so it does start again, but not more often than every 2 s.
		CheckTraffic(Tally, 5, 10, 0.5, {80, 500}, City, S, [&](double) { return FViewer{Position, FVector::ZeroVector}; });
	}
	return Tally.Finish();
}

CAB_TEST(FCabTrafficDrop, "Traffic.AroundTheDrop")
bool FCabTrafficDrop::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	FTally Tally(*this);
	CheckTraffic(Tally, 0, 35, 1.5, {80, 500}, City, S, [&](double Time)
	{
		const FCamera C = CameraAt(EMode::Drop, Time, 0, S);
		return FViewer{C.Position, C.Velocity};
	});
	return Tally.Finish();
}

CAB_TEST(FCabTrafficBusy, "Traffic.AroundTheBusyAndSplitPaths")
bool FCabTrafficBusy::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	const FCity City(S);
	FTally Tally(*this);
	CheckTraffic(Tally, 0, 60, 1.5, {80, 500}, City, S, [&](double Time)
	{
		const FCamera C = CameraAt(EMode::Busy, Time, 0, S);
		return FViewer{C.Position, C.Velocity};
	});
	for (int32 Player = 0; Player < 2; ++Player)
	{
		CheckTraffic(Tally, 0, 60, 1.5, {40, 250}, City, S, [&](double Time)
		{
			const FCamera C = CameraAt(EMode::Split, Time, Player, S);
			return FViewer{C.Position, C.Velocity};
		});
	}
	return Tally.Finish();
}

CAB_TEST(FCabTrafficSeed, "Traffic.SpreadOutAndRepeatable")
bool FCabTrafficSeed::RunTest(const FString&)
{
	const FSettings S = DocSettings();
	FSettings Other = S;
	Other.Seed = 2166;
	const FViewer Viewer{{0, 0, 2000}, FVector::ZeroVector};
	const FTrafficCounts Counts{80, 500};
	TArray<FTrafficCar> Cars;
	for (int32 I = 0; I < 580; ++I)
	{
		Cars.Add(TrafficAt(I, 20, Viewer, Counts, S));
	}
	int32 Alone = 0, Different = 0, Same = 0;
	for (int32 I = 579; I >= 0; --I) // Backwards, so the order of asking would show
	{
		Different += FVector::Distance(TrafficAt(I, 20, Viewer, Counts, Other).Position, Cars[I].Position) > 1;
		Same += TrafficAt(I, 20, Viewer, Counts, S).Position == Cars[I].Position;
		bool bAlone = true;
		for (int32 J = 0; J < 580; ++J)
		{
			bAlone &= I == J || FVector::Distance(Cars[I].Position, Cars[J].Position) > 1;
		}
		Alone += bAlone;
	}
	TestEqual(TEXT("The same question gives the same answer"), Same, 580);
	TestTrue(FString::Printf(TEXT("Cars have their own places: %d of 580"), Alone), Alone >= 522);
	TestTrue(FString::Printf(TEXT("Another seed moves the cars: %d of 580"), Different), Different >= 522);
	return true;
}

#undef CAB_TEST
#undef CAB_CHECK

#endif
