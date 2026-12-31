#pragma once

#include "GameFramework/Actor.h"
#include "CabBooths.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

// The respray booths. docs/gameplay/traffic-police-and-gps.md, Respray booths. The rules are UCabJobs::PaintInBooth's.
UCLASS()
class CABTRAFFIC_API ACabBooths : public AActor
{
	GENERATED_BODY()

public:
	ACabBooths();
	void Build();
	// The booth that a cab is inside, or INDEX_NONE.
	int32 Within(const FVector& Cab) const;
	// How far a paint job is, from 0 to 1. The sprayers go along the cab and back, and the light has the colours of the paint.
	void Show(int32 Index, double Share);
	static FVector WayIn(const struct FCabLedge& Booth); // Where the GPS leads

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Sprayers; // Two for each
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> Lights;
};
