#pragma once

#include "CityRules.h"

// What the traffic, walkway, marker and giant rules share about lanes. Metres, as in CityRules.h.
namespace CabTest::Lanes
{
	// Every canyon has four lanes at each level, and two go each way.
	inline constexpr int32 LanesAcross = 4;

	inline double WayOf(int32 Lane) { return Lane < LanesAcross / 2 ? 1 : -1; }

	// The longest, widest and highest vehicle that uses lanes.
	const FVector& LargestVehicle();

	// How far a lane is from the middle of its canyon. Line is which canyon, counted in blocks from the
	// middle of the city. Along is the axis it runs along: 0 or 1.
	double Aside(int32 Lane, int32 Along, int32 Line, double Height, const FSettings& S);

	// Whether a giant or its drones need this level of this canyon. Traffic that would cross a giant's way
	// stays out too, so the way is always empty.
	bool IsFreightWay(int32 Along, int32 Line, double Height, const FSettings& S);

	// Whether a box is in the air that giants must have around them.
	bool InGiantsAir(const FBox& Box, const FSettings& S);
}
