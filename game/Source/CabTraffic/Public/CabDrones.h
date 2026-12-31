#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CabDrones.generated.h"

class ACabGiants;
class FCabContent;
class UInstancedStaticMeshComponent;

struct CABTRAFFIC_API FCabDroneNumbers
{
	int32 Each = 0;
	double Ms = 0, PushMs2 = 0, ReachM = 0, LeastM = 0, WaitFromS = 0, WaitToS = 0, WindowS = 0, OffWallM = 0;
	double DodgeM = 0, DodgeMs = 0, HitM = 0, Scratch = 0, NearM = 0, DownS = 0;
	static bool Read(const FCabContent& Content, FCabDroneNumbers& Out, FString& OutProblem);
};

// The delivery drones of one flying depot: from the ship to a window nearby and back. Data metres. docs/gameplay/traffic-police-and-gps.md, Giants.
class CABTRAFFIC_API FCabDroneSwarm
{
public:
	enum class EDoes : uint8 { Aboard, Out, AtWindow, Back, Down };
	struct FDrone
	{
		EDoes Does = EDoes::Aboard;
		FVector Place = FVector::ZeroVector, Velocity = FVector::ZeroVector, To = FVector::ZeroVector, Wall = FVector::ZeroVector;
		double LeftS = 0; // Of waiting, or of falling
		double Side = 1;  // Of the ship, where its bay is
		double Along = 0; // From the middle of the ship
	};
	struct FShip { FVector Place = FVector::ZeroVector, Way = FVector::ForwardVector, Velocity = FVector::ZeroVector, SizeM = FVector::ZeroVector; };

	FCabDroneSwarm(const FCabDroneNumbers& InNumbers, int32 Seed);
	// Look gives the first wall on the way, if there is one. Cabs dodge none of this: the drones dodge them.
	void Fly(const FShip& Ship, const TArray<FVector>& Cabs, double Seconds, TFunctionRef<bool(const FVector& From, const FVector& To, FVector& OutWall)> Look);
	// Those that a cab at this place, this large, runs into. They fall.
	int32 Hit(const FVector& Cab, const FVector& Velocity, double RadiusM);
	const TArray<FDrone>& Drones() const { return All; }

private:
	FCabDroneNumbers Numbers;
	FRandomStream Dice;
	TArray<FDrone> All;
	static FVector Bay(const FShip& Ship, const FDrone& One);
};

UCLASS()
class CABTRAFFIC_API ACabDrones : public AActor
{
	GENERATED_BODY()

public:
	ACabDrones();
	bool Start(const ACabGiants& Ships, FString& OutProblem);
	void Fly(const ACabGiants& Ships, double Seconds);
	int32 Count() const; // Of those in the air

private:
	FCabDroneNumbers Numbers;
	TArray<int32> Depots; // Which ships
	TArray<FCabDroneSwarm> Swarms;
	TArray<bool> bShown;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Shown;
	FVector Middle = FVector::ZeroVector;
};
