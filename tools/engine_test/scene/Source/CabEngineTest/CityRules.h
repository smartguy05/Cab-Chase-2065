#pragma once

#include "CoreMinimal.h"

// The rules of the engine test scene: where towers, cameras and traffic are, and what to load.
// Lengths are metres and times are seconds. x is east, y is north, z is up. Zero is the centre of
// the city at the ground. The scene converts to centimetres. No engine objects are used here.
// The same settings, including the seed, always give the same answers.
namespace CabTest
{
	// Where one giant flies: along x, eastwards, in the middle of one canyon.
	struct FGiantWay
	{
		int32 Vehicle = 0;    // giant: an EVehicle, by its name
		int32 Line = 0;       // canyon: how many blocks north of the middle of the city
		double Height = 0;    // height_m
		double Start = 0;     // start_x_m: where it is at the start
		bool bOnDeck = false; // deck: the Steam Deck has it too
	};

	inline constexpr int32 VehicleKinds = 17; // See EVehicle in VehicleRules.h

	// Every number the scene uses. Loaded from Config/scene.json; the key is in the comment.
	struct FSettings
	{
		int32 Seed = 0;                   // seed

		double CityHalfWidth = 0;         // city_half_width_m
		double CityHeight = 0;            // city_height_m
		FVector BlockSize = FVector::ZeroVector; // block_x_m, block_y_m, block_z_m

		double CanyonMin = 0;             // canyon_min_m
		double CanyonMax = 0;             // canyon_max_m
		double DropShaftWidth = 0;        // drop_shaft_width_m
		int32 TowerVariants = 0;          // tower_variants

		double FullDetail = 0;            // full_detail_m
		double SimpleDetail = 0;          // simple_detail_m
		double LoadAhead = 0;             // load_ahead_s

		double BusyMinSpeedKmh = 0;       // busy_min_speed_kmh
		double BusyTopSpeedKmh = 0;       // busy_top_speed_kmh
		double BoostSpeedKmh = 0;         // boost_speed_kmh
		double BusyLoop = 0;              // busy_loop_s
		double BusyHeight = 0;            // busy_height_m: the middle of the busy flight. May be missing: then it is halfway up the city
		double TowerClearanceMin = 0;     // tower_clearance_min_m
		double TowerClearanceMax = 0;     // tower_clearance_max_m

		double DropStart = 0;             // drop_start_m
		double DropSpeed = 0;             // drop_speed_mps
		double DropAccelerate = 0;        // drop_accelerate_s
		double DropRecord = 0;            // drop_record_s

		double Fov = 0;                   // fov_deg
		double FovBoost = 0;              // fov_boost_deg
		double CameraBack = 0;            // camera_back_m
		double CameraUp = 0;              // camera_up_m
		double CameraDropBack = 0;        // camera_drop_back_m

		double NearTraffic = 0;           // near_traffic_m
		double SimpleTraffic = 0;         // simple_traffic_m
		double TrafficMinSpeedKmh = 0;    // traffic_min_speed_kmh
		double TrafficMaxSpeedKmh = 0;    // traffic_max_speed_kmh
		int32 DesktopNearCars = 0;        // desktop_near_cars
		int32 DesktopSimpleCars = 0;      // desktop_simple_cars
		int32 DeckNearCars = 0;           // deck_near_cars
		int32 DeckSimpleCars = 0;         // deck_simple_cars

		// These may all be missing, like busy_height_m: then there are no giants and no other cabs.
		double MiddlesCabs = 0;           // middles_cabs: the part of the traffic there that is other cabs
		double OtherCabs = 0;             // other_cabs: the same in the other layers above the Sump
		double GiantSpeedKmh = 0;         // giant_speed_kmh
		int32 DesktopGiants = 0;          // desktop_giants: the most within simple_traffic_m of a camera
		int32 DeckGiants = 0;             // deck_giants
		double GiantClearSide = 0;        // giant_clear_side_m: from towers, adverts, walkways and cables
		double GiantClearAbove = 0;       // giant_clear_above_m: the same, above and below
		int32 GiantDrones = 0;            // giant_drones: for each flying depot
		double GiantTrip = 0;             // giant_trip_m: how far a giant flies before it starts again
		TArray<FGiantWay> GiantWays;      // giant_ways
		double Mix[VehicleKinds] = {};    // traffic_mix: the part of the traffic that is this vehicle, where it may fly
	};

	// Returns false and explains why in Error, naming the key, if a value is missing, has the
	// wrong type or is out of range. Error is empty when it works.
	CABENGINETEST_API bool LoadSettings(const FString& Path, FSettings& Out, FString& Error);

	// One block of the city. Block 0, 0, 0 has its lowest corner at the centre of the city, at the
	// ground. An edge belongs to the block above it, east of it or north of it.
	struct FBlock
	{
		int32 X = 0;
		int32 Y = 0;
		int32 Z = 0;

		bool operator==(const FBlock& Other) const { return X == Other.X && Y == Other.Y && Z == Other.Z; }
	};

	inline uint32 GetTypeHash(const FBlock& Block)
	{
		return HashCombine(HashCombine(::GetTypeHash(Block.X), ::GetTypeHash(Block.Y)), ::GetTypeHash(Block.Z));
	}

	CABENGINETEST_API FBlock BlockAt(const FVector& Position, const FSettings& Settings);

	// For example B_+03_-02_08.
	CABENGINETEST_API FString BlockName(const FBlock& Block);

	struct FTower
	{
		FVector Centre = FVector::ZeroVector;
		FVector Size = FVector::ZeroVector;
		int32 Variant = 0;                // 0 to TowerVariants - 1
	};

	// The tower pieces in one block. Every column of blocks holds one tower, from the ground to the
	// city height, made of pieces stacked on each other. Canyons run along the edges between
	// columns, and half of the narrowest canyon belongs to each side. The Drop is a round shaft at
	// 0, 0. Blocks outside the city are empty.
	CABENGINETEST_API TArray<FTower> TowersIn(const FBlock& Block, const FSettings& Settings);

	struct FViewer
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
	};

	// Best first.
	enum class EDetail : uint8 { Full, Simple, Outline };

	struct FWantedBlock
	{
		FBlock Block;
		EDetail Detail = EDetail::Outline;
	};

	// Every block of the city, once, most urgent first: better detail first, then nearest first.
	// Distance is from the viewer to the nearest point of the block. A distance equal to a limit is
	// inside it. A falling viewer also gets full detail around their path for the next LoadAhead
	// seconds, at their present velocity.
	CABENGINETEST_API TArray<FWantedBlock> WantedBlocks(const TArray<FViewer>& Viewers, const FSettings& Settings);

	enum class EMode : uint8 { Busy, Drop, Split };

	struct FCamera
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FVector Direction = FVector::ZeroVector; // Length 1
		double Fov = 0;                          // Degrees
	};

	// Player is 0 or 1, and only matters in split mode.
	CABENGINETEST_API FCamera CameraAt(EMode Mode, double Time, int32 Player, const FSettings& Settings);

	// The cab from doc 11: length, width and height. The stand-in traffic is as big.
	inline const FVector CabSize(5.2, 2.4, 1.9);

	// Whether a box comes within about Clearance of the busy flight or either split-screen flight, at
	// any time. That counts the cab and its camera. It may also say yes for a box a few metres
	// further away. The Drop is not counted.
	CABENGINETEST_API bool NearAFlight(const FBox& Box, double Clearance, const FSettings& Settings);

	// All traffic flies at one of these heights: FirstLaneLevel, and every LaneLevelGap (two floors)
	// above it. Walkways and cables hang between them.
	inline constexpr double FirstLaneLevel = 1.75;
	inline constexpr double LaneLevelGap = 7;

	enum class EMachine : uint8 { Desktop, SteamDeck };

	// How many vehicles ONE viewer gets.
	struct FTrafficCounts
	{
		int32 Near = 0;
		int32 Simple = 0;
	};

	CABENGINETEST_API FTrafficCounts TrafficCounts(EMachine Machine, int32 ViewerCount, const FSettings& Settings);

	struct FTrafficCar
	{
		FVector Position = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		// A car that leaves the range is used again somewhere else, as a new trip. Its position is
		// continuous for as long as the trip number stays the same.
		int32 Trip = 0;
	};

	// Cars 0 to Near - 1 stay within NearTraffic of the viewer. The next Simple cars stay between
	// NearTraffic and SimpleTraffic. Cars keep to lanes along the canyons, with at least 10 m from one
	// to the next, and never meet each other, a tower, a link or a cab on one of the paths above.
	CABENGINETEST_API FTrafficCar TrafficAt(int32 Index, double Time, const FViewer& Viewer, const FTrafficCounts& Counts, const FSettings& Settings);
}
