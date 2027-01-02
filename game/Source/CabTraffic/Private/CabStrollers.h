#pragma once

#include "GameFramework/Actor.h"
#include "CabStrollers.generated.h"

class ACabLedges;
class UInstancedStaticMeshComponent;

// People on their way: out of a door, across a drop-off place, a wait and back in, and up and down the platforms of the metro.
// docs/gameplay/traffic-police-and-gps.md, People on their way. Where somebody is depends only on the clock, so every player sees the same.
UCLASS()
class ACabStrollers : public AActor
{
	GENERATED_BODY()

public:
	ACabStrollers();
	void Build(ACabLedges& Ledges);
	void Walk(double ClockS);

private:
	struct FOne
	{
		TArray<FVector> Way; // In metres
		double LongM = 0, WaitS = 0, InsideS = 0, StartS = 0;
		double Yaw = 0;       // The way they look while they wait at the far end
		bool bDoor = false;   // The way begins behind a door, so nobody sees them there
		int32 Kind = 0;
	};
	// False while they are indoors
	bool At(const FOne& One, double ClockS, FTransform& Out, bool& bWalks) const;
	TArray<FOne> All;
	TArray<int32> Near;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Shown; // One for each of Kinds
	double WalkMs = 0, SeenM = 0, AskS = 0, BeforeS = 0;
};
