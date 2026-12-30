#pragma once

#include "CoreMinimal.h"

// The mouth of a parking garage in the wall of a building. Made by tools/grey_district/garages.py.
struct FCabMouth
{
	FVector Place = FVector::ZeroVector; // The middle of the opening, in the wall
	FVector Out = FVector::ForwardVector;
	double Yaw = 0; // The same way, in degrees
};

namespace CabMouths
{
	// All of the city's, read once. Empty if the file is missing, and then there is a line in the log.
	CABCONTENT_API const TArray<FCabMouth>& All();
}
