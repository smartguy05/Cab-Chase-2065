#pragma once

#include "UObject/Object.h"
#include "CabWantedBoards.generated.h"

class ACabGreyTowers;
class ACabPawn;
class UTextureRenderTarget2D;

struct FCabWantedBoardNumbers
{
	int32 FromLevel = 0, AllFromLevel = 0;
	double Share = 0, AheadM = 0, BackM = 0, AheadDeg = 0;
	TArray<FVector2D> NotIn; // Heights in metres
	static FCabWantedBoardNumbers Read();
	// Whether the police want this one now. bHas: they have it already.
	bool Wants(const FVector& Board, float Seed, int32 State, const FVector& Cab, const FVector& Way, int32 Level, bool bHas) const;
};

// The billboards near a wanted cab show it. docs/world/city.md, Wanted pictures.
UCLASS()
class UCabWantedBoards : public UObject
{
	GENERATED_BODY()

public:
	void Step(ACabPawn& Cab, int32 Level, double Seconds);
	void End();
	int32 Count() const { return Has.Num(); }

private:
	void Picture(ACabPawn& Cab);
	FCabWantedBoardNumbers Numbers;
	TWeakObjectPtr<ACabGreyTowers> Towers;
	TSet<int32> Has;
	double WaitS = 0;
	bool bTaken = false;
	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> Paint;
	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> Way;
};
