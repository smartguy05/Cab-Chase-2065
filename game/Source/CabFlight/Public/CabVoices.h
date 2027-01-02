#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class USceneComponent;

// Engines, wind, damage and sirens, made here as they are needed: our own stand-ins until step 2.E records them.
// docs/audio/radio-voice-and-sound.md, Sound effects. The numbers are sounds in content/tuning.json.
namespace CabVoices
{
	constexpr int32 Rate = 24000;
	// A vehicle that only just misses
	CABFLIGHT_API void Whoosh(UObject* World, const FVector& Where);
	// Cloth that somebody flies into. Hard is from 0 to 1
	CABFLIGHT_API void Flap(UObject* World, const FVector& Where, double Hard);
	// A blow of air that stops engines
	CABFLIGHT_API void Thump(UObject* World, const FVector& Where);
	// The bell of a tram, struck so many times. How it sounds, and then somewhere in the city
	CABFLIGHT_API void MakeBell(TArray<int16>& Out, int32 Strokes, double Loud);
	CABFLIGHT_API void Bell(UObject* World, const FVector& Where, int32 Strokes);
}

// What an engine is asked for now.
struct FCabEngineAsk
{
	double Speed = 0;  // Of its top speed. Above 1 in a boost
	double Push = 0;   // From 0 to 1, forward or up
	bool bBoost = false;
	bool bDark = false;
	double Health = 100;
};

struct CABFLIGHT_API FCabEngineNumbers
{
	double BaseHz = 60, Rough = 0.5, Loud = 1; // Of this cab. Rough is how much it buzzes
	double Engine = 1, Wind = 1, Damage = 1;   // How loud each part is
	double RattleBelow = 50, CoughBelow = 25, AlarmBelow = 10; // Percent of health

	static FCabEngineNumbers Read(const class FCabContent& Content, const FString& Cab);
};

// One cab's engine, with the wind round it and what is broken. It knows nothing of the world.
class CABFLIGHT_API FCabEngineVoice
{
public:
	FCabEngineNumbers Numbers;
	void Make(TArrayView<int16> Out, const FCabEngineAsk& Ask);
	int32 Coughs() const { return CoughCount; }

private:
	double Phase = 0, Phase2 = 0, Throb = 0, AlarmS = 0;
	double Speed = 0, Push = 0, Boost = 0, On = 0; // They follow what is asked
	double Jet = 0, JetLow = 0, Gust = 0, GustLow = 0;
	double RattleInS = 0.2, RattleS = 1, RattleHz = 1800, RattleLoud = 0;
	double CoughInS = 1, CoughS = 1;
	int32 CoughCount = 0;
	FRandomStream Dice{ 7 };
};

// The siren of one kind of police unit: wrench, snake or drip.
class CABFLIGHT_API FCabSirenVoice
{
public:
	// Near is from 0 far away to 1 close. Only the drip minds
	void Make(TArrayView<int16> Out, FName Kind, double Near);

private:
	double Clock = 0, Phase = 0, Hum = 0, DripS = 10;
};

// Wheels that brake on a rail. Hard is from 0 to 1.
class CABFLIGHT_API FCabBrakeVoice
{
public:
	void Make(TArrayView<int16> Out, double Hard);

private:
	double Clock = 0, High = 0, Low = 0, Is = 0, Hiss = 0;
	FRandomStream Dice{ 9 };
};

// A place that is heard before it is seen: heart, a pump that beats; organ, broken pipes in the wind; bins, a club through a wall of speakers;
// rubbish, light things that knock against sheet metal; fans, as big as houses; alarm, two notes in the cab.
class CABFLIGHT_API FCabPlaceVoice
{
public:
	void Make(TArrayView<int16> Out, FName Kind);
	void Begin(double ClockS) { Clock = ClockS; } // Where it is in its beat
	double BeatS = 4; // Of the heart
	double Share = 1; // Rubbish: from a rattle to all of it at once

private:
	double Clock = 0, Phase = 0, Phase2Of = 0, Phases[4] = {}, Breath = 0, Bass = 0, Bass2 = 0, Hat = 0, Knocks[4] = {}, Rings[4] = { 300, 520, 810, 1240 };
	FRandomStream Dice{ 11 };
};

// Many people who talk at once, without words. Upset is from 0 to 1, when they run from something.
class CABFLIGHT_API FCabCrowdVoice
{
public:
	FCabCrowdVoice();
	void Make(TArrayView<int16> Out, double Upset);

private:
	// One of them: how high the voice is, and the two rings of a mouth that is open so far
	struct FTalker { double Hz = 120, Phase = 0, LeftS = 0, LengthS = 1, Loud = 0, Turn[2] = {}, Ring[2][2] = {}; };
	FTalker Talkers[9];
	double Is = 0, Room = 0, Chest = 0;
	FRandomStream Dice{ 23 };
};

// A sound that goes on for as long as it is fed. It hangs on something in the world.
class CABFLIGHT_API FCabLoop
{
public:
	// Full loudness within NearM, and nothing FadeM beyond that. All round: from no direction
	void Fit(USceneComponent* On, FName Name, double NearM, double FadeM, bool bAllRound = false);
	void Feed(double Loud, TFunctionRef<void(TArrayView<int16>)> Make); // In every frame
	void Stop();
	void MoveTo(const FVector& Where);
	bool Sounds() const { return bSounds; }

private:
	TWeakObjectPtr<UAudioComponent> Part; // Whatever it hangs on owns it
	bool bSounds = false;
};
