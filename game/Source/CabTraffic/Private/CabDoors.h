#pragma once

#include "CabPress.h"
#include "GameFramework/Actor.h"
#include "CabDoors.generated.h"

class FJsonObject;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// The doors that open and shut in the alleys, each in its own time, with the frames at the slots and the lamps at the forks.
// tools/grey_district/alleys.py finds their places and writes Grey/alleys.json.
UCLASS()
class ACabDoors : public AActor
{
	GENERATED_BODY()

public:
	ACabDoors();
	void Build(const FJsonObject& Alleys);
	int32 Count() const { return Doors.Num(); }
	// The door of this alley that somebody flew through between two places, or none. OutTurn counts how often it opened before
	int32 Through(const FString& Alley, const FVector& FromM, const FVector& ToM, int64& OutTurn) const;
	// The middle of the first door of an alley
	TOptional<FVector> MiddleOf(const FString& Alley) const;

	virtual void Tick(float DeltaSeconds) override;

	struct FDoor
	{
		FString Alley;
		FCabPress Press;
		double StartS = 0;                // Each alley has its own time
		double SlideM = 0;                // Sideways, or down for a shutter
		bool bUpright = false, bWas = false;
		TArray<UStaticMeshComponent*> Leaves;
		UBoxComponent* Plate = nullptr;   // What a cab hits while it is shut
		UMaterialInstanceDynamic* Lamps = nullptr;
		double HalfM = 0;
		bool bTram = false, bWarned = false; // No leaves, but a tram that crosses from house to house
		FVector MiddleCm = FVector::ZeroVector;
	};

private:
	void Move(FDoor& Door);
	bool IsSomebodyIn(const FDoor& Door) const;
	bool IsHeard(const FDoor& Door) const;
	TArray<FDoor> Doors; // Their parts are components of this actor, which keep them alive, and the lamps are below
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
	double ClockS = 0, LampPower = 0, HeardM = 0;
};
