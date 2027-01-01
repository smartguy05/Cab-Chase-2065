#pragma once

#include "CabPress.h"
#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabChute.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// What moves and shines on one rubbish chute: its compactor, the lamps at its opening, and the rubbish that falls down it.
// ACabLandmarks builds the chute itself and makes one of these for each.
UCLASS()
class ACabChute : public AActor
{
	GENERATED_BODY()

public:
	ACabChute();
	// LowM is where the rubbish is gone, and BellM the foot of the mouth. Order sets its own time for the compactor
	void Build(const FTransform& Rim, const FTransform& PressPlace, const FVector& LowM, const FVector& BellM, int32 Number, int32 Order);
	// How far below this place the compactor is, if it will be shut when somebody comes there at this speed
	double FreeBelow(const FVector& PlaceM, double Ms) const;

	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildNumber(const FVector& BellM, const FVector& Up, int32 Number);
	// The compactor: two jaws, what they are for whoever hits them, and lamps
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
	FCabPlaceVoice Voice;
	FCabLoop Loop;
	double Loud = 0, HeardM = 0;
};
