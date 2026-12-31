#pragma once

#include "CoreMinimal.h"

// The only place that turns the measurements of the data files into Unreal's, and back.
// docs/production/technical-plan.md, "Shared measurements".
namespace CabUnits
{
	constexpr double FloorM = 3.5;
	constexpr double CmPerM = 100;

	// Data: x east, y north, z up, in metres. Unreal: X east, Y south, Z up, in centimetres. Unreal's Y is
	// to the right of X, and south is to the right of east, so without the minus the city would be a mirror image.
	inline FVector ToMetres(const FVector& Unreal) { return FVector(Unreal.X, -Unreal.Y, Unreal.Z) / CmPerM; }
	inline FVector ToUnreal(const FVector& Metres) { return FVector(Metres.X, -Metres.Y, Metres.Z) * CmPerM; }
	inline FVector FromUnreal(const FVector& Place) { return FVector(Place.X, -Place.Y, Place.Z) / CmPerM; }
}
