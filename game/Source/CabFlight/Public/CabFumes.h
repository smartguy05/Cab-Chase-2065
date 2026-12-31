#pragma once

#include "Components/SceneComponent.h"
#include "CabFumes.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

// Smoke, fire and sparks of one cab. Shown only, so it pushes nothing. The numbers are fumes in content/tuning.json.
// A puff is a ball that is soft from every side, so both players of a split screen see it right.
UCLASS()
class CABFLIGHT_API UCabFumes : public USceneComponent
{
	GENERATED_BODY()

public:
	UCabFumes();
	// How hurt the cab is, and where on it that shows. Data metres. Every frame
	void Hurting(double Health, const FVector& PlaceM, const FVector& VelocityMs, double Seconds);
	// A thick trail that nobody behind sees through. Every frame
	void Screen(const FVector& PlaceM, const FVector& VelocityMs, double Seconds);
	// Smog that it tears open behind it, from hardly to as much as it can. Every frame
	void Stir(const FVector& PlaceM, const FVector& VelocityMs, double Much, double Seconds);
	// A crash: sparks away from what was hit, more of them the harder it was, from 0 to 1
	void Knock(const FVector& PlaceM, const FVector& AwayM, const FVector& VelocityMs, double Hard);
	// The cab goes up in fire, which turns into smoke
	void Burst(const FVector& PlaceM, const FVector& VelocityMs);
	void Clear();
	// Sparks that are seen from far must be bigger than those of a cab
	double SparkSize = 1;
	int32 Count() const { return Puffs.Num() + Sparks.Num(); }

	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self) override;

private:
	struct FBit
	{
		FVector Place, Velocity;
		double LastS = 1, SizeM = 1, GrownM = 2, Heat = 0, Thick = 0.5, Seed = 0;
		double AgeS = 0;
	};
	TArray<FBit> Puffs, Sparks;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Clouds;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Streaks;
	double ScreenOwed = 0, StirOwed = 0;
	double SmokeOwed = 0, FlameOwed = 0, SparksInS = 1;

	bool Make();
	void Puff(const FVector& Place, const FVector& Velocity, double SizeM, double GrownM, double LastS, double Heat, double Thick);
	void Spark(const FVector& Place, const FVector& Velocity);
	void Draw();
};
