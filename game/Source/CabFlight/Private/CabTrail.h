#pragma once

#include "Components/SceneComponent.h"
#include "CabBuild.h"
#include "CabTrail.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;

// What a boost leaves in the air: bands of light, or paper. For show only: nobody sees a cab better or worse for it, and nothing
// touches it. It stays where it was made and fades. The kinds are paint.trails in content/tuning.json.
UCLASS()
class UCabTrail : public USceneComponent
{
	GENERATED_BODY()

public:
	// Instead of its own colours it takes the underglow, if it is a trail that does. Unset for none
	void Use(const TOptional<FCabTrail>& Its, const TOptional<FLinearColor>& Under);
	// From here, in Unreal's world. The drift is for a cab that stands still while somebody looks at it
	void Step(const FTransform& Tail, const FVector& VelocityCms, const FVector& DriftCms, bool bOn, double Seconds);
	void Clear();
	int32 Count() const;
	bool HasAny() const { return Now.IsSet(); }

private:
	struct FPoint { FVector Place, Side, Up; double AgeS = 0; bool bJoins = false; }; // Joins the one before it
	struct FBit { FVector Place, Velocity; FRotator Turned, Spins; double AgeS = 0, LastS = 0; };
	static constexpr int32 Most = 64; // For each line, and bits of each colour
	TOptional<FCabTrail> Now;
	TArray<FPoint> Points; // A ring, so that a piece keeps its own instance
	TArray<FBit> Bits;     // Most of each colour, one colour after the other
	int32 Next = 0;
	double Owed = 0;
	bool bWasOn = false, bShown = false;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Lines; // One for each colour
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	void Make(int32 Colours);
};
