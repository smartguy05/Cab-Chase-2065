#pragma once

#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabCrowds.generated.h"

class FJsonObject;
class UInstancedStaticMeshComponent;

// The crowds that a cab can hide in. They make room for a cab that comes slowly, and run to the edge of their square from one that is fast.
// tools/grey_district/hides.py finds the places of the squares. docs/gameplay/systems-reference.md, Hiding in a crowd.
UCLASS()
class ACabCrowds : public AActor
{
	GENERATED_BODY()

public:
	ACabCrowds();
	void Build(const FJsonObject& Hides);
	virtual void Tick(float DeltaSeconds) override;

	// Where somebody wants to stand, from the middle of their square whose half this is, in metres. Cab is null if none is low enough to mind
	static FVector2D Wants(const FVector2D& Home, const FVector2D& Half, bool bScattered, const FVector2D* Cab, double RoomM);

private:
	struct FPerson { int32 Kind = 0, Index = 0; FVector2D Home = FVector2D::ZeroVector, At = FVector2D::ZeroVector; double Face = 0, Now = 0, Seed = 0, Walks = 0; bool bDances = false, bPartner = false; };
	struct FCrowd { FTransform At; FVector2D Half = FVector2D::ZeroVector; double ScatteredUntilS = 0; TArray<FPerson> People; };
	FTransform Stand(const FCrowd& Crowd, const FPerson& Person, bool bWalks) const;
	TArray<FCrowd> Crowds;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Kinds;
	FCabLoop Talk; // Of the nearest crowd
	FCabCrowdVoice Voice;
	double HeardNearM = 0, HeardFarM = 0, Loud = 0;
	double ClockS = 0, RoomM = 0, LowM = 0, WalkMs = 0, RunMs = 0, StirM = 0, NearM = 0, FastMs = 0, ScatterS = 0, DanceDeg = 0, DanceM = 0;
};
