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
	bool bFloats = false; // No building is near, so the pier ends at a cabin of its own
	TArray<FVector> Way;  // A model of its own stands here instead of the pier, and this is how people walk in: metres left, back and up

	// Metres to the left as it looks out, back from the edge, and up. The models are made in these.
	FVector At(double Left, double Back, double Up) const { return Place - Out * Back + FVector(-Out.Y, Out.X, 0) * Left + FVector(0, 0, Up); }
};

// One side of a station of a metro line. Trains stop behind it, and cabs hover before it. Made by tools/grey_district/stations.py.
struct FCabPlatform
{
	FCabLedge Edge;    // The middle of the outer edge. WalkM is from there to the building, or 0
	double WalkLeft = 0; // How far to the left of the middle that way is
	FString Station, Name, Line;
};

namespace CabLedges
{
	CABCONTENT_API const TArray<FCabPlatform>& Platforms();
	// All of the city's, read once. Empty if the file is missing, and then there is a line in the log.
	CABCONTENT_API const TArray<FCabLedge>& All();
	// The respray booths. Place is the middle of the front edge of the floor, and Stop is the ID in map/places
	CABCONTENT_API const TArray<FCabLedge>& Booths();
	// The pier of a stop, or null
	CABCONTENT_API const FCabLedge* OfStop(const FString& PlaceId);
}
