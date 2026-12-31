#pragma once

#include "CoreMinimal.h"

struct FCabFlightState;

// A line from the cab to a building's corner, or to something large that flies. Data metres. docs/gameplay/cabs-and-garage.md, Accessories.
struct CABFLIGHT_API FCabGrapple
{
	FVector To = FVector::ZeroVector;     // Where it holds
	FVector Moving = FVector::ZeroVector; // How fast that goes
	double RopeM = 0;                     // It winds in what hangs loose, and never pays out again
	double LeastM = 0;
	bool bTows = false; // It hangs from something, and does not swing
	double Side = 0;    // Of the corner. 1 is the left
	double Heading = 0; // Where it lets go: along the open street round the corner
	bool bRound = false; // It is there
	double SwungDeg = 0;
	double ForS = 0;

	// Before each step of the flight. A corner turns the cab round itself without slowing it. What tows it gives a movement to add.
	FVector Step(FCabFlightState& State, double Dt);
};
