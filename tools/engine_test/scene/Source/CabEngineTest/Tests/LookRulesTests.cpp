#include "../LookRules.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Containers/Map.h"
#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Expected numbers are worked out by hand from docs 03, 11, 13, 14 and 18, not copied from the code.
// A floor is 3.5 m, so the Sump ends at 420 m, the Shade at 1225, the Middles at 2100 and the
// Glassline at 2975. The city is 5000 m across and 3500 m high in blocks of 250 x 250 x 175 m.
namespace CabLookChecks
{
	using namespace CabTest;

	constexpr double Frame = 1.0 / 60.0;
	constexpr double SumpTop = 420;
	constexpr double ShadeTop = 1225;
	constexpr double MiddlesTop = 2100;
	constexpr double GlasslineTop = 2975;
	constexpr double CityTop = 3500;
	constexpr double Hidden = 0.02; // Less than this of something cannot be made out
	constexpr double Clearance = 5; // Between a camera or cab and anything solid, as for towers
	const FVector CabSize(5.2, 2.4, 1.9); // Length, width, height

	FString SettingsPath() { return FPaths::ProjectConfigDir() / TEXT("scene.json"); }

	struct FLookKey
	{
		const TCHAR* Name;
		double Value;
		double Bad;
		double (*Get)(const FLookSettings&);
		void (*Set)(FLookSettings&, double);
	};

#define LOOK_KEY(Name, Value, Bad, Member) \
	{ TEXT(Name), Value, Bad, [](const FLookSettings& L) { return double(L.Member); }, [](FLookSettings& L, double V) { L.Member = decltype(L.Member)(V); } }
	const FLookKey Keys[] = {
		LOOK_KEY("floor_height_m", 3.5, 0, FloorHeight),
		LOOK_KEY("sump_top_floor", 120, -1, SumpTopFloor),
		LOOK_KEY("shade_top_floor", 350, -1, ShadeTopFloor),
		LOOK_KEY("middles_top_floor", 600, -1, MiddlesTopFloor),
		LOOK_KEY("glassline_top_floor", 850, -1, GlasslineTopFloor),
		LOOK_KEY("middles_bottom_view_m", 600, 0, MiddlesView),
		LOOK_KEY("shade_bottom_view_m", 200, 0, ShadeView),
		LOOK_KEY("sump_view_m", 75, 0, SumpView),
		LOOK_KEY("swirl_start_kmh", 40, -1, SwirlStartKmh),
		LOOK_KEY("swirl_full_kmh", 150, -1, SwirlFullKmh),
		LOOK_KEY("trail_s", 4, 0, Trail),
		LOOK_KEY("gorge_x_m", -700, 1e6, GorgeX),
		LOOK_KEY("gorge_y_m", 600, 1e6, GorgeY),
		LOOK_KEY("gorge_size_x_m", 1200, -1, GorgeSizeX),
		LOOK_KEY("gorge_size_y_m", 500, -1, GorgeSizeY),
		LOOK_KEY("gorge_bottom_floor", 620, -1, GorgeBottomFloor),
		LOOK_KEY("gorge_top_floor", 820, -1, GorgeTopFloor),
		LOOK_KEY("board_moves_m", 400, -1, BoardMoves),
		LOOK_KEY("searchlight_count", 4, -1, Searchlights),
		LOOK_KEY("searchlight_beam_deg", 20, 0, SearchlightBeam),
		LOOK_KEY("searchlight_reach_m", 120, -1, SearchlightReach),
		LOOK_KEY("searchlight_sweep_deg", 40, -1, SearchlightSweep),
		LOOK_KEY("searchlight_sweep_s", 10, 0, SearchlightTime),
		LOOK_KEY("headlight_m", 100, -1, Headlight),
		LOOK_KEY("headlight_smog_m", 40, -1, HeadlightSmog),
	};
#undef LOOK_KEY

	struct FLoaded
	{
		FSettings Settings;
		FSceneSettings Scene;
		FLookSettings Look;
		FString Error;
		bool bLook;

		FLoaded()
		{
			FString Ignored;
			LoadSettings(SettingsPath(), Settings, Ignored);
			LoadSceneSettings(SettingsPath(), Scene, Ignored);
			bLook = LoadLookSettings(SettingsPath(), Look, Error);
			if (!bLook)
			{
				// Only so that the other tests fail for their own reasons. Look.Settings tests the file.
				for (const FLookKey& Key : Keys)
				{
					Key.Set(Look, Key.Value);
				}
			}
		}
	};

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

#define LOOK_CHECK(Tally, Condition, ...) \
	do { ++(Tally).Checks; if (!(Condition)) { (Tally).Fail(FString::Printf(__VA_ARGS__)); } } while (false)

	void ForEachBlock(TFunctionRef<void(const FBlock&)> Do)
	{
		for (int32 X = -10; X < 10; ++X)
			for (int32 Y = -10; Y < 10; ++Y)
				for (int32 Z = 0; Z < 20; ++Z)
					Do({X, Y, Z});
	}

	FBox BoxOf(const FBlock& B)
	{
		const FVector Low(B.X * 250.0, B.Y * 250.0, B.Z * 175.0);
		return FBox(Low, Low + FVector(250, 250, 175));
	}

	FBox BoxOf(const FTower& T) { return FBox(T.Centre - T.Size / 2, T.Centre + T.Size / 2); }

	double Distance(const FBox& Box, const FVector& P) { return FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(P)); }

	double Distance(const FBox& A, const FBox& B)
	{
		return FVector::Max(FVector::Max(A.Min - B.Max, B.Min - A.Max), FVector::ZeroVector).Size();
	}

	// True if they share more than a surface. Touching is allowed.
	bool Overlap(const FBox& A, const FBox& B)
	{
		const FVector Shared = FVector::Min(A.Max, B.Max) - FVector::Max(A.Min, B.Min);
		return Shared.GetMin() > 0.001;
	}

	struct FThings
	{
		TArray<FBox> Towers;
		TArray<FBoard> Boards;
		TArray<FBoard> Signs;
		TArray<FLink> Links;
	};

	// Everything in the city, asked for once.
	struct FCity
	{
		TMap<FBlock, FThings> Blocks;
		int32 Boards = 0;
		int32 Signs = 0;
		int32 Walkways = 0;
		int32 Cables = 0;

		FCity(const FSettings& S, const FLookSettings& L)
		{
			ForEachBlock([&](const FBlock& B)
			{
				FThings& Things = Blocks.Add(B);
				for (const FTower& T : TowersIn(B, S))
				{
					Things.Towers.Add(BoxOf(T));
				}
				Things.Boards = BoardsIn(B, S, L);
				Things.Signs = SignsIn(B, S, L);
				Things.Links = LinksIn(B, S, L);
				Boards += Things.Boards.Num();
				Signs += Things.Signs.Num();
				for (const FLink& Link : Things.Links)
				{
					++(Link.bCable ? Cables : Walkways);
				}
			});
		}

		// The blocks up to one away. Nothing reaches further than that from its own block.
		void Around(const FBlock& At, TFunctionRef<void(const FThings&)> Do) const
		{
			for (int32 X = -1; X <= 1; ++X)
				for (int32 Y = -1; Y <= 1; ++Y)
					for (int32 Z = -1; Z <= 1; ++Z)
						if (const FThings* Things = Blocks.Find({At.X + X, At.Y + Y, At.Z + Z}))
							Do(*Things);
		}
	};

	struct FCab
	{
		FVector Position;
		FVector Forward;
	};

	// From doc 11: the camera is 9 m behind and 2.5 m above the cab, and 14 m behind it in a drop.
	// In a drop the scene tilts the cab 37 degrees down.
	FCab CabOf(EMode Mode, const FCamera& C)
	{
		const FVector Up = FRotationMatrix::MakeFromXZ(C.Direction, FVector::UpVector).GetUnitAxis(EAxis::Z);
		const bool bDrop = Mode == EMode::Drop;
		return {C.Position + C.Direction * (bDrop ? 14.0 : 9.0) - Up * 2.5, bDrop ? FVector(0.8, 0, -0.6) : C.Direction};
	}

	struct FPath
	{
		EMode Mode;
		int32 Player;
		double Seconds;
		const TCHAR* Name;
	};

	const FPath Paths[] = {
		{EMode::Busy, 0, 60, TEXT("busy")},
		{EMode::Drop, 0, 35, TEXT("drop")},
		{EMode::Split, 0, 60, TEXT("split, player 1")},
		{EMode::Split, 1, 60, TEXT("split, player 2")},
	};

	// Checks that boxes keep away from every camera, every cab and the shaft of the Drop.
	void CheckClear(FTally& Tally, const FCity& City, const FSettings& S, const TCHAR* What, TFunctionRef<void(const FThings&, TFunctionRef<void(const FBox&)>)> BoxesOf)
	{
		for (const FPath& Path : Paths)
		{
			for (double Time = 0; Time <= Path.Seconds; Time += Frame)
			{
				const FCamera C = CameraAt(Path.Mode, Time, Path.Player, S);
				const FVector Cab = CabOf(Path.Mode, C).Position;
				City.Around(BlockAt(C.Position, S), [&](const FThings& Things)
				{
					BoxesOf(Things, [&](const FBox& Box)
					{
						LOOK_CHECK(Tally, Distance(Box, C.Position) >= Clearance, TEXT("%s: %s is %.1f m from the camera at %.2f s: %s"), Path.Name, What, Distance(Box, C.Position), Time, *Box.ToString());
						LOOK_CHECK(Tally, Distance(Box, Cab) >= Clearance, TEXT("%s: %s is %.1f m from the cab at %.2f s: %s"), Path.Name, What, Distance(Box, Cab), Time, *Box.ToString());
					});
				});
			}
		}
		for (const auto& [Block, Things] : City.Blocks)
		{
			BoxesOf(Things, [&](const FBox& Box)
			{
				// The shaft is 160 m across.
				const double Away = Distance(Box, FVector(0, 0, Box.Min.Z));
				LOOK_CHECK(Tally, Away >= 80, TEXT("%s is %.1f m from the middle of the Drop: %s"), What, Away, *Box.ToString());
			});
		}
	}

	struct FShare
	{
		int32 Count = 0;
		int32 Dead = 0;
		int32 Flickers = 0; // Not dead
		double Volume = 0;  // Cubic kilometres
		double Each() const { return Count / Volume; }
		double PartDead() const { return Count ? double(Dead) / Count : -1; }
		double PartBroken() const { return Count ? double(Dead + Flickers) / Count : -1; }
	};

	// Boards or signs by layer: Sump, Shade, Middles, Glassline without the Gorge, Halo, Gorge.
	// By hand, so that a mistake in LayerAt or InGorge cannot hide one here.
	enum { Sump, Shade, Middles, Glassline, Halo, Gorge, PlaceCount };

	int32 PlaceOf(const FVector& P)
	{
		// 1200 x 500 m round -700, 600, from floor 620 to 820.
		if (P.X >= -1300 && P.X <= -100 && P.Y >= 350 && P.Y <= 850 && P.Z >= 2170 && P.Z <= 2870)
		{
			return Gorge;
		}
		return P.Z < SumpTop ? Sump : P.Z < ShadeTop ? Shade : P.Z < MiddlesTop ? Middles : P.Z < GlasslineTop ? Glassline : Halo;
	}

	TArray<FShare> SharesOf(const FCity& City, bool bBoards, bool bSigns)
	{
		TArray<FShare> Shares;
		Shares.SetNum(PlaceCount);
		const double Area = 5 * 5;
		const double GorgeVolume = 1.2 * 0.5 * 0.7;
		Shares[Sump].Volume = Area * SumpTop / 1000;
		Shares[Shade].Volume = Area * (ShadeTop - SumpTop) / 1000;
		Shares[Middles].Volume = Area * (MiddlesTop - ShadeTop) / 1000;
		Shares[Glassline].Volume = Area * (GlasslineTop - MiddlesTop) / 1000 - GorgeVolume;
		Shares[Halo].Volume = Area * (CityTop - GlasslineTop) / 1000;
		Shares[Gorge].Volume = GorgeVolume;
		const auto Add = [&](const TArray<FBoard>& Boards)
		{
			for (const FBoard& Board : Boards)
			{
				FShare& Share = Shares[PlaceOf(Board.Box.GetCenter())];
				++Share.Count;
				Share.Dead += Board.bDead;
				Share.Flickers += !Board.bDead && Board.bFlickers;
			}
		};
		for (const auto& [Block, Things] : City.Blocks)
		{
			if (bBoards) { Add(Things.Boards); }
			if (bSigns) { Add(Things.Signs); }
		}
		return Shares;
	}

	void CheckMoreLowerDown(FAutomationTestBase& Test, const TArray<FShare>& Shares, const TCHAR* What)
	{
		const double Few = Shares[Glassline].Each(), Lots = Shares[Middles].Each(), Packed = Shares[Shade].Each(), Most = Shares[Sump].Each();
		Test.TestEqual(FString::Printf(TEXT("%s in the Halo"), What), Shares[Halo].Count, 0);
		Test.TestTrue(FString::Printf(TEXT("Some %s in the Glassline outside the Gorge: %d"), What, Shares[Glassline].Count), Shares[Glassline].Count > 0);
		Test.TestTrue(FString::Printf(TEXT("Very few %s in the Glassline: %.0f in each cubic km, and %.0f in the Middles"), What, Few, Lots), Few < 0.15 * Lots);
		Test.TestTrue(FString::Printf(TEXT("Many more %s in the Shade than in the Middles: %.0f and %.0f"), What, Packed, Lots), Packed > 1.5 * Lots);
		Test.TestTrue(FString::Printf(TEXT("Most %s in the Sump: %.0f, and %.0f in the Shade"), What, Most, Packed), Most > 1.1 * Packed);
	}

	// A car, straight and level along one axis.
	struct FCarBox
	{
		FBox Box;
		int32 Axis;
		double Way;
		int32 Index;
	};

	FCarBox CarBox(const FTrafficCar& Car, int32 Index)
	{
		const int32 Axis = FMath::Abs(Car.Velocity.X) > FMath::Abs(Car.Velocity.Y) ? 0 : 1;
		FVector Half(CabSize.Y / 2, CabSize.Y / 2, CabSize.Z / 2);
		Half[Axis] = CabSize.X / 2;
		return {FBox(Car.Position - Half, Car.Position + Half), Axis, Car.Velocity[Axis] > 0 ? 1.0 : -1.0, Index};
	}

	// Follows all the traffic of one mode. The steps are short enough that two cars cannot pass
	// through each other between two of them: head on they close 78 m/s, and overlap for 10.4 m.
	void CheckTidyTraffic(FTally& Tally, EMode Mode, const FTrafficCounts& Counts, double From, double Seconds, const FCity& City, const FSettings& S)
	{
		constexpr double Step = 0.05;
		constexpr double Gap = 10; // From one bumper to the next in a lane
		const int32 Players = Mode == EMode::Split ? 2 : 1;
		const int32 Each = Counts.Near + Counts.Simple;
		TArray<FTrafficCar> Before;
		int32 Trips = 0;
		const int32 Steps = FMath::RoundToInt32(Seconds / Step);
		for (int32 I = 0; I <= Steps; ++I)
		{
			const double Time = From + I * Step;
			TArray<FTrafficCar> Now;
			TArray<FCarBox> Boxes;
			TArray<FCab> Cabs;
			for (int32 Player = 0; Player < Players; ++Player)
			{
				const FCamera C = CameraAt(Mode, Time, Player, S);
				Cabs.Add(CabOf(Mode, C));
				for (int32 Car = 0; Car < Each; ++Car)
				{
					Now.Add(TrafficAt(Car, Time, {C.Position, C.Velocity}, Counts, S));
					Boxes.Add(CarBox(Now.Last(), Boxes.Num()));
					const double Away = FVector::Distance(Now.Last().Position, C.Position);
					LOOK_CHECK(Tally, Car < Counts.Near ? Away <= 150.5 : (Away >= 149.5 && Away <= 800.5), TEXT("Car %d is %.1f m away at %.2f s"), Car, Away, Time);
				}
			}

			for (int32 Car = 0; Car < Now.Num(); ++Car)
			{
				const FBox& Box = Boxes[Car].Box;
				const int32 Axis = Boxes[Car].Axis;

				// It keeps to its lane for the whole trip.
				if (I > 0 && Now[Car].Trip == Before[Car].Trip)
				{
					const FVector Moved = Now[Car].Position - Before[Car].Position;
					LOOK_CHECK(Tally, FMath::Abs(Moved[1 - Axis]) < 0.1 && FMath::Abs(Moved.Z) < 0.1, TEXT("Car %d leaves its lane at %.2f s: it moves %s"), Car, Time, *Moved.ToString());
				}
				Trips += I > 0 && Now[Car].Trip != Before[Car].Trip;

				for (const FCab& Cab : Cabs)
				{
					// Three balls along the cab cover it: sqrt(1.2^2 + 0.95^2 + 0.9^2) = 1.78.
					for (const double Along : {-1.7, 0.0, 1.7})
					{
						const double Away = Distance(Box, Cab.Position + Cab.Forward * Along);
						LOOK_CHECK(Tally, Away > 1.78, TEXT("Car %d hits the player's cab at %.2f s"), Car, Time);
					}
				}

				const FBlock At = BlockAt(Box.GetCenter(), S);
				const FBlock Other = BlockAt(Box.Min, S) == At ? BlockAt(Box.Max, S) : BlockAt(Box.Min, S);
				for (const FBlock& Block : {At, Other})
				{
					if (const FThings* Things = City.Blocks.Find(Block))
					{
						for (const FBox& Tower : Things->Towers)
						{
							LOOK_CHECK(Tally, !Overlap(Box, Tower), TEXT("Car %d is in a tower at %.2f s"), Car, Time);
						}
						for (const TArray<FBoard>* Boards : {&Things->Boards, &Things->Signs})
						{
							for (const FBoard& Board : *Boards)
							{
								LOOK_CHECK(Tally, !Overlap(Box, Board.Box), TEXT("Car %d flies through an advert at %.2f s: %s"), Car, Time, *Board.Box.ToString());
							}
						}
					}
				}
				City.Around(At, [&](const FThings& Things)
				{
					for (const FLink& Link : Things.Links)
					{
						LOOK_CHECK(Tally, !Overlap(Box, Link.Box), TEXT("Car %d flies through a %s at %.2f s: %s"), Car, Link.bCable ? TEXT("cable") : TEXT("walkway"), Time, *Link.Box.ToString());
					}
				});
			}

			// Lowest first, so that each car is compared only with those at its own height.
			Boxes.Sort([](const FCarBox& A, const FCarBox& B) { return A.Box.Min.Z < B.Box.Min.Z; });
			for (int32 A = 0; A < Boxes.Num(); ++A)
			{
				for (int32 B = A + 1; B < Boxes.Num() && Boxes[B].Box.Min.Z < Boxes[A].Box.Max.Z; ++B)
				{
					LOOK_CHECK(Tally, !Overlap(Boxes[A].Box, Boxes[B].Box), TEXT("Cars %d and %d are in each other at %.2f s, near %s"), Boxes[A].Index, Boxes[B].Index, Time, *Boxes[A].Box.GetCenter().ToString());
					const int32 Axis = Boxes[A].Axis;
					if (Axis == Boxes[B].Axis && Boxes[A].Way == Boxes[B].Way && FMath::Abs(Boxes[A].Box.GetCenter()[1 - Axis] - Boxes[B].Box.GetCenter()[1 - Axis]) < CabSize.Y)
					{
						const double Between = FMath::Abs(Boxes[A].Box.GetCenter()[Axis] - Boxes[B].Box.GetCenter()[Axis]) - CabSize.X;
						LOOK_CHECK(Tally, Between >= Gap, TEXT("Cars %d and %d in one lane are only %.1f m apart at %.2f s"), Boxes[A].Index, Boxes[B].Index, Between, Time);
					}
				}
			}
			Before = MoveTemp(Now);
		}
		// The trip rule that the traffic tests in CityRulesTests.cpp have too.
		LOOK_CHECK(Tally, Trips <= 1.5 * Seconds * Before.Num(), TEXT("%d new trips in %.0f s for %d cars is too many"), Trips, Seconds, Before.Num());
	}
}

using namespace CabLookChecks;

#define LOOK_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "CabTest.Look." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

// ---- Settings and options ----

LOOK_TEST(FCabLookFile, "Settings.FileHoldsDocValues")
bool FCabLookFile::RunTest(const FString&)
{
	const FLoaded L;
	TestTrue(FString::Printf(TEXT("scene.json loads. The error is '%s'"), *L.Error), L.bLook);
	TestEqual(TEXT("No error"), L.Error, FString());
	for (const FLookKey& Key : Keys)
	{
		TestEqual(Key.Name, Key.Get(L.Look), Key.Value);
	}
	return true;
}

LOOK_TEST(FCabLookBad, "Settings.BadValuesNameTheKey")
bool FCabLookBad::RunTest(const FString&)
{
	for (const FLookKey& Key : Keys)
	{
		for (int32 Case = 0; Case < 3; ++Case)
		{
			FString Text;
			TSharedPtr<FJsonObject> Json;
			if (!FFileHelper::LoadFileToString(Text, *SettingsPath()) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json))
			{
				AddError(TEXT("scene.json cannot be read"));
				return false;
			}
			if (Case == 0) { Json->RemoveField(Key.Name); }
			if (Case == 1) { Json->SetStringField(Key.Name, TEXT("5")); }
			if (Case == 2) { Json->SetNumberField(Key.Name, Key.Bad); }
			Text.Reset();
			FJsonSerializer::Serialize(Json.ToSharedRef(), TJsonWriterFactory<>::Create(&Text));
			const FString Path = FPaths::ProjectIntermediateDir() / TEXT("LookRulesTest.json");
			FFileHelper::SaveStringToFile(Text, *Path);
			FLookSettings Look;
			FString Error;
			TestFalse(FString::Printf(TEXT("%s case %d loads"), Key.Name, Case), LoadLookSettings(Path, Look, Error));
			TestTrue(FString::Printf(TEXT("%s case %d is named in '%s'"), Key.Name, Case, *Error), Error.Contains(Key.Name));
		}
	}
	return true;
}

LOOK_TEST(FCabLookEffects, "Options.EffectsCanBeTurnedOff")
bool FCabLookEffects::RunTest(const FString&)
{
	const FLoaded L;
	const struct { const TCHAR* Line; bool bOn; } Cases[] = {
		{TEXT("-CabTest=busy"), true},
		{TEXT("-CabTest=busy -Effects=on"), true},
		{TEXT("-CabTest=drop -Effects=off -Seconds=20"), false},
		{TEXT("-Effects=OFF -CabTest=split -Quality=low"), false},
	};
	for (const auto& Case : Cases)
	{
		FRunOptions O;
		FString Error;
		TestTrue(FString::Printf(TEXT("%s is read. The error is '%s'"), Case.Line, *Error), ReadRunOptions(Case.Line, L.Settings, L.Scene, O, Error));
		TestEqual(FString::Printf(TEXT("Effects for %s"), Case.Line), O.bEffects, Case.bOn);
	}
	for (const TCHAR* Line : {TEXT("-CabTest=busy -Effects=maybe"), TEXT("-CabTest=busy -Effects=0"), TEXT("-CabTest=busy -Effects=")})
	{
		FRunOptions O;
		FString Error;
		TestFalse(FString::Printf(TEXT("%s is accepted"), Line), ReadRunOptions(Line, L.Settings, L.Scene, O, Error));
		TestTrue(FString::Printf(TEXT("The error for %s names it: '%s'"), Line, *Error), Error.Contains(TEXT("-Effects")));
	}
	return true;
}

// ---- Layers ----

LOOK_TEST(FCabLookLayers, "Layers.HeightsAndTheGorge")
bool FCabLookLayers::RunTest(const FString&)
{
	const FLoaded L;
	const struct { double Height; ELayer Layer; } Heights[] = {
		{0, ELayer::Sump}, {419.9, ELayer::Sump}, {420, ELayer::Shade}, {1224.9, ELayer::Shade}, {1225, ELayer::Middles},
		{2099.9, ELayer::Middles}, {2100, ELayer::Glassline}, {2974.9, ELayer::Glassline}, {2975, ELayer::Halo}, {3500, ELayer::Halo},
	};
	for (const auto& Case : Heights)
	{
		TestEqual(FString::Printf(TEXT("The layer at %.1f m"), Case.Height), int32(LayerAt(Case.Height, L.Look)), int32(Case.Layer));
	}
	const struct { FVector Position; bool bIn; } Places[] = {
		{{-700, 600, 2500}, true}, {{-1299, 351, 2171}, true}, {{-101, 849, 2869}, true},
		{{-99, 600, 2500}, false}, {{-1301, 600, 2500}, false}, {{-700, 349, 2500}, false}, {{-700, 851, 2500}, false},
		{{-700, 600, 2169}, false}, {{-700, 600, 2871}, false}, {{700, 600, 2500}, false}, {{-700, -600, 2500}, false},
	};
	for (const auto& Case : Places)
	{
		TestEqual(FString::Printf(TEXT("%s is in the Gorge"), *Case.Position.ToString()), InGorge(Case.Position, L.Look), Case.bIn);
	}
	return true;
}

// ---- Fog ----

LOOK_TEST(FCabLookFogHeight, "Fog.ClearAtTheTopAndSmogAtTheBottom")
bool FCabLookFogHeight::RunTest(const FString&)
{
	const FLoaded L;
	const auto Density = [&](double Height) { return FogDensity(Height, L.Look); };
	FTally Tally(*this);
	for (double Height = 1; Height <= CityTop; ++Height)
	{
		const double Here = Density(Height);
		const double Below = Density(Height - 1);
		LOOK_CHECK(Tally, Here >= 0 && Below >= Here, TEXT("The fog at %.0f m is thinner than 1 m above it: %g and %g"), Height - 1, Below, Here);
		// No visible edge anywhere, such as at the top of the Sump.
		LOOK_CHECK(Tally, Below - Here <= 0.0025, TEXT("The fog changes suddenly at %.0f m, from %g to %g"), Height, Here, Below);
	}
	// The table in doc 03. You see as far as 5% of the light still arrives, and ln(1 / 0.05) = 3.0.
	const auto View = [&](double Height) { return 2.996 / Density(Height); };
	const struct { double Height; double Least; double Most; } Table[] = {
		{GlasslineTop, 5000, 10000}, {MiddlesTop, 1800, 2200}, {ShadeTop, 540, 660}, {SumpTop, 180, 220},
		{300, 60, 90}, {210, 70, 80}, {100, 60, 90}, {0, 60, 90},
	};
	for (const auto& Row : Table)
	{
		LOOK_CHECK(Tally, View(Row.Height) >= Row.Least && View(Row.Height) <= Row.Most, TEXT("At %.0f m you see %.0f m, not %.0f to %.0f"), Row.Height, View(Row.Height), Row.Least, Row.Most);
	}
	// It thickens all the way through the Shade.
	for (double Height = SumpTop; Height + 200 < ShadeTop; Height += 50)
	{
		LOOK_CHECK(Tally, Density(Height) > 1.2 * Density(Height + 200), TEXT("The fog at %.0f m is hardly thicker than 200 m higher: %g and %g"), Height, Density(Height), Density(Height + 200));
	}
	return Tally.Finish();
}

LOOK_TEST(FCabLookFogSeen, "Fog.WhatIsSeenFollowsTheDensity")
bool FCabLookFogSeen::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	const FVector Lines[][2] = {
		{{0, 0, 200}, {30, 0, 200}},
		{{0, 0, 440}, {0, 20, 400}},
		{{-100, 50, 900}, {200, -100, 700}},
		{{0, 0, 1800}, {600, 0, 1200}},
		{{0, 0, 3400}, {10, 0, 2300}},
		{{2000, 0, 1225}, {1900, 0, 1225.001}},
	};
	for (const auto& Line : Lines)
	{
		double Sum = 0;
		constexpr int32 Parts = 20000;
		for (int32 I = 0; I < Parts; ++I)
		{
			Sum += FogDensity(FMath::Lerp(Line[0].Z, Line[1].Z, (I + 0.5) / Parts), L.Look);
		}
		const double Right = FMath::Exp(-Sum / Parts * FVector::Distance(Line[0], Line[1]));
		const double Seen = SeenThrough(Line[0], Line[1], L.Look);
		LOOK_CHECK(Tally, FMath::Abs(Seen - Right) <= 0.01, TEXT("From %s to %s %.3f is seen, but the density gives %.3f"), *Line[0].ToString(), *Line[1].ToString(), Seen, Right);
		LOOK_CHECK(Tally, FMath::IsNearlyEqual(Seen, SeenThrough(Line[1], Line[0], L.Look), 1e-6), TEXT("It is not the same from both ends"));
	}
	LOOK_CHECK(Tally, FMath::IsNearlyEqual(SeenThrough({1, 2, 100}, {1, 2, 100}, L.Look), 1.0, 1e-6), TEXT("Something right here is not seen"));
	return Tally.Finish();
}

LOOK_TEST(FCabLookGround, "Fog.TheGroundIsHiddenFromHighUp")
bool FCabLookGround::RunTest(const FString&)
{
	const FLoaded L;
	const auto Ground = [&](double Height, double Aside) { return SeenThrough({0, 0, Height}, {Aside, 0, 0}, L.Look); };
	FTally Tally(*this);
	// Straight down is the shortest way through the fog, so it is the hardest case.
	for (double Height = CityTop; Height >= ShadeTop; Height -= 5)
	{
		for (const double Aside : {0.0, 100.0, 1000.0})
		{
			LOOK_CHECK(Tally, Ground(Height, Aside) < Hidden, TEXT("From %.0f m %.3f of the ground %.0f m aside is seen"), Height, Ground(Height, Aside), Aside);
		}
	}
	// The smog stays when you arrive: the ground shows only when you are nearly on it.
	for (double Height = ShadeTop; Height >= 100; Height -= 5)
	{
		LOOK_CHECK(Tally, Ground(Height, 0) < Hidden, TEXT("From %.0f m %.3f of the ground is seen"), Height, Ground(Height, 0));
	}
	LOOK_CHECK(Tally, Ground(10, 0) > 0.35, TEXT("From 10 m only %.3f of the ground is seen"), Ground(10, 0));
	// The city fades away below. It is not cut off.
	for (const double Height : {1500.0, 1750.0, 2400.0})
	{
		const double Below = SeenThrough({0, 0, Height}, {0, 0, Height - 100}, L.Look);
		LOOK_CHECK(Tally, Below > 0.65, TEXT("From %.0f m only %.3f of what is 100 m below is seen"), Height, Below);
	}
	return Tally.Finish();
}

namespace CabLookChecks
{
	// What Unreal's fog leaves of the light, copied from FSceneRenderer::InitFogConstants and
	// GetExponentialHeightFog in HeightFogCommon.ush, with the limit on the camera's height.
	double SeenInUnreal(const FVector& Camera, const FVector& Object, const FDrawnFog& Fog)
	{
		const double Height = Fog.Height * 100;
		const double ObserverZ = FMath::Min(Camera.Z * 100, Height + 65536);
		FVector Ray = (Object - Camera) * 100;
		Ray.Z += Camera.Z * 100 - ObserverZ;
		const auto Layer = [&](double Density, double Falloff)
		{
			const double PerCm = Falloff / 1000;
			const double AtCamera = Density / 1000 * FMath::Pow(2.0, FMath::Clamp(-PerCm * (ObserverZ - Height), -125.0, 126.0));
			const double Turns = FMath::Max(-127.0, PerCm * Ray.Z);
			const double Ln2 = FMath::Loge(2.0);
			return AtCamera * (FMath::Abs(Turns) > 0.01 ? (1 - FMath::Pow(2.0, -Turns)) / Turns : Ln2 - 0.5 * Ln2 * Ln2 * Turns);
		};
		return FMath::Pow(2.0, -(Layer(Fog.Density, Fog.Falloff) + Layer(Fog.SmogDensity, Fog.SmogFalloff)) * Ray.Size());
	}
}

LOOK_TEST(FCabLookFogDrawn, "Fog.UnrealDrawsWhatTheRulesSay")
bool FCabLookFogDrawn::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	for (double Height = 5; Height <= CityTop; Height += 7)
	{
		const FVector Camera(0, 0, Height);
		const FDrawnFog Fog = FogToDraw(Height, Height, L.Look);
		// The player's own cab is 14 m below the camera in a drop. High up nothing may veil it.
		if (Height >= MiddlesTop)
		{
			const double Cab = SeenInUnreal(Camera, {0, 0, Height - 14}, Fog);
			LOOK_CHECK(Tally, Cab > 0.95, TEXT("From %.0f m only %.3f of the player's own cab is seen"), Height, Cab);
		}
		for (const double Rise : {-800.0, -400.0, -200.0, -100.0, -50.0, -20.0, -5.0, 0.0, 5.0, 20.0, 50.0, 100.0, 300.0})
		{
			for (const double Aside : {10.0, 100.0, 1000.0})
			{
				const FVector Object(Aside, 0, FMath::Clamp(Height + Rise, 0.0, CityTop));
				const double Drawn = SeenInUnreal(Camera, Object, Fog);
				const double Right = SeenThrough(Camera, Object, L.Look);
				// Unreal cannot draw the edge of the smog exactly. Through it, things may look a little
				// fainter, never clearer. That is hard to see, because so little is left of them anyway.
				const double Low = FMath::Abs(Height - SumpTop) < 200 ? 0.06 : 0.02;
				LOOK_CHECK(Tally, Drawn >= Right - Low && Drawn <= Right + 0.02, TEXT("From %.0f m to %s Unreal shows %.3f, but the rules say %.3f"), Height, *Object.ToString(), Drawn, Right);
			}
		}
	}
	// Two players share one fog. Each must have the right view at their own height.
	for (const double Low : {100.0, 300.0, 430.0, 700.0, 1300.0, 2500.0})
	{
		for (const double High : {330.0, 600.0, 1500.0, 2520.0, 3400.0})
		{
			const FDrawnFog Fog = FogToDraw(FMath::Min(Low, High), FMath::Max(Low, High), L.Look);
			for (const double Height : {Low, High})
			{
				for (const double Aside : {14.0, 70.0, 500.0})
				{
					const double Drawn = SeenInUnreal({0, 0, Height}, {Aside, 0, Height}, Fog);
					const double Right = SeenThrough({0, 0, Height}, {Aside, 0, Height}, L.Look);
					LOOK_CHECK(Tally, FMath::Abs(Drawn - Right) <= 0.02, TEXT("With players at %.0f and %.0f m, the one at %.0f m sees %.3f of what is %.0f m away, not %.3f"), Low, High, Height, Drawn, Aside, Right);
				}
			}
		}
	}
	return Tally.Finish();
}

LOOK_TEST(FCabLookFogKind, "Fog.EveryQualityHidesTheGround")
bool FCabLookFogKind::RunTest(const FString&)
{
	TestEqual(TEXT("low is cheap"), int32(FogKindFor(EQuality::Low, true)), int32(EFogKind::Cheap));
	TestEqual(TEXT("medium is volumetric"), int32(FogKindFor(EQuality::Medium, true)), int32(EFogKind::Volumetric));
	TestEqual(TEXT("high is volumetric"), int32(FogKindFor(EQuality::High, true)), int32(EFogKind::Volumetric));
	for (const EQuality Quality : {EQuality::Low, EQuality::Medium, EQuality::High})
	{
		TestEqual(TEXT("without effects it is plain"), int32(FogKindFor(Quality, false)), int32(EFogKind::Plain));
	}
	return true;
}

// ---- Smog trails ----

LOOK_TEST(FCabLookSwirl, "Smog.SwirlsMoreTheFasterYouGo")
bool FCabLookSwirl::RunTest(const FString&)
{
	const FLoaded L;
	const auto Swirl = [&](double Speed) { return SwirlStrength(Speed, L.Look); };
	FTally Tally(*this);
	LOOK_CHECK(Tally, Swirl(0) >= 0 && Swirl(0) < 0.02, TEXT("Standing still stirs %.3f"), Swirl(0));
	LOOK_CHECK(Tally, Swirl(39) > 0 && Swirl(39) <= 0.1, TEXT("Below 40 km/h it should barely stir, but it is %.3f"), Swirl(39));
	LOOK_CHECK(Tally, Swirl(40) > 0 && Swirl(40) <= 0.1, TEXT("At 40 km/h it should only start, but it is %.3f"), Swirl(40));
	for (const double Fast : {150.0, 200.0, 364.0})
	{
		LOOK_CHECK(Tally, FMath::IsNearlyEqual(Swirl(Fast), 1.0, 1e-6), TEXT("At %.0f km/h it should be 1, but it is %.3f"), Fast, Swirl(Fast));
	}
	const double Start = Swirl(40);
	for (double Speed = 40; Speed <= 150; ++Speed)
	{
		const double Even = Start + (1 - Start) * (Speed - 40) / 110;
		LOOK_CHECK(Tally, FMath::IsNearlyEqual(Swirl(Speed), Even, 0.001), TEXT("It does not grow evenly: %.3f at %.0f km/h, not %.3f"), Swirl(Speed), Speed, Even);
	}
	for (double Speed = 1; Speed <= 400; ++Speed)
	{
		LOOK_CHECK(Tally, Swirl(Speed) >= Swirl(Speed - 1) && Swirl(Speed) - Swirl(Speed - 1) < 0.02, TEXT("It jumps or falls at %.0f km/h"), Speed);
	}
	return Tally.Finish();
}

LOOK_TEST(FCabLookTrail, "Smog.ATrailClosesAfterFourSeconds")
bool FCabLookTrail::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	for (const double Speed : {20.0, 95.0, 260.0})
	{
		const double New = SwirlStrength(Speed, L.Look);
		LOOK_CHECK(Tally, New > 0 && FMath::IsNearlyEqual(TrailStrength(Speed, 0, L.Look), New, 1e-6), TEXT("A new trail at %.0f km/h is %.3f, not %.3f"), Speed, TrailStrength(Speed, 0, L.Look), New);
		for (double Age = 0.1; Age < 3.95; Age += 0.1)
		{
			const double Now = TrailStrength(Speed, Age, L.Look);
			LOOK_CHECK(Tally, Now > 0 && Now < TrailStrength(Speed, Age - 0.1, L.Look), TEXT("At %.0f km/h the trail does not fade at %.1f s"), Speed, Age);
		}
		LOOK_CHECK(Tally, TrailStrength(Speed, 2, L.Look) > 0.2 * New, TEXT("At %.0f km/h the trail is nearly gone after half its time"), Speed);
		LOOK_CHECK(Tally, TrailStrength(Speed, 3.9, L.Look) < 0.1 * New, TEXT("At %.0f km/h the trail ends suddenly"), Speed);
		for (const double Gone : {4.0, 4.1, 60.0, -0.1})
		{
			LOOK_CHECK(Tally, TrailStrength(Speed, Gone, L.Look) == 0, TEXT("At %.0f km/h there is a trail at %.1f s"), Speed, Gone);
		}
	}
	return Tally.Finish();
}

// ---- Adverts ----

LOOK_TEST(FCabLookAdverts, "Adverts.MoreOfThemTheLowerYouGo")
bool FCabLookAdverts::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	CheckMoreLowerDown(*this, SharesOf(City, true, false), TEXT("billboards"));
	CheckMoreLowerDown(*this, SharesOf(City, false, true), TEXT("signs"));
	for (const auto& [Block, Things] : City.Blocks)
	{
		for (const TArray<FBoard>* Boards : {&Things.Boards, &Things.Signs})
		{
			for (const FBoard& Board : *Boards)
			{
				if (Board.Box.Max.Z > GlasslineTop)
				{
					AddError(FString::Printf(TEXT("An advert reaches into the Halo: %s"), *Board.Box.ToString()));
					return false;
				}
			}
		}
	}
	return true;
}

LOOK_TEST(FCabLookBroken, "Adverts.MostlyDeadInTheSump")
bool FCabLookBroken::RunTest(const FString&)
{
	const FLoaded L;
	const TArray<FShare> Shares = SharesOf(FCity(L.Settings, L.Look), true, true);
	const FShare& Low = Shares[Sump];
	TestTrue(FString::Printf(TEXT("Most in the Sump are dead, but not all: %.2f"), Low.PartDead()), Low.PartDead() > 0.5 && Low.PartDead() < 0.95);
	TestTrue(FString::Printf(TEXT("Most of the rest flicker: %d of %d"), Low.Flickers, Low.Count - Low.Dead), Low.Flickers > 0.5 * (Low.Count - Low.Dead) && Low.Flickers > 0);
	TestTrue(FString::Printf(TEXT("About half in the Shade are broken: %.2f"), Shares[Shade].PartBroken()), Shares[Shade].PartBroken() > 0.35 && Shares[Shade].PartBroken() < 0.65);
	TestTrue(FString::Printf(TEXT("Few in the Middles are broken: %.2f"), Shares[Middles].PartBroken()), Shares[Middles].PartBroken() >= 0 && Shares[Middles].PartBroken() < 0.2);
	TestEqual(TEXT("None in the Glassline are broken"), Shares[Glassline].PartBroken(), 0.0);
	return true;
}

LOOK_TEST(FCabLookGorge, "Adverts.TheGorgeIsPacked")
bool FCabLookGorge::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	const TArray<FShare> Shares = SharesOf(City, true, false);
	TestTrue(FString::Printf(TEXT("Billboards in each cubic km: %.0f in the Gorge, %.0f in the Shade"), Shares[Gorge].Each(), Shares[Shade].Each()), Shares[Gorge].Each() > 1.2 * Shares[Shade].Each());
	int32 Giant = 0;
	double Tallest = 0;
	for (const auto& [Block, Things] : City.Blocks)
	{
		for (const FBoard& Board : Things.Boards)
		{
			const double Height = Board.Box.GetSize().Z;
			const int32 Place = PlaceOf(Board.Box.GetCenter());
			Giant += Place == Gorge && Height >= 35; // Ten floors
			Tallest = FMath::Max(Tallest, Place == Gorge ? Height : 0);
			if (Place == Glassline && Height > 10.5)
			{
				AddError(FString::Printf(TEXT("Outside the Gorge the Glassline has only small signs, but one is %.1f m high"), Height));
				return false;
			}
		}
	}
	TestTrue(FString::Printf(TEXT("Giant boards in the Gorge: %d"), Giant), Giant >= 20);
	TestTrue(FString::Printf(TEXT("The tallest is nearly thirty floors, 105 m: %.1f m"), Tallest), Tallest >= 80);
	return true;
}

LOOK_TEST(FCabLookGorgeFlight, "Adverts.TheBusyFlightPassesTheGorge")
bool FCabLookGorgeFlight::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	const FBox Place(FVector(-1300, 350, 2170), FVector(-100, 850, 2870));
	double Seconds = 0;
	int32 Close = 0;
	for (double Time = 0; Time < 60; Time += 0.1)
	{
		const FVector P = CameraAt(EMode::Busy, Time, 0, L.Settings).Position;
		if (Distance(Place, P) > 60) // The width of a canyon
		{
			continue;
		}
		Seconds += 0.1;
		int32 Now = 0;
		City.Around(BlockAt(P, L.Settings), [&](const FThings& Things)
		{
			for (const FBoard& Board : Things.Boards)
			{
				Now += Distance(Board.Box, P) < 150;
			}
		});
		Close = FMath::Max(Close, Now);
	}
	TestTrue(FString::Printf(TEXT("Each loop is in or beside the Gorge for %.1f s, at least 5"), Seconds), Seconds >= 5);
	TestTrue(FString::Printf(TEXT("At best %d billboards are within 150 m there, at least 5"), Close), Close >= 5);
	return true;
}

LOOK_TEST(FCabLookBoardPlaces, "Adverts.FixedToTowersAndNotInEachOther")
bool FCabLookBoardPlaces::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	FTally Tally(*this);
	LOOK_CHECK(Tally, City.Boards > 0 && City.Signs > 0, TEXT("There are %d billboards and %d signs"), City.Boards, City.Signs);
	TSet<int32> Pictures;
	double Smallest = 1e9, Tallest = 0;
	for (const auto& [Block, Things] : City.Blocks)
	{
		TArray<FBoard> All = Things.Boards;
		All.Append(Things.Signs);
		for (int32 I = 0; I < All.Num(); ++I)
		{
			const FBoard& Board = All[I];
			const FString Text = Board.Box.ToString();
			const FVector Size = Board.Box.GetSize();
			const int32 Axis = FMath::Abs(Board.Facing.X) > 0.5 ? 0 : 1;
			LOOK_CHECK(Tally, BoxOf(Block).ExpandBy(0.001).IsInsideOrOn(Board.Box.Min) && BoxOf(Block).ExpandBy(0.001).IsInsideOrOn(Board.Box.Max), TEXT("An advert leaves its block: %s"), *Text);
			LOOK_CHECK(Tally, FMath::Abs(Board.Facing[Axis]) == 1 && Board.Facing[1 - Axis] == 0 && Board.Facing.Z == 0, TEXT("An advert faces %s"), *Board.Facing.ToString());
			LOOK_CHECK(Tally, Size.GetMin() > 0 && Size[Axis] <= 2 && Size[Axis] < Size[1 - Axis] && Size[Axis] < Size.Z, TEXT("An advert is not flat: %s"), *Text);
			LOOK_CHECK(Tally, Size.Z <= 105.001, TEXT("An advert is more than thirty floors high: %.1f m"), Size.Z);
			LOOK_CHECK(Tally, Board.Picture >= 0 && Board.Picture < PictureCount, TEXT("Picture %d does not exist"), Board.Picture);
			double Fixed = 1e9;
			const FVector InFront = Board.Box.GetCenter() + Board.Facing * 5;
			for (const FBox& Tower : Things.Towers)
			{
				Fixed = FMath::Min(Fixed, Distance(Tower, Board.Box));
				LOOK_CHECK(Tally, !Overlap(Tower, Board.Box), TEXT("An advert is in a tower: %s"), *Text);
				LOOK_CHECK(Tally, !Tower.IsInside(InFront), TEXT("An advert faces a wall: %s"), *Text);
			}
			LOOK_CHECK(Tally, Fixed <= 2, TEXT("An advert hangs in the air, %.1f m from its tower: %s"), Fixed, *Text);
			for (int32 J = I + 1; J < All.Num(); ++J)
			{
				LOOK_CHECK(Tally, !Overlap(Board.Box, All[J].Box), TEXT("Two adverts are in each other: %s and %s"), *Text, *All[J].Box.ToString());
			}
		}
		for (const FBoard& Board : Things.Boards)
		{
			Pictures.Add(Board.Picture);
			Smallest = FMath::Min(Smallest, Board.Box.GetSize().Z);
			Tallest = FMath::Max(Tallest, Board.Box.GetSize().Z);
		}
	}
	LOOK_CHECK(Tally, Smallest >= 1.5 && Smallest <= 4, TEXT("The smallest billboard is %.1f m high, not about as high as a van"), Smallest);
	LOOK_CHECK(Tally, Pictures.Num() == 15, TEXT("%d of the 15 pictures are used"), Pictures.Num());
	return Tally.Finish();
}

LOOK_TEST(FCabLookBoardPaths, "Adverts.ClearOfEveryCameraAndTheShaft")
bool FCabLookBoardPaths::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	CheckClear(Tally, FCity(L.Settings, L.Look), L.Settings, TEXT("An advert"), [](const FThings& Things, TFunctionRef<void(const FBox&)> Do)
	{
		for (const TArray<FBoard>* Boards : {&Things.Boards, &Things.Signs})
		{
			for (const FBoard& Board : *Boards)
			{
				Do(Board.Box);
			}
		}
	});
	return Tally.Finish();
}

LOOK_TEST(FCabLookRepeat, "Adverts.TheSeedDecidesThem")
bool FCabLookRepeat::RunTest(const FString&)
{
	const FLoaded L;
	FSettings Other = L.Settings;
	++Other.Seed;
	const auto Same = [](const TArray<FBoard>& A, const TArray<FBoard>& B)
	{
		bool bSame = A.Num() == B.Num();
		for (int32 I = 0; bSame && I < A.Num(); ++I)
		{
			bSame = A[I].Box == B[I].Box && A[I].Facing == B[I].Facing && A[I].Picture == B[I].Picture && A[I].bDead == B[I].bDead && A[I].bFlickers == B[I].bFlickers;
		}
		return bSame;
	};
	int32 Full = 0, Again = 0, Changed = 0;
	ForEachBlock([&](const FBlock& B)
	{
		if (B.Z >= 7) // Only the Sump and the Shade, where every block should have signs
		{
			return;
		}
		const TArray<FBoard> Signs = SignsIn(B, L.Settings, L.Look);
		const TArray<FBoard> Boards = BoardsIn(B, L.Settings, L.Look);
		Full += !Signs.IsEmpty();
		Changed += !Same(Signs, SignsIn(B, Other, L.Look));
		Again += Same(Signs, SignsIn(B, L.Settings, L.Look)) && Same(Boards, BoardsIn(B, L.Settings, L.Look));
	});
	TestEqual(TEXT("Every block has signs"), Full, 20 * 20 * 7);
	TestEqual(TEXT("Asking again gives the same"), Again, 20 * 20 * 7);
	TestTrue(FString::Printf(TEXT("Another seed changes most blocks: %d of 2800"), Changed), Changed > 1400);
	return true;
}

LOOK_TEST(FCabLookBoardMoves, "Adverts.NearOnesMoveAndFarOnesHoldStill")
bool FCabLookBoardMoves::RunTest(const FString&)
{
	const FLoaded L;
	FBoard Board;
	Board.Box = FBox(FVector(0, 0, 1000), FVector(1, 60, 1100));
	const auto Moves = [&](const TArray<FVector>& Places)
	{
		TArray<FViewer> Viewers;
		for (const FVector& Place : Places)
		{
			Viewers.Add({Place, FVector::ZeroVector});
		}
		return BoardMoves(Board, Viewers, L.Look);
	};
	TestTrue(TEXT("100 m away"), Moves({{101, 30, 1050}}));
	TestTrue(TEXT("behind it"), Moves({{-100, 30, 1050}}));
	TestTrue(TEXT("exactly 400 m away"), Moves({{401, 30, 1050}}));
	TestFalse(TEXT("401 m away"), Moves({{402, 30, 1050}}));
	TestTrue(TEXT("390 m above its top, 440 m from its middle"), Moves({{0.5, 30, 1490}}));
	TestFalse(TEXT("410 m above its top"), Moves({{0.5, 30, 1510}}));
	TestTrue(TEXT("near the second viewer"), Moves({{2000, 0, 0}, {50, 30, 1050}}));
	TestFalse(TEXT("nobody is there"), Moves({}));
	Board.bFlickers = true;
	TestTrue(TEXT("a flickering one still moves"), Moves({{101, 30, 1050}}));
	Board.bDead = true;
	TestFalse(TEXT("a dead one"), Moves({{101, 30, 1050}}));
	return true;
}

// ---- Lights ----

LOOK_TEST(FCabLookSearchlight, "Lights.SearchlightsSweepSlowly")
bool FCabLookSearchlight::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	const auto Angle = [](const FVector& A, const FVector& B) { return FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(A.Dot(B), -1.0, 1.0))); };
	for (const FVector& Forward : {FVector(1, 0, 0), FVector(0, -1, 0), FVector(0.6, 0.8, 0)})
	{
		const FVector Right(-Forward.Y, Forward.X, 0);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			double Least = 1e9, Most = -1e9;
			for (double Time = 0; Time <= 30; Time += Frame)
			{
				const FVector D = SearchlightDirection(Index, Time, Forward, L.Look);
				const FVector Next = SearchlightDirection(Index, Time + Frame, Forward, L.Look);
				const double Side = FMath::RadiansToDegrees(FMath::Atan2(D.Dot(Right), D.Dot(Forward)));
				Least = FMath::Min(Least, Side);
				Most = FMath::Max(Most, Side);
				LOOK_CHECK(Tally, FMath::IsNearlyEqual(D.Size(), 1.0, 1e-3), TEXT("The direction has length %.3f"), D.Size());
				LOOK_CHECK(Tally, D.Z <= 0.001 && D.Z >= -0.71, TEXT("Light %d points up, or more than 45 degrees down, at %.2f s: %s"), Index, Time, *D.ToString());
				LOOK_CHECK(Tally, Angle(D, Next) / Frame <= 30, TEXT("Light %d turns at %.1f degrees a second at %.2f s"), Index, Angle(D, Next) / Frame, Time);
				LOOK_CHECK(Tally, Angle(D, SearchlightDirection(Index, Time + 10, Forward, L.Look)) < 0.1, TEXT("Light %d is not back after 10 s"), Index);
			}
			LOOK_CHECK(Tally, Least >= -40.1 && Least <= -38 && Most <= 40.1 && Most >= 38, TEXT("Light %d sweeps from %.1f to %.1f degrees, not -40 to 40"), Index, Least, Most);
			for (int32 Other = 0; Other < Index; ++Other)
			{
				double Apart = 0;
				for (double Time = 0; Time < 10; Time += 0.1)
				{
					Apart = FMath::Max(Apart, Angle(SearchlightDirection(Index, Time, Forward, L.Look), SearchlightDirection(Other, Time, Forward, L.Look)));
				}
				LOOK_CHECK(Tally, Apart > 10, TEXT("Lights %d and %d move together"), Index, Other);
			}
		}
	}
	return Tally.Finish();
}

LOOK_TEST(FCabLookHeadlight, "Lights.HeadlightsReachLessFarInSmog")
bool FCabLookHeadlight::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	for (double Height = 0; Height <= CityTop; Height += 5)
	{
		const double Reach = HeadlightReach(Height, L.Look);
		LOOK_CHECK(Tally, Reach >= HeadlightReach(FMath::Max(0.0, Height - 5), L.Look), TEXT("The headlights reach less far at %.0f m than below it"), Height);
		LOOK_CHECK(Tally, Height >= SumpTop || FMath::IsNearlyEqual(Reach, 40.0, 0.01), TEXT("In the smog at %.0f m they reach %.1f m, not 40"), Height, Reach);
		LOOK_CHECK(Tally, Height < ShadeTop || FMath::IsNearlyEqual(Reach, 100.0, 0.01), TEXT("In the air at %.0f m they reach %.1f m, not 100"), Height, Reach);
	}
	return Tally.Finish();
}

// ---- Walkways and cables ----

LOOK_TEST(FCabLookLinks, "Links.CrossCanyonsBetweenTowers")
bool FCabLookLinks::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	FTally Tally(*this);
	// About one of each for every 20 blocks below the Halo, which are 6800.
	LOOK_CHECK(Tally, City.Walkways >= 340, TEXT("There are only %d walkways"), City.Walkways);
	LOOK_CHECK(Tally, City.Cables >= 340, TEXT("There are only %d cables"), City.Cables);
	int32 InLayer[PlaceCount] = {};
	int32 NearFlight = 0;
	for (const auto& [Block, Things] : City.Blocks)
	{
		for (const FLink& Link : Things.Links)
		{
			const FString Text = FString::Printf(TEXT("%s from %s to %s"), Link.bCable ? TEXT("The cable") : TEXT("The walkway"), *Link.From.ToString(), *Link.To.ToString());
			++InLayer[PlaceOf(Link.Box.GetCenter())];
			LOOK_CHECK(Tally, BlockAt(Link.From, L.Settings) == Block, TEXT("%s does not start in its block"), *Text);
			LOOK_CHECK(Tally, Link.Box.Min.Z >= BoxOf(Block).Min.Z && Link.Box.Max.Z <= BoxOf(Block).Max.Z, TEXT("%s leaves the height of its block"), *Text);
			LOOK_CHECK(Tally, Link.Box.ExpandBy(0.1).IsInside(Link.From) && Link.Box.ExpandBy(0.1).IsInside(Link.To), TEXT("%s is not in its box"), *Text);
			const double Length = FVector::Distance(Link.From, Link.To);
			LOOK_CHECK(Tally, Length >= 55 && Length <= 180, TEXT("%s is %.1f m long, but canyons are 60 to 120 m wide"), *Text, Length);

			// It meets a tower at each end and goes through none on the way.
			double Ends[2] = {1e9, 1e9};
			City.Around(Block, [&](const FThings& Near)
			{
				for (const FBox& Tower : Near.Towers)
				{
					Ends[0] = FMath::Min(Ends[0], Distance(Tower, Link.From));
					Ends[1] = FMath::Min(Ends[1], Distance(Tower, Link.To));
					const FVector Shared = FVector::Min(Tower.Max, Link.Box.Max) - FVector::Max(Tower.Min, Link.Box.Min);
					LOOK_CHECK(Tally, Shared.GetMin() <= 2, TEXT("%s goes %.1f m into a tower"), *Text, Shared.GetMin());
				}
				for (const TArray<FBoard>* Boards : {&Near.Boards, &Near.Signs})
				{
					for (const FBoard& Board : *Boards)
					{
						LOOK_CHECK(Tally, !Overlap(Board.Box, Link.Box), TEXT("%s goes through an advert: %s"), *Text, *Board.Box.ToString());
					}
				}
				for (const FLink& Other : Near.Links)
				{
					LOOK_CHECK(Tally, Other.Box == Link.Box || !Overlap(Other.Box, Link.Box), TEXT("%s goes through another one: %s"), *Text, *Other.Box.ToString());
				}
			});
			LOOK_CHECK(Tally, Ends[0] <= 1 && Ends[1] <= 1, TEXT("%s ends %.1f and %.1f m from a tower"), *Text, Ends[0], Ends[1]);
		}
	}
	for (double Time = 0; Time < 60; Time += 1)
	{
		const FVector P = CameraAt(EMode::Busy, Time, 0, L.Settings).Position;
		City.Around(BlockAt(P, L.Settings), [&](const FThings& Things)
		{
			for (const FLink& Link : Things.Links)
			{
				NearFlight += Distance(Link.Box, P) < 150;
			}
		});
	}
	LOOK_CHECK(Tally, InLayer[Sump] > 0 && InLayer[Shade] > 0 && InLayer[Middles] > 0, TEXT("A layer has no walkways or cables: %d in the Sump, %d in the Shade, %d in the Middles"), InLayer[Sump], InLayer[Shade], InLayer[Middles]);
	LOOK_CHECK(Tally, NearFlight > 0, TEXT("The busy flight never comes near a walkway or cable"));
	return Tally.Finish();
}

LOOK_TEST(FCabLookLinkPaths, "Links.ClearOfEveryCameraAndTheShaft")
bool FCabLookLinkPaths::RunTest(const FString&)
{
	const FLoaded L;
	FTally Tally(*this);
	CheckClear(Tally, FCity(L.Settings, L.Look), L.Settings, TEXT("A walkway or cable"), [](const FThings& Things, TFunctionRef<void(const FBox&)> Do)
	{
		for (const FLink& Link : Things.Links)
		{
			Do(Link.Box);
		}
	});
	return Tally.Finish();
}

// ---- Tidy traffic ----

LOOK_TEST(FCabLookTrafficBusy, "Traffic.TidyOnTheBusyFlight")
bool FCabLookTrafficBusy::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	FTally Tally(*this);
	CheckTidyTraffic(Tally, EMode::Busy, {80, 500}, 0, 180, City, L.Settings);
	CheckTidyTraffic(Tally, EMode::Busy, {80, 500}, 3600, 60, City, L.Settings);
	CheckTidyTraffic(Tally, EMode::Busy, {40, 200}, 0, 60, City, L.Settings);
	return Tally.Finish();
}

LOOK_TEST(FCabLookTrafficDrop, "Traffic.TidyInTheDrop")
bool FCabLookTrafficDrop::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	FTally Tally(*this);
	CheckTidyTraffic(Tally, EMode::Drop, {80, 500}, 0, 35, City, L.Settings);
	CheckTidyTraffic(Tally, EMode::Drop, {40, 200}, 0, 35, City, L.Settings);
	return Tally.Finish();
}

LOOK_TEST(FCabLookTrafficSplit, "Traffic.TidyForBothPlayers")
bool FCabLookTrafficSplit::RunTest(const FString&)
{
	const FLoaded L;
	const FCity City(L.Settings, L.Look);
	FTally Tally(*this);
	CheckTidyTraffic(Tally, EMode::Split, {40, 250}, 0, 120, City, L.Settings);
	return Tally.Finish();
}

#undef LOOK_TEST
#undef LOOK_CHECK

#endif
