#pragma once

#include "CabGaps.h"
#include "CabRouteNetwork.h"
#include "Subsystems/WorldSubsystem.h"
#include "CabCity.generated.h"

class ACabBooths;
class ACabDrones;
class ACabGiants;
class ACabGlows;
class ACabLandmarks;
class ACabLaneMarkers;
class ACabTraffic;
class ACabTrains;
class ACabTrams;

// Something for the mini-map, as a line drawing around its middle, so that colour is never the only signal.
struct FCabBlip
{
	FVector Place = FVector::ZeroVector;
	TArray<FVector2D> Shape;
	FLinearColor Colour = FLinearColor::White;
	bool bKeepAtEdge = false; // Shown at the edge when it is further away
};

// What moves and what is open in the city of one game. Everybody in the game shares it.
UCLASS()
class CABTRAFFIC_API UCabCity : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCabCity* Of(const UObject* Anything);

	// Reads the map and starts traffic, giants and lane markers. False, with the reason, if the map cannot be read.
	bool Open(FString& OutProblem);
	bool IsOpen() const { return bOpen; }

	FCabRouteNetwork& Network() { return Routes; }
	const FCabRouteNetwork& Network() const { return Routes; }
	// Seconds since the city opened. It stands still while the game is paused.
	double Clock() const { return ClockS; }
	ACabTraffic* Traffic() const { return Moving; }
	ACabGiants* Giants() const { return Ships; }
	ACabBooths* Booths() const { return Painters; }
	ACabTrains* Trains() const { return Rail; }
	// The Daredevil Gaps that somebody flew through between these two places. Data metres, asked in every frame
	// Where a small mark hints at each Daredevil Gap, in metres. A way has one near each end
	TArray<TPair<FString, FVector>> GapMarks() const;
	TArray<FString> GapsPassed(const FVector& FromM, const FVector& ToM, double Kmh, CabGaps::FRuns& Runs) const;

	// Whoever has something for the mini-map of a player adds it here. Asked in every frame.
	TArray<TFunction<void(const APawn* For, TArray<FCabBlip>&)>> Blips;

	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCabCity, STATGROUP_Tickables); }

private:
	FCabRouteNetwork Routes;
	bool bOpen = false;
	double ClockS = 0;
	UPROPERTY()
	TObjectPtr<ACabTraffic> Moving;
	UPROPERTY()
	TObjectPtr<ACabGiants> Ships;
	UPROPERTY()
	TObjectPtr<ACabTrains> Rail;
	UPROPERTY()
	TObjectPtr<ACabTrams> Trolleys;
	UPROPERTY()
	TObjectPtr<ACabLaneMarkers> Markers;
	UPROPERTY()
	TObjectPtr<ACabBooths> Painters;
	UPROPERTY()
	TObjectPtr<ACabDrones> Couriers;
	UPROPERTY()
	TObjectPtr<ACabGlows> Lights;
	UPROPERTY()
	TObjectPtr<ACabLandmarks> Sights;
};
