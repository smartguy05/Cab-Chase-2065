#pragma once

#include "LookRules.h"

// Lane markers: holograms that show where the lanes are and which way they go. The rules are in
// docs/gameplay/traffic-police-and-gps.md#lane-markers. Only rules, no engine objects. Metres and seconds.
namespace CabTest
{
	enum class EMarker : uint8
	{
		EdgeLight,    // One dash of the line along each side of a lane
		Arrow,        // A chevron in the middle of a lane
		Gate,         // A frame that the traffic flies through, 30 to 100 m after the middle of a junction
		JunctionSign, // A board beside or above the lane, before a junction
	};

	inline constexpr int32 MarkerKindCount = 4;
	inline constexpr double ArrowsInAWave = 4; // The light of the arrows is as bright again after this many

	struct FMarker
	{
		EMarker Kind = EMarker::EdgeLight;
		FVector Position = FVector::ZeroVector; // Its middle, inside its block
		FVector Facing = FVector::ForwardVector; // The way traffic flows, length 1. Along x or y unless it is crooked
		FVector Size = FVector::ZeroVector;     // Along Facing, across it, and up. A gate is hollow
		bool bDead = false;    // No light at all
		bool bFlickers = false; // Not dead
		bool bCrooked = false; // Knocked 2 to 30 degrees out of line
	};

	// The markers of one block, only for lanes that are open to traffic. Not every lane has them. The Halo
	// and the Glassline have perfect ones, some in the Middles are broken or crooked, most in the Shade are
	// dead and the Sump has none. Ask once when the block loads, not every frame.
	CABENGINETEST_API TArray<FMarker> MarkersIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look);

	// How bright a working one is in each layer, where 1 is the brightest.
	CABENGINETEST_API double MarkerGlow(ELayer Layer, const FLookSettings& Look);

	// How much of a marker shows from this far away, from 0 to 1: nothing from MarkerFadeIn on, all of it near by.
	CABENGINETEST_API double MarkerFade(double Distance, const FLookSettings& Look);

	// How bright an arrow is now, from 0 to 1. The light runs from arrow to arrow the way traffic flows, and
	// comes back every MarkerPulse seconds.
	CABENGINETEST_API double MarkerPulseAt(const FMarker& Arrow, double Time, const FLookSettings& Look);
}
