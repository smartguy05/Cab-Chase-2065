#pragma once

#include "CabSightVoice.h"
#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabPlaceSounds.generated.h"

// The landmarks that are heard from close by: which, and where, is sounds.places in content/tuning.json. docs/audio/radio-voice-and-sound.md, Sound effects.
UCLASS()
class ACabPlaceSounds : public AActor
{
	GENERATED_BODY()

public:
	ACabPlaceSounds();
	void Build();
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FOne { FName Kind; FVector At; double Loud = 0; FCabSightVoice Voice; FCabLoop Loop; };
	TArray<FOne> All;
	double FarM = 0;
};
