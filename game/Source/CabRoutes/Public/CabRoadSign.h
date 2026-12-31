#pragma once

#include "CabRouteNetwork.h"

// Which ways lead on from a junction, as a board before it tells them. docs/gameplay/traffic-police-and-gps.md, Lane markers.
struct CABROUTES_API FCabRoadSign
{
	struct FRow
	{
		FCabLaneWay Onto;
		double TurnDeg = 0;  // To the left. 0 is straight on
		int32 Climbs = 0;    // 1 up to another road, -1 down
		int32 Floor = 0;     // and where that leads
		FString District;    // The first one on that way. Its name goes on the board,
		FString Place;       // or the name of this place if there is none, or if another row has it already
	};
	TArray<FRow> Rows; // From left to right

	// What stands before the end of this way. No rows if there is nothing to choose.
	static FCabRoadSign Before(const FCabRouteNetwork& Network, const FCabLaneWay& Way, double KnownWithinM, int32 MostRows);
	// The district that comes first on this way, on the same level. Empty if none does within so many metres.
	static FString Leads(const FCabRouteNetwork& Network, const FCabLaneWay& Way, double WithinM, const FString& NotThis);
};
