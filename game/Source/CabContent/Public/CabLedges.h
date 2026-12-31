#pragma once

#include "CoreMinimal.h"

// A drop-off place: a deck on the wall of a building, or a pier that leads from one to a stop. Made by tools/grey_district/dropoffs.py.
struct FCabLedge
{
	FVector Place = FVector::ZeroVector; // The middle of the front edge, on top of the deck. Cabs hover before it
	FVector Out = FVector::ForwardVector;
	double Yaw = 0;    // The same way, in degrees
	double WalkM = 0;  // From the back of a pier to the building. A deck on a wall has none
	FString Stop;      // Whose pier it is, in map/places

	// Metres to the left as it looks out, back from the edge, and up. The models are made in these.
	FVector At(double Left, double Back, double Up) const { return Place - Out * Back + FVector(-Out.Y, Out.X, 0) * Left + FVector(0, 0, Up); }
};

namespace CabLedges
{
	// All of the city's, read once. Empty if the file is missing, and then there is a line in the log.
	CABCONTENT_API const TArray<FCabLedge>& All();
	// The pier of a stop, or null
	CABCONTENT_API const FCabLedge* OfStop(const FString& PlaceId);
}
