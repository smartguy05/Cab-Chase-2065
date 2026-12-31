#pragma once

#include "CabVoices.h"

// What the city sounds like from inside the cab, and the engines of others. Stand-ins of our own, like CabVoices.h.
namespace CabAir
{
	enum ELayer : int32 { Sump, Shade, Middles, Glassline, Halo, Layers };
	// How much of each layer is heard at a height. Tops are where the lower four end, and BlendM is how far one runs into the next
	CABFLIGHT_API void Mix(double Height, const double (&Tops)[Layers - 1], double BlendM, double (&Out)[Layers]);
}

// The background of the layers, all at once and each as loud as it is told.
class CABFLIGHT_API FCabAirVoice
{
public:
	void Make(TArrayView<int16> Out, const double (&Shares)[CabAir::Layers]);

private:
	// A soft note that rings out, like a drip, a bell or a bird
	struct FNote { double Hz = 0, ToHz = 0, Fades = 1, Loud = 0, S = -1, Phase = 0; };
	struct FBand { double A = 0, B = 0; };

	double Now[CabAir::Layers] = {};
	double Low = 0, Lower = 0, Mid = 0, MidLow = 0, High = 0, HighLow = 0;
	double Swell = 0.6, SwellTo = 0.6, SwellS = 0;
	FBand Talk[3];                 // People in the distance: no words, only how they rise and fall
	double Says[3] = {}, SaysTo[3] = {}, SaysS[3] = {};
	double Chord[4] = {}, Trem = 0, Drone[2] = {}, Beat = 0, BeatOn = 0, BeatS = 0;
	double GroanS = 100, GroanInS = 6, GroanPhase = 0, GroanHz = 60;
	double NextS[CabAir::Layers] = { 2, 1, 3, 6, 4 };
	FNote Notes[8];
	int32 NextNote = 0;
	FRandomStream Dice{ 11 };

	void Ring(double AfterS, double Hz, double ToHz, double Fades, double Loud);
};

struct FCabPassAsk
{
	double LongM = 5;     // The longer, the deeper
	double SpeedMs = 0;
	double TowardsMs = 0; // How fast it comes closer. It sounds higher then, and lower once it is past
	double Detune = 0;    // From -1 to 1, so that no two are the same
	bool bRails = false;
};

// Somebody else's vehicle.
class CABFLIGHT_API FCabPassVoice
{
public:
	void Make(TArrayView<int16> Out, const FCabPassAsk& Ask);

private:
	double Phase = 0, Phase2 = 0, Hz = 0, Jet = 0, JetLow = 0, Clack = 0, ClackS = 1;
	FRandomStream Dice{ 5 };
};

// The few vehicles that are close enough to be heard, each with its own voice.
class CABFLIGHT_API FCabPassers
{
public:
	struct FOne { int32 Id = 0; FVector Place; FCabPassAsk Ask; double AwayM = 0; }; // Data measurements. Ids are above 0

	void Hear(USceneComponent* On, const TCHAR* Name, TArray<FOne>& Around, double Loud, double NearM, double FarM);

private:
	struct FHeard { int32 Id = 0; FCabLoop Loop; FCabPassVoice Voice; };
	FHeard All[5];
};
