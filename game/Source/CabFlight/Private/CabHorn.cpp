#include "CabHorn.h"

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

	void Fill(USoundWaveProcedural& Into, double Hz, double FromS, double Seconds, bool bEnds)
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
			Samples[i] = int16(FMath::Tanh((Note(Hz) + Note(Hz * Third)) * 0.8) * Loud * 9000);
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
}

void CabHorn::Blast(UObject* World, const FVector& Where, double LengthM)
{
	if (!World || !World->GetWorld()) { return; }
	USoundWaveProcedural* Sound = Wave(World);
	// A van is a little deeper than a cab, and a bus much deeper. No two are quite the same
	Fill(*Sound, CabHz * FMath::Clamp(5.2 / FMath::Max(1.0, LengthM), 0.4, 1.3) * FMath::FRandRange(0.92, 1.08), 0, BlastS, true);
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, 1.f, 1.f, 0.f, Fades(World)))
	{
		Playing->StopDelayed(BlastS + 0.2); // Or it would wait for more
	}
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
	USoundWaveProcedural* Sound = Wave(World);
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, 1.f, 1.f, 0.f, Fades(World)))
	{
		Playing->StopDelayed(double(Samples.Num()) / Rate + 0.2);
	}
}

void FCabHeldHorn::Fit(USceneComponent* On)
{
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
		Fill(*Sound, CabHz, MadeS, AheadS, false);
		MadeS += AheadS;
	}
	if (!bSounds) { Horn->Play(); }
	bSounds = true;
}
