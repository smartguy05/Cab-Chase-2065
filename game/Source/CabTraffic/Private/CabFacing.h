#pragma once

#include "CabUnits.h"

// A model that looks along its own Y, turned to fly along this heading and slope, in degrees.
// In the game its own X is to the right, and its Y comes towards whoever flies in
inline FTransform CabFacing(const FVector& PlaceM, double Heading, double Slope)
{
	const double H = FMath::DegreesToRadians(Heading), S = FMath::DegreesToRadians(Slope);
	const FVector Side(FMath::Sin(H), -FMath::Cos(H), 0), Way(FMath::Cos(S) * FMath::Cos(H), FMath::Cos(S) * FMath::Sin(H), FMath::Sin(S));
	const FVector Up = FVector::CrossProduct(Side, Way);
	return FTransform(FRotationMatrix::MakeFromXZ(FVector(Side.X, -Side.Y, Side.Z), FVector(Up.X, -Up.Y, Up.Z)).ToQuat(), CabUnits::ToUnreal(PlaceM));
}
