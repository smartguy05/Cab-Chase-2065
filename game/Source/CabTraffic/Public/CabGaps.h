#pragma once

#include "CoreMinimal.h"

class FCabContent;

// Daredevil Gaps: whether somebody flew through one, between one moment and the next. docs/gameplay/exploration-and-progress.md, Daredevil Gaps.
namespace CabGaps
{
	// A word of gaps.those in content/tuning.json: the kind of one, or the model it is in
	CABTRAFFIC_API FString Word(const FCabContent& Content, const FString& Id, const TCHAR* Which);
	// From and To as seen from the middle of the opening: X through it, Y across and Z up
	CABTRAFFIC_API bool ThroughSlot(const FVector& From, const FVector& To, double WideM, double HighM);
	// As seen from the axle of a wheel, which is X, turned with it. The first spoke lies along Y
	CABTRAFFIC_API bool BetweenSpokes(const FVector& From, const FVector& To, int32 Spokes, double HubM, double RimM, double ClearM);
	// Between two that pass each other. Each is where somebody is as seen from it: X the way it goes
	CABTRAFFIC_API bool BetweenTwo(const FVector& FromA, const FVector& FromB, double LongM, double HighM, double AsideM);
}
