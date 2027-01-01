#pragma once

#include "GameFramework/Actor.h"
#include "CabWashing.generated.h"

class FJsonObject;
class UInstancedStaticMeshComponent;

// Washing and awnings across the alleys. Everybody flies through them, and nobody sees through them: they swing and flap.
// tools/grey_district/alleys.py finds their places and writes Grey/alleys.json.
UCLASS()
class ACabWashing : public AActor
{
	GENERATED_BODY()

public:
	ACabWashing();
	void Build(const FJsonObject& Alleys);
	// Whether a cab that is here touches any of it
	bool IsTouched(const FVector& PlaceM) const;

	virtual void Tick(float DeltaSeconds) override;

private:
	struct FPiece { int32 Kind = 0, Index = 0; FTransform At; double Turn = 0, Speed = 0; bool bIn = false, bStill = true; };
	bool Touches(const FPiece& Piece, const FVector& PlaceM) const;
	TArray<FPiece> Pieces;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Kinds; // What gives way: each sheet, and each side of an awning
	FVector CabHalfM = FVector::ZeroVector;
	double Spring = 0, Damp = 0, Push = 0, Most = 0;
};
