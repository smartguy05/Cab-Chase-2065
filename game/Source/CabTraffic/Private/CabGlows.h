#pragma once

#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabGlows.generated.h"

// The lit landmarks of the Sump, by which cabs find their way in the smog, and the sound of the Falls.
// docs/world/districts/sump.md. The places are in Grey/glows.json, the numbers in smog.glows. Stand-ins until the real landmarks are there.
UCLASS()
class ACabGlows : public AActor
{
	GENERATED_BODY()

public:
	ACabGlows();
	void Build();
	virtual void Tick(float DeltaSeconds) override;
	// Through the turning wheel, between two of its spokes
	// Halfway between the axle and the rim, below it
	TOptional<FVector> WheelMark() const;
	bool ThroughWheel(const FVector& FromM, const FVector& ToM, double ClearM) const;

private:
	void NobodySees(const TCHAR* Name, const FVector& FromM, const FVector& ToM, double TopM);
	void Pour(const FString& Numbers, const FVector& FromM, const FVector& ToM, const FVector& Out);
	UPROPERTY()
	TObjectPtr<USceneComponent> Wheel; // It never stops, so nobody takes it for a lift that failed
	double TurnS = 60, WheelM = 0;
	FVector Falls = FVector::ZeroVector;
	double FallsHeardM = 0, FallsLoud = 0, FallsTopM = 0;
	UPROPERTY()
	TObjectPtr<USceneComponent> FallsAt;
	FCabLoop Water;
	double Low = 0, Mid = 0, High = 0, Surge = 0;
	FRandomStream Dice{ 60 };
};
