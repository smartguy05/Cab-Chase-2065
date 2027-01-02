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
			// The second tone is no whole number of times as high, as with everything of metal or glass
			Sum += FMath::Min(1.0, U / 0.002) * Note.Loud * (FMath::Exp(-U * Note.Dies) * FMath::Sin(Turn * Note.Hz * U) + Its->Glass * 0.5 * FMath::Exp(-U * Note.Dies * 2.2) * FMath::Sin(Turn * Note.Hz * 2.76 * U));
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

void CabChimes::Play(const UObject* World, FName Kind)
{
	if (!World || !World->GetWorld() || ScreensSet <= 0) { return; }
	static TMap<FName, uint64> Before;
	uint64& Last = Before.FindOrAdd(Kind);
	if (Last == GFrameCounter) { return; }
	Last = GFrameCounter;
	TArray<int16> Samples;
	Make(Kind, Samples, FCabContent::Current()->Tuning(TEXT("sounds.chimes.") + Kind.ToString().ToLower()).Get(0) * ScreensSet);
	if (Samples.IsEmpty()) { return; }
	USoundWaveProcedural* Sound = NewObject<USoundWaveProcedural>(World->GetWorld());
	Sound->SetSampleRate(Rate);
	Sound->NumChannels = 1;
	Sound->Duration = INDEFINITELY_LOOPING_DURATION;
	Sound->SoundGroup = SOUNDGROUP_UI;
	Sound->bLooping = false;
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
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
