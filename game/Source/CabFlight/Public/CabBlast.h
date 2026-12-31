#pragma once

#include "Components/SceneComponent.h"
#include "CabBlast.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;

// A cab going up: a flash and flying pieces, made of Unreal's own shapes. Shown only, so it pushes nothing.
// The fire and the smoke are in CabFumes.
UCLASS()
class CABFLIGHT_API UCabBlast : public USceneComponent
{
	GENERATED_BODY()

public:
	UCabBlast();
	// In data metres each second, so that the pieces fly on the way the cab was going.
	void Start(const FVector& PlaceM, const FVector& VelocityMs);
	void Stop();
	bool IsOn() const { return ForS >= 0; }

	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self) override;

private:
	enum EPart { Pieces, Dark, Parts };
	struct FBit
	{
		FVector Velocity = FVector::ZeroVector;
		FVector SizeM = FVector::OneVector;
		FRotator Spin = FRotator::ZeroRotator; // Degrees a second
		double GrowS = 0.1, GoneS = 1;
	};
	TArray<FBit> Bits[Parts];
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Shapes;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> Lamp;
	FVector Middle = FVector::ZeroVector;
	double ForS = -1;

	void Make();
	void Draw();
};
