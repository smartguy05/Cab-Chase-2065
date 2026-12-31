#pragma once

#include "GameFramework/Actor.h"
#include "CabSigns.generated.h"

class FCabRouteNetwork;

// The boards before each junction. docs/gameplay/traffic-police-and-gps.md, Lane markers.
UCLASS()
class ACabSigns : public AActor
{
	GENERATED_BODY()

public:
	ACabSigns();
	void Build(const FCabRouteNetwork& Network);
};
