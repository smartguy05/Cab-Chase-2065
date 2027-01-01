#pragma once

#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabEdgeWall.generated.h"

class UInstancedStaticMeshComponent;
class UTextRenderComponent;

// Where the city ends: the wall with its fans, the wrecks along it, the gas outside, and the signs that hang in the air before it.
// docs/world/city.md, The edge of the city. What it does to vehicles is CabEdge.
UCLASS()
class CABTRAFFIC_API ACabEdgeWall : public AActor
{
	GENERATED_BODY()

public:
	ACabEdgeWall();
	void Build();
	void Fly(double ClockS, double Seconds);

	// The places in the air where a sign can hang, near somebody. It is the same one for as long as they are near it
	struct FSpot
	{
		int32 Side = 0, Along = 0, Up = 0;
		bool operator==(const FSpot& B) const { return Side == B.Side && Along == B.Along && Up == B.Up; }
	};
	struct FLattice
	{
		double AtM = 0, AlongM = 120, ApartM = 90, SeenM = 300;
		FVector PlaceOf(const FSpot& Spot) const;
		TArray<FSpot> Near(const FVector& Place) const;
	};

private:
	struct FSign
	{
		FSpot Spot;
		bool bWanted = false, bShown = false, bBack = false; // bBack: seen from outside, it shows the way home
		double Open = 0; // From 0 to 1
	};
	FLattice Lattice;
	double GrowsS = 0.3, FanDegS = 0, FansWithinM = 0, FansHeardM = 0, FansLoud = 0, AlarmLoud = 0, WallHighM = 600;
	TArray<FTransform> FanAt;
	TArray<FVector> FanPlace;
	TArray<FSign> Signs;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Fans;
	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> Boards;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> Words; // Two for each sign
	UPROPERTY()
	TObjectPtr<USceneComponent> Ear;
	FCabLoop FanLoop, AlarmLoop;
	FCabPlaceVoice FanVoice, AlarmVoice;
	FString Turn, Ends, Home, HomeMore;

	void MakeSign(double WideM, double TallM);
};
