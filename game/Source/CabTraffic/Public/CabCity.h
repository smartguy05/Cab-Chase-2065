#pragma once

#include "CabGaps.h"
#include "CabRouteNetwork.h"
#include "Subsystems/WorldSubsystem.h"
#include "CabCity.generated.h"

class ACabBooths;
class ACabDens;
class ACabLifts;
class ACabDrones;
class ACabGiants;
class ACabGlows;
class ACabDoors;
class ACabLandmarks;
class ACabSights;
class ACabWashing;
class UStaticMeshComponent;
class ACabLaneMarkers;
class ACabTraffic;
class ACabTrains;
class ACabTrams;
class ACabHarbor;
class ACabEdgeWall;

// Something for the mini-map, as a line drawing around its middle, so that colour is never the only signal.
struct FCabBlip
{
	FVector Place = FVector::ZeroVector;
	TArray<FVector2D> Shape;
	FLinearColor Colour = FLinearColor::White;
	bool bKeepAtEdge = false; // Shown at the edge when it is further away
};

// Where a cab stands at a hiding place that has its shape, and for a building the box that it can be in. Data metres.
struct FCabHideSpot
{
	FVector Place = FVector::ZeroVector, Middle = FVector::ZeroVector, Half = FVector::ZeroVector;
	double Yaw = 0;

	bool Holds(const FVector& At) const
	{
		const FVector Off = FVector(FVector2D(At - Middle).GetRotated(-Yaw), At.Z - Middle.Z).GetAbs() - Half;
		return Off.GetMax() < 0;
	}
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
	// How much the graphics card's driver still has to prepare. It is a lot when a version runs for the first time on a computer, and the
	// picture stutters until it is done. Afterwards the driver keeps it.
	static int32 PicturesLeft();

	FCabRouteNetwork& Network() { return Routes; }
	const FCabRouteNetwork& Network() const { return Routes; }
	// Seconds since the city opened. It stands still while the game is paused.
	double Clock() const { return ClockS; }
	ACabTraffic* Traffic() const { return Moving; }
	ACabGiants* Giants() const { return Ships; }
	ACabBooths* Booths() const { return Painters; }
	ACabDens* Dens() const { return Hidden; }
	ACabLifts* Lifts() const { return Hoists; }
	ACabTrains* Trains() const { return Rail; }
	// The Daredevil Gaps that somebody flew through between these two places. Data metres, asked in every frame
	// Null for a hiding place without a shape of its own, like a cab rank
	const FCabHideSpot* HideSpot(const FString& Id) const { return HideSpots.Find(Id); }
	// Where a small mark hints at each Daredevil Gap, in metres. A way has one near each end
	TArray<TPair<FString, FVector>> GapMarks() const;
	// The chute or pipe that is open to cabs and that this place is in, or just above. Ms is how fast they come, to know what will be shut by then
	bool TubeAt(const FVector& PlaceM, double Ms, bool bOnNose, struct FCabTube& Out) const;
	// Whether something of this size would meet a pipe that cabs fly in, on its way between two places
	bool MeetsPipe(const FVector& FromM, const FVector& ToM, double HalfM) const;
	TArray<FString> GapsPassed(const FVector& FromM, const FVector& ToM, double Kmh, double Leaned, CabGaps::FRuns& Runs) const;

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
	TObjectPtr<ACabHarbor> Harbor;
	UPROPERTY()
	TObjectPtr<ACabEdgeWall> Around;
	UPROPERTY()
	TObjectPtr<class ACabStrollers> Walkers;
	UPROPERTY()
	TObjectPtr<ACabLaneMarkers> Markers;
	UPROPERTY()
	TObjectPtr<ACabBooths> Painters;
	UPROPERTY()
	TObjectPtr<ACabDens> Hidden;
	UPROPERTY()
	TObjectPtr<ACabLifts> Hoists;
	UPROPERTY()
	TObjectPtr<ACabDrones> Couriers;
	UPROPERTY()
	TObjectPtr<ACabGlows> Lights;
	UPROPERTY()
	TObjectPtr<ACabLandmarks> Sights;
	UPROPERTY()
	TObjectPtr<ACabSights> Statues;
	TMap<FString, FCabHideSpot> HideSpots;
	UPROPERTY()
	TObjectPtr<ACabDoors> Gateways;
	UPROPERTY()
	TObjectPtr<ACabWashing> Washing;
	mutable TWeakObjectPtr<UStaticMeshComponent> Posts; // The row that one gap weaves through. Somebody else put it up
	const UStaticMeshComponent* PostsOf(const FString& Model) const;
	struct FTube { int32 Line = INDEX_NONE; double LongM = 0, FirstM = 0; bool bChute = false, bStops = false, bUnderChute = false, bMail = false, bLinen = false; double FunnelM = 0, BlowsMs = 0; FVector Leaves = FVector::ForwardVector; }; // How much of the line is built, and from where, and where a cab looks as it leaves
	TArray<FTube> Tubes;
	double TubeSmoothM = 0, TubeNearM = 0, TubeAboveM = 0, TubeClearM = 0, TubeLipM = 0, TubeFunnelM = 0;
};
