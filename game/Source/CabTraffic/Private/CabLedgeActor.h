#pragma once

#include "GameFramework/Actor.h"
#include "CabLedgeActor.generated.h"

class FCabRouteNetwork;

// The drop-off places on the buildings, the piers at the stops, and the people there. docs/gameplay/traffic-police-and-gps.md, Drop-off places.
UCLASS()
class ACabLedges : public AActor
{
	GENERATED_BODY()

public:
	ACabLedges();
	void Build(const FCabRouteNetwork& Network);

	// How somebody comes out of a door, and where they stop. Nobody else stands there
	struct FWalk { TArray<FVector> Way; double Yaw = 0; };
	TArray<FWalk> Walks;
};
