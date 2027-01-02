#include "CabVoices.h"

#include "CabChimes.h"
#include "CabContent.h"
#include "CabVoiceTools.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
	using namespace CabVoiceTools;
	constexpr double AheadS = 0.2, PartS = 0.02; // How much is made before it is needed, and how much at once

	USoundWaveProcedural* NewWave(UObject* Outer)
	{
		USoundWaveProcedural* Made = NewObject<USoundWaveProcedural>(Outer);
		Made->SetSampleRate(CabVoices::Rate);
		Made->NumChannels = 1;
		Made->Duration = INDEFINITELY_LOOPING_DURATION;
		Made->SoundGroup = SOUNDGROUP_Effects;
		Made->bLooping = false;
		return Made;
	}

	USoundAttenuation* Fades(UObject* Outer, double NearM, double FadeM)
	{
		USoundAttenuation* Made = NewObject<USoundAttenuation>(Outer);
		Made->Attenuation.AttenuationShapeExtents = FVector(NearM * 100, 0, 0);
		Made->Attenuation.FalloffDistance = FadeM * 100;
		return Made;
	}
}

FCabEngineNumbers FCabEngineNumbers::Read(const FCabContent& Content, const FString& Cab)
{
	FCabEngineNumbers T;
	auto G = [&](const FString& Path, double Else) { return Content.Tuning(TEXT("sounds.") + Path).Get(Else); };
	const FString Its = TEXT("engines.") + (Content.Tuning(TEXT("sounds.engines.") + Cab + TEXT(".hz")) ? Cab : FString(TEXT("other"))) + TEXT(".");
	T.BaseHz = G(Its + TEXT("hz"), T.BaseHz);
	T.Rough = G(Its + TEXT("rough"), T.Rough);
	T.Loud = G(Its + TEXT("loud"), T.Loud);
	T.Engine = G(TEXT("loud.engine"), 1);
	T.Wind = G(TEXT("loud.wind"), 1);
	T.Damage = G(TEXT("loud.damage"), 1);
	T.RattleBelow = G(TEXT("rattle_below"), T.RattleBelow);
	T.CoughBelow = G(TEXT("cough_below"), T.CoughBelow);
	T.AlarmBelow = G(TEXT("alarm_below"), T.AlarmBelow);
	return T;
}

void FCabEngineVoice::Make(TArrayView<int16> Out, const FCabEngineAsk& Ask)
{
	const double Quick = Keep(1.2), Slow = Keep(0.6);
	const bool bRattles = Ask.Health < Numbers.RattleBelow && Ask.Health > 0, bCoughs = Ask.Health < Numbers.CoughBelow && !Ask.bDark, bAlarm = Ask.Health < Numbers.AlarmBelow && Ask.Health > 0;
	for (int16& Sample : Out)
	{
		Speed += (FMath::Clamp(Ask.Speed, 0.0, 1.6) - Speed) * Quick;
		Push += (FMath::Clamp(Ask.Push, 0.0, 1.0) - Push) * Quick;
		Boost += ((Ask.bBoost ? 1 : 0) - Boost) * Quick;
		On += ((Ask.bDark ? 0 : 1) - On) * Slow * 2;
		const double Noise = Dice.FRandRange(-1.f, 1.f);

		// Two tones that are nearly the same, so that they beat, and a slower throb
		const double Hz = Numbers.BaseHz * (0.85 + 0.75 * Speed + 0.18 * Push + 0.3 * Boost) * (0.4 + 0.6 * On);
		Wrap(Phase, Hz);
		Wrap(Phase2, Hz * 1.008);
		Wrap(Throb, Hz / 7);
		double Tone = 0;
		for (int32 k = 1; k <= 7; ++k)
		{
			const double Each = FMath::Pow((double)k, -(2.1 - 1.2 * Numbers.Rough));
			Tone += Each * (FMath::Sin(Tau * Phase * k) + 0.7 * FMath::Sin(Tau * Phase2 * k));
		}
		Tone *= 0.16 * (0.55 + 0.25 * Push + 0.3 * Boost + 0.15 * Speed) * (1 + 0.22 * FMath::Sin(Tau * Throb));

		// The thrusters hiss
		Jet += (Noise - Jet) * Keep(350 + 900 * Push + 2200 * Boost);
		JetLow += (Jet - JetLow) * Keep(90);
		double Hiss = (Jet - JetLow) * (0.07 + 0.06 * Push + 0.06 * Boost);

		// One thruster dies for a moment, and catches again with a pop
		if (bCoughs)
		{
			CoughInS -= Step;
			if (CoughInS <= 0)
			{
				++CoughCount;
				CoughS = 0;
				CoughInS = Dice.FRand() < 0.35f ? 0.22 : Dice.FRandRange(0.7f, 2.4f);
			}
		}
		CoughS = FMath::Min(1.0, CoughS + Step);
		const double Misses = CoughS < 0.1 ? 0.15 : FMath::Min(1.0, 0.15 + (CoughS - 0.1) * 8);
		const double Pop = CoughS > 0.1 && CoughS < 0.3 && CoughCount ? FMath::Exp(-(CoughS - 0.1) * 28) * (0.55 * FMath::Sin(Tau * 58 * (CoughS - 0.1)) + 0.4 * Jet) : 0;
		double Sum = (Tone + Hiss) * On * Misses * Numbers.Loud * Numbers.Engine + Pop * Numbers.Damage * On;

		// Wind, also with the engine off
		Gust += (Noise - Gust) * Keep(250 + 1500 * Speed);
		GustLow += (Gust - GustLow) * Keep(140);
		Sum += (Gust - GustLow) * 0.75 * FMath::Min(1.4, Speed * Speed) * Numbers.Wind;

		// A loose panel, quicker with the wind
		if (bRattles)
		{
			RattleInS -= Step * (0.25 + 1.4 * Speed);
			if (RattleInS <= 0)
			{
				RattleInS = Dice.FRand() < 0.7f ? Dice.FRandRange(0.035f, 0.09f) : Dice.FRandRange(0.25f, 0.8f);
				RattleS = 0;
				RattleHz = Dice.FRandRange(1300.f, 2100.f);
				RattleLoud = Dice.FRandRange(0.3f, 1.f);
			}
		}
		RattleS = FMath::Min(1.0, RattleS + Step);
		if (RattleS < 0.06) { Sum += RattleLoud * 0.3 * FMath::Exp(-RattleS * 90) * (0.6 * Noise + FMath::Sin(Tau * RattleHz * RattleS) + 0.5 * FMath::Sin(Tau * RattleHz * 1.52 * RattleS)) * Numbers.Damage; }

		// Two notes, and a rest that is longer than both
		if (bAlarm)
		{
			AlarmS += Step;
			if (AlarmS > 1.1) { AlarmS = 0; }
			if (AlarmS < 0.32)
			{
				const double T = FMath::Fmod(AlarmS, 0.16);
				Sum += 0.09 * FMath::Min(1.0, FMath::Min(T, 0.16 - T) / 0.008) * FMath::Sin(Tau * (AlarmS < 0.16 ? 880 : 660) * AlarmS) * Numbers.Damage;
			}
		}
		else { AlarmS = 0; }
		Sample = Out16(Sum);
	}
}

void FCabSirenVoice::Make(TArrayView<int16> Out, FName Kind, double Near)
{
	for (int16& Sample : Out)
	{
		Clock += Step;
		double Sum = 0;
		if (Kind == "wrench")
		{
			// Two notes, like an old fire engine
			const double T = FMath::Fmod(Clock, 0.6);
			Wrap(Phase, FMath::Fmod(Clock, 1.2) < 0.6 ? 440 : 587);
			const double Edge = FMath::Min(1.0, FMath::Min(T, 0.6 - T) / 0.02);
			for (const int32 k : { 1, 2, 3, 5 }) { Sum += FMath::Sin(Tau * Phase * k) / (k * k * 0.6 + 0.4); }
			Sum *= 0.26 * Edge;
		}
		else if (Kind == "snake")
		{
			// Slides up and down all the time
			const double U = 0.5 - 0.5 * FMath::Cos(Tau * Clock / 0.42);
			Wrap(Phase, 720 * FMath::Pow(2.0, U));
			for (const int32 k : { 1, 2, 3 }) { Sum += FMath::Sin(Tau * Phase * k) / (k * k); }
			Sum *= 0.24;
		}
		else
		{
			// A drop into a pool, quicker when it is close, over a hum
			DripS += Step;
			if (DripS > FMath::Lerp(1.5, 0.32, FMath::Clamp(Near, 0.0, 1.0))) { DripS = 0; Phase = 0; }
			Wrap(Phase, 760 + 900 * FMath::Min(1.0, DripS / 0.07));
			Wrap(Hum, 118);
			Sum = 0.5 * FMath::Min(1.0, DripS / 0.003) * FMath::Exp(-DripS * 20) * FMath::Sin(Tau * Phase) + 0.05 * (FMath::Sin(Tau * Hum) + 0.5 * FMath::Sin(Tau * Hum * 2));
		}
		Sample = Out16(Sum);
	}
}

void CabVoices::Whoosh(UObject* World, const FVector& Where)
{
	if (!World || !World->GetWorld()) { return; }
	constexpr double LastS = 0.55;
	const double Loud = FCabContent::Current()->Tuning(TEXT("sounds.loud.whoosh")).Get(0);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(FMath::RoundToInt(LastS * Rate));
	double High = 0, Low = 0;
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const double U = double(i) / Samples.Num(), Swell = FMath::Square(FMath::Sin(UE_DOUBLE_PI * FMath::Sqrt(U)));
		// It sinks as it goes by
		High += (FMath::FRandRange(-1.0, 1.0) - High) * Keep(FMath::Lerp(2400.0, 500.0, U));
		Low += (High - Low) * Keep(220);
		Samples[i] = Out16((High - Low) * Swell * Loud);
	}
	USoundWaveProcedural* Sound = NewWave(World);
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, float(CabChimes::Effects()), 1.f, 0.f, Fades(World, 20, 80))) { Playing->StopDelayed(LastS + 0.2); }
}

void CabVoices::Flap(UObject* World, const FVector& Where, double Hard)
{
	if (!World || !World->GetWorld()) { return; }
	constexpr double LastS = 0.4;
	const double Loud = FCabContent::Current()->Tuning(TEXT("sounds.loud.flap")).Get(0) * FMath::Lerp(0.35, 1.0, Hard), BeatHz = FMath::FRandRange(13.0, 19.0);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(FMath::RoundToInt(LastS * Rate));
	double High = 0, Low = 0;
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		// A few quick beats of a wet sheet, each softer than the last
		const double T = double(i) / Rate, Beat = FMath::Frac(T * BeatHz);
		const double Swell = FMath::Exp(-Beat * 5) * FMath::Min(1.0, Beat / 0.06) * FMath::Exp(-T * 9);
		High += (FMath::FRandRange(-1.0, 1.0) - High) * Keep(1500);
		Low += (High - Low) * Keep(110);
		Samples[i] = Out16((High - Low) * Swell * Loud);
	}
	USoundWaveProcedural* Sound = NewWave(World);
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, float(CabChimes::Effects()), 1.f, 0.f, Fades(World, 15, 60))) { Playing->StopDelayed(LastS + 0.2); }
}

void CabVoices::Thump(UObject* World, const FVector& Where)
{
	if (!World || !World->GetWorld()) { return; }
	constexpr double LastS = 0.7;
	const double Loud = FCabContent::Current()->Tuning(TEXT("sounds.loud.thump")).Get(0);
	TArray<int16> Samples;
	Samples.SetNumUninitialized(FMath::RoundToInt(LastS * Rate));
	double Phase = 0, Low = 0;
	for (int32 i = 0; i < Samples.Num(); ++i)
	{
		const double U = double(i) / Samples.Num();
		// Low and sinking, with a hiss on top at first
		Phase += UE_DOUBLE_TWO_PI * FMath::Lerp(150.0, 38.0, FMath::Sqrt(U)) / Rate;
		Low += (FMath::FRandRange(-1.0, 1.0) - Low) * Keep(900);
		Samples[i] = Out16((FMath::Sin(Phase) * FMath::Exp(-U * 4) + Low * 0.5 * FMath::Exp(-U * 12)) * FMath::Min(1.0, U * 60) * Loud);
	}
	USoundWaveProcedural* Sound = NewWave(World);
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, float(CabChimes::Effects()), 1.f, 0.f, Fades(World, 20, 80))) { Playing->StopDelayed(LastS + 0.2); }
}

void CabVoices::MakeBell(TArray<int16>& Out, int32 Strokes, double Loud)
{
	constexpr double ApartS = 0.32, RingS = 1.3;
	Out.SetNumUninitialized(FMath::RoundToInt((RingS + ApartS * (Strokes - 1)) * Rate));
	// The tones of a small brass bell: the higher they are, the sooner they die away
	const double Tones[][3] = { { 1, 1, 3 }, { 2.01, 0.6, 4.5 }, { 2.74, 0.45, 6 }, { 5.2, 0.25, 11 } };
	for (int32 i = 0; i < Out.Num(); ++i)
	{
		double Sum = 0;
		for (int32 k = 0; k < Strokes; ++k)
		{
			const double T = double(i) / Rate - k * ApartS;
			if (T < 0) { break; }
			for (const double (&Its)[3] : Tones) { Sum += FMath::Min(1.0, T / 0.002) * Its[1] * FMath::Exp(-T * Its[2]) * FMath::Sin(Tau * 988 * Its[0] * T); }
		}
		Out[i] = Out16(Sum * 0.4 * Loud * FMath::Min(1.0, double(Out.Num() - i) / (Rate * 0.05)));
	}
}

void CabVoices::Bell(UObject* World, const FVector& Where, int32 Strokes)
{
	if (!World || !World->GetWorld()) { return; }
	TArray<int16> Samples;
	MakeBell(Samples, Strokes, FCabContent::Current()->Tuning(TEXT("sounds.loud.tram_bell")).Get(0));
	USoundWaveProcedural* Sound = NewWave(World);
	Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Playing = UGameplayStatics::SpawnSoundAtLocation(World, Sound, Where, FRotator::ZeroRotator, float(CabChimes::Effects()), 1.f, 0.f, Fades(World, 25, 200))) { Playing->StopDelayed(double(Samples.Num()) / Rate + 0.2); }
}

void FCabBrakeVoice::Make(TArrayView<int16> Out, double Hard)
{
	for (int16& Sample : Out)
	{
		Clock += Step;
		Is += (FMath::Clamp(Hard, 0.0, 1.0) - Is) * Keep(3);
		// Two wheels that are not quite alike. They catch and let go
		const double Catches = 0.55 + 0.45 * FMath::Sin(Tau * 5.3 * Clock) * FMath::Sin(Tau * 1.7 * Clock);
		Wrap(High, 1730 * (1 + 0.012 * FMath::Sin(Tau * 6.1 * Clock)));
		Wrap(Low, 1385 * (1 + 0.009 * FMath::Sin(Tau * 4.3 * Clock)));
		Hiss += (Dice.FRandRange(-1.f, 1.f) - Hiss) * Keep(2600);
		Sample = Out16(Is * (0.3 * Catches * (FMath::Sin(Tau * High) + 0.7 * FMath::Sin(Tau * Low) + 0.25 * FMath::Sin(Tau * 2 * Low)) + 0.12 * Hiss));
	}
}

void FCabPlaceVoice::Make(TArrayView<int16> Out, FName Kind)
{
	const bool bHeart = Kind == "heart", bOrgan = Kind == "organ";
	for (int16& Sample : Out)
	{
		Clock += Step;
		const double Noise = Dice.FRandRange(-1.f, 1.f);
		double Sum = 0;
		if (bHeart)
		{
			// Two thumps, the second one softer, and the steam that it lets go
			const double T = FMath::Fmod(Clock, BeatS);
			double Hz = 0, Much = 0;
			for (const double At : { 0.0, 0.42 })
			{
				const double U = T - At;
				if (U < 0) { continue; }
				Much = FMath::Min(1.0, U * 80) * FMath::Exp(-U * 5.5) * (At > 0 ? 0.6 : 1);
				Hz = 36 + 34 * FMath::Exp(-U * 9);
			}
			Phase = FMath::Fmod(Phase + Hz * Step, 1.0);
			Breath += (Noise - Breath) * Keep(1900);
			const double Steam = T > 1.1 ? FMath::Min(1.0, (T - 1.1) * 6) * FMath::Exp(-(T - 1.1) * 2.6) : 0;
			Sum = Much * (0.85 * FMath::Sin(Tau * Phase) + 0.2 * FMath::Sin(Tau * 2 * Phase)) + 0.16 * Steam * (Noise - Breath);
		}
		else if (Kind == "fans")
		{
			// Seven blades go by, and each one pushes a little air before it
			const double Beat = 0.5 + 0.5 * FMath::Sin(Tau * 0.93 * Clock);
			Breath += (Noise - Breath) * Keep(260);
			Bass += (Noise - Bass) * Keep(1100);
			Phase = FMath::Fmod(Phase + 41 * Step, 1.0);
			Phase2Of = FMath::Fmod(Phase2Of + 61.7 * Step, 1.0);
			Sum = (0.25 + 0.75 * Beat * Beat) * (2.1 * Breath + 0.22 * Bass) + 0.16 * FMath::Sin(Tau * Phase) + 0.08 * FMath::Sin(Tau * Phase2Of);
		}
		else if (Kind == "alarm")
		{
			// Two notes down, and a breath
			const double T = FMath::Fmod(Clock, 0.62);
			const bool bLow = T > 0.2;
			const double U = bLow ? T - 0.2 : T;
			Phase = FMath::Fmod(Phase + (bLow ? 622.3 : 830.6) * Step, 1.0);
			const double Much = T < 0.4 ? FMath::Min(1.0, U * 200) * FMath::Min(1.0, FMath::Max(0.0, 0.2 - U) * 60) : 0;
			Sum = Much * (0.4 * FMath::Sin(Tau * Phase) + 0.16 * FMath::Sin(Tau * 3 * Phase));
		}
		else if (Kind == "rubbish")
		{
			// Each knock lets one of four sheets ring, at another pitch each time
			Breath += (Noise - Breath) * Keep(420);
			const double Is = FMath::Clamp(Share, 0.0, 1.0);
			for (int32 i = 0; i < 4; ++i)
			{
				if (Dice.FRand() < (1.5 + 8 * Is * Is) * Step) { Knocks[i] = Dice.FRandRange(0.35f, 1.f); Rings[i] = (260 + 330 * i) * Dice.FRandRange(0.8f, 1.25f); }
				Knocks[i] *= 1 - Step * (9 + 5 * i);
				Phases[i] = FMath::Fmod(Phases[i] + Rings[i] * Step, 1.0);
				Sum += Knocks[i] * (0.24 * FMath::Sin(Tau * Phases[i]) + 0.13 * FMath::Sin(Tau * 2.76 * Phases[i]) + 0.5 * Knocks[i] * Breath);
			}
			Sum = Is * (Sum + 0.35 * Is * Breath);
		}
		else if (bOrgan)
		{
			// B flat, F, B flat and D, each for as long as the wind finds its pipe
			const double Pipes[4][3] = { { 116.54, 0.11, 0 }, { 174.61, 0.073, 1.9 }, { 233.08, 0.131, 3.7 }, { 293.66, 0.057, 5.1 } };
			Breath += (Noise - Breath) * Keep(900);
			for (int32 i = 0; i < 4; ++i)
			{
				Phases[i] = FMath::Fmod(Phases[i] + Pipes[i][0] * (1 + 0.004 * FMath::Sin(Tau * (0.7 + 0.2 * i) * Clock)) * Step, 1.0);
				const double Wind = FMath::Square(FMath::Max(0.0, FMath::Sin(Tau * Pipes[i][1] * Clock + Pipes[i][2])));
				Sum += Wind * (0.26 - 0.035 * i) * (FMath::Sin(Tau * Phases[i]) + 0.3 * FMath::Sin(Tau * 3 * Phases[i]) + 0.9 * Breath);
			}
			Sum += 0.12 * Breath;
		}
		else
		{
			// Four beats to the bar at 122, and a bass line of our own under it. The walls let only the low end through
			constexpr double BeatHz = 122.0 / 60;
			const double Beats = Clock * BeatHz, U = FMath::Frac(Beats) / BeatHz, Half = FMath::Frac(Beats * 2) / (BeatHz * 2);
			static const int32 Line[16] = { 0, -1, 0, 3, -1, 0, -1, 5, 0, -1, 0, 7, -1, 5, 3, -1 };
			const int32 Note = Line[FMath::FloorToInt(Beats * 2) % 16];
			Phase = FMath::Fmod(Phase + (44 + 90 * FMath::Exp(-U * 26)) * Step, 1.0);
			if (Note >= 0) { Phases[0] = FMath::Fmod(Phases[0] + 48.99 * FMath::Pow(2.0, Note / 12.0) * Step, 1.0); }
			const double Saw = Note >= 0 ? (2 * Phases[0] - 1) * FMath::Min(1.0, Half * 120) * FMath::Exp(-Half * 5) : 0;
			Bass += (Saw - Bass) * Keep(210);
			Bass2 += (Bass - Bass2) * Keep(210);
			Hat += (Noise - Hat) * Keep(5200);
			const double Off = FMath::Frac(Beats + 0.5) / BeatHz;
			Sum = 0.75 * FMath::Sin(Tau * Phase) * FMath::Exp(-U * 8) * FMath::Min(1.0, U * 300) + 0.6 * Bass2 + 0.06 * (Noise - Hat) * FMath::Exp(-Off * 40);
		}
		Sample = Out16(Sum);
	}
}

FCabCrowdVoice::FCabCrowdVoice()
{
	for (FTalker& One : Talkers) { One.Hz = Dice.FRandRange(95.f, 245.f); One.LeftS = One.LengthS = Dice.FRandRange(0.05f, 0.5f); }
}

void FCabCrowdVoice::Make(TArrayView<int16> Out, double Upset)
{
	constexpr double Narrow = 0.985; // How long a mouth rings
	for (int16& Sample : Out)
	{
		Is += (FMath::Clamp(Upset, 0.0, 1.0) - Is) * Keep(1.5);
		double Sum = 0;
		for (FTalker& One : Talkers)
		{
			One.LeftS -= Step;
			if (One.LeftS <= 0)
			{
				// The next syllable, or a rest. Everybody is quicker and higher when they run
				const bool bRests = Dice.FRand() < 0.28f - 0.2f * float(Is);
				One.LengthS = One.LeftS = Dice.FRandRange(0.09f, bRests ? 0.9f : 0.28f) * (1 - 0.3 * Is);
				One.Loud = bRests ? 0 : Dice.FRandRange(0.35f, 1.f);
				One.Turn[0] = Tau * Dice.FRandRange(320.f, 820.f) * Step, One.Turn[1] = Tau * Dice.FRandRange(1000.f, 2300.f) * Step;
			}
			const double U = 1 - One.LeftS / One.LengthS, Much = One.Loud * FMath::Square(FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(U, 0.0, 1.0)));
			Wrap(One.Phase, One.Hz * (1.06 - 0.12 * U) * (1 + 0.45 * Is));
			const double Throat = (2 * One.Phase - 1) * Much;
			for (int32 k = 0; k < 2; ++k)
			{
				double (&Ring)[2] = One.Ring[k];
				const double Now = Throat * (k ? 0.02 : 0.02) + 2 * Narrow * FMath::Cos(One.Turn[k]) * Ring[0] - Narrow * Narrow * Ring[1];
				Ring[1] = Ring[0];
				Ring[0] = Now;
				Sum += Now;
			}
		}
		Room += (Sum - Room) * Keep(1500 + 1500 * Is); // They stand in a wide place, not at your ear
		Chest += (Room - Chest) * Keep(300);
		Sample = Out16((Room - Chest) * (0.16 + 0.16 * Is));
	}
}

void FCabLoop::Fit(USceneComponent* On, FName Name, double NearM, double FadeM, bool bAllRound)
{
	if (Part.IsValid()) { return; }
	UAudioComponent* Made = NewObject<UAudioComponent>(On->GetOwner(), Name);
	Made->bAutoActivate = false;
	Made->bAutoDestroy = false;
	Made->SetupAttachment(On);
	Made->RegisterComponent();
	Made->AttenuationSettings = Fades(Made, NearM, FadeM);
	Made->bAllowSpatialization = !bAllRound;
	Part = Made;
}

void FCabLoop::Feed(double Loud, TFunctionRef<void(TArrayView<int16>)> Make)
{
	UAudioComponent* Its = Part.Get();
	if (!Its) { return; }
	if (!bSounds) { Its->SetSound(NewWave(Its)); }
	USoundWaveProcedural* Sound = CastChecked<USoundWaveProcedural>(Its->Sound);
	int16 Samples[int32(PartS * CabVoices::Rate)];
	while (Sound->GetAvailableAudioByteCount() < AheadS * CabVoices::Rate * sizeof(int16))
	{
		Make(Samples);
		Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples), sizeof(Samples));
	}
	Its->SetVolumeMultiplier(FMath::Max(0.0001, Loud * CabChimes::Effects()));
	if (!bSounds) { Its->Play(); }
	bSounds = true;
}

void FCabLoop::Stop()
{
	if (!bSounds) { return; }
	bSounds = false;
	if (UAudioComponent* Its = Part.Get()) { Its->FadeOut(0.08f, 0.f); }
}

void FCabLoop::MoveTo(const FVector& Where) { if (UAudioComponent* Its = Part.Get()) { Its->SetWorldLocation(Where); } }
