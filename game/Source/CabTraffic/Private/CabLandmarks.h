#pragma once

#include "CabPress.h"
#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabLandmarks.generated.h"

// The landmarks that have a real model, on their decks and ropes, with the people who look at them.
// tools/grey_district/landmarks.py finds their places and writes Grey/landmarks.json. Those of Noodle Heights are in ACabGreyDistrict.
class UBoxComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class ACabLandmarks : public AActor
{
	GENERATED_BODY()

public:
	ACabLandmarks();
	void Build();
	// How far below this place the compactor is, if it will be shut when somebody comes there at this speed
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
	// The compactor in Chute 7: two jaws, what they are for whoever hits them, and lamps
	void BuildPress(const FTransform& Where);
	void MovePress();
	// A lit frame on the rim of a chute, and arrows beside it that run down
	void BuildSign(const FTransform& Rim);
	// Every minute rubbish falls down it. The frame turns yellow and it rattles before that
	void BuildRubbish(const FVector& FromM, const FVector& ToM);
	void MoveRubbish(double Seconds);
	struct FPiece { double AfterS = 0; FVector Aside = FVector::ZeroVector, Spin = FVector::ZeroVector, Pushed = FVector::ZeroVector; };
	TArray<FPiece> RubbishPieces;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> PieceParts;
	UPROPERTY()
	TObjectPtr<USceneComponent> RubbishAt;
	TArray<TWeakObjectPtr<AActor>> WasHit, Arrived; // By what falls now
	FCabRubbish Rubbish;
	FVector ChuteTop = FVector::ZeroVector, ChuteWay = FVector::DownVector;
	double ChuteM = 0, RubbishAboveM = 0, RubbishHitM = 0, RubbishScratch = 0, RubbishNearM = 0, RubbishAgainS = 0;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ArrowLamps; // The top one first
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> EdgeLamp;
	double SignS = 0, SignPower = 0, SignRunsS = 1;
	UPROPERTY()
	TObjectPtr<USceneComponent> PressAt;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Jaws;
	UPROPERTY()
	TObjectPtr<UBoxComponent> Plate;
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PressLamps;
	FCabPress Press;
	double PressS = 0, JawM = 0, LampPower = 0, PressHeardM = 0;
	bool bPressWas = false;
};
