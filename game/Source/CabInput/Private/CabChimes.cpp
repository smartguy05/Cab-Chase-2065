#include "CabChimes.h"

#include "CabContent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	double EffectsSet = 1, ScreensSet = 1;

	// One struck note: when it starts, how high it is, how loud, and how soon it dies away
	struct FNote { double AtS, Hz, Loud, Dies; };

	struct FChime
	{
		FName Kind;
		double LastS;
		TArray<FNote> Notes;
		double Glass = 0; // How much of a second, higher tone each note has. Coins have much
		double HissS = 0, HissLoud = 0, HissHz = 2000; // Air that is let out at the start
		double KnockAtS = -1, KnockLoud = 0; // Something heavy that falls shut
		double Slide = 0; // How many times e as high each note is after a second. Below 0 it sinks
	};

	const TArray<FChime>& All()
	{
		static const TArray<FChime> Its = {
			{ "move", 0.05, { { 0, 1180, 0.5, 90 } } },
			{ "accept", 0.2, { { 0, 660, 0.5, 28 }, { 0.055, 990, 0.55, 24 } }, 0.15 },
			{ "back", 0.2, { { 0, 740, 0.45, 30 }, { 0.055, 494, 0.5, 26 } }, 0.1 },
			{ "refuse", 0.3, { { 0, 196, 0.7, 14 }, { 0.11, 185, 0.7, 14 } }, 0.3 },
			{ "money", 0.75, { { 0, 2637, 0.4, 16 }, { 0.07, 3136, 0.4, 14 }, { 0.12, 2794, 0.3, 18 }, { 0.2, 3520, 0.45, 9 }, { 0.27, 3951, 0.3, 10 } }, 0.8 },
			{ "spend", 0.6, { { 0.09, 2093, 0.5, 8 }, { 0.09, 2637, 0.3, 9 } }, 0.5, 0.05, 0.3, 3200, 0.0, 0.5 },
			{ "offer", 0.45, { { 0.09, 880, 0.45, 20 }, { 0.2, 1175, 0.5, 14 } }, 0.1, 0.07, 0.35, 2600 },
			{ "done", 1.3, { { 0, 523.3, 0.4, 5 }, { 0.12, 659.3, 0.4, 5 }, { 0.24, 784, 0.4, 5 }, { 0.38, 1046.5, 0.5, 3.5 } }, 0.25 },
			{ "failed", 1.0, { { 0, 392, 0.5, 6 }, { 0.2, 311.1, 0.5, 5 }, { 0.2, 155.6, 0.4, 5 } }, 0.15 },
			{ "door_open", 0.5, { { 0, 92, 0.35, 22 } }, 0.4, 0.34, 0.5, 2300 },
			{ "door_shut", 0.55, {}, 0, 0.2, 0.35, 1700, 0.2, 1.0 },
			// In the cab: everything goes off, and comes on again
			{ "dark", 0.9, { { 0, 330, 0.5, 5 }, { 0, 166, 0.5, 4 } }, 0, 0, 0, 2000, 0.0, 0.5, -2.4 },
			{ "lights", 0.6, { { 0, 150, 0.45, 4.5 }, { 0, 226, 0.3, 4.5 } }, 0, 0, 0, 2000, 0.0, 0.35, 2.2 },
			// The police: a shutter, a gate that reads the plate, a chase, a way out of one, and the end of one
			{ "camera", 0.16, { { 0, 2400, 0.3, 90 }, { 0.07, 1800, 0.35, 80 } }, 0.5, 0.05, 0.35, 5000 },
			{ "scan", 0.4, { { 0, 1480, 0.35, 12 }, { 0.12, 1480, 0.35, 12 }, { 0.24, 1109, 0.45, 12 } } },
			{ "hunted", 0.95, { { 0, 220, 0.55, 5 }, { 0, 233.1, 0.45, 5 }, { 0.3, 220, 0.5, 4 }, { 0.3, 233.1, 0.45, 4 } }, 0, 0, 0, 2000, 0.0, 0.7 },
			{ "escaped", 1.3, { { 0, 587.3, 0.4, 4 }, { 0.16, 880, 0.4, 3.5 }, { 0.16, 440, 0.3, 3.5 } }, 0.1, 0.5, 0.2, 1500 },
			{ "caught", 1.2, { { 0.1, 147, 0.6, 4 }, { 0.38, 110, 0.6, 3.5 } }, 0.15, 0, 0, 2000, 0.0, 1.1 },
			// What is fitted to the cab: smoke, anything else, and one that cannot be used now
			{ "smoke", 0.9, {}, 0, 0.85, 0.8, 1900, 0.0, 0.6 },
			{ "gadget", 0.45, { { 0.05, 440, 0.45, 9 } }, 0.2, 0.06, 0.3, 3000, 0.0, 0.5, 2.5 },
			{ "empty", 0.18, { { 0, 1250, 0.45, 70 }, { 0.08, 1050, 0.4, 70 } }, 0.3 },
			// The GPS, and something in the way, on its side
			{ "route", 0.3, { { 0, 988, 0.35, 22 }, { 0.09, 1319, 0.35, 20 } } },
			{ "arrived", 0.7, { { 0, 1319, 0.35, 12 }, { 0.12, 988, 0.35, 12 }, { 0.24, 1319, 0.4, 8 } }, 0.1 },
			{ "danger", 0.2, { { 0, 932, 0.5, 30 }, { 0.09, 932, 0.5, 30 } }, 0.1 },
		};
		return Its;
	}
}

const TArray<FName>& CabChimes::Kinds()
{
	static const TArray<FName> Its = [] { TArray<FName> Out; for (const FChime& One : All()) { Out.Add(One.Kind); } return Out; }();
	return Its;
}

void CabChimes::Make(FName Kind, TArray<int16>& Out, double Loud)
{
	Out.Reset();
	const FChime* Its = All().FindByPredicate([Kind](const FChime& One) { return One.Kind == Kind; });
	if (!Its) { return; }
	constexpr double Turn = UE_DOUBLE_TWO_PI;
	Out.SetNumUninitialized(FMath::RoundToInt32(Its->LastS * Rate));
	FRandomStream Dice(5);
	const double Lets = 1 - FMath::Exp(-Turn * Its->HissHz / Rate), LetsLow = 1 - FMath::Exp(-Turn * 260 / Rate);
	double High = 0, Low = 0;
	for (int32 i = 0; i < Out.Num(); ++i)
	{
		const double T = double(i) / Rate;
		double Sum = 0;
		for (const FNote& Note : Its->Notes)
		{
			const double U = T - Note.AtS;
			if (U < 0) { continue; }
			// How long it would have sounded by now, if it had not slid
			const double Slid = Its->Slide != 0 ? (FMath::Exp(Its->Slide * U) - 1) / Its->Slide : U;
			// The second tone is no whole number of times as high, as with everything of metal or glass
			Sum += FMath::Min(1.0, U / 0.002) * Note.Loud * (FMath::Exp(-U * Note.Dies) * FMath::Sin(Turn * Note.Hz * Slid) + Its->Glass * 0.5 * FMath::Exp(-U * Note.Dies * 2.2) * FMath::Sin(Turn * Note.Hz * 2.76 * Slid));
		}
		High += (Dice.FRandRange(-1.f, 1.f) - High) * Lets;
		Low += (High - Low) * LetsLow;
		if (T < Its->HissS) { Sum += Its->HissLoud * (High - Low) * FMath::Min(1.0, T / 0.01) * FMath::Square(1 - T / Its->HissS) * 2; }
		if (const double U = T - Its->KnockAtS; Its->KnockAtS >= 0 && U >= 0)
		{
			Sum += Its->KnockLoud * (FMath::Exp(-U * 26) * FMath::Sin(Turn * (62 + 70 * FMath::Exp(-U * 40)) * U) + 0.8 * FMath::Exp(-U * 70) * Low);
		}
		// Nothing ends with a click
		Out[i] = int16(FMath::Clamp(FMath::Tanh(Sum * Loud * FMath::Min(1.0, (Its->LastS - T) / 0.02)) * 26000, -32000.0, 32000.0));
	}
}

void CabChimes::Play(const UObject* World, FName Kind, double Side)
{
	if (!World || !World->GetWorld() || ScreensSet <= 0) { return; }
	static TMap<FName, uint64> Before;
	uint64& Last = Before.FindOrAdd(Kind);
	if (Last == GFrameCounter) { return; }
	Last = GFrameCounter;
	UE_LOG(LogTemp, Verbose, TEXT("Chime: %s"), *Kind.ToString());
	TArray<int16> Samples;
	Make(Kind, Samples, FCabContent::Current()->Tuning(TEXT("sounds.chimes.") + Kind.ToString().ToLower()).Get(0) * ScreensSet);
	if (Samples.IsEmpty()) { return; }
	// Never quite silent on the other side
	const double Right = FMath::Clamp(Side, -1.0, 1.0), Gains[] = { FMath::Min(1.0, 1 - 0.75 * Right), FMath::Min(1.0, 1 + 0.75 * Right) };
	TArray<int16> Both;
	Both.Reserve(Samples.Num() * 2);
	for (const int16 One : Samples) { for (const double Gain : Gains) { Both.Add(int16(One * Gain)); } }
	USoundWaveProcedural* Sound = NewObject<USoundWaveProcedural>(World->GetWorld());
	Sound->SetSampleRate(Rate);
	Sound->NumChannels = 2;
	Sound->Duration = INDEFINITELY_LOOPING_DURATION;
	Sound->SoundGroup = SOUNDGROUP_UI;
	Sound->bLooping = false;
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Both.GetData()), Both.Num() * sizeof(int16));
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSound2D(World, Sound))
	{
		Playing->bIsUISound = true;
		Playing->StopDelayed(double(Samples.Num()) / Rate + 0.1);
	}
}

double CabChimes::Effects() { return EffectsSet; }

void CabChimes::SetLoudness(double OfEffects, double OfScreens)
{
	// Ears count in steps of times, not of plus
	EffectsSet = FMath::Square(FMath::Clamp(OfEffects, 0.0, 1.0));
	ScreensSet = FMath::Square(FMath::Clamp(OfScreens, 0.0, 1.0));
}
