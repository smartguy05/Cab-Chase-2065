#pragma once

#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabLandmarks.generated.h"

// The landmarks that have a real model, on their decks and ropes, with the people who look at them.
// tools/grey_district/landmarks.py finds their places and writes Grey/landmarks.json. Those of Noodle Heights are in ACabGreyDistrict.
class ACabChute;
class UStaticMeshComponent;

UCLASS()
class ACabLandmarks : public AActor
{
	GENERATED_BODY()

public:
	ACabLandmarks();
	void Build();
	// How far below this place a compactor is, if it will be shut when somebody comes there at this speed
	double FreeBelow(const FVector& PlaceM, double Ms) const;
	// Through the opening of this landmark, whose model it is measured in
	TOptional<FVector> MiddleOf(const FString& Model, const TArray<double>& Slot) const;
	bool Through(const FString& Model, const FVector& FromM, const FVector& ToM, const TArray<double>& Slot) const;

	virtual void Tick(float DeltaSeconds) override;

private:
	// The Heart: its wheel turns once for each beat, and takes the crosshead up and down
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Crosshead;
	double BeatS = 0, StrokeM = 0, HeartS = 0;
	// What some of them sound like, and how far away
	struct FHeard { FName Kind; FVector At; double Loud = 0; FCabPlaceVoice Voice; FCabLoop Loop; };
	TArray<FHeard> Sounds;
	double NearM = 0, FarM = 0;
	TMap<FString, FTransform> Stands;
	UPROPERTY()
	TArray<TObjectPtr<ACabChute>> Chutes;
};
