#pragma once

#include "CoreMinimal.h"

// The mouth of a parking garage in the wall of a building. Made by tools/grey_district/garages.py.
struct FCabMouth
{
	FVector Place = FVector::ZeroVector; // The middle of the opening, in the wall
	FVector Out = FVector::ForwardVector;
	double Yaw = 0; // The same way, in degrees
	bool bOpen = false; // A cab can fly in. Behind the others is the solid building

	// For saves. It stays the same as long as the garage does not move
	FString Id() const { return FString::Printf(TEXT("parking_%d_%d_%d"), FMath::RoundToInt32(Place.X), FMath::RoundToInt32(Place.Y), FMath::RoundToInt32(Place.Z)); }
};

namespace CabMouths
{
	// All of the city's, read once. Empty if the file is missing, and then there is a line in the log.
	CABCONTENT_API const TArray<FCabMouth>& All();
	// The open one that this place is inside of, or null. RoomM is its width, height and depth
	CABCONTENT_API const FCabMouth* Within(const FVector& Place, const FVector& RoomM);
	inline bool IsInside(const FVector& Place, const FVector& RoomM) { return Within(Place, RoomM) != nullptr; }
}
