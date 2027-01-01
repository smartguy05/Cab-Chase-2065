#pragma once

#include "GameFramework/Actor.h"
#include "CabHides.generated.h"

class FJsonObject;
class UInstancedStaticMeshComponent;

// What stands at the hiding places: shelters, steam vents and parking towers with a few parked cars.
// The models are from tools/middles/alleys, and tools/grey_district/hides.py finds their places and writes Grey/hides.json.
UCLASS()
class ACabHides : public AActor
{
	GENERATED_BODY()

public:
	ACabHides();
	void Build(const FJsonObject& Hides);
	virtual void Tick(float DeltaSeconds) override;

	// How high a puff of steam has risen and how large it is, in metres, and how thick, from 0 to 1. Age goes from 0 to 1
	static FVector Puff(double Age, double RiseM, double FromM, double ToM);

private:
	struct FVent { FVector MouthCm = FVector::ZeroVector; UInstancedStaticMeshComponent* Steam = nullptr; };
	TArray<FVent> Vents;
	TArray<FVector> Seeds; // How far along each puff is, and how it drifts
	double ClockS = 0, LivesS = 1, RiseM = 0, FromM = 0, ToM = 0, Thick = 0, SteamFarM = 0;
};
