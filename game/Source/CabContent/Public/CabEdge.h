#pragma once

#include "CoreMinimal.h"

// Where the lift grid ends, and the city with it. docs/world/city.md, The edge of the city. The numbers are edge in content/tuning.json.
namespace CabEdge
{
	struct FNumbers
	{
		double FullM = 1e9, NoneM = 2e9; // From the middle of the city, to any of its four sides: the whole lift up to one, none from the other on
		double WallM = 3e9, GasM = 0;    // The inner face of the wall, and how high the gas lies outside
		double PullMs2 = 0, DropMs = 0;  // How a vehicle falls without the grid
		double LostS = 0;                // For how long somebody can be out there
		double BackFromM = 0, TurnedWithinM = 0; // Nobody is put back nearer to the edge than this, and near it they look into the city
		double PoliceStopM = 0;
	};
	CABCONTENT_API const FNumbers& Numbers();
	// How far towards one of the sides
	inline double OutM(const FVector& Place) { return FMath::Max(FMath::Abs(Place.X), FMath::Abs(Place.Y)); }
	// How much of the lift there is, from 0 to 1
	CABCONTENT_API double Grid(const FVector& Place);
	// The heading that leads away from the nearest side
	CABCONTENT_API double Inward(const FVector& Place);
	// The same place, or the nearest one where vehicles without a death wish still go
	CABCONTENT_API FVector Inside(const FVector& Place, double ShortM);
}
