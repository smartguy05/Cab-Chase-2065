#pragma once

#include "GameFramework/Actor.h"
#include "CabGates.generated.h"

class FCabRouteNetwork;

// The frame at the start of each lane, with its speed limit and where it leads. docs/gameplay/traffic-police-and-gps.md, Lane markers.
UCLASS()
class ACabGates : public AActor
{
	GENERATED_BODY()

public:
	ACabGates();
	void Build(const FCabRouteNetwork& Network);
};
