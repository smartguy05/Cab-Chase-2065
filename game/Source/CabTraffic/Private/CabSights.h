#pragma once

#include "GameFramework/Actor.h"
#include "CabSights.generated.h"

class FJsonObject;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

// The landmarks of the Halo, the Glassline and the Slant, and what moves on them: the Wheel turns, the Woman with the Soap turns to whoever passes,
// the light on the Needle beats, and share prices run round a block. tools/grey_district/sights.py finds their places. What is solid stands with the fronts of the streets.
UCLASS()
class ACabSights : public AActor
{
	GENERATED_BODY()

public:
	ACabSights();
	void Build(const FJsonObject& Streets);
	// A room of an alley, if somebody may dare something in it
	void Remember(const FString& Model, const FTransform& Where) { Stands.Add(Model, Where); }
	virtual void Tick(float DeltaSeconds) override;
	// How bright the light on the Needle is, from 0 to 1. It misses a beat now and then
	static double Beat(double S, double EachS, double MissEveryS);
	// How far it turns in this time towards where it wants to look, in degrees, never further than Most from where it hangs
	static double Turned(double Now, double Wanted, double Most, double Step);

	// Through the opening of this one, whose model it is measured in
	TOptional<FVector> MiddleOf(const FString& Model, const TArray<double>& Slot) const;
	bool Through(const FString& Model, const FVector& FromM, const FVector& ToM, const TArray<double>& Slot) const;
	TOptional<FVector> WheelMark() const;
	bool ThroughWheel(const FVector& FromM, const FVector& ToM, double ClearM) const;

private:
	void MakeSoap(const FTransform& Where);
	void MakeTicker(const TArray<TSharedPtr<class FJsonValue>>& Row);
	TMap<FString, FTransform> Stands;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Wheel;
	UPROPERTY()
	TObjectPtr<USceneComponent> Soap;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Tip;
	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> Cells;
	TArray<TPair<TCHAR, FColor>> Tape;
	TArray<float> TipPower;
	FRotator SoapRest = FRotator::ZeroRotator;
	FVector TickerAt = FVector::ZeroVector;
	double SoapDeg = 0, ClockS = 0, TickerS = 0;
	int32 TapeAt = 0;
};
