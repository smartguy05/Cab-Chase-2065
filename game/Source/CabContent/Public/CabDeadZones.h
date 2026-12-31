#pragma once

#include "CoreMinimal.h"

// A patch of the Sump where lift hardly works, from content/map/places.json. docs/gameplay/systems-reference.md, Rules added for Act 2.
struct FCabDeadZone
{
	FString Id;
	FVector Middle = FVector::ZeroVector; // Metres
	double RadiusM = 0;
	double TallM = 0;

	bool Holds(const FVector& Place) const { return FMath::Abs(Place.Z - Middle.Z) < TallM / 2 && FVector::DistSquared2D(Place, Middle) < RadiusM * RadiusM; }
	double BottomM() const { return FMath::Max(0.0, Middle.Z - TallM / 2); }
};

namespace CabDeadZones
{
	// All of them, read once.
	CABCONTENT_API const TArray<FCabDeadZone>& All();
	// The one that holds this place, or none.
	CABCONTENT_API const FCabDeadZone* At(const FVector& Place);
	// The one whose edge is nearest, if that is within this many metres. Inside one that is nought.
	CABCONTENT_API const FCabDeadZone* Near(const FVector& Place, double WithinM);
}
