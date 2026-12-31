#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class USceneComponent;

// A stand-in for the horns, two plain notes made here, until step 2.E records them. Our own, so there is no licence to check.
namespace CabHorn
{
	// One short blast somewhere in the city, in Unreal's measurements. Deeper for something bigger.
	CABFLIGHT_API void Blast(UObject* World, const FVector& Where, double LengthM);
	// A small bell for a hidden thing that is near, or a brighter one, of three notes, for one that was found
	CABFLIGHT_API void Chime(UObject* World, const FVector& Where, bool bFound);
}

// The horn of one cab, which sounds for as long as it is held.
class FCabHeldHorn
{
public:
	void Fit(USceneComponent* On);
	void Hold(bool bDown); // In every frame

private:
	TWeakObjectPtr<UAudioComponent> Part; // The cab owns it
	double MadeS = 0; // How much of this blast has been made
	bool bSounds = false;
};
