#pragma once

#include "CoreMinimal.h"

class FCabProgress;
class FSlateWindowElementList;
struct FGeometry;

// The reward of driver rank 10: a wide circle on the map round each of the last few things of a set. docs/gameplay/screens.md, City map.
namespace CabMapAreas
{
	// Those of one layer of the map. At says where a place is on the screen, and Scale how many pixels a metre has.
	// Only the one under the pointer says what it is, until they are so large that there is room for all.
	void Draw(FSlateWindowElementList& Out, const FGeometry& Geometry, int32 On, const FCabProgress& Me, const FString& Layer, double Scale, const FVector2D& Pointer, TFunctionRef<FVector2D(const FVector&)> At);
}
