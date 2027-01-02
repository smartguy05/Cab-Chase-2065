#pragma once

#include "Components/PrimitiveComponent.h"

// For whatever moves through the city, before it is registered. It is lit like everything else, but the light in the streets does
// not bounce off it. Otherwise Unreal takes new pictures of every vehicle's sides in every frame, which cost 12 ms of 41.
//
// Never move anything with ETeleportType::TeleportPhysics while the city is open. Since 5.9 Unreal notes every such move for a network
// server, makes a list of all of them in each picture, and without a network nobody ever frees those lists: 90 MB a minute.
// A plain move puts the body in its new place just as quickly.
inline void CabMoves(UPrimitiveComponent& Part)
{
	Part.bAffectDynamicIndirectLighting = false;
	Part.bAffectDistanceFieldLighting = false;
}
