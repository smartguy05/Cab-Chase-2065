#include "../GlbFile.h"
#include "../MarkerRules.h"
#include "../SceneAssets.h"
#include "../SceneRules.h"
#include "../VehicleRules.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Containers/Map.h"
#include "Containers/Set.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// The second pass: real vehicles, giants, drones, lane markers and fifteen billboards. Expected numbers
// are written out by hand from docs/gameplay/traffic-police-and-gps.md, content/tuning.json,
// content/billboards.json and each vehicle.json, not copied from the code.
namespace CabPass2Checks
{
	using namespace CabTest;

	constexpr double Kmh = 1.0 / 3.6;
	constexpr double SumpTop = 420, ShadeTop = 1225, MiddlesTop = 2100, GlasslineTop = 2975; // 120, 350, 600 and 850 floors of 3.5 m
	constexpr int32 PoliceEach = 2;

	const TCHAR* const LayerNames[] = {TEXT("Sump"), TEXT("Shade"), TEXT("Middles"), TEXT("Glassline"), TEXT("Halo")};

	int32 LayerOf(double Z) { return Z < SumpTop ? 0 : Z < ShadeTop ? 1 : Z < MiddlesTop ? 2 : Z < GlasslineTop ? 3 : 4; }

	// ---- The vehicles, by hand ----

	struct FKnown
	{
		EVehicle Vehicle;
		const TCHAR* Name;
		const TCHAR* Pack;
		FVector Size;        // Length, width, height. vehicle.json has width, height, length
		const TCHAR* Layers; // Sump, Shade, Middles, Glassline, Halo
		const TCHAR* File;
		const TCHAR* Simple;
	};

	const FKnown Known[] = {
		{EVehicle::Simple, TEXT(""), TEXT(""), {5.2, 2.4, 1.9}, TEXT("11111"), TEXT(""), TEXT("")},
		{EVehicle::Police, TEXT(""), TEXT(""), {5.2, 2.4, 1.9}, TEXT("11111"), TEXT(""), TEXT("")},
		{EVehicle::Cab, TEXT("hackney"), TEXT("example"), {5.2, 2.4, 1.9}, TEXT("01111"), TEXT("F/example/vehicles/hackney/cab_hackney_body_v01.glb"), TEXT("")},
		{EVehicle::Diadem, TEXT("diadem"), TEXT("highline"), {7.09, 2.8, 1.91}, TEXT("00001"), TEXT("F/highline/vehicles/diadem/diadem.glb"), TEXT("F/highline/vehicles/diadem/diadem_simple.glb")},
		{EVehicle::Lancet, TEXT("lancet"), TEXT("highline"), {5.455, 3.08, 1.38}, TEXT("00010"), TEXT("F/highline/vehicles/lancet/lancet.glb"), TEXT("F/highline/vehicles/lancet/lancet_simple.glb")},
		{EVehicle::Vesper, TEXT("vesper"), TEXT("highline"), {5.4, 3.34, 1.93}, TEXT("00010"), TEXT("F/highline/vehicles/vesper/vesper.glb"), TEXT("F/highline/vehicles/vesper/vesper_simple.glb")},
		{EVehicle::Pulse, TEXT("pulse"), TEXT("civic"), {6.66, 2.74, 3.17}, TEXT("01110"), TEXT("F/civic/vehicles/pulse/pulse.glb"), TEXT("F/civic/vehicles/pulse/pulse_simple.glb")},
		{EVehicle::Baler, TEXT("baler"), TEXT("civic"), {9.61, 3.06, 3.54}, TEXT("11100"), TEXT("F/civic/vehicles/baler/baler.glb"), TEXT("F/civic/vehicles/baler/baler_simple.glb")},
		{EVehicle::Loop, TEXT("loop"), TEXT("civic"), {12.33, 2.99, 3.29}, TEXT("00110"), TEXT("F/civic/vehicles/loop/loop.glb"), TEXT("F/civic/vehicles/loop/loop_simple.glb")},
		{EVehicle::Deluge, TEXT("deluge"), TEXT("civic"), {8.56, 3.17, 3.84}, TEXT("01110"), TEXT("F/civic/vehicles/deluge/deluge.glb"), TEXT("F/civic/vehicles/deluge/deluge_simple.glb")},
		{EVehicle::Gantry, TEXT("gantry"), TEXT("civic"), {7.98, 2.96, 3.67}, TEXT("11100"), TEXT("F/civic/vehicles/gantry/gantry.glb"), TEXT("F/civic/vehicles/gantry/gantry_simple.glb")},
		{EVehicle::Skiff, TEXT("skiff"), TEXT("freight"), {1.947, 1.177, 0.866}, TEXT("01110"), TEXT("F/freight/vehicles/skiff/skiff.glb"), TEXT("F/freight/vehicles/skiff/skiff_simple.glb")},
		{EVehicle::Quay, TEXT("quay"), TEXT("freight"), {48.49, 12.58, 14.24}, TEXT("01100"), TEXT("F/freight/vehicles/quay/quay.glb"), TEXT("F/freight/vehicles/quay/quay_simple.glb")},
		{EVehicle::Cistern, TEXT("cistern"), TEXT("freight"), {38.49, 11.22, 12.19}, TEXT("01100"), TEXT("F/freight/vehicles/cistern/cistern.glb"), TEXT("F/freight/vehicles/cistern/cistern_simple.glb")},
		{EVehicle::Porter, TEXT("porter"), TEXT("freight"), {31.005, 9.24, 9.66}, TEXT("00110"), TEXT("F/freight/vehicles/porter/porter.glb"), TEXT("F/freight/vehicles/porter/porter_simple.glb")},
		{EVehicle::Apiary, TEXT("apiary"), TEXT("freight"), {42.49, 13.84, 15.39}, TEXT("00110"), TEXT("F/freight/vehicles/apiary/apiary.glb"), TEXT("F/freight/vehicles/apiary/apiary_simple.glb")},
		{EVehicle::Ballast, TEXT("ballast"), TEXT("freight"), {33.59, 12.05, 13.49}, TEXT("01100"), TEXT("F/freight/vehicles/ballast/ballast.glb"), TEXT("F/freight/vehicles/ballast/ballast_simple.glb")},
	};

	const FKnown& Of(EVehicle Vehicle) { return Known[int32(Vehicle)]; }
	bool MayFly(EVehicle Vehicle, int32 Layer) { return Of(Vehicle).Layers[Layer] == TEXT('1'); }
	bool IsGiant(EVehicle Vehicle) { return Vehicle >= EVehicle::Quay; }

	// ---- Settings ----

	FString SettingsPath() { return FPaths::ProjectConfigDir() / TEXT("scene.json"); }

	// The numbers of this pass are put in by hand, so that the tests fail for their own reasons. The
	// Settings test checks the file.
	struct FLoaded
	{
		FSettings Settings;
		FLookSettings Look;

		FLoaded()
		{
			FString Ignored;
			LoadSettings(SettingsPath(), Settings, Ignored);
			LoadLookSettings(SettingsPath(), Look, Ignored);
			Settings.MiddlesCabs = 0.1;
			Settings.OtherCabs = 0.05;
			Settings.GiantSpeedKmh = 40;
			Settings.DesktopGiants = 3;
			Settings.DeckGiants = 2;
			Settings.GiantClearSide = 15;
			Settings.GiantClearAbove = 10;
			Settings.GiantDrones = 12;
			Look.MarkerEdgeEvery = 25;
			Look.MarkerArrowEvery = 100;
			Look.MarkerSignBefore = 150;
			Look.MarkerFadeIn = 300;
			Look.MarkerPulse = 2;
		}
	};

	// ---- Counting failures ----

	struct FTally
	{
		FAutomationTestBase& Test;
		TMap<FString, int32> Failures; // By kind, so that one kind does not hide another
		int32 Checks = 0;

		explicit FTally(FAutomationTestBase& InTest) : Test(InTest) {}

		void Fail(const FString& Kind, const FString& Message)
		{
			if (++Failures.FindOrAdd(Kind) <= 3)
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
			for (const auto& [Kind, Count] : Failures)
			{
				if (Count > 3)
				{
					Test.AddError(FString::Printf(TEXT("In all, %d times: %s"), Count, *Kind));
				}
			}
			return Checks > 0 && Failures.IsEmpty();
		}
	};

#define PASS_CHECK(Tally, Condition, Format, ...) \
	do { ++(Tally).Checks; if (!(Condition)) { (Tally).Fail(Format, FString::Printf(Format, ##__VA_ARGS__)); } } while (false)

	// ---- Boxes ----

	FBox BoxOf(const FTower& T) { return FBox(T.Centre - T.Size / 2, T.Centre + T.Size / 2); }
	double Distance(const FBox& Box, const FVector& P) { return FMath::Sqrt(Box.ComputeSquaredDistanceToPoint(P)); }
	double Distance(const FBox& A, const FBox& B) { return FVector::Max(FVector::Max(A.Min - B.Max, B.Min - A.Max), FVector::ZeroVector).Size(); }
	bool Overlap(const FBox& A, const FBox& B) { return (FVector::Min(A.Max, B.Max) - FVector::Max(A.Min, B.Min)).GetMin() > 0.001; }

	// The axis something flies along, or -1 if it flies at a slant.
	int32 AxisOf(const FVector& Way)
	{
		return FMath::Abs(Way.X) > 0.001 && FMath::Abs(Way.Y) < 0.001 && FMath::Abs(Way.Z) < 0.001 ? 0
			: FMath::Abs(Way.Y) > 0.001 && FMath::Abs(Way.X) < 0.001 && FMath::Abs(Way.Z) < 0.001 ? 1 : -1;
	}

	FBox BoxAlong(const FVector& Middle, const FVector& Size, int32 Axis)
	{
		FVector Half(Size.Y / 2, Size.Y / 2, Size.Z / 2);
		Half[Axis] = Size.X / 2;
		return FBox(Middle - Half, Middle + Half);
	}

	FBox BoxOf(const FGiant& Giant) { return BoxAlong(Giant.Position, Of(Giant.Vehicle).Size, FMath::Max(0, AxisOf(Giant.Velocity))); }

	FBox BoxOf(const FMarker& Marker)
	{
		FMarker Straight = Marker;
		// A crooked one turns inside a box as long as itself both ways
		const double Long = Marker.bCrooked ? FVector2D(Marker.Size).GetMax() : 0;
		Straight.Size.X = FMath::Max(Straight.Size.X, Long);
		Straight.Size.Y = FMath::Max(Straight.Size.Y, Long);
		return BoxAlong(Marker.Position, Straight.Size, FMath::Abs(Marker.Facing.X) > FMath::Abs(Marker.Facing.Y) ? 0 : 1);
	}

	// ---- What stands still ----

	struct FThings
	{
		TArray<FBox> Towers;
		TArray<FBox> Others; // Billboards, signs, walkways and cables
		TArray<FMarker> Markers;
	};

	// Blocks are asked for when they are first needed, and then kept.
	struct FCity
	{
		const FSettings& Settings;
		const FLookSettings& Look;
		TMap<FBlock, TUniquePtr<FThings>> Blocks;

		explicit FCity(const FLoaded& L) : Settings(L.Settings), Look(L.Look) {}

		const FThings& At(const FBlock& Block)
		{
			TUniquePtr<FThings>& Found = Blocks.FindOrAdd(Block);
			if (!Found)
			{
				Found = MakeUnique<FThings>();
				for (const FTower& Tower : TowersIn(Block, Settings)) { Found->Towers.Add(BoxOf(Tower)); }
				for (const FBoard& Board : BoardsIn(Block, Settings, Look)) { Found->Others.Add(Board.Box); }
				for (const FBoard& Sign : SignsIn(Block, Settings, Look)) { Found->Others.Add(Sign.Box); }
				for (const FLink& Link : LinksIn(Block, Settings, Look)) { Found->Others.Add(Link.Box); }
				Found->Markers = MarkersIn(Block, Settings, Look);
			}
			return *Found;
		}

		// Every block that could hold something touching this box. A link may start one block to the west or south.
		void Around(const FBox& Box, TFunctionRef<void(const FThings&)> Do)
		{
			const FBlock From = BlockAt(Box.Min, Settings);
			const FBlock To = BlockAt(Box.Max, Settings);
			for (int32 X = From.X - 1; X <= To.X; ++X)
				for (int32 Y = From.Y - 1; Y <= To.Y; ++Y)
					for (int32 Z = From.Z; Z <= To.Z; ++Z)
						Do(At({X, Y, Z}));
		}

		// Whether a tower is between two points.
		bool Blocked(const FVector& From, const FVector& To)
		{
			const FVector Way = To - From;
			const int32 Steps = FMath::CeilToInt32(Way.Size() / 100);
			for (int32 I = 0; I < Steps; ++I)
			{
				const FVector A = From + Way * I / Steps;
				const FVector B = From + Way * (I + 1) / Steps;
				bool bHit = false;
				Around(FBox(FVector::Min(A, B), FVector::Max(A, B)), [&](const FThings& Things)
				{
					for (const FBox& Tower : Things.Towers)
					{
						bHit |= FMath::LineBoxIntersection(Tower, A, B, B - A);
					}
				});
				if (bHit)
				{
					return true;
				}
			}
			return false;
		}
	};

	// ---- Cameras and cabs ----

	struct FPath
	{
		EMode Mode;
		int32 Player;
		double Seconds; // As long as the longest recording that is normal
		const TCHAR* Name;
	};

	const FPath Paths[] = {
		{EMode::Busy, 0, 65, TEXT("busy")},
		{EMode::Drop, 0, 35, TEXT("drop")},
		{EMode::Split, 0, 65, TEXT("split, player 1")},
		{EMode::Split, 1, 65, TEXT("split, player 2")},
	};

	// From doc 11: the camera is 9 m behind and 2.5 m above the cab, and 14 m behind it in a drop.
	FVector CabOf(EMode Mode, const FCamera& C)
	{
		const FVector Up = FRotationMatrix::MakeFromXZ(C.Direction, FVector::UpVector).GetUnitAxis(EAxis::Z);
		return C.Position + C.Direction * (Mode == EMode::Drop ? 14.0 : 9.0) - Up * 2.5;
	}

	FVector CabForward(EMode Mode, const FCamera& C) { return Mode == EMode::Drop ? FVector(0.8, 0, -0.6) : C.Direction; }

	// The width of one player's picture for a height of 1. Two players share the screen side by side.
	double ShapeOfView(EMode Mode, EMachine Machine)
	{
		return (Machine == EMachine::Desktop ? 16.0 / 9 : 16.0 / 10) / (Mode == EMode::Split ? 2 : 1);
	}

	// Where a point is in the picture of one camera: from -1 to 1, left to right and bottom to top. Unreal keeps
	// the height of the view (AspectRatio_MaintainYFOV), so half a screen shows only half as much from side to side.
	bool InView(const FCamera& C, const FVector& P, double Shape, FVector2D& Place)
	{
		const FMatrix Axes = FRotationMatrix::MakeFromXZ(C.Direction, FVector::UpVector);
		const FVector To = P - C.Position;
		const double Ahead = To.Dot(Axes.GetUnitAxis(EAxis::X));
		const double Wide = FMath::Tan(FMath::DegreesToRadians(C.Fov / 2));
		const double High = Wide * 9 / 16;
		Place = FVector2D(To.Dot(Axes.GetUnitAxis(EAxis::Y)) / (High * Shape), To.Dot(Axes.GetUnitAxis(EAxis::Z)) / High) / Ahead;
		return Ahead > 0 && Place.GetAbsMax() < 1;
	}

	// The player's own cab covers the middle of the lower part of the picture.
	bool BehindOwnCab(const FVector2D& Place, double Shape) { return Place.Y < -0.3 && FMath::Abs(Place.X) * Shape < 0.4; }

	// ---- Following everything that moves ----

	struct FMoving
	{
		FBox Box;
		int32 Axis;
		double Way;
		int32 Index;
		EVehicle Vehicle;
	};

	struct FSeen
	{
		int32 Kinds[VehicleCount] = {}; // Cars of each kind, at every step
		double RealNear = 0;            // The average part of the near cars that are not Simple or Police
		int32 Giants = 0;               // At every step, within 400 m of a camera
	};

	// Checks every vehicle at its real size for one stretch of time. The steps are short enough that two
	// cannot pass through each other between them: head on they close 78 m/s, and the shortest ordinary
	// pair overlaps for 10.4 m. Skiffs are shorter, but lanes that go opposite ways are apart anyway.
	FSeen CheckWorld(FTally& Tally, FCity& City, EMode Mode, EMachine Machine, const FTrafficCounts& Counts, double From, double Seconds, const FLoaded& L)
	{
		constexpr double Step = 0.1;
		constexpr double LaneGap = 10;  // Between bumpers
		constexpr double GiantAir = 2;  // Between a giant and traffic
		const int32 Players = Mode == EMode::Split ? 2 : 1;
		const int32 Each = Counts.Near + Counts.Simple;
		const int32 Steps = FMath::RoundToInt32(Seconds / Step);
		TArray<FVehicleCar> Before;
		FSeen Seen;
		for (int32 I = 0; I <= Steps; ++I)
		{
			const double Time = From + I * Step;
			const TArray<FGiant> Giants = GiantsAt(Time, Machine, L.Settings, L.Look);
			const TArray<FDrone> Drones = DronesAt(Time, Giants, L.Settings, L.Look);
			TArray<FVehicleCar> Now;
			TArray<FMoving> Moving;
			TArray<FCamera> Cameras;
			for (int32 Player = 0; Player < Players; ++Player)
			{
				const FCamera C = CameraAt(Mode, Time, Player, L.Settings);
				Cameras.Add(C);
				int32 Real = 0;
				for (int32 Car = 0; Car < Each; ++Car)
				{
					const FViewer Viewer{C.Position, C.Velocity};
					const FVehicleCar V = VehicleAt(Car, Time, Viewer, Counts, PoliceEach, L.Settings, L.Look);
					const FTrafficCar Plain = TrafficAt(Car, Time, Viewer, Counts, L.Settings);
					PASS_CHECK(Tally, V.Car.Position == Plain.Position && V.Car.Velocity == Plain.Velocity && V.Car.Trip == Plain.Trip, TEXT("Car %d is not where TrafficAt says at %.1f s"), Car, Time);
					PASS_CHECK(Tally, int32(V.Vehicle) < FirstGiant, TEXT("Car %d is a giant"), Car);
					if (int32(V.Vehicle) >= FirstGiant)
					{
						return Seen;
					}
					const int32 Layer = LayerOf(V.Car.Position.Z);
					PASS_CHECK(Tally, MayFly(V.Vehicle, Layer), TEXT("Car %d is a %s in the %s at %.1f s"), Car, Of(V.Vehicle).Name, LayerNames[Layer], Time);
					PASS_CHECK(Tally, (V.Vehicle == EVehicle::Police) == (Car < PoliceEach), TEXT("Car %d has the wrong police at %.1f s: the first %d are police"), Car, Time, PoliceEach);
					PASS_CHECK(Tally, V.Paint >= 0 && V.Paint < PaintCount, TEXT("Car %d has paint %d"), Car, V.Paint);
					const int32 Axis = AxisOf(V.Car.Velocity);
					PASS_CHECK(Tally, Axis >= 0, TEXT("Car %d does not fly along a canyon at %.1f s"), Car, Time);
					++Seen.Kinds[int32(V.Vehicle)];
					Real += Car < Counts.Near && V.Vehicle != EVehicle::Simple && V.Vehicle != EVehicle::Police;
					Moving.Add({BoxAlong(V.Car.Position, Of(V.Vehicle).Size, FMath::Max(0, Axis)), FMath::Max(0, Axis), V.Car.Velocity[FMath::Max(0, Axis)] > 0 ? 1.0 : -1.0, Now.Num(), V.Vehicle});
					Now.Add(V);
				}
				Seen.RealNear += double(Real) / FMath::Max(1, Counts.Near) / (Steps + 1) / Players;
			}

			for (int32 Car = 0; Car < Now.Num(); ++Car)
			{
				const FBox& Box = Moving[Car].Box;
				if (I > 0 && Now[Car].Car.Trip == Before[Car].Car.Trip)
				{
					PASS_CHECK(Tally, Now[Car].Vehicle == Before[Car].Vehicle && Now[Car].Paint == Before[Car].Paint, TEXT("Car %d turns into another vehicle in one trip at %.1f s"), Car, Time);
				}
				City.Around(Box, [&](const FThings& Things)
				{
					for (const FBox& Tower : Things.Towers)
					{
						PASS_CHECK(Tally, !Overlap(Box, Tower), TEXT("Car %d (%d) is in a tower at %.1f s: %s"), Car, int32(Moving[Car].Vehicle), Time, *Box.ToString());
					}
					for (const FBox& Other : Things.Others)
					{
						PASS_CHECK(Tally, !Overlap(Box, Other), TEXT("Car %d (%d) flies through an advert, walkway or cable at %.1f s: %s"), Car, int32(Moving[Car].Vehicle), Time, *Other.ToString());
					}
					for (const FMarker& Marker : Things.Markers)
					{
						if (Marker.Kind == EMarker::EdgeLight || Marker.Kind == EMarker::JunctionSign)
						{
							PASS_CHECK(Tally, !Overlap(Box, BoxOf(Marker)), TEXT("Car %d flies through an edge light or a sign at %.1f s: %s"), Car, Time, *Marker.Position.ToString());
						}
					}
				});
				for (const FCamera& C : Cameras)
				{
					// Three balls along the cab cover it: sqrt(1.2^2 + 0.95^2 + 0.9^2) = 1.78.
					for (const double Along : {-1.7, 0.0, 1.7})
					{
						PASS_CHECK(Tally, Distance(Box, CabOf(Mode, C) + CabForward(Mode, C) * Along) > 1.78, TEXT("Car %d (%d) hits a player's cab at %.1f s"), Car, int32(Moving[Car].Vehicle), Time);
					}
				}
				for (const FGiant& Giant : Giants)
				{
					PASS_CHECK(Tally, Distance(Box, BoxOf(Giant)) >= GiantAir, TEXT("Car %d is %.1f m from a giant at %.1f s, near %s"), Car, Distance(Box, BoxOf(Giant)), Time, *Giant.Position.ToString());
				}
				for (const FDrone& Drone : Drones)
				{
					PASS_CHECK(Tally, Distance(Box, Drone.Position) > 1.22, TEXT("Car %d hits a drone at %.1f s, near %s"), Car, Time, *Drone.Position.ToString());
				}
			}
			for (const FGiant& Giant : Giants)
			{
				for (const FCamera& C : Cameras)
				{
					Seen.Giants += Distance(BoxOf(Giant), C.Position) <= 400;
				}
			}

			// Lowest first, so that each is compared only with those at its own height.
			Moving.Sort([](const FMoving& A, const FMoving& B) { return A.Box.Min.Z < B.Box.Min.Z; });
			for (int32 A = 0; A < Moving.Num(); ++A)
			{
				for (int32 B = A + 1; B < Moving.Num() && Moving[B].Box.Min.Z < Moving[A].Box.Max.Z; ++B)
				{
					const FMoving& M = Moving[A];
					const FMoving& N = Moving[B];
					PASS_CHECK(Tally, !Overlap(M.Box, N.Box), TEXT("Cars %d and %d (%d and %d) are in each other at %.1f s, near %s"), M.Index, N.Index, int32(M.Vehicle), int32(N.Vehicle), Time, *M.Box.GetCenter().ToString());
					const int32 Side = 1 - M.Axis;
					if (M.Axis == N.Axis && M.Way == N.Way && M.Box.Min[Side] < N.Box.Max[Side] && N.Box.Min[Side] < M.Box.Max[Side])
					{
						const double Between = FMath::Max(M.Box.Min[M.Axis] - N.Box.Max[M.Axis], N.Box.Min[M.Axis] - M.Box.Max[M.Axis]);
						PASS_CHECK(Tally, Between >= LaneGap - 0.001, TEXT("Cars %d and %d (%d and %d) in one lane are %.1f m apart at %.1f s"), M.Index, N.Index, int32(M.Vehicle), int32(N.Vehicle), Between, Time);
					}
				}
			}
			Before = MoveTemp(Now);
		}
		return Seen;
	}

	// The part of this check that no empty answer passes: every kind that may fly here is really there.
	void CheckKinds(FTally& Tally, const FSeen& Seen, const TArray<int32>& Layers, const TCHAR* Where)
	{
		for (int32 Kind = 0; Kind < FirstGiant; ++Kind)
		{
			bool bAllowed = false;
			for (const int32 Layer : Layers)
			{
				bAllowed |= MayFly(EVehicle(Kind), Layer);
			}
			PASS_CHECK(Tally, !bAllowed || Seen.Kinds[Kind] > 0, TEXT("%s: there is never a %s (kind %d)"), Where, Of(EVehicle(Kind)).Name, Kind);
		}
		PASS_CHECK(Tally, Seen.RealNear >= 0.2, TEXT("%s: only %.0f%% of the near traffic is new vehicles, not 20%% or more"), Where, Seen.RealNear * 100);
	}

#define PASS_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "CabTest.Pass2." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

	// ---- Settings ----

	PASS_TEST(FPass2Settings, "Settings.FileHoldsDocValues")
	bool FPass2Settings::RunTest(const FString&)
	{
		FSettings S;
		FLookSettings L;
		FString Error;
		TestTrue(TEXT("scene.json loads"), LoadSettings(SettingsPath(), S, Error) && LoadLookSettings(SettingsPath(), L, Error));
		TestEqual(TEXT("The error"), Error, FString());
		// From the traffic doc and content/tuning.json: giants and lane_markers.
		const struct { const TCHAR* Key; double Found; double Right; } Keys[] = {
			{TEXT("middles_cabs"), S.MiddlesCabs, 0.1}, {TEXT("other_cabs"), S.OtherCabs, 0.05},
			{TEXT("giant_speed_kmh"), S.GiantSpeedKmh, 40}, {TEXT("desktop_giants"), double(S.DesktopGiants), 3}, {TEXT("deck_giants"), double(S.DeckGiants), 2},
			{TEXT("giant_clear_side_m"), S.GiantClearSide, 15}, {TEXT("giant_clear_above_m"), S.GiantClearAbove, 10}, {TEXT("giant_drones"), double(S.GiantDrones), 12},
			{TEXT("marker_edge_every_m"), L.MarkerEdgeEvery, 25}, {TEXT("marker_arrow_every_m"), L.MarkerArrowEvery, 100},
			{TEXT("marker_sign_before_m"), L.MarkerSignBefore, 150}, {TEXT("marker_fade_in_m"), L.MarkerFadeIn, 300},
		};
		for (const auto& Key : Keys)
		{
			TestEqual(Key.Key, Key.Found, Key.Right);
		}
		TestTrue(FString::Printf(TEXT("marker_pulse_s is %g, a calm pulse of 0.5 to 5 s"), L.MarkerPulse), L.MarkerPulse >= 0.5 && L.MarkerPulse <= 5);
		return true;
	}

	// ---- Vehicles ----

	PASS_TEST(FPass2Facts, "Vehicles.FactsMatchTheirPacks")
	bool FPass2Facts::RunTest(const FString&)
	{
		TestEqual(TEXT("Vehicles"), int32(UE_ARRAY_COUNT(Known)), VehicleCount);
		int32 Files = 0;
		for (const FKnown& Right : Known)
		{
			const FVehicleInfo& Info = VehicleInfo(Right.Vehicle);
			const FString What = FString::Printf(TEXT("Vehicle %d %s: "), int32(Right.Vehicle), Right.Name);
			TestEqual(What + TEXT("name"), FString(Info.Name), FString(Right.Name));
			TestEqual(What + TEXT("pack"), FString(Info.Pack), FString(Right.Pack));
			TestTrue(What + TEXT("size is ") + Info.Size.ToString(), Info.Size.Equals(Right.Size, 0.001));
			TestEqual(What + TEXT("model"), VehicleFile(Right.Vehicle, false, TEXT("F")), FString(Right.File));
			TestEqual(What + TEXT("simple model"), VehicleFile(Right.Vehicle, true, TEXT("F")), FString(Right.Simple));

			// The packs are in the same repository, so a change there shows here.
			FString Text;
			TSharedPtr<FJsonObject> Json;
			const FString Path = FPaths::ProjectDir() / TEXT("../../vehicles") / Right.Pack / TEXT("vehicles") / Right.Name / TEXT("vehicle.json");
			if (*Right.Name == 0 || !FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json))
			{
				continue;
			}
			++Files;
			const TArray<TSharedPtr<FJsonValue>>& Size = Json->GetArrayField(TEXT("size_m"));
			TestTrue(What + TEXT("size in vehicle.json"), Info.Size.Equals(FVector(Size[2]->AsNumber(), Size[0]->AsNumber(), Size[1]->AsNumber()), 0.001));
			const TArray<TSharedPtr<FJsonValue>>* Layers = nullptr;
			if (Json->TryGetArrayField(TEXT("layers"), Layers))
			{
				for (int32 Layer = 0; Layer < 5; ++Layer)
				{
					const bool bListed = Layers->ContainsByPredicate([&](const TSharedPtr<FJsonValue>& Value) { return Value->AsString().Equals(LayerNames[Layer], ESearchCase::IgnoreCase); });
					TestEqual(What + TEXT("flies in the ") + LayerNames[Layer] + TEXT(" by vehicle.json"), FliesIn(Right.Vehicle, ELayer(Layer)), bListed);
				}
			}
		}
		if (Files == 0)
		{
			AddInfo(TEXT("The vehicle packs are not beside this project, so they were not compared"));
		}
		return true;
	}

	PASS_TEST(FPass2Layers, "Vehicles.EachKeepsToItsLayers")
	bool FPass2Layers::RunTest(const FString&)
	{
		for (const FKnown& Right : Known)
		{
			for (int32 Layer = 0; Layer < 5; ++Layer)
			{
				TestEqual(FString::Printf(TEXT("Vehicle %d %s in the %s"), int32(Right.Vehicle), Right.Name, LayerNames[Layer]), FliesIn(Right.Vehicle, ELayer(Layer)), MayFly(Right.Vehicle, Layer));
			}
		}
		return true;
	}

	PASS_TEST(FPass2Mix, "Vehicles.AGoodMixInEveryLayer")
	bool FPass2Mix::RunTest(const FString&)
	{
		FLoaded L;
		FTally Tally(*this);
		int32 Kinds[5][VehicleCount] = {};
		int32 Paints[PaintCount] = {};
		int32 All[5] = {};
		// Four cities, because one city has only some hundreds of different places for cars.
		for (int32 Seed = 2165; Seed < 2169; ++Seed)
		{
			L.Settings.Seed = Seed;
			for (double Height = 50; Height < 3500; Height += 150)
			{
				for (const FVector2D& Place : {FVector2D(0, 125), FVector2D(-1125, 750)})
				{
					for (int32 Car = 0; Car < 580; ++Car)
					{
						const FVehicleCar V = VehicleAt(Car, 10, {FVector(Place, Height), FVector::ZeroVector}, {80, 500}, 0, L.Settings, L.Look);
						const int32 Layer = LayerOf(V.Car.Position.Z);
						const int32 Kind = FMath::Min(int32(V.Vehicle), VehicleCount - 1);
						++Kinds[Layer][Kind];
						++All[Layer];
						Paints[FMath::Clamp(V.Paint, 0, PaintCount - 1)] += V.Vehicle == EVehicle::Simple;
						PASS_CHECK(Tally, Kind < FirstGiant && MayFly(EVehicle(Kind), Layer), TEXT("A %s flies in the %s"), Of(EVehicle(Kind)).Name, LayerNames[Layer]);
					}
				}
			}
		}
		for (int32 Layer = 0; Layer < 5; ++Layer)
		{
			const auto Part = [&](EVehicle Vehicle) { return double(Kinds[Layer][int32(Vehicle)]) / FMath::Max(1, All[Layer]); };
			PASS_CHECK(Tally, All[Layer] > 5000, TEXT("Only %d cars in the %s"), All[Layer], LayerNames[Layer]);
			for (int32 Kind = int32(EVehicle::Diadem); Kind < FirstGiant; ++Kind)
			{
				PASS_CHECK(Tally, !MayFly(EVehicle(Kind), Layer) || Part(EVehicle(Kind)) >= 0.01, TEXT("In the %s only %.2f%% of the traffic is a %s"), LayerNames[Layer], Part(EVehicle(Kind)) * 100, Of(EVehicle(Kind)).Name);
			}
			PASS_CHECK(Tally, Part(EVehicle::Simple) >= 0.1, TEXT("In the %s only %.0f%% are the simple cars"), LayerNames[Layer], Part(EVehicle::Simple) * 100);
			// One in ten in the Middles is another cab, one in twenty in the other layers above the Sump.
			const double Cabs = Part(EVehicle::Cab);
			const double Least = Layer == 0 ? 0 : Layer == 2 ? 0.07 : 0.03;
			const double Most = Layer == 0 ? 0 : Layer == 2 ? 0.13 : 0.07;
			PASS_CHECK(Tally, Cabs >= Least && Cabs <= Most, TEXT("In the %s %.1f%% of the traffic is other cabs, not %.0f to %.0f%%"), LayerNames[Layer], Cabs * 100, Least * 100, Most * 100);
		}
		int32 Simple = 0;
		for (const int32 Count : Paints)
		{
			Simple += Count;
		}
		for (int32 Paint = 0; Paint < PaintCount; ++Paint)
		{
			PASS_CHECK(Tally, Paints[Paint] > 0.3 * Simple / PaintCount, TEXT("Only %d of %d simple cars have paint %d"), Paints[Paint], Simple, Paint);
		}
		return Tally.Finish();
	}

	// ---- No two things in one place ----

	PASS_TEST(FPass2BusyTraffic, "Traffic.RealSizesFitOnTheBusyFlight")
	bool FPass2BusyTraffic::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		const FSeen Seen = CheckWorld(Tally, City, EMode::Busy, EMachine::Desktop, {80, 500}, 0, 120, L);
		CheckKinds(Tally, Seen, {3}, TEXT("Busy"));
		PASS_CHECK(Tally, Seen.Giants > 0, TEXT("No giant comes within 400 m of the busy flight, so its room was not checked"));
		CheckWorld(Tally, City, EMode::Busy, EMachine::Desktop, {80, 500}, 3600, 60, L);
		CheckWorld(Tally, City, EMode::Busy, EMachine::Desktop, {80, 500}, 86400, 30, L);
		CheckWorld(Tally, City, EMode::Busy, EMachine::SteamDeck, {40, 200}, 0, 65, L);
		return Tally.Finish();
	}

	PASS_TEST(FPass2DropTraffic, "Traffic.RealSizesFitInTheDrop")
	bool FPass2DropTraffic::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		CheckKinds(Tally, CheckWorld(Tally, City, EMode::Drop, EMachine::Desktop, {80, 500}, 0, 35, L), {0, 1, 2, 3, 4}, TEXT("Drop"));
		CheckWorld(Tally, City, EMode::Drop, EMachine::SteamDeck, {40, 200}, 0, 35, L);
		return Tally.Finish();
	}

	PASS_TEST(FPass2SplitTraffic, "Traffic.RealSizesFitForBothPlayers")
	bool FPass2SplitTraffic::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		CheckKinds(Tally, CheckWorld(Tally, City, EMode::Split, EMachine::Desktop, {40, 250}, 0, 90, L), {1, 2, 3}, TEXT("Split"));
		return Tally.Finish();
	}

	// ---- Giants ----

	PASS_TEST(FPass2GiantRoute, "Giants.SlowStraightAndNeverStopping")
	bool FPass2GiantRoute::RunTest(const FString&)
	{
		const FLoaded L;
		FTally Tally(*this);
		constexpr double Step = 0.1;
		TArray<FGiant> Before;
		int32 Kinds = 0;
		for (int32 I = 0; I <= 9000; ++I) // Fifteen minutes: every start of the busy loop meets every place of a giant
		{
			const double Time = I * Step;
			const TArray<FGiant> Now = GiantsAt(Time, EMachine::Desktop, L.Settings, L.Look);
			const TArray<FGiant> Deck = GiantsAt(Time, EMachine::SteamDeck, L.Settings, L.Look);
			PASS_CHECK(Tally, Now.Num() > 0 && (I == 0 || Now.Num() == Before.Num()), TEXT("There are %d giants at %.1f s"), Now.Num(), Time);
			PASS_CHECK(Tally, Deck.Num() > 0, TEXT("The Steam Deck has no giants at %.1f s"), Time);
			for (const FGiant& Giant : Deck)
			{
				PASS_CHECK(Tally, Now.ContainsByPredicate([&](const FGiant& Other) { return Other.Vehicle == Giant.Vehicle && Other.Position == Giant.Position; }), TEXT("The Steam Deck has a giant of its own at %.1f s, so the lanes are not clear for it"), Time);
			}
			for (int32 G = 0; G < Now.Num(); ++G)
			{
				const FGiant& Giant = Now[G];
				PASS_CHECK(Tally, IsGiant(Giant.Vehicle), TEXT("Giant %d is vehicle %d"), G, int32(Giant.Vehicle));
				if (!IsGiant(Giant.Vehicle))
				{
					return Tally.Finish();
				}
				Kinds |= 1 << int32(Giant.Vehicle);
				const FBox Box = BoxOf(Giant);
				PASS_CHECK(Tally, MayFly(Giant.Vehicle, LayerOf(Giant.Position.Z)), TEXT("A %s flies in the %s"), Of(Giant.Vehicle).Name, LayerNames[LayerOf(Giant.Position.Z)]);
				PASS_CHECK(Tally, AxisOf(Giant.Velocity) >= 0 && FMath::IsNearlyEqual(Giant.Velocity.Size(), 40 * Kmh, 0.001), TEXT("Giant %d flies at %s m/s at %.1f s, not 11.1 along a canyon"), G, *Giant.Velocity.ToString(), Time);
				if (I > 0 && Before[G].Trip == Giant.Trip)
				{
					PASS_CHECK(Tally, Before[G].Vehicle == Giant.Vehicle && Before[G].Velocity == Giant.Velocity && (Giant.Position - Before[G].Position - Giant.Velocity * Step).Size() < 0.01,
						TEXT("Giant %d turns, stops or jumps at %.1f s in one trip"), G, Time);
				}
				else if (I > 0)
				{
					for (const FPath& Path : Paths)
					{
						for (const FBox& Place : {BoxOf(Before[G]), Box})
						{
							PASS_CHECK(Tally, Distance(Place, CameraAt(Path.Mode, Time, Path.Player, L.Settings).Position) > 800, TEXT("Giant %d appears or disappears near a camera (%s) at %.1f s"), G, Path.Name, Time);
						}
					}
				}
				for (int32 Other = 0; Other < G; ++Other)
				{
					PASS_CHECK(Tally, Distance(Box, BoxOf(Now[Other])) >= 10, TEXT("Giants %d and %d are %.1f m apart at %.1f s"), G, Other, Distance(Box, BoxOf(Now[Other])), Time);
				}
			}
			Before = Now;
		}
		PASS_CHECK(Tally, FMath::CountBits64(uint64(Kinds)) >= 3, TEXT("There are only %d kinds of giant"), int32(FMath::CountBits64(uint64(Kinds))));
		PASS_CHECK(Tally, (Kinds & 1 << int32(EVehicle::Apiary)) != 0, TEXT("There is no Apiary, the one with the drones"));
		return Tally.Finish();
	}

	PASS_TEST(FPass2GiantClear, "Giants.TouchNothing")
	bool FPass2GiantClear::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		int32 Giants = 0;
		for (double Time = 0; Time <= 900; Time += 0.25) // 2.8 m a step
		{
			TArray<FVector, TInlineAllocator<8>> Eyes; // Every camera, and the nose and tail of every cab
			for (const FPath& Path : Paths)
			{
				if (Path.Mode == EMode::Drop && Time > Path.Seconds)
				{
					continue; // The recording is over
				}
				const FCamera C = CameraAt(Path.Mode, Time, Path.Player, L.Settings);
				Eyes.Add(C.Position);
				Eyes.Add(CabOf(Path.Mode, C) + CabForward(Path.Mode, C) * 2.6);
				Eyes.Add(CabOf(Path.Mode, C) - CabForward(Path.Mode, C) * 2.6);
			}
			for (const FGiant& Giant : GiantsAt(Time, EMachine::Desktop, L.Settings, L.Look))
			{
				if (!IsGiant(Giant.Vehicle))
				{
					continue; // The test above says so
				}
				++Giants;
				const FBox Box = BoxOf(Giant);
				for (const FVector& Eye : Eyes)
				{
					PASS_CHECK(Tally, Distance(Box, Eye) >= 7, TEXT("A giant is %.1f m from a camera or cab at %.2f s"), Distance(Box, Eye), Time);
				}
				const FVector Air = AxisOf(Giant.Velocity) == 0 ? FVector(0, 15, 10) : FVector(15, 0, 10);
				const FBox Room(Box.Min - Air, Box.Max + Air);
				City.Around(Room, [&](const FThings& Things)
				{
					for (const FBox& Tower : Things.Towers)
					{
						PASS_CHECK(Tally, !Overlap(Room, Tower), TEXT("A giant at %s has less than 15 m beside it or 10 m above and below it: the tower %s"), *Giant.Position.ToString(), *Tower.ToString());
					}
					for (const FBox& Other : Things.Others)
					{
						PASS_CHECK(Tally, !Overlap(Room, Other), TEXT("A giant at %s has less than 15 m beside it or 10 m above and below it: the advert, walkway or cable %s"), *Giant.Position.ToString(), *Other.ToString());
					}
					for (const FMarker& Marker : Things.Markers)
					{
						PASS_CHECK(Tally, !Overlap(Box, BoxOf(Marker)), TEXT("A giant flies through a lane marker at %s"), *Marker.Position.ToString());
					}
				});
			}
		}
		PASS_CHECK(Tally, Giants > 0, TEXT("There are no giants to check"));
		return Tally.Finish();
	}

	PASS_TEST(FPass2GiantNumber, "Giants.NeverTooManyNearby")
	bool FPass2GiantNumber::RunTest(const FString&)
	{
		const FLoaded L;
		FTally Tally(*this);
		int32 Most[2] = {};
		for (double Time = 0; Time <= 900; Time += 0.5)
		{
			for (int32 Machine = 0; Machine < 2; ++Machine)
			{
				const TArray<FGiant> Giants = GiantsAt(Time, EMachine(Machine), L.Settings, L.Look);
				for (const FPath& Path : Paths)
				{
					const FVector Eye = CameraAt(Path.Mode, Time, Path.Player, L.Settings).Position;
					int32 Near = 0;
					for (const FGiant& Giant : Giants)
					{
						Near += IsGiant(Giant.Vehicle) && Distance(BoxOf(Giant), Eye) <= 800;
					}
					Most[Machine] = FMath::Max(Most[Machine], Near);
					PASS_CHECK(Tally, Near <= (Machine == 0 ? 3 : 2), TEXT("%d giants are within 800 m of a camera (%s) at %.1f s, on machine %d"), Near, Path.Name, Time, Machine);
				}
			}
		}
		PASS_CHECK(Tally, Most[0] > 0 && Most[1] > 0, TEXT("No giant ever comes within 800 m of a camera: %d on the desktop, %d on the Steam Deck"), Most[0], Most[1]);
		return Tally.Finish();
	}

	PASS_TEST(FPass2GiantSeen, "Giants.ClearlySeenInEveryMode")
	bool FPass2GiantSeen::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		constexpr double Step = 0.1;
		for (const EMachine Machine : {EMachine::Desktop, EMachine::SteamDeck})
		{
			double Seen[4] = {}; // Seconds, for each path
			double Large[4] = {}; // Seconds when it is also within 110 m and not behind the player's own cab, so that it is large in the picture
			double Closest = 1e9;
			for (int32 P = 0; P < 4; ++P)
			{
				const double Shape = ShapeOfView(Paths[P].Mode, Machine);
				for (double Time = 0; Time <= Paths[P].Seconds; Time += Step)
				{
					const FCamera C = CameraAt(Paths[P].Mode, Time, Paths[P].Player, L.Settings);
					bool bSeen = false, bLarge = false;
					for (const FGiant& Giant : GiantsAt(Time, Machine, L.Settings, L.Look))
					{
						if (!IsGiant(Giant.Vehicle))
						{
							continue;
						}
						const double Away = Distance(BoxOf(Giant), C.Position);
						Closest = P == 0 ? FMath::Min(Closest, Away) : Closest;
						// Its middle and one end are in the picture with no tower in front, it is less than 400 m
						// away, and at least two fifths of its light comes through the fog.
						const FVector End = Giant.Velocity.GetSafeNormal() * Of(Giant.Vehicle).Size.X * 0.45;
						FVector2D Place, Other;
						const auto Shows = [&](const FVector& Point, FVector2D& At) { return InView(C, Point, Shape, At) && !City.Blocked(C.Position, Point); };
						const bool bThis = Away < 400 && SeenThrough(C.Position, Giant.Position, L.Look) >= 0.4 && Shows(Giant.Position, Place) && (Shows(Giant.Position + End, Other) || Shows(Giant.Position - End, Other));
						bSeen |= bThis;
						bLarge |= bThis && Away <= 110 && !BehindOwnCab(Place, Shape);
					}
					Seen[P] += bSeen ? Step : 0;
					Large[P] += bLarge ? Step : 0;
				}
			}
			const TCHAR* Which = Machine == EMachine::Desktop ? TEXT("desktop") : TEXT("Steam Deck");
			TestTrue(FString::Printf(TEXT("%s, busy: a giant is clearly seen for %.1f s, at least 3"), Which, Seen[0]), Seen[0] >= 3);
			TestTrue(FString::Printf(TEXT("%s, drop: a giant is clearly seen for %.1f s, at least 1.5"), Which, Seen[1]), Seen[1] >= 1.5);
			TestTrue(FString::Printf(TEXT("%s, split: a giant is clearly seen for %.1f and %.1f s, at least 3 for one player"), Which, Seen[2], Seen[3]), FMath::Max(Seen[2], Seen[3]) >= 3);
			TestTrue(FString::Printf(TEXT("%s, split: a giant is large in the picture for %.1f and %.1f s, at least 2 for one player"), Which, Large[2], Large[3]), FMath::Max(Large[2], Large[3]) >= 2);
			TestTrue(FString::Printf(TEXT("%s: the busy flight passes a giant at %.1f m, 60 or less"), Which, Closest), Closest <= 60);
		}
		return true;
	}

	// ---- Drones ----

	PASS_TEST(FPass2Pads, "Drones.PadsAreWhereTheReadmeSays")
	bool FPass2Pads::RunTest(const FString&)
	{
		// From tools/vehicles/freight/README.md. A Skiff's origin is its underside, 6.58 m above the Apiary's
		// underside. The Apiary is 15.39 m high and a Skiff 0.866: 6.58 - 7.695 + 0.433.
		const double Stations[] = {-16.45, -10, -3.55, 2.9, 9.35, 15.8};
		for (int32 Pad = 0; Pad < 12; ++Pad)
		{
			const FVector Right(Stations[Pad % 6], Pad < 6 ? 4.5198 : -4.5198, -0.682);
			TestTrue(FString::Printf(TEXT("Pad %d is at %s, not %s"), Pad, *PadPlace(Pad).ToString(), *Right.ToString()), PadPlace(Pad).Equals(Right, 0.001));
		}
		return true;
	}

	PASS_TEST(FPass2Drones, "Drones.LeaveAndComeBackWithoutTouchingAnything")
	bool FPass2Drones::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		constexpr double Step = 0.05;
		constexpr double Round = 1.14; // A ball round a Skiff, on its side: half of sqrt(1.947^2 + 1.177^2)
		const double Stations[] = {-16.45, -10, -3.55, 2.9, 9.35, 15.8};
		struct FTrip
		{
			int32 Left = 0;
			int32 Back = 0;
			int32 Windows = 0;
			bool bAtWindow = false;
			double Furthest = 0;
		};
		TMap<int32, FTrip> Trips; // By giant and pad
		TMap<int32, FDrone> Before;
		TArray<FGiant> GiantsBefore;
		for (int32 I = 0; I <= 6000; ++I) // Five minutes
		{
			const double Time = I * Step;
			const TArray<FGiant> Giants = GiantsAt(Time, EMachine::Desktop, L.Settings, L.Look);
			const TArray<FDrone> Drones = DronesAt(Time, Giants, L.Settings, L.Look);
			TMap<int32, int32> Each;
			TMap<int32, FDrone> Now;
			TArray<FVector, TInlineAllocator<8>> Eyes;
			for (const FPath& Path : Paths)
			{
				if (Path.Mode != EMode::Drop || Time <= Path.Seconds)
				{
					const FCamera C = CameraAt(Path.Mode, Time, Path.Player, L.Settings);
					Eyes.Add(C.Position);
					Eyes.Add(CabOf(Path.Mode, C));
				}
			}
			for (const FDrone& Drone : Drones)
			{
				const bool bGood = Giants.IsValidIndex(Drone.Giant) && Giants[Drone.Giant].Vehicle == EVehicle::Apiary && Drone.Pad >= 0 && Drone.Pad < 12;
				PASS_CHECK(Tally, bGood, TEXT("A drone belongs to giant %d and pad %d, which is not a pad of an Apiary"), Drone.Giant, Drone.Pad);
				if (!bGood)
				{
					return Tally.Finish();
				}
				const FGiant& Giant = Giants[Drone.Giant];
				const int32 Key = Drone.Giant * 100 + Drone.Pad;
				++Each.FindOrAdd(Drone.Giant);
				PASS_CHECK(Tally, !Now.Contains(Key), TEXT("Two drones have pad %d"), Drone.Pad);
				Now.Add(Key, Drone);
				FTrip& Trip = Trips.FindOrAdd(Key);

				// As the giant sees it: forward, right and up. Right is y when forward is x, as in Unreal.
				const FVector Ahead = Giant.Velocity.GetSafeNormal();
				const FVector Right(-Ahead.Y, Ahead.X, 0);
				const FVector From = Drone.Position - Giant.Position;
				const FVector Local(From.Dot(Ahead), From.Dot(Right), From.Z);
				const double Side = Drone.Pad < 6 ? 1 : -1;
				const FVector Pad(Stations[Drone.Pad % 6], Side * 4.5198, -0.682);
				if (Drone.bOnPad)
				{
					PASS_CHECK(Tally, Local.Equals(Pad, 0.05), TEXT("Drone %d says it is on its pad at %.2f s, but is %.2f m from it"), Drone.Pad, Time, FVector::Distance(Local, Pad));
					PASS_CHECK(Tally, Drone.Velocity.Equals(Giant.Velocity, 0.01), TEXT("Drone %d slides on its pad at %.2f s"), Drone.Pad, Time);
					PASS_CHECK(Tally, Drone.Facing.Equals(Right * Side, 0.01), TEXT("Drone %d does not face outwards on its pad at %.2f s"), Drone.Pad, Time);
				}
				else if (FMath::Abs(Local.X) < 21.25 + Round && FMath::Abs(Local.Y) < 6.92 + Round && FMath::Abs(Local.Z) < 7.695 + 0.433)
				{
					// Inside the outline of the giant it may only go straight out from its pad, or straight in.
					PASS_CHECK(Tally, FMath::Abs(Local.X - Pad.X) < 0.5 && Local.Y * Side > 4.5198 - 0.05 && Local.Z > Pad.Z - 0.05 && Local.Z < Pad.Z + 3, TEXT("Drone %d flies through its giant at %.2f s, at %s from its middle"), Drone.Pad, Time, *Local.ToString());
				}
				PASS_CHECK(Tally, FMath::IsNearlyEqual(Drone.Facing.Size(), 1.0, 0.001) && FMath::Abs(Drone.Facing.Z) < 0.001, TEXT("Drone %d faces %s"), Drone.Pad, *Drone.Facing.ToString());
				PASS_CHECK(Tally, Drone.Velocity.Size() <= 140 * Kmh, TEXT("Drone %d flies at %.0f km/h, faster than a police drone"), Drone.Pad, Drone.Velocity.Size() / Kmh);

				double Window = 1e9;
				const FBox Ball(Drone.Position - FVector(Round, Round, 0.433), Drone.Position + FVector(Round, Round, 0.433));
				City.Around(Ball.ExpandBy(4), [&](const FThings& Things)
				{
					for (const FBox& Tower : Things.Towers)
					{
						Window = FMath::Min(Window, Distance(Ball, Tower));
						PASS_CHECK(Tally, !Overlap(Ball, Tower), TEXT("Drone %d is in a tower at %.2f s"), Drone.Pad, Time);
					}
					for (const FBox& Other : Things.Others)
					{
						PASS_CHECK(Tally, !Overlap(Ball, Other), TEXT("Drone %d is in an advert, walkway or cable at %.2f s: %s"), Drone.Pad, Time, *Other.ToString());
					}
				});
				for (const FDrone& Other : Drones)
				{
					PASS_CHECK(Tally, &Other == &Drone || FVector::Distance(Other.Position, Drone.Position) > 2 * Round, TEXT("Drones %d and %d touch at %.2f s"), Drone.Pad, Other.Pad, Time);
				}
				for (int32 G = 0; G < Giants.Num(); ++G)
				{
					PASS_CHECK(Tally, G == Drone.Giant || !IsGiant(Giants[G].Vehicle) || Distance(BoxOf(Giants[G]), Drone.Position) > Round, TEXT("Drone %d hits another giant at %.2f s"), Drone.Pad, Time);
				}
				for (const FVector& Eye : Eyes)
				{
					PASS_CHECK(Tally, FVector::Distance(Eye, Drone.Position) > 4.2, TEXT("Drone %d is %.1f m from a camera or the middle of a cab at %.2f s"), Drone.Pad, FVector::Distance(Eye, Drone.Position), Time);
				}

				const FDrone* Last = Before.Find(Key);
				if (Last && GiantsBefore.IsValidIndex(Drone.Giant) && GiantsBefore[Drone.Giant].Trip == Giant.Trip)
				{
					const FVector Moved = Drone.Position - Last->Position;
					PASS_CHECK(Tally, (Moved - (Drone.Velocity + Last->Velocity) / 2 * Step).Size() < 0.2, TEXT("Drone %d jumps %.2f m at %.2f s"), Drone.Pad, Moved.Size(), Time);
					Trip.Left += Last->bOnPad && !Drone.bOnPad;
					Trip.Back += !Last->bOnPad && Drone.bOnPad;
				}
				Trip.Furthest = FMath::Max(Trip.Furthest, FVector::Distance(Local, Pad));
				Trip.Windows += Window <= 4 && !Trip.bAtWindow;
				Trip.bAtWindow = Window <= 4;
			}
			for (int32 G = 0; G < Giants.Num(); ++G)
			{
				const int32 Right = Giants[G].Vehicle == EVehicle::Apiary ? 12 : 0;
				PASS_CHECK(Tally, Each.FindRef(G) == Right, TEXT("Giant %d has %d drones, not %d"), G, Each.FindRef(G), Right);
			}
			Before = MoveTemp(Now);
			GiantsBefore = Giants;
		}
		PASS_CHECK(Tally, Trips.Num() >= 12, TEXT("There are only %d drones"), Trips.Num());
		int32 Windows = 0, Left = 0;
		for (const auto& [Key, Trip] : Trips)
		{
			PASS_CHECK(Tally, Trip.Left >= 2 && Trip.Back >= 2, TEXT("Drone %d leaves %d times and comes back %d times in five minutes, not 2 or more"), Key, Trip.Left, Trip.Back);
			PASS_CHECK(Tally, Trip.Furthest >= 12, TEXT("Drone %d never gets further than %.1f m from its pad"), Key, Trip.Furthest);
			Windows += Trip.Windows;
			Left += Trip.Left;
		}
		PASS_CHECK(Tally, Left > 0 && Windows >= Left / 2, TEXT("Only %d of %d flights come within 4 m of a wall with windows"), Windows, Left);
		return Tally.Finish();
	}

	// ---- Lane markers ----

	int32 AxisOf(const FMarker& Marker) { return FMath::Abs(Marker.Facing.X) > FMath::Abs(Marker.Facing.Y) ? 0 : 1; }
	double WayOf(const FMarker& Marker) { return Marker.Facing[AxisOf(Marker)] > 0 ? 1 : -1; }

	// Everything with the same axis, direction, height and distance to the side, to the nearest 10 cm.
	using FLine = TTuple<int32, int32, int32, int32>;
	FLine LineOf(const FMarker& Marker)
	{
		const int32 Axis = AxisOf(Marker);
		return FLine(Axis, int32(WayOf(Marker)), FMath::RoundToInt32(Marker.Position[1 - Axis] * 10), FMath::RoundToInt32(Marker.Position.Z * 10));
	}

	TArray<FMarker> AllMarkers(const FLoaded& L, FTally& Tally)
	{
		TArray<FMarker> All;
		for (int32 X = -10; X < 10; ++X)
			for (int32 Y = -10; Y < 10; ++Y)
				for (int32 Z = 0; Z < 20; ++Z)
					for (const FMarker& Marker : MarkersIn({X, Y, Z}, L.Settings, L.Look))
					{
						PASS_CHECK(Tally, BlockAt(Marker.Position, L.Settings) == FBlock({X, Y, Z}), TEXT("A marker is outside its block, at %s"), *Marker.Position.ToString());
						All.Add(Marker);
					}
		return All;
	}

	PASS_TEST(FPass2MarkerLayers, "Markers.EachLayerHasItsOwnState")
	bool FPass2MarkerLayers::RunTest(const FString&)
	{
		const FLoaded L;
		FTally Tally(*this);
		struct FShare { int32 All = 0, Dead = 0, Flickers = 0, Crooked = 0, Edges = 0; double Width = 0; } Shares[5];
		int32 Kinds[MarkerKindCount] = {};
		for (const FMarker& Marker : AllMarkers(L, Tally))
		{
			FShare& Share = Shares[LayerOf(Marker.Position.Z)];
			++Share.All;
			Share.Dead += Marker.bDead;
			Share.Flickers += Marker.bFlickers;
			Share.Crooked += Marker.bCrooked;
			++Kinds[int32(Marker.Kind)];
			if (Marker.Kind == EMarker::EdgeLight)
			{
				++Share.Edges;
				Share.Width += Marker.Size.Y;
			}
			PASS_CHECK(Tally, !(Marker.bDead && Marker.bFlickers), TEXT("A dead marker flickers at %s"), *Marker.Position.ToString());
			PASS_CHECK(Tally, FMath::IsNearlyEqual(Marker.Facing.Size(), 1.0, 0.001) && Marker.Size.GetMin() > 0, TEXT("A marker faces %s and has size %s"), *Marker.Facing.ToString(), *Marker.Size.ToString());
			const double Slant = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FMath::Max(FMath::Abs(Marker.Facing.X), FMath::Abs(Marker.Facing.Y)), 0.0, 1.0)));
			PASS_CHECK(Tally, Marker.bCrooked ? Slant >= 1.99 && Slant <= 30.01 : Slant < 0.01, TEXT("A marker that is %scrooked is %.1f degrees out of line"), Marker.bCrooked ? TEXT("") : TEXT("not "), Slant);
		}
		const auto Part = [&](int32 Layer, int32 Count) { return double(Count) / FMath::Max(1, Shares[Layer].All); };
		PASS_CHECK(Tally, Shares[0].All == 0, TEXT("The Sump has %d markers"), Shares[0].All);
		for (int32 Layer = 1; Layer < 5; ++Layer)
		{
			PASS_CHECK(Tally, Shares[Layer].All > 500 && Shares[Layer].Edges > 0, TEXT("The %s has only %d markers"), LayerNames[Layer], Shares[Layer].All);
		}
		for (const int32 Layer : {3, 4})
		{
			PASS_CHECK(Tally, Shares[Layer].Dead + Shares[Layer].Flickers + Shares[Layer].Crooked == 0, TEXT("The %s has broken or crooked markers"), LayerNames[Layer]);
		}
		PASS_CHECK(Tally, Part(2, Shares[2].Crooked) >= 0.1 && Part(2, Shares[2].Crooked) <= 0.5, TEXT("%.0f%% are crooked in the Middles, not 10 to 50"), Part(2, Shares[2].Crooked) * 100);
		PASS_CHECK(Tally, Shares[2].Flickers > 0 && Part(2, Shares[2].Dead + Shares[2].Flickers) <= 0.3, TEXT("%.0f%% are dead or flicker in the Middles, not a few"), Part(2, Shares[2].Dead + Shares[2].Flickers) * 100);
		PASS_CHECK(Tally, Part(1, Shares[1].Dead) >= 0.6 && Part(1, Shares[1].Dead) <= 0.95, TEXT("%.0f%% are dead in the Shade, not 60 to 95"), Part(1, Shares[1].Dead) * 100);
		// Fine and pale in the Halo, bright in the Middles.
		PASS_CHECK(Tally, Shares[4].Width / FMath::Max(1, Shares[4].Edges) < 0.8 * Shares[3].Width / FMath::Max(1, Shares[3].Edges), TEXT("The edge lights of the Halo are not finer than those of the Glassline"));
		const double Glow[] = {MarkerGlow(ELayer::Sump, L.Look), MarkerGlow(ELayer::Shade, L.Look), MarkerGlow(ELayer::Middles, L.Look), MarkerGlow(ELayer::Glassline, L.Look), MarkerGlow(ELayer::Halo, L.Look)};
		PASS_CHECK(Tally, Glow[4] > 0 && Glow[4] < 0.7 * Glow[3] && Glow[3] <= Glow[2] && Glow[2] <= 1 && Glow[1] > 0 && Glow[1] <= Glow[2], TEXT("How brightly they glow, from the Shade up: %.2f, %.2f, %.2f, %.2f"), Glow[1], Glow[2], Glow[3], Glow[4]);
		// A few gates and signs among many lights and arrows.
		PASS_CHECK(Tally, Kinds[2] > 0 && Kinds[3] > 0 && Kinds[2] + Kinds[3] < 0.1 * (Kinds[0] + Kinds[1]), TEXT("There are %d gates and %d signs among %d edge lights and %d arrows"), Kinds[2], Kinds[3], Kinds[0], Kinds[1]);
		return Tally.Finish();
	}

	PASS_TEST(FPass2MarkerPlaces, "Markers.PerfectlySpacedInTheGlassline")
	bool FPass2MarkerPlaces::RunTest(const FString&)
	{
		const FLoaded L;
		FTally Tally(*this);
		TMap<FLine, TArray<double>> Edges, Arrows;
		int32 Counts[MarkerKindCount] = {};
		const TArray<FMarker> All = AllMarkers(L, Tally);
		for (const FMarker& Marker : All)
		{
			if (LayerOf(Marker.Position.Z) < 3)
			{
				continue; // Those below may be out of place
			}
			++Counts[int32(Marker.Kind)];
			const int32 Axis = AxisOf(Marker);
			const double Along = Marker.Position[Axis];
			// How far after the middle of the last junction, the way traffic flows. Junctions are 250 m apart.
			const double After = WayOf(Marker) > 0 ? Along - FMath::FloorToDouble(Along / 250) * 250 : FMath::CeilToDouble(Along / 250) * 250 - Along;
			switch (Marker.Kind)
			{
			case EMarker::EdgeLight: Edges.FindOrAdd(LineOf(Marker)).Add(Along); break;
			case EMarker::Arrow: Arrows.FindOrAdd(LineOf(Marker)).Add(Along); break;
			case EMarker::Gate:
				PASS_CHECK(Tally, After >= 30 && After <= 100, TEXT("A gate is %.1f m after a junction, not 30 to 100"), After);
				// It must have room for the widest and highest vehicle: 3.34 and 3.84 m.
				PASS_CHECK(Tally, Marker.Size.Y >= 4 && Marker.Size.Z >= 4.5, TEXT("A gate is only %s m"), *Marker.Size.ToString());
				break;
			case EMarker::JunctionSign:
				PASS_CHECK(Tally, FMath::IsNearlyEqual(After, 100.0, 1.0), TEXT("A sign is %.1f m before a junction, not 150"), 250 - After);
				break;
			}
		}
		for (int32 Kind = 0; Kind < MarkerKindCount; ++Kind)
		{
			PASS_CHECK(Tally, Counts[Kind] > 0, TEXT("There are no markers of kind %d in the Glassline and the Halo"), Kind);
		}
		const auto CheckGaps = [&](TMap<FLine, TArray<double>>& Lines, double Every, const TCHAR* What)
		{
			int32 Gaps = 0, Right = 0;
			for (auto& [Line, Places] : Lines)
			{
				Places.Sort();
				for (int32 I = 1; I < Places.Num(); ++I)
				{
					const double Gap = Places[I] - Places[I - 1];
					++Gaps;
					Right += FMath::IsNearlyEqual(Gap, Every, 0.01);
					PASS_CHECK(Tally, Gap > Every - 0.01 && FMath::IsNearlyEqual(Gap / Every, FMath::RoundToDouble(Gap / Every), 0.001), TEXT("Two %s of one lane are %.2f m apart, not a multiple of %.0f"), What, Gap, Every);
				}
			}
			PASS_CHECK(Tally, Right > 0.6 * Gaps, TEXT("Only %d of %d %s are the right distance from the next: some are left out at junctions, but not most"), Right, Gaps, What);
		};
		CheckGaps(Edges, 25, TEXT("edge lights"));
		CheckGaps(Arrows, 100, TEXT("arrows"));

		// Every edge light has a partner on the other side of its lane, and every arrow has both beside it or a gap for a junction.
		int32 Middle = 0;
		for (const auto& [Line, Places] : Edges)
		{
			const auto& [Axis, Way, Aside, Height] = Line;
			const TSet<double> Own(Places);
			int32 Partners = 0;
			for (const auto& [Other, OtherPlaces] : Edges)
			{
				const double Apart = FMath::Abs(Other.Get<2>() - Aside) / 10.0;
				Partners += Other.Get<0>() == Axis && Other.Get<1>() == Way && Other.Get<3>() == Height && Apart >= 3.4 && Apart <= 14 && OtherPlaces.Num() == Places.Num();
			}
			PASS_CHECK(Tally, Partners > 0, TEXT("A line of edge lights %.1f m from the middle of the city at %.1f m has no other side"), Aside / 10.0, Height / 10.0);
		}
		for (const auto& [Line, Places] : Arrows)
		{
			const auto& [Axis, Way, Aside, Height] = Line;
			bool bLeft = false, bRight = false;
			for (const auto& [Other, OtherPlaces] : Edges)
			{
				const double Apart = (Other.Get<2>() - Aside) / 10.0;
				const bool bSame = Other.Get<0>() == Axis && Other.Get<1>() == Way && FMath::Abs(Other.Get<3>() - Height) < 35;
				bLeft |= bSame && Apart <= -1.7 && Apart >= -7;
				bRight |= bSame && Apart >= 1.7 && Apart <= 7;
			}
			PASS_CHECK(Tally, bLeft && bRight, TEXT("An arrow %.1f m from the middle of the city at %.1f m is not between two lines of edge lights"), Aside / 10.0, Height / 10.0);
			Middle += bLeft && bRight;
		}
		PASS_CHECK(Tally, Middle > 0, TEXT("No arrow is in the middle of a lane"));
		return Tally.Finish();
	}

	PASS_TEST(FPass2MarkerFlow, "Markers.PointTheWayTrafficFlows")
	bool FPass2MarkerFlow::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		int32 Matched = 0, Arrows = 0;
		// Still viewers all over the city, and all their traffic for a minute.
		for (const FVector& Eye : {FVector(500, 125, 2500), FVector(-625, 500, 2300), FVector(250, -875, 3200), FVector(-1000, 125, 1700), FVector(125, 1250, 1900), FVector(750, 375, 900)})
		{
			struct FCar { FVector Position; int32 Axis; double Way; };
			TArray<FCar> Cars;
			for (double Time = 0; Time < 60; Time += 6)
			{
				for (int32 Car = 0; Car < 580; ++Car)
				{
					const FTrafficCar T = TrafficAt(Car, Time, {Eye, FVector::ZeroVector}, {80, 500}, L.Settings);
					const int32 Axis = FMath::Abs(T.Velocity.X) > FMath::Abs(T.Velocity.Y) ? 0 : 1;
					Cars.Add({T.Position, Axis, T.Velocity[Axis] > 0 ? 1.0 : -1.0});
				}
			}
			const FBox Region(Eye - FVector(400, 400, 150), Eye + FVector(400, 400, 150));
			City.Around(Region, [&](const FThings& Things)
			{
				for (const FMarker& Marker : Things.Markers)
				{
					if (!Region.IsInside(Marker.Position) || Marker.Kind == EMarker::JunctionSign)
					{
						continue;
					}
					const int32 Axis = AxisOf(Marker);
					const bool bArrow = Marker.Kind == EMarker::Arrow;
					bool bSame = false;
					for (const FCar& Car : Cars)
					{
						// An arrow is in the middle of a lane, give or take a knock, and an edge light beside it.
						if (Car.Axis == Axis && FMath::Abs(Car.Position[1 - Axis] - Marker.Position[1 - Axis]) < 2 && FMath::Abs(Car.Position.Z - Marker.Position.Z) < 3 && bArrow)
						{
							bSame = true;
							PASS_CHECK(Tally, Car.Way == WayOf(Marker), TEXT("An arrow at %s points against the traffic in its lane"), *Marker.Position.ToString());
						}
					}
					Arrows += bArrow;
					Matched += bArrow && bSame;
				}
			});
		}
		PASS_CHECK(Tally, Arrows > 50, TEXT("There are only %d arrows near six places in the city"), Arrows);
		// Fewer than half of the lanes near a viewer have a car in them in one minute, but many arrows must.
		PASS_CHECK(Tally, Matched >= 0.25 * Arrows && Matched > 0, TEXT("Traffic flies past only %d of %d arrows"), Matched, Arrows);
		return Tally.Finish();
	}

	PASS_TEST(FPass2MarkerClear, "Markers.HangInFreeAir")
	bool FPass2MarkerClear::RunTest(const FString&)
	{
		const FLoaded L;
		FCity City(L);
		FTally Tally(*this);
		int32 Markers = 0;
		for (int32 X = -6; X < 6; ++X)
			for (int32 Y = -6; Y < 6; ++Y)
				for (int32 Z = 2; Z < 20; ++Z)
					for (const FMarker& Marker : City.At({X, Y, Z}).Markers)
					{
						++Markers;
						const FBox Box = BoxOf(Marker);
						// Thin, so that they never hide traffic. Only a sign is a board.
						const double Thickest = Marker.Kind == EMarker::JunctionSign ? 0.5 : Marker.Kind == EMarker::EdgeLight ? 0.3 : 4;
						PASS_CHECK(Tally, (Marker.Kind == EMarker::EdgeLight ? Marker.Size.Y : Marker.Size.X) <= Thickest, TEXT("A marker of kind %d is %s m, and could hide traffic"), int32(Marker.Kind), *Marker.Size.ToString());
						City.Around(Box, [&](const FThings& Things)
						{
							for (const FBox& Tower : Things.Towers)
							{
								PASS_CHECK(Tally, !Overlap(Box, Tower), TEXT("A marker is in a tower at %s"), *Marker.Position.ToString());
							}
							for (const FBox& Other : Things.Others)
							{
								PASS_CHECK(Tally, !Overlap(Box, Other), TEXT("A marker of kind %d is in an advert, walkway or cable at %s"), int32(Marker.Kind), *Marker.Position.ToString());
							}
						});
					}
		PASS_CHECK(Tally, Markers > 0, TEXT("There are no markers to check"));

		// No player flies through one, and the busy flight has enough of them around it, but not too many to draw.
		double Edges = 0, Arrows = 0;
		int32 Gates = 0, Signs = 0, Steps = 0, Most = 0;
		for (const FPath& Path : Paths)
		{
			for (double Time = 0; Time <= Path.Seconds; Time += 0.05)
			{
				const FCamera C = CameraAt(Path.Mode, Time, Path.Player, L.Settings);
				const FVector Cab = CabOf(Path.Mode, C);
				City.Around(FBox(C.Position, C.Position).ExpandBy(20), [&](const FThings& Things)
				{
					for (const FMarker& Marker : Things.Markers)
					{
						const FBox Box = BoxOf(Marker);
						PASS_CHECK(Tally, Distance(Box, C.Position) > 1.78 && Distance(Box, Cab) > 1.78, TEXT("%s: a marker of kind %d is in the way at %.2f s: %s"), Path.Name, int32(Marker.Kind), Time, *Marker.Position.ToString());
					}
				});
				if (Path.Mode == EMode::Busy && FMath::IsNearlyZero(FMath::Fmod(Time + 0.01, 1.0), 0.02))
				{
					int32 Near = 0;
					++Steps;
					City.Around(FBox(C.Position, C.Position).ExpandBy(300), [&](const FThings& Things)
					{
						for (const FMarker& Marker : Things.Markers)
						{
							const double Away = FVector::Distance(Marker.Position, C.Position);
							Near += Away < 300;
							Edges += Away < 150 && Marker.Kind == EMarker::EdgeLight;
							Arrows += Away < 150 && Marker.Kind == EMarker::Arrow;
							Gates += Away < 200 && Marker.Kind == EMarker::Gate;
							Signs += Away < 200 && Marker.Kind == EMarker::JunctionSign;
						}
					});
					Most = FMath::Max(Most, Near);
				}
			}
		}
		Steps = FMath::Max(1, Steps);
		PASS_CHECK(Tally, Edges / Steps >= 40 && Arrows / Steps >= 4, TEXT("The busy flight has only %.1f edge lights and %.1f arrows within 150 m"), Edges / Steps, Arrows / Steps);
		PASS_CHECK(Tally, Gates > 0 && Signs > 0, TEXT("The busy flight never passes a gate or a sign: %d and %d"), Gates, Signs);
		PASS_CHECK(Tally, Most <= 6000, TEXT("There are %d markers within 300 m of the busy flight, too many to look at"), Most);
		return Tally.Finish();
	}

	PASS_TEST(FPass2MarkerLight, "Markers.FadeInAndPulseForwards")
	bool FPass2MarkerLight::RunTest(const FString&)
	{
		const FLoaded L;
		FTally Tally(*this);
		PASS_CHECK(Tally, MarkerFade(0, L.Look) == 1 && FMath::IsNearlyEqual(MarkerFade(100, L.Look), 1.0, 0.01), TEXT("At 100 m a marker shows for %.2f, not 1"), MarkerFade(100, L.Look));
		PASS_CHECK(Tally, MarkerFade(300, L.Look) == 0 && MarkerFade(1000, L.Look) == 0, TEXT("At 300 m a marker still shows for %.2f"), MarkerFade(300, L.Look));
		PASS_CHECK(Tally, MarkerFade(250, L.Look) > 0.05 && MarkerFade(250, L.Look) < 0.95, TEXT("At 250 m a marker shows for %.2f, not in part"), MarkerFade(250, L.Look));
		for (double Away = 1; Away <= 310; ++Away)
		{
			const double Step = MarkerFade(Away - 1, L.Look) - MarkerFade(Away, L.Look);
			PASS_CHECK(Tally, Step >= 0 && Step < 0.05, TEXT("At %.0f m the fade jumps by %.2f"), Away, Step);
		}

		// When each of three arrows in a row is brightest, in parts of one pulse. The light goes from the first
		// to the second to the third.
		for (const FVector& Way : {FVector(1, 0, 0), FVector(-1, 0, 0), FVector(0, 1, 0), FVector(0, -1, 0)})
		{
			double Peak[3];
			for (int32 I = 0; I < 3; ++I)
			{
				FMarker Arrow;
				Arrow.Kind = EMarker::Arrow;
				Arrow.Position = FVector(260, -510, 2600) + Way * 100 * I;
				Arrow.Facing = Way;
				Arrow.Size = FVector(2, 3, 0.2);
				double Best = -1, Least = 2;
				for (int32 Part = 0; Part < 200; ++Part)
				{
					const double Now = MarkerPulseAt(Arrow, 100 + L.Look.MarkerPulse * Part / 200, L.Look);
					Least = FMath::Min(Least, Now);
					if (Now > Best)
					{
						Best = Now;
						Peak[I] = Part / 200.0;
					}
				}
				PASS_CHECK(Tally, Best > 0.9 && Best <= 1 && Least >= 0 && Least < 0.5, TEXT("An arrow goes from %.2f to %.2f, which is no pulse"), Least, Best);
				PASS_CHECK(Tally, FMath::IsNearlyEqual(MarkerPulseAt(Arrow, 7.3, L.Look), MarkerPulseAt(Arrow, 7.3 + L.Look.MarkerPulse, L.Look), 0.01), TEXT("The pulse does not repeat every %.1f s"), L.Look.MarkerPulse);
				Arrow.bDead = true;
				PASS_CHECK(Tally, MarkerPulseAt(Arrow, 100, L.Look) == 0, TEXT("A dead arrow pulses"));
			}
			for (int32 I = 1; I < 3; ++I)
			{
				const double Later = FMath::Frac(Peak[I] - Peak[I - 1] + 1);
				PASS_CHECK(Tally, Later > 0.04 && Later < 0.46, TEXT("Flying %s, an arrow is brightest %.2f of a pulse after the one behind it, so the light does not run forwards"), *Way.ToString(), Later);
			}
		}
		return Tally.Finish();
	}

	// ---- Billboards ----

	const struct { const TCHAR* Name; double Shape; } Businesses[] = {
		{TEXT("ascendant"), 2.0 / 3}, {TEXT("halo_heights"), 1.5}, {TEXT("gleam"), 2.0 / 3}, {TEXT("lather_light"), 2.0 / 3}, {TEXT("soft_landing"), 1.5},
		{TEXT("upward_academy"), 2.0 / 3}, {TEXT("uncle_bao"), 1.5}, {TEXT("last_call_v2"), 1.5}, {TEXT("constabulary"), 1.5},
		// content/billboards.json: "tall" is 2 to 3 and "wide" is 3 to 2, like the pictures above.
		{TEXT("krill"), 2.0 / 3}, {TEXT("limbs"), 1.5}, {TEXT("second_sky"), 1.5}, {TEXT("big_drop"), 1.5}, {TEXT("madame_static"), 2.0 / 3}, {TEXT("clockwork_pets"), 1.5},
	};

	TArray<FBoard> AllBoards(const FLoaded& L, TFunctionRef<TArray<FBoard>(const FBlock&)> Ask)
	{
		TArray<FBoard> All;
		for (int32 X = -10; X < 10; ++X)
			for (int32 Y = -10; Y < 10; ++Y)
				for (int32 Z = 0; Z < 20; ++Z)
					All.Append(Ask({X, Y, Z}));
		return All;
	}

	PASS_TEST(FPass2Fifteen, "Boards.FifteenBusinesses")
	bool FPass2Fifteen::RunTest(const FString&)
	{
		const FLoaded L;
		TestEqual(TEXT("Pictures"), PictureCount, 15);
		TestEqual(TEXT("Colours for the light of each"), int32(UE_ARRAY_COUNT(PictureColours)), 15);
		for (const auto& Business : Businesses)
		{
			const FPicture* Picture = nullptr;
			for (const FPicture& Other : PictureList)
			{
				Picture = FString(Other.Name) == Business.Name ? &Other : Picture;
			}
			TestTrue(FString::Printf(TEXT("There is a picture %s"), Business.Name), Picture != nullptr);
			TestTrue(FString::Printf(TEXT("%s has the right shape"), Business.Name), Picture && FMath::IsNearlyEqual(Picture->Shape, Business.Shape, 0.001));
		}
		TMap<int32, int32> Used;
		const TArray<FBoard> Boards = AllBoards(L, [&](const FBlock& B) { return BoardsIn(B, L.Settings, L.Look); });
		for (const FBoard& Board : Boards)
		{
			++Used.FindOrAdd(Board.Picture);
			const FVector Size = Board.Box.GetSize();
			if (Board.Picture >= 0 && Board.Picture < PictureCount && !FMath::IsNearlyEqual(FMath::Max(Size.X, Size.Y) / Size.Z, PictureList[Board.Picture].Shape, 0.01))
			{
				AddError(FString::Printf(TEXT("A board of %.1f x %.1f m does not have the shape of %s"), FMath::Max(Size.X, Size.Y), Size.Z, PictureList[Board.Picture].Name));
				break;
			}
		}
		TestEqual(TEXT("Pictures in use"), Used.Num(), 15);
		for (const auto& [Picture, Count] : Used)
		{
			TestTrue(FString::Printf(TEXT("Picture %d is on %d of %d boards, at least 1 in 40"), Picture, Count, Boards.Num()), Count * 40 >= Boards.Num());
		}
		return true;
	}

	PASS_TEST(FPass2Neighbours, "Boards.NeighboursNeverShowTheSame")
	bool FPass2Neighbours::RunTest(const FString&)
	{
		// Neighbours look the same way and are at most 20 m apart, also from one block to the next above.
		constexpr double Beside = 20;
		const FLoaded L;
		FTally Tally(*this);
		int32 Pairs = 0;
		for (int32 X = -10; X < 10; ++X)
		{
			for (int32 Y = -10; Y < 10; ++Y)
			{
				TArray<FBoard> Below;
				for (int32 Z = 0; Z < 20; ++Z)
				{
					const TArray<FBoard> Own = BoardsIn({X, Y, Z}, L.Settings, L.Look);
					TArray<FBoard> Others = Own;
					Others.Append(Below);
					for (int32 A = 0; A < Own.Num(); ++A)
					{
						for (int32 B = A + 1; B < Others.Num(); ++B)
						{
							if (Own[A].Facing == Others[B].Facing && Distance(Own[A].Box, Others[B].Box) <= Beside)
							{
								++Pairs;
								PASS_CHECK(Tally, Own[A].Picture != Others[B].Picture, TEXT("Two boards %.1f m apart both show picture %d, at %s"), Distance(Own[A].Box, Others[B].Box), Own[A].Picture, *Own[A].Box.GetCenter().ToString());
							}
						}
					}
					Below = Own;
				}
			}
		}
		PASS_CHECK(Tally, Pairs > 10000, TEXT("Only %d pairs of neighbours"), Pairs);
		return Tally.Finish();
	}

	PASS_TEST(FPass2BigNeighbours, "Boards.LargeNeighboursNeverShowTheSame")
	bool FPass2BigNeighbours::RunTest(const FString&)
	{
		// Large boards look like neighbours from further away. Two that look the same way differ if the gap
		// between them is no more than the height of the lower one, and no more than that of the higher one
		// if both are giants (60 m or more).
		const FLoaded L;
		FTally Tally(*this);
		int32 Pairs = 0, Giants = 0;
		for (int32 X = -10; X < 10; ++X)
		{
			for (int32 Y = -10; Y < 10; ++Y)
			{
				for (int32 Z = 0; Z < 18; ++Z)
				{
					const TArray<FBoard> Own = BoardsIn({X, Y, Z}, L.Settings, L.Look);
					// Above, and the blocks beside it along each wall. Blocks before this one have had their turn.
					TArray<FBoard> Others = Own;
					Others.Append(BoardsIn({X, Y, Z + 1}, L.Settings, L.Look));
					if (Z >= 11) // The Gorge starts at 2170 m, and only it has boards that reach across a street
					{
						for (int32 Up = -1; Up <= 1; ++Up)
						{
							Others.Append(BoardsIn({X + 1, Y, Z + Up}, L.Settings, L.Look));
							Others.Append(BoardsIn({X, Y + 1, Z + Up}, L.Settings, L.Look));
						}
					}
					for (int32 A = 0; A < Own.Num(); ++A)
					{
						for (int32 B = A + 1; B < Others.Num(); ++B)
						{
							const double One = Own[A].Box.GetSize().Z, Two = Others[B].Box.GetSize().Z;
							const bool bGiants = FMath::Min(One, Two) >= 60;
							const double Gap = Distance(Own[A].Box, Others[B].Box);
							if (Own[A].Facing == Others[B].Facing && Gap <= (bGiants ? FMath::Max(One, Two) : FMath::Min(One, Two)))
							{
								++Pairs;
								Giants += bGiants;
								PASS_CHECK(Tally, Own[A].Picture != Others[B].Picture, TEXT("Boards %.1f and %.1f m high, %.1f m apart, both show picture %d, at %s"), One, Two, Gap, Own[A].Picture, *Own[A].Box.GetCenter().ToString());
							}
						}
					}
				}
			}
		}
		PASS_CHECK(Tally, Pairs > 1000 && Giants >= 20, TEXT("Only %d pairs of neighbours, and %d of giants"), Pairs, Giants);
		return Tally.Finish();
	}

	PASS_TEST(FPass2GorgeView, "Boards.TheBusyFlightSeldomSeesALargeOneTwice")
	bool FPass2GorgeView::RunTest(const FString&)
	{
		// A board looks large if it is at least a fifth as high as it is far away. A picture at 41 s once had
		// the same one three times: two giants behind the edge of a tower, and a board of 31 m opposite.
		// Two in the picture never match if they are less than 250 m apart. Further apart they may, but for no
		// more than a second and a quarter of the whole flight: there are only 8 wide pictures and 7 tall ones.
		const FLoaded L;
		FCity City(L);
		TArray<FBoard> Boards;
		for (int32 X = -6; X < 1; ++X)
			for (int32 Y = 0; Y < 5; ++Y)
				for (int32 Z = 11; Z < 18; ++Z)
					Boards.Append(BoardsIn({X, Y, Z}, L.Settings, L.Look));
		FTally Tally(*this);
		constexpr double Step = 0.25;
		int32 Most = 0;
		double Twice = 0;
		for (double Time = 36; Time <= 50; Time += Step)
		{
			const FCamera C = CameraAt(EMode::Busy, Time, 0, L.Settings);
			TArray<FBoard> Seen;
			for (const FBoard& Board : Boards)
			{
				const FVector Middle = Board.Box.GetCenter() + Board.Facing;
				const FVector To = C.Position - Middle;
				if (To.Dot(Board.Facing) <= 0 || Board.Box.GetSize().Z < To.Size() / 5)
				{
					continue;
				}
				// Whether any upright strip of it is in the picture, without a tower in front.
				bool bSeen = false;
				for (const double Part : {-0.45, -0.3, -0.15, 0.0, 0.15, 0.3, 0.45})
				{
					for (const double Up : {-0.35, 0.0, 0.35})
					{
						const FVector Size = Board.Box.GetSize();
						const FVector Point = Middle + (Board.Facing.X == 0 ? FVector(Size.X * Part, 0, Size.Z * Up) : FVector(0, Size.Y * Part, Size.Z * Up));
						FVector2D Place;
						bSeen = bSeen || (InView(C, Point, 16.0 / 9, Place) && !City.Blocked(C.Position, Point));
					}
				}
				if (bSeen)
				{
					Seen.Add(Board);
				}
			}
			Most = FMath::Max(Most, Seen.Num());
			bool bTwice = false;
			for (int32 A = 0; A < Seen.Num(); ++A)
			{
				for (int32 B = A + 1; B < Seen.Num(); ++B)
				{
					const bool bSame = Seen[A].Picture == Seen[B].Picture;
					bTwice |= bSame;
					PASS_CHECK(Tally, !bSame || FVector::Dist(Seen[A].Box.GetCenter(), Seen[B].Box.GetCenter()) >= 250, TEXT("At %.2f s, boards %.0f and %.0f m high both show picture %d, at %s and %s"), Time, Seen[A].Box.GetSize().Z, Seen[B].Box.GetSize().Z, Seen[A].Picture, *Seen[A].Box.GetCenter().ToString(), *Seen[B].Box.GetCenter().ToString());
				}
			}
			Twice += bTwice ? Step : 0;
		}
		PASS_CHECK(Tally, Twice <= 1.25, TEXT("For %.2f s two large boards show the same"), Twice);
		PASS_CHECK(Tally, Most >= 5, TEXT("At most %d large boards are seen at once"), Most);
		return Tally.Finish();
	}

	PASS_TEST(FPass2Facing, "Boards.SeldomTheSameOnBothSidesOfAStreet")
	bool FPass2Facing::RunTest(const FString&)
	{
		// Two boards that look at each other across a street. By pure chance about 1 in 8 pairs would match.
		constexpr double Across = 90;
		const FLoaded L;
		int32 Pairs = 0, Same = 0;
		for (int32 X = -8; X < 8; ++X)
		{
			for (int32 Y = -8; Y < 8; ++Y)
			{
				for (int32 Z = 0; Z < 16; ++Z)
				{
					const TArray<FBoard> Own = BoardsIn({X, Y, Z}, L.Settings, L.Look);
					for (const FBlock& Next : {FBlock{X + 1, Y, Z}, FBlock{X, Y + 1, Z}})
					{
						for (const FBoard& Other : BoardsIn(Next, L.Settings, L.Look))
						{
							for (const FBoard& Board : Own)
							{
								const FVector Away = Other.Box.GetCenter() - Board.Box.GetCenter();
								if (Board.Facing.Dot(Other.Facing) < -0.9 && Board.Facing.Dot(Away) > 0 && Distance(Board.Box, Other.Box) <= Across)
								{
									++Pairs;
									Same += Board.Picture == Other.Picture;
								}
							}
						}
					}
				}
			}
		}
		TestTrue(FString::Printf(TEXT("%d pairs face each other, more than 1000"), Pairs), Pairs > 1000);
		TestTrue(FString::Printf(TEXT("%d of %d facing pairs show the same business, at most 3 in 100"), Same, Pairs), Same * 100 <= Pairs * 3);
		return true;
	}

	PASS_TEST(FPass2Density, "Boards.AsManyAndInTheSamePlacesAsBefore")
	bool FPass2Density::RunTest(const FString&)
	{
		// Counted before this pass: the developer likes it as it is. Places are to the nearest centimetre.
		const auto Count = [&](const TArray<FBoard>& Boards, const TCHAR* What, const int32 (&Right)[5], uint32 RightPlaces)
		{
			int32 Found[5] = {};
			uint32 Places = 0;
			for (const FBoard& Board : Boards)
			{
				++Found[LayerOf(Board.Box.GetCenter().Z)];
				const FVector Low = Board.Box.Min * 100, High = Board.Box.Max * 100;
				const int32 Numbers[] = {FMath::RoundToInt32(Low.X), FMath::RoundToInt32(Low.Y), FMath::RoundToInt32(Low.Z), FMath::RoundToInt32(High.X), FMath::RoundToInt32(High.Y), FMath::RoundToInt32(High.Z),
					FMath::RoundToInt32(Board.Facing.X), FMath::RoundToInt32(Board.Facing.Y), Board.bDead, Board.bFlickers};
				Places = FCrc::MemCrc32(Numbers, sizeof(Numbers), Places);
			}
			for (int32 Layer = 0; Layer < 5; ++Layer)
			{
				TestEqual(FString::Printf(TEXT("%s in the %s"), What, LayerNames[Layer]), Found[Layer], Right[Layer]);
			}
			TestTrue(FString::Printf(TEXT("%s are where they were, and broken where they were: %08x, not %08x"), What, Places, RightPlaces), Places == RightPlaces);
		};
		const FLoaded L;
		Count(AllBoards(L, [&](const FBlock& B) { return BoardsIn(B, L.Settings, L.Look); }), TEXT("Billboards"), {34370, 52588, 33854, 2141, 0}, 0xbc20ad7f);
		Count(AllBoards(L, [&](const FBlock& B) { return SignsIn(B, L.Settings, L.Look); }), TEXT("Signs"), {137454, 199102, 144056, 3283, 0}, 0x190468aa);
		return true;
	}

	// ---- Reading models ----

	// Makes small .glb files, by the glTF 2.0 rules: y is up, x is forward and z is right.
	struct FGlbMaker
	{
		TArray<uint8> Data;
		TArray<FString> Views, Accessors;

		int32 Add(const void* Bytes, int32 Size, int32 Count, int32 Component, const TCHAR* Type, const TCHAR* More = TEXT(""))
		{
			Views.Add(FString::Printf(TEXT("{\"buffer\":0,\"byteOffset\":%d,\"byteLength\":%d}"), Data.Num(), Size));
			Accessors.Add(FString::Printf(TEXT("{\"bufferView\":%d,\"componentType\":%d,\"count\":%d,\"type\":\"%s\"%s}"), Views.Num() - 1, Component, Count, Type, More));
			Data.Append(static_cast<const uint8*>(Bytes), Size);
			while (Data.Num() % 4) { Data.Add(0); }
			return Accessors.Num() - 1;
		}

		static void Number(TArray<uint8>& To, uint32 Value) { To.Append(reinterpret_cast<const uint8*>(&Value), 4); }

		TArray<uint8> Finish(const FString& Meshes, const FString& Nodes) const
		{
			const FString Json = FString::Printf(TEXT("{\"asset\":{\"version\":\"2.0\"},\"scene\":0,\"scenes\":[{\"nodes\":[0,1]}],\"nodes\":[%s],\"meshes\":[%s],")
				TEXT("\"materials\":[{\"name\":\"paint_main\"},{\"name\":\"paint_second\"}],\"accessors\":[%s],\"bufferViews\":[%s],\"buffers\":[{\"byteLength\":%d}]}"),
				*Nodes, *Meshes, *FString::Join(Accessors, TEXT(",")), *FString::Join(Views, TEXT(",")), Data.Num());
			TArray<uint8> Text(reinterpret_cast<const uint8*>(TCHAR_TO_ANSI(*Json)), Json.Len());
			while (Text.Num() % 4) { Text.Add(' '); }
			TArray<uint8> File;
			Number(File, 0x46546C67); // glTF
			Number(File, 2);
			Number(File, 12 + 8 + Text.Num() + 8 + Data.Num());
			Number(File, Text.Num());
			Number(File, 0x4E4F534A); // JSON
			File.Append(Text);
			Number(File, Data.Num());
			Number(File, 0x004E4942); // BIN
			File.Append(Data);
			return File;
		}
	};

	// Two meshes: a triangle with colours and 16-bit indices, and one with 32-bit indices and no colours.
	TArray<uint8> SmallModel(const TCHAR* Nodes = TEXT("{\"mesh\":0},{\"mesh\":1}"), int32 Biggest = 2)
	{
		FGlbMaker Maker;
		// It faces up, y in glTF: (2-1) x (0-1) points along +y. 0 is 5 m ahead and 1 m to the right.
		const float Places[] = {5, 2, 1, 0, 2, 0, 0, 2, 1};
		const float Normals[] = {0, 1, 0, 0, 1, 0, 0, 1, 0};
		const float Colours[] = {1, 0.5f, 0.25f, 0, 0, 0, 1, 1, 1};
		const uint16 Short[] = {0, 1, uint16(Biggest)};
		const uint32 Long[] = {0, 1, 2};
		const int32 P = Maker.Add(Places, sizeof(Places), 3, 5126, TEXT("VEC3"), TEXT(",\"min\":[0,2,0],\"max\":[5,2,1]"));
		const int32 N = Maker.Add(Normals, sizeof(Normals), 3, 5126, TEXT("VEC3"));
		const int32 C = Maker.Add(Colours, sizeof(Colours), 3, 5126, TEXT("VEC3"));
		const int32 S = Maker.Add(Short, sizeof(Short), 3, 5123, TEXT("SCALAR"));
		const int32 W = Maker.Add(Long, sizeof(Long), 3, 5125, TEXT("SCALAR"));
		const FString First = FString::Printf(TEXT("{\"primitives\":[{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"COLOR_0\":%d},\"indices\":%d,\"material\":1}]}"), P, N, C, S);
		const FString Second = FString::Printf(TEXT("{\"primitives\":[{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d},\"indices\":%d,\"material\":1},{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d},\"indices\":%d,\"material\":0}]}"), P, N, W, P, N, W);
		return Maker.Finish(First + TEXT(",") + Second, Nodes);
	}

	bool ReadBytes(const TArray<uint8>& Bytes, FGlbModel& Model, FString& Error)
	{
		const FString Path = FPaths::ProjectIntermediateDir() / TEXT("Pass2Test.glb");
		FFileHelper::SaveArrayToFile(Bytes, *Path);
		const bool bRead = ReadGlb(Path, Model, Error);
		IFileManager::Get().Delete(*Path);
		return bRead;
	}

	const FGlbPart* PartOf(const FGlbModel& Model, const TCHAR* Material)
	{
		return Model.Parts.FindByPredicate([&](const FGlbPart& Part) { return Part.Material == Material; });
	}

	PASS_TEST(FPass2Glb, "Models.ReadsAGlbFile")
	bool FPass2Glb::RunTest(const FString&)
	{
		FGlbModel Model;
		FString Error;
		const bool bRead = ReadBytes(SmallModel(), Model, Error);
		TestTrue(TEXT("A good file is read. The error is ") + Error, bRead);
		TestEqual(TEXT("No error"), Error, FString());
		TestEqual(TEXT("One part for each material"), Model.Parts.Num(), 2);
		const FGlbPart* Second = PartOf(Model, TEXT("paint_second"));
		const FGlbPart* Main = PartOf(Model, TEXT("paint_main"));
		if (!TestTrue(TEXT("Both materials are there by name"), Second && Main))
		{
			return false;
		}
		TestEqual(TEXT("Two triangles of paint_second, from both meshes"), Second->Triangles.Num(), 6);
		TestEqual(TEXT("One of paint_main"), Main->Triangles.Num(), 3);
		for (const FGlbPart* Part : {Second, Main})
		{
			if (!TestTrue(TEXT("Everything is complete"), Part->Positions.Num() >= 3 && Part->Normals.Num() == Part->Positions.Num() && Part->Colours.Num() == Part->Positions.Num()))
			{
				return false;
			}
			for (int32 T = 0; T + 2 < Part->Triangles.Num(); T += 3)
			{
				const int32 A = Part->Triangles[T], B = Part->Triangles[T + 1], C = Part->Triangles[T + 2];
				if (!TestTrue(TEXT("Corners exist"), Part->Positions.IsValidIndex(A) && Part->Positions.IsValidIndex(B) && Part->Positions.IsValidIndex(C)))
				{
					return false;
				}
				// The order that FMeshMaker in GenerateTools.h gives to Unreal.
				const FVector3f Cross = (Part->Positions[B] - Part->Positions[A]).Cross(Part->Positions[C] - Part->Positions[A]);
				TestTrue(TEXT("The outside is outside"), Cross.Dot(Part->Normals[A]) < 0);
				TestTrue(TEXT("It faces up"), Part->Normals[A].Equals(FVector3f(0, 0, 1), 1e-4f));
			}
		}
		// The first corner of the first mesh: 5 m ahead, 1 m to the right and 2 m up, and orange.
		const int32 Corner = Second->Positions.IndexOfByPredicate([](const FVector3f& P) { return P.Equals(FVector3f(5, 1, 2), 1e-4f); });
		TestTrue(TEXT("x is forward, y is right and z is up"), Corner != INDEX_NONE);
		TestTrue(TEXT("A mesh with colours keeps them"), Second->Colours.ContainsByPredicate([](const FLinearColor& Colour) { return Colour.Equals(FLinearColor(1, 0.5f, 0.25f), 1e-3f); }));
		TestTrue(TEXT("A mesh without colours is white"), Main->Colours[0].Equals(FLinearColor::White, 1e-3f));
		return true;
	}

	PASS_TEST(FPass2GlbBad, "Models.AMissingOrBrokenFileIsExplained")
	bool FPass2GlbBad::RunTest(const FString&)
	{
		const auto Fails = [&](const TCHAR* What, bool bRead, const FGlbModel& Model, const FString& Error, const TCHAR* Says)
		{
			TestFalse(FString::Printf(TEXT("%s is read"), What), bRead);
			TestEqual(FString::Printf(TEXT("%s: parts"), What), Model.Parts.Num(), 0);
			TestTrue(FString::Printf(TEXT("%s: the error names the file and says why: '%s'"), What, *Error), Error.Contains(TEXT(".glb")) && Error.Contains(Says));
		};
		FGlbModel Model;
		FString Error;
		Model.Parts.AddDefaulted(); // What was there before must not stay
		bool bRead = ReadGlb(FPaths::ProjectIntermediateDir() / TEXT("no_such_model.glb"), Model, Error);
		Fails(TEXT("A missing file"), bRead, Model, Error, TEXT("Cannot read"));

		const TArray<uint8> Good = SmallModel();
		const auto Try = [&](const TCHAR* What, const TArray<uint8>& Bytes, const TCHAR* Says)
		{
			Model.Parts.SetNum(1);
			Error.Reset();
			bRead = ReadBytes(Bytes, Model, Error);
			Fails(What, bRead, Model, Error, Says);
		};
		Try(TEXT("An empty file"), {}, TEXT(""));
		TArray<uint8> Bytes = Good;
		Bytes[0] = 'X';
		Try(TEXT("Something else"), Bytes, TEXT(""));
		Bytes = Good;
		Bytes[4] = 1;
		Try(TEXT("An old version"), Bytes, TEXT("version"));
		for (const int32 Length : {8, 15, 40, Good.Num() / 2, Good.Num() - 4})
		{
			Try(TEXT("Half a file"), TArray<uint8>(Good.GetData(), Length), TEXT(""));
		}
		Bytes = Good;
		Bytes[12] = Bytes[13] = Bytes[14] = 0xff; // The length of the first chunk
		Try(TEXT("A wrong length"), Bytes, TEXT(""));
		Try(TEXT("A corner that does not exist"), SmallModel(TEXT("{\"mesh\":0},{\"mesh\":1}"), 3), TEXT(""));
		// The guide says to apply every move before exporting. Forgetting one must not go unseen.
		Try(TEXT("A moved part"), SmallModel(TEXT("{\"mesh\":0},{\"mesh\":1,\"translation\":[0,1,0]}")), TEXT("moved"));
		return true;
	}

	PASS_TEST(FPass2GlbReal, "Models.RealModelsHaveTheSizeInTheirPack")
	bool FPass2GlbReal::RunTest(const FString&)
	{
		const FString Folder = FPaths::ProjectDir() / TEXT("../../vehicles");
		int32 Files = 0;
		for (const FKnown& Right : Known)
		{
			for (const TCHAR* File : {Right.File, Right.Simple})
			{
				const FString Path = Folder / FString(File).RightChop(2);
				if (*File == 0 || !IFileManager::Get().FileExists(*Path))
				{
					continue; // They are not in Git
				}
				++Files;
				FGlbModel Model;
				FString Error;
				const bool bRead = ReadGlb(Path, Model, Error);
				if (!TestTrue(FString::Printf(TEXT("%s is read. The error is '%s'"), File, *Error), bRead))
				{
					continue;
				}
				FBox3f Box(ForceInit);
				for (const FGlbPart& Part : Model.Parts)
				{
					Box += FBox3f(Part.Positions);
				}
				const FVector Size(Box.GetSize());
				// The guide allows 5% for mirrors, and simple models leave out small parts.
				TestTrue(FString::Printf(TEXT("%s is %s m, not %s"), File, *Size.ToString(), *Right.Size.ToString()), (Size - Right.Size).GetAbs().GetMax() <= 0.08 * Right.Size.X && FMath::Abs(Size.X / Right.Size.X - 1) < 0.05);
				for (const TCHAR* Material : {TEXT("paint_main"), TEXT("glow_head"), TEXT("glow_tail")})
				{
					TestTrue(FString::Printf(TEXT("%s has %s"), File, Material), PartOf(Model, Material) != nullptr);
				}
			}
		}
		if (Files == 0)
		{
			AddInfo(TEXT("The models are not on this computer, so none were read"));
		}
		return true;
	}

#undef PASS_TEST
#undef PASS_CHECK
}

#endif
