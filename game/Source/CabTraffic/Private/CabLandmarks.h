#pragma once

#include "GameFramework/Actor.h"
#include "CabLandmarks.generated.h"

// The landmarks that have a real model, on their decks and ropes, with the people who look at them.
// tools/grey_district/landmarks.py finds their places and writes Grey/landmarks.json. Those of Noodle Heights are in ACabGreyDistrict.
UCLASS()
class ACabLandmarks : public AActor
{
	GENERATED_BODY()

public:
	ACabLandmarks();
	void Build();
	// Through the opening of this landmark, whose model it is measured in
	bool Through(const FString& Model, const FVector& FromM, const FVector& ToM, const TArray<double>& Slot) const;

private:
	TMap<FString, FTransform> Stands;
};
