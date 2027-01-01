#pragma once

#include "CoreMinimal.h"

class FCabContent;

struct FCabRadioSong
{
	FString Id, Name; // A jingle has no name
	double Seconds = 0; // As long as it was asked for. The real one may be a few seconds longer or shorter
};

struct FCabRadioStation
{
	FString Id, Name;
	double Low = 0, High = 0; // Floors
	bool bEverywhere = false; // Somebody has found its booster
	double StartS = 0;        // Where in its songs it was when the game began
	TArray<FCabRadioSong> Songs;
	double Length() const;
};

// Which stations there are, how well each is heard at a height, and what each plays now. It knows nothing of the world.
// docs/audio/radio-voice-and-sound.md, Radio stations.
class CABRADIO_API FCabRadioDial
{
public:
	static constexpr int32 Off = -1;

	// Only stations with a song that is there. Seed says where in its songs each one begins.
	static bool Read(const FCabContent& Content, TFunctionRef<bool(const FString&)> IsThere, int32 Seed, FCabRadioDial& Out, FString& OutProblem);

	// From 0 for nothing to 1 for a clear one. In between it crackles.
	double Signal(int32 Station, double Floor) const;
	// The next one that is heard at that height, or off, which has a place of its own among them.
	int32 Step(int32 From, int32 Way, double Floor) const;
	// Off if nothing is heard there.
	int32 Clearest(double Floor) const;
	// Stations go on while nobody listens. How far into which song it is after so many seconds.
	int32 SongAt(int32 Station, double ClockS, double& OutAtS) const;

	TArray<FCabRadioStation> Stations; // From the top of the city to the bottom, as in the data
	double EdgeFloors = 0, ShowS = 0, Loud = 0, HissLoud = 0, TuneS = 0;
};
