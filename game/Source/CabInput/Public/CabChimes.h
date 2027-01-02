#pragma once

#include "CoreMinimal.h"

// Short sounds without a place in the city: menus, money, doors, news and what happens in the cab. Made here as they are needed, our own stand-ins until step 2.E.
// docs/audio/radio-voice-and-sound.md, Sound effects. How loud each one is stands under sounds.chimes in content/tuning.json.
namespace CabChimes
{
	constexpr int32 Rate = 24000;
	// Any of Kinds. Empty for anything else
	CABINPUT_API void Make(FName Kind, TArray<int16>& Out, double Loud);
	CABINPUT_API const TArray<FName>& Kinds();
	// Also while the game stands still. The same one twice in one frame, as with two players, is heard once
	// Side is from -1, left, to 1, right
	CABINPUT_API void Play(const UObject* World, FName Kind, double Side = 0);

	// What the player set, from 0 to 1. Effects are engines, sirens and the city. Screens are these chimes
	CABINPUT_API double Effects();
	CABINPUT_API void SetLoudness(double OfEffects, double OfScreens);
}
