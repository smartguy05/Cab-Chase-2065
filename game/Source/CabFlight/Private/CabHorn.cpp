#include "CabHorn.h"

#include "CabChimes.h"
#include "CabContent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	constexpr int32 Rate = 24000;
	constexpr double CabHz = 392;     // G, with a B above it
	constexpr double Third = 1.26;
	constexpr double BlastS = 0.45;
	constexpr double AheadS = 0.12;   // How much of a held horn is made before it is needed

	USoundWaveProcedural* Wave(UObject* Outer)
	{
		USoundWaveProcedural* Made = NewObject<USoundWaveProcedural>(Outer);
		Made->SetSampleRate(Rate);
		Made->NumChannels = 1;
		Made->Duration = INDEFINITELY_LOOPING_DURATION;
		Made->SoundGroup = SOUNDGROUP_Effects;
		Made->bLooping = false;
		return Made;
	}

	FCabTune Usual(double Hz) { return { { Hz }, { Hz * Third }, 1 }; }

	FCabTune TuneOf(const FString& Id) { return CabPaint::Horn(*FCabContent::Current(), Id).Get(Usual(CabHz)); }

	void Fill(USoundWaveProcedural& Into, const FCabTune& Tune, double FromS, double Seconds, bool bEnds)
	{
		TArray<int16> Samples;
		Samples.SetNumUninitialized(FMath::Max(1, FMath::RoundToInt(Seconds * Rate)));
		const int64 First = FMath::RoundToInt64(FromS * Rate);
		for (int32 i = 0; i < Samples.Num(); ++i)
		{
			const double T = double(First + i) / Rate;
			auto Note = [T](double Its) { double Sum = 0; for (int32 k = 1; k <= 5; ++k) { Sum += FMath::Sin(2 * UE_DOUBLE_PI * Its * k * T) / k; } return Sum; };
			double Loud = FMath::Min(1.0, T / 0.015);
			if (bEnds) { Loud *= FMath::Min(1.0, double(Samples.Num() - i) / (Rate * 0.06)); }
			const int32 Chord = FMath::FloorToInt32(T / Tune.EachS) % Tune.Low.Num();
			if (Tune.Low.Num() > 1)
			{
				// Or each change of chord would click
				const double In = FMath::Fmod(T, Tune.EachS);
				Loud *= FMath::Min(1.0, FMath::Min(In, Tune.EachS - In) / 0.008);
			}
			Samples[i] = int16(FMath::Tanh((Note(Tune.Low[Chord]) + Note(Tune.High[Chord])) * 0.8) * Loud * 9000);
		}
		Into.QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	}

	USoundAttenuation* Fades(UObject* Outer)
	{
		USoundAttenuation* Made = NewObject<USoundAttenuation>(Outer);
		Made->Attenuation.AttenuationShapeExtents = FVector(1500, 0, 0);
		Made->Attenuation.FalloffDistance = 15000;
		return Made;
	}

	void Play(UObject* World, const FVector& Where, const TArray<int16>& Samples)
	{
		USoundWaveProcedural* Sound = Wave(World);
		Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
		if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, float(CabChimes::Effects()), 1.f, 0.f, Fades(World)))
		{
			Playing->StopDelayed(double(Samples.Num()) / Rate + 0.2);
		}
	}
}

void CabHorn::Blast(UObject* World, const FVector& Where, double LengthM)
{
	if (!World || !World->GetWorld()) { return; }
	USoundWaveProcedural* Sound = Wave(World);
	// A van is a little deeper than a cab, and a bus much deeper. No two are quite the same
	Fill(*Sound, Usual(CabHz * FMath::Clamp(5.2 / FMath::Max(1.0, LengthM), 0.4, 1.3) * FMath::FRandRange(0.92, 1.08)), 0, BlastS, true);
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, float(CabChimes::Effects()), 1.f, 0.f, Fades(World)))
	{
		Playing->StopDelayed(BlastS + 0.2); // Or it would wait for more
	}
}

void CabHorn::Try(UObject* World, const FString& Id)
{
	if (!World || !World->GetWorld()) { return; }
	const FCabTune Tune = TuneOf(Id);
	USoundWaveProcedural* Sound = Wave(World);
	const double Seconds = FMath::Clamp(Tune.LengthS(), BlastS, 1.4);
	Fill(*Sound, Tune, 0, Seconds, true);
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSound2D(World, Sound, 0.7f)) { Playing->bIsUISound = true; Playing->StopDelayed(Seconds + 0.2); }
}

void CabHorn::Chime(UObject* World, const FVector& Where, bool bFound)
{
	if (!World || !World->GetWorld()) { return; }
	const TArray<double> Notes = bFound ? TArray<double>{ 1047, 1319, 1568 } : TArray<double>{ 2093 };
	constexpr double ApartS = 0.09, RingS = 0.7;
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::RoundToInt((RingS + ApartS * (Notes.Num() - 1)) * Rate));
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		double Sum = 0;
		for (int32 k = 0; k < Notes.Num(); ++k)
		{
			const double T = double(i) / Rate - k * ApartS;
			if (T < 0) { continue; }
			// A bell: the higher tones do not fit the lowest, and die away sooner
			Sum += FMath::Min(1.0, T / 0.004) * (FMath::Exp(-T * 6) * FMath::Sin(2 * UE_DOUBLE_PI * Notes[k] * T) + 0.4 * FMath::Exp(-T * 11) * FMath::Sin(2 * UE_DOUBLE_PI * Notes[k] * 2.76 * T));
		}
		Samples[i] = int16(FMath::Clamp(Sum * (bFound ? 7000 : 3000) * FMath::Min(1.0, double(Samples.Num() - i) / (Rate * 0.05)), -30000.0, 30000.0));
	}
	Play(World, Where, Samples);
}

void CabHorn::MakeHint(TArray<int16>& Out, FName Set)
{
	constexpr double LongS = 1.15, AfterS = 0.22;
	const double Mine = FCabContent::Current()->Tuning(TEXT("sounds.loud.hint")).Get(0);
	Out.SetNumZeroed(FMath::RoundToInt32(LongS * Rate));
	FRandomStream Dice(5);
	double Low = 0, Lower = 0;
	for (int32 i = 0; i < Out.Num(); ++i)
	{
		const double T = double(i) / Rate, U = T - AfterS, Noise = Dice.FRandRange(-1.f, 1.f);
		double Sum = 0.3 * FMath::Min(1.0, T / 0.004) * (FMath::Exp(-T * 9) * FMath::Sin(2 * UE_DOUBLE_PI * 2093 * T) + 0.4 * FMath::Exp(-T * 14) * FMath::Sin(2 * UE_DOUBLE_PI * 2093 * 2.76 * T));
		if (U > 0)
		{
			const double All = FMath::Min(1.0, U / 0.05) * FMath::Min(1.0, (LongS - T) / 0.15);
			double Its = 0;
			if (Set == "dogs")
			{
				// A head on a spring: wooden knocks that come closer together and softer
				for (const double At : { 0.0, 0.19, 0.35, 0.48, 0.58, 0.66 })
				{
					const double K = U - At;
					if (K > 0) { Its += (1 - At) * FMath::Exp(-K * 55) * (FMath::Sin(2 * UE_DOUBLE_PI * (620 - 200 * At) * K) + 0.4 * FMath::Sin(2 * UE_DOUBLE_PI * 1490 * K)); }
				}
			}
			else if (Set == "cats")
			{
				Low += (Noise - Low) * 0.09;
				Its = All * (2.2 * Low + 0.5 * FMath::Sin(2 * UE_DOUBLE_PI * 52 * U)) * FMath::Square(0.5 + 0.5 * FMath::Sin(2 * UE_DOUBLE_PI * 26 * U)) * (0.7 + 0.3 * FMath::Sin(2 * UE_DOUBLE_PI * 1.1 * U));
			}
			else if (Set == "signs")
			{
				// Two hooks that swing
				const double Hz = 900 + 260 * FMath::Sin(2 * UE_DOUBLE_PI * 1.15 * U);
				Low += 2 * UE_DOUBLE_PI * Hz / Rate;
				Its = 0.5 * All * FMath::Square(FMath::Sin(2 * UE_DOUBLE_PI * 1.15 * U)) * (FMath::Sin(Low) + 0.5 * FMath::Sin(2.03 * Low)) * (0.6 + 0.4 * FMath::Sin(2 * UE_DOUBLE_PI * 47 * U));
			}
			else
			{
				// A station that is almost there
				Low += (Noise - Low) * 0.5;
				Lower += (Dice.FRandRange(0.f, 1.f) - Lower) * 0.004;
				Its = All * (0.35 * Low * (Lower > 0.5 ? 1.0 : 0.35) + 0.16 * FMath::Sin(2 * UE_DOUBLE_PI * (700 + 500 * U) * U));
			}
			Sum += Mine * Its;
		}
		Out[i] = int16(FMath::Clamp(FMath::Tanh(Sum) * 11000, -30000.0, 30000.0));
	}
}

void CabHorn::Hint(UObject* World, const FVector& Where, FName Set)
{
	if (!World || !World->GetWorld()) { return; }
	TArray<int16> Samples;
	MakeHint(Samples, Set);
	Play(World, Where, Samples);
}

void CabHorn::Thud(UObject* World, const FVector& Where, double Hard)
{
	if (!World || !World->GetWorld()) { return; }
	Hard = FMath::Clamp(Hard, 0.05, 1.0);
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::RoundToInt((0.25 + 0.55 * Hard) * Rate));
	double Low = 0, Phase = 0;
	const double Ring = FMath::FRandRange(310.0, 420.0), Loud = 5000 + 15000 * Hard;
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const double T = double(i) / Rate;
		// Crumpling, a blow that sinks, and sheet metal that rings
		Low += (FMath::FRandRange(-1.0, 1.0) - Low) * (0.12 + 0.5 * FMath::Exp(-T * 14));
		Phase += 2 * UE_DOUBLE_PI * (55 + 90 * FMath::Exp(-T * 18)) / Rate;
		const double Sum = 1.3 * Low * FMath::Exp(-T * (13 - 7 * Hard)) + 0.9 * FMath::Sin(Phase) * FMath::Exp(-T * 11) + 0.16 * FMath::Exp(-T * 9) * (FMath::Sin(2 * UE_DOUBLE_PI * Ring * T) + FMath::Sin(2 * UE_DOUBLE_PI * Ring * 2.43 * T));
		Samples[i] = int16(FMath::Tanh(Sum) * Loud * FMath::Min(1.0, double(Samples.Num() - i) / (Rate * 0.04)));
	}
	Play(World, Where, Samples);
}

void CabHorn::Boom(UObject* World, const FVector& Where)
{
	if (!World || !World->GetWorld()) { return; }
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::RoundToInt(2.4 * Rate));
	double Low = 0, Lower = 0, Phase = 0;
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const double T = double(i) / Rate, Noise = FMath::FRandRange(-1.0, 1.0);
		Low += (Noise - Low) * (0.03 + 0.55 * FMath::Exp(-T * 9));
		Lower += (Low - Lower) * 0.06;
		Phase += 2 * UE_DOUBLE_PI * (30 + 75 * FMath::Exp(-T * 6)) / Rate;
		const double Sum = 2.2 * Low * FMath::Exp(-T * 3.2) + 5 * Lower * FMath::Exp(-T * 1.5) + 1.2 * FMath::Sin(Phase) * FMath::Exp(-T * 3);
		Samples[i] = int16(FMath::Tanh(Sum) * 24000 * FMath::Min(1.0, double(Samples.Num() - i) / (Rate * 0.3)));
	}
	Play(World, Where, Samples);
}

void FCabHeldHorn::Use(const FString& Id) { Tune = TuneOf(Id); }

void FCabHeldHorn::Fit(USceneComponent* On)
{
	Use(FString());
	UAudioComponent* Horn = NewObject<UAudioComponent>(On->GetOwner(), TEXT("Horn"));
	Horn->bAutoActivate = false;
	Horn->bAutoDestroy = false;
	Horn->SetupAttachment(On);
	Horn->RegisterComponent();
	Horn->AttenuationSettings = Fades(Horn);
	Part = Horn;
}

void FCabHeldHorn::Hold(bool bDown)
{
	UAudioComponent* Horn = Part.Get();
	if (!Horn || (!bDown && !bSounds)) { return; }
	if (!bDown)
	{
		bSounds = false;
		Horn->FadeOut(0.06f, 0.f);
		return;
	}
	if (!bSounds)
	{
		MadeS = 0;
		Horn->SetSound(Wave(Horn));
	}
	USoundWaveProcedural* Sound = CastChecked<USoundWaveProcedural>(Horn->Sound);
	while (Sound->GetAvailableAudioByteCount() < AheadS * Rate * sizeof(int16))
	{
		Fill(*Sound, Tune, MadeS, AheadS, false);
		MadeS += AheadS;
	}
	if (!bSounds) { Horn->Play(); }
	bSounds = true;
}
