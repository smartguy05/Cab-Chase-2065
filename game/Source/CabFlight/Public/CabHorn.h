#pragma once

#include "CabBuild.h"

class UAudioComponent;
class USceneComponent;

// A stand-in for the horns, two plain notes made here, until step 2.E records them. Our own, so there is no licence to check.
namespace CabHorn
{
	// One short blast somewhere in the city, in Unreal's measurements. Deeper for something bigger.
	CABFLIGHT_API void Blast(UObject* World, const FVector& Where, double LengthM);
	// A small bell for a hidden thing that is near, or a brighter one, of three notes, for one that was found
	CABFLIGHT_API void Chime(UObject* World, const FVector& Where, bool bFound);
	// The same small bell, and then what it is: dogs nod, cats purr, signs swing and boosters crackle
	CABFLIGHT_API void Hint(UObject* World, const FVector& Where, FName Set);
	CABFLIGHT_API void MakeHint(TArray<int16>& Out, FName Set);
	// How this horn from the garage sounds, once through, for whoever chooses it. Empty for the usual one.
	CABFLIGHT_API void Try(UObject* World, const FString& Id);
	// Metal on something hard, from a knock at 0 to a heavy crash at 1. And a cab that explodes
	CABFLIGHT_API void Thud(UObject* World, const FVector& Where, double Hard);
	CABFLIGHT_API void Boom(UObject* World, const FVector& Where);
}

// The horn of one cab, which sounds for as long as it is held.
class FCabHeldHorn
{
public:
	void Fit(USceneComponent* On);
	void Hold(bool bDown); // In every frame
	void Use(const FString& Id); // One of the garage, or empty for the usual one

private:
	TWeakObjectPtr<UAudioComponent> Part; // The cab owns it
	FCabTune Tune;
	double MadeS = 0; // How much of this blast has been made
	bool bSounds = false;
};
