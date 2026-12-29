#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CabObstacle.generated.h"

class ACabPawn;
class UPrimitiveComponent;

UINTERFACE()
class CABFLIGHT_API UCabObstacle : public UInterface
{
	GENERATED_BODY()
};

// Something solid that moves or minds being hit: traffic, giants and the police. Anything else is a building.
class CABFLIGHT_API ICabObstacle
{
	GENERATED_BODY()

public:
	// In data measurements, metres a second.
	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const { return FVector::ZeroVector; }
	// What the cab hit: vehicle, police or giant.
	virtual FName KindOf(const UPrimitiveComponent* Part) const { return NAME_None; }
	// How large it is, in cubic metres, which stands for its weight. 0 is too heavy to move, like a building or a giant.
	virtual double WeightOf(const UPrimitiveComponent* Part) const { return 0; }
	// A cab flew into it, and goes on with Share of that speed: more against something light. Push points away from the cab, in data measurements, metres a second into it.
	virtual void WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, double Share, bool bCrash) {}
};
