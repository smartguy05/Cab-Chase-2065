#pragma once

#include "LookRules.h"

// Which vehicles fly where: ordinary traffic, the giants and the delivery drones. Only rules, no engine
// objects. Metres and seconds, as in CityRules.h. The same settings always give the same answers.
namespace CabTest
{
	// Everything that flies. Giants come last.
	enum class EVehicle : uint8
	{
		Simple, // The plain car of the first version, in many colours
		Police, // The plain police car, with a searchlight
		Cab,    // Another Hackney
		Diadem, Lancet, Vesper,             // tools/vehicles/highline
		Pulse, Baler, Loop, Deluge, Gantry, // tools/vehicles/civic
		Skiff,                              // tools/vehicles/freight
		Quay, Cistern, Porter, Apiary, Ballast
	};

	inline constexpr int32 VehicleCount = VehicleKinds;
	inline constexpr int32 FirstGiant = int32(EVehicle::Quay);

	// The facts of one vehicle, from its vehicle.json. The game has no such file, so they are kept here,
	// and a test compares them. They are the same when a model is missing, so that the traffic is too.
	struct FVehicleInfo
	{
		const TCHAR* Name = TEXT(""); // Its id. Empty for Simple and Police
		const TCHAR* Pack = TEXT(""); // Its folder in the vehicle folder: example, highline, civic or freight
		FVector Size = FVector::ZeroVector; // Length, width and height, like CabSize
	};

	CABENGINETEST_API const FVehicleInfo& VehicleInfo(EVehicle Vehicle);

	// Whether it may fly in this layer as traffic, or for a giant, as a giant. Simple and Police may fly
	// anywhere, and Cab anywhere above the Sump.
	CABENGINETEST_API bool FliesIn(EVehicle Vehicle, ELayer Layer);

	// Where its model is, such as FOLDER/civic/vehicles/loop/loop_simple.glb. Empty if there is none: for
	// Simple and Police, and for the simple version of Cab.
	CABENGINETEST_API FString VehicleFile(EVehicle Vehicle, bool bSimple, const FString& Folder);

	struct FVehicleCar
	{
		FTrafficCar Car; // Position is the middle of the box around the vehicle, Size from VehicleInfo
		EVehicle Vehicle = EVehicle::Simple; // The same for a whole trip, and so is Paint
		int32 Paint = 0; // 0 to PaintCount - 1
	};

	// TrafficAt, and what is flying there. Car is exactly what TrafficAt gives. The first Police near cars
	// are police and no others are. There are at least 10 m between the real ends of two vehicles in one
	// lane, and no vehicle touches anything, whatever its size: see CityRules.h. Giants and their drones count too.
	CABENGINETEST_API FVehicleCar VehicleAt(int32 Index, double Time, const FViewer& Viewer, const FTrafficCounts& Counts, int32 Police, const FSettings& Settings, const FLookSettings& Look);

	// ---- Giants ----

	struct FGiant
	{
		EVehicle Vehicle = EVehicle::Quay;
		FVector Position = FVector::ZeroVector; // The middle of its box
		FVector Velocity = FVector::ZeroVector; // Straight and level along x or y, for a whole trip
		int32 Trip = 0; // Changes when it starts again somewhere else, which is always more than 800 m from every camera
	};

	// All the giants in the city, the same for every mode and both players. The Steam Deck has fewer: some of
	// the same ones. They never stop or swerve, and touch nothing.
	CABENGINETEST_API TArray<FGiant> GiantsAt(double Time, EMachine Machine, const FSettings& Settings, const FLookSettings& Look);

	// ---- Delivery drones ----

	inline constexpr int32 PadCount = 12;

	// The place of a Skiff's middle on pad 0 to PadCount - 1 of an Apiary, from the middle of the Apiary's
	// box: x forward, y right, z up. Pads 0 to 5 are on the right, back to front, and 6 to 11 on the left.
	CABENGINETEST_API FVector PadPlace(int32 Pad);

	struct FDrone
	{
		int32 Giant = 0; // Its place in the list of giants
		int32 Pad = 0;
		FVector Position = FVector::ZeroVector; // The middle of its box
		FVector Velocity = FVector::ZeroVector; // On its pad, that of the giant
		FVector Facing = FVector::ForwardVector; // Level, length 1. On its pad, outwards
		bool bOnPad = false;
	};

	// GiantDrones Skiffs for each Apiary. Each flies out to a window nearby and back to its own pad, again and
	// again. It leaves and lands from the side, never through the giant.
	CABENGINETEST_API TArray<FDrone> DronesAt(double Time, const TArray<FGiant>& Giants, const FSettings& Settings, const FLookSettings& Look);
}
