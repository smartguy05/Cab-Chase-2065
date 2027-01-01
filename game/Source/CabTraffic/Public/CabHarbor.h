#pragma once

#include "CabAir.h"
#include "CabObstacle.h"
#include "GameFramework/Actor.h"
#include "CabHarbor.generated.h"

class UStaticMeshComponent;

// The way of an airship from its gate, out of the city and back. docs/world/districts/halo.md, The Long Goodbye.
struct CABTRAFFIC_API FCabAirshipTrip
{
	double EveryS = 0;                    // From one departure of a gate to the next
	double SlowMs = 0, CruiseMs = 0, SlowMs2 = 0, FasterMs2 = 0;
	double BackS = 0, TurnS = 0;          // It backs out for so long, and then turns round
	double ClimbM = 0, GoneM = 0, GoneS = 0;

	static bool Read(const class FCabContent& Content, FCabAirshipTrip& Out, FString& OutProblem);
	struct FAt
	{
		double OutM = 0;     // From its place at the gate
		double OutMs = 0;    // Below 0 when it comes back
		double TurnDeg = 0;  // 0 with its bow at the gate, 180 with its stern
		double UpM = 0;
		bool bGone = false;  // Far away
		bool bMoored = false;
	};
	FAt At(double ClockS) const;
	double AwayS() const { return LeaveS * 2 + GoneS; }
	bool Plan(); // False if the numbers do not fit together

private:
	double LeaveS = 0;
	double Far(double S, double& OutMs) const; // How far it is, so many seconds after it let go
};

// The airships that moor at the terminal. The terminal itself is one of ACabLandmarks.
UCLASS()
class CABTRAFFIC_API ACabHarbor : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabHarbor();
	bool Start(FString& OutProblem);
	void Fly(double ClockS);
	int32 Count() const { return Hulls.Num(); }
	int32 Moored() const;

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "giant"; }

private:
	struct FShip
	{
		double StartS = 0, OutDeg = 0, MooredM = 0; // MooredM: from the middle of the tower to its own
		double LongM = 0;
		FVector Place = FVector::ZeroVector, Velocity = FVector::ZeroVector;
		FCabAirshipTrip::FAt Is;
	};
	FCabAirshipTrip Trip;
	FVector Middle = FVector::ZeroVector;
	double HeardM = 0;
	TArray<FShip> Ships;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Hulls;
	FCabPassers Heard;
};
