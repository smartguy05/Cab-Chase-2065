#pragma once

#include "GameFramework/Actor.h"
#include "CabDust.generated.h"

class UInstancedStaticMeshComponent;

// What gives a dead zone away: everywhere else dust and drops hang in the air, and there they fall. The pull is CabFlight's.
UCLASS()
class CABTRAFFIC_API ACabDust : public AActor
{
	GENERATED_BODY()

public:
	ACabDust();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FMote { FVector Off; double Down = 0; double SpeedMs = 0; double LongM = 0; };
	TArray<TArray<FMote>> Motes; // For each zone
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Shown;
	double FarM = 0;
};
