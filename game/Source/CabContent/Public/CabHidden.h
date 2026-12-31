#pragma once

#include "CoreMinimal.h"

// A dog, cat, sign or booster to find, where tools/grey_district/finds.py put it: on a wall or a roof near its place on the map.
struct FCabHidden
{
	FString Id, Set;
	FVector Place = FVector::ZeroVector;
	FVector Out = FVector::ForwardVector; // Away from the wall
	double Yaw = 0;                       // The same way, in degrees
};

namespace CabHidden
{
	// All of them, read once. Empty if the file is missing, and then there is a line in the log.
	CABCONTENT_API const TArray<FCabHidden>& All();
}
