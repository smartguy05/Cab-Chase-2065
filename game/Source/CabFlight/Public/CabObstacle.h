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
	// A cab flew into it. Push points away from the cab, in data measurements, metres a second into it.
	virtual void WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, bool bCrash) {}
};
