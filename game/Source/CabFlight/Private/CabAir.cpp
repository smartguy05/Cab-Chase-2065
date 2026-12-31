#include "CabAir.h"

#include "CabUnits.h"
#include "CabVoiceTools.h"
#include "Components/SceneComponent.h"

using namespace CabVoiceTools;

void CabAir::Mix(double Height, const double (&Tops)[Layers - 1], double BlendM, double (&Out)[Layers])
{
	for (int32 i = 0; i < Layers; ++i)
	{
		const double From = i == 0 ? 1 : FMath::Clamp((Height - Tops[i - 1]) / FMath::Max(1.0, BlendM) + 0.5, 0.0, 1.0);
		const double To = i == Layers - 1 ? 0 : FMath::Clamp((Height - Tops[i]) / FMath::Max(1.0, BlendM) + 0.5, 0.0, 1.0);
		// As roots, or it would be quieter half way between two
		Out[i] = FMath::Sqrt(FMath::Max(0.0, From - To));
	}
}

void FCabAirVoice::Ring(double AfterS, double Hz, double ToHz, double Fades, double Loud)
{
	Notes[NextNote] = { Hz, ToHz, Fades, Loud, -AfterS - 1, 0 }; // It begins at -1
	NextNote = (NextNote + 1) % UE_ARRAY_COUNT(Notes);
}

void FCabAirVoice::Make(TArrayView<int16> Out, const double (&Shares)[CabAir::Layers])
{
	using namespace CabAir;
	const double KLow = Keep(260), KLower = Keep(60), KMid = Keep(1500), KMidLow = Keep(650), KHigh = Keep(5200), KHighLow = Keep(2400), KShare = Keep(0.5), KSwell = Keep(0.25), KSay = Keep(7);
	static constexpr double Tones[] = { 98, 147, 196.4, 294.6 }, Vowels[] = { 430, 820, 1250 };
	double Turn[3], Damp = 0.985;
	for (int32 i = 0; i < 3; ++i) { Turn[i] = 2 * Damp * FMath::Cos(Tau * Vowels[i] * Step); }

	const double PartS = Out.Num() * Step;
	for (double& One : NextS) { One -= PartS; }
	// Things that happen now and then
	if (NextS[Sump] <= 0)
	{
		NextS[Sump] = Dice.FRandRange(0.8f, 3.5f);
		const double Hz = Dice.FRandRange(500.f, 900.f), Loud = 0.05 * Shares[Sump];
		Ring(0, Hz, Hz * 1.7, 22, Loud);
		Ring(0.31, Hz, Hz * 1.7, 22, Loud * 0.35);
	}
	if (NextS[Shade] <= 0)
	{
		NextS[Shade] = Dice.FRandRange(1.2f, 5.f);
		const double Hz = Dice.FRandRange(800.f, 1300.f), Loud = 0.045 * Shares[Shade];
		Ring(0, Hz, Hz * 1.6, 26, Loud);
		Ring(0.24, Hz, Hz * 1.6, 26, Loud * 0.4);
	}
	if (NextS[Middles] <= 0)
	{
		// A pan, a plate, somebody's washing up
		NextS[Middles] = Dice.FRandRange(2.f, 7.f);
		const double Hz = Dice.FRandRange(1500.f, 2600.f), Loud = 0.018 * Shares[Middles];
		for (int32 i = 0, Many = Dice.RandRange(1, 3); i < Many; ++i) { Ring(i * Dice.FRandRange(0.12f, 0.3f), Hz * (1 + 0.13 * i), Hz * (1 + 0.13 * i), 18, Loud); }
	}
	if (NextS[Glassline] <= 0)
	{
		// A lift arrives
		NextS[Glassline] = Dice.FRandRange(11.f, 26.f);
		Ring(0, 1046.5, 1046.5, 3, 0.022 * Shares[Glassline]);
		Ring(0.28, 784, 784, 2.5, 0.022 * Shares[Glassline]);
	}
	if (NextS[Halo] <= 0)
	{
		// Birds from the Aviary
		NextS[Halo] = Dice.FRandRange(3.f, 10.f);
		const double Hz = Dice.FRandRange(2700.f, 3800.f);
		for (int32 i = 0, Many = Dice.RandRange(2, 4); i < Many; ++i) { Ring(i * 0.13, Hz, Hz * Dice.FRandRange(0.75f, 1.35f), 24, 0.02 * Shares[Halo]); }
	}
	if ((GroanInS -= PartS) <= 0) { GroanInS = Dice.FRandRange(9.f, 22.f); GroanS = 0; GroanHz = Dice.FRandRange(52.f, 88.f); }
	if ((BeatS -= PartS) <= 0) { BeatS = Dice.FRandRange(8.f, 20.f); BeatOn = BeatOn > 0 ? 0 : 1; }
	if ((SwellS -= PartS) <= 0) { SwellS = Dice.FRandRange(1.5f, 5.f); SwellTo = Dice.FRandRange(0.35f, 1.f); }
	for (int32 i = 0; i < 3; ++i) { if ((SaysS[i] -= PartS) <= 0) { SaysS[i] = Dice.FRandRange(0.09f, 0.3f); SaysTo[i] = Dice.FRand() < 0.3f ? 0 : Dice.FRandRange(0.3f, 1.f); } }

	for (int16& Sample : Out)
	{
		for (int32 i = 0; i < Layers; ++i) { Now[i] += (Shares[i] - Now[i]) * KShare; }
		Swell += (SwellTo - Swell) * KSwell;
		const double Noise = Dice.FRandRange(-1.f, 1.f);
		Low += (Noise - Low) * KLow;
		Lower += (Low - Lower) * KLower;
		Mid += (Noise - Mid) * KMid;
		MidLow += (Mid - MidLow) * KMidLow;
		High += (Noise - High) * KHigh;
		HighLow += (High - HighLow) * KHighLow;
		double Sum = 0;

		if (Now[Middles] > 0.001)
		{
			double People = 0;
			for (int32 i = 0; i < 3; ++i)
			{
				Says[i] += (SaysTo[i] - Says[i]) * KSay;
				FBand& One = Talk[i];
				const double Rings = Noise * 0.02 + Turn[i] * One.A - Damp * Damp * One.B;
				One.B = One.A;
				One.A = Rings;
				People += Rings * Says[i];
			}
			Sum += 0.5 * Now[Middles] * ((Low - Lower) * 0.28 * (0.5 + 0.5 * Swell) + People * 0.10);
		}
		if (Now[Glassline] > 0.001)
		{
			Wrap(Trem, 0.13);
			double Tone = 0;
			for (int32 i = 0; i < 4; ++i) { Wrap(Chord[i], Tones[i]); Tone += FMath::Sin(Tau * Chord[i]) * (0.7 + 0.3 * FMath::Sin(Tau * (Trem + i * 0.27))) / (1 + i * 0.6); }
			Sum += Now[Glassline] * (Tone * 0.010 + (Mid - MidLow) * 0.03 + (Low - Lower) * 0.08);
		}
		if (Now[Halo] > 0.001) { Sum += Now[Halo] * ((Mid - MidLow) * 0.10 * Swell * Swell + (High - HighLow) * 0.012 * Swell); }
		if (Now[Shade] > 0.001)
		{
			// Somebody's music, through three walls
			Beat += Step;
			if (Beat > 60.0 / 104) { Beat = 0; }
			const double Kick = BeatOn * FMath::Min(1.0, Beat / 0.006) * FMath::Exp(-Beat * 11) * FMath::Sin(Tau * (58 * Beat + 0.8 * (1 - FMath::Exp(-Beat * 30))));
			Sum += 1.6 * Now[Shade] * (Lower * 0.5 + (Low - Lower) * 0.12 * Swell + Kick * 0.11);
		}
		if (Now[Sump] > 0.001)
		{
			Wrap(Drone[0], 41);
			Wrap(Drone[1], 61.7);
			double Groan = 0;
			if (GroanS < 3)
			{
				GroanS += Step;
				Wrap(GroanPhase, GroanHz * (1 + 0.25 * FMath::Sin(GroanS * 1.7)));
				Groan = FMath::Square(FMath::Sin(UE_DOUBLE_PI * FMath::Min(1.0, GroanS / 3))) * (FMath::Sin(Tau * GroanPhase) + 0.6 * FMath::Sin(Tau * GroanPhase * 3.02) + 0.35 * FMath::Sin(Tau * GroanPhase * 5.1));
			}
			Sum += 1.8 * Now[Sump] * (0.045 * FMath::Sin(Tau * Drone[0]) + 0.03 * FMath::Sin(Tau * Drone[1]) * (0.6 + 0.4 * Swell) + 0.02 * FMath::Sin(Tau * Drone[1] * 2) + Groan * 0.028 + Lower * 0.5 + (High - HighLow) * 0.010 * FMath::Max(0.0, Swell - 0.7) * 3);
		}
		for (FNote& One : Notes)
		{
			if (One.Loud <= 0) { continue; }
			One.S += Step;
			const double T = One.S + 1;
			if (T < 0) { continue; }
			const double Rest = FMath::Exp(-T * One.Fades);
			Wrap(One.Phase, FMath::Lerp(One.ToHz, One.Hz, FMath::Exp(-T * 18)));
			Sum += One.Loud * FMath::Min(1.0, T / 0.004) * Rest * FMath::Sin(Tau * One.Phase);
			if (Rest < 0.002) { One.Loud = 0; }
		}
		Sample = Out16(Sum);
	}
}

void FCabPassVoice::Make(TArrayView<int16> Out, const FCabPassAsk& Ask)
{
	// The speed of sound, and never so near to it that the tone runs away
	const double Shift = 343 / FMath::Max(150.0, 343 - Ask.TowardsMs);
	const double Want = (Ask.bRails ? 34 : 88 * FMath::Pow(FMath::Max(2.0, Ask.LongM) / 5, -0.55)) * (1 + 0.09 * Ask.Detune) * (0.85 + 0.3 * FMath::Min(1.5, Ask.SpeedMs / 30)) * Shift;
	if (Hz <= 0) { Hz = Want; }
	const double Rush = FMath::Min(1.5, Ask.SpeedMs / 35), KJet = Keep((500 + 900 * Rush) * Shift), KJetLow = Keep(160), KHz = Keep(4);
	for (int16& Sample : Out)
	{
		Hz += (Want - Hz) * KHz;
		Wrap(Phase, Hz);
		Wrap(Phase2, Hz * 1.013);
		const double Noise = Dice.FRandRange(-1.f, 1.f);
		Jet += (Noise - Jet) * KJet;
		JetLow += (Jet - JetLow) * KJetLow;
		double Tone = 0;
		for (int32 k = 1; k <= 4; ++k) { Tone += (FMath::Sin(Tau * Phase * k) + 0.6 * FMath::Sin(Tau * Phase2 * k)) / FMath::Pow((double)k, 1.1); }
		double Sum = Tone * 0.09 + (Jet - JetLow) * (0.12 + 0.35 * Rush);
		if (Ask.bRails)
		{
			// Every coupling that passes
			Clack += Step * FMath::Max(0.0, Ask.SpeedMs) / 14;
			if (Clack >= 1) { Clack -= 1; ClackS = 0; }
			ClackS += Step;
			Sum += FMath::Exp(-ClackS * 45) * (0.25 * Noise + 0.3 * FMath::Sin(Tau * 190 * ClackS)) + FMath::Exp(-FMath::Square((ClackS - 0.09) * 60)) * 0.12 * Noise;
		}
		Sample = Out16(Sum);
	}
}

void FCabPassers::Hear(USceneComponent* On, const TCHAR* Name, TArray<FOne>& Around, double Loud, double NearM, double FarM)
{
	Around.RemoveAll([FarM](const FOne& One) { return One.AwayM > FarM; });
	Around.Sort([this](const FOne& A, const FOne& B)
	{
		// Whoever is heard already stays a little longer, or two at the same distance would take turns
		auto Counts = [this](const FOne& One) { for (const FHeard& Its : All) { if (Its.Id == One.Id) { return One.AwayM * 0.8; } } return One.AwayM; };
		return Counts(A) < Counts(B);
	});
	Around.SetNum(FMath::Min(Around.Num(), (int32)UE_ARRAY_COUNT(All)));
	for (FHeard& Its : All) { if (Its.Id && !Around.ContainsByPredicate([&](const FOne& One) { return One.Id == Its.Id; })) { Its.Id = 0; Its.Loop.Stop(); } }
	for (const FOne& One : Around)
	{
		FHeard* Has = nullptr;
		for (FHeard& Its : All) { if (Its.Id == One.Id) { Has = &Its; } }
		for (int32 i = 0; !Has && i < (int32)UE_ARRAY_COUNT(All); ++i)
		{
			if (All[i].Id) { continue; }
			Has = &All[i];
			Has->Id = One.Id;
			Has->Voice = FCabPassVoice();
			Has->Loop.Fit(On, *FString::Printf(TEXT("%s_%d"), Name, i), NearM, FarM);
		}
		if (!Has) { continue; }
		Has->Loop.MoveTo(CabUnits::ToUnreal(One.Place));
		Has->Loop.Feed(Loud, [&](TArrayView<int16> Out) { Has->Voice.Make(Out, One.Ask); });
	}
}
