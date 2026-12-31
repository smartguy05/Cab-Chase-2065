#pragma once

#include "Components/PrimitiveComponent.h"

// For whatever moves through the city, before it is registered. It is lit like everything else, but the light in the streets does
// not bounce off it. Otherwise Unreal takes new pictures of every vehicle's sides in every frame, which cost 12 ms of 41.
inline void CabMoves(UPrimitiveComponent& Part)
{
	Part.bAffectDynamicIndirectLighting = false;
	Part.bAffectDistanceFieldLighting = false;
}
