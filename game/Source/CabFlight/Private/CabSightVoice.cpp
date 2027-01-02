#include "CabSightVoice.h"

#include "CabVoiceTools.h"

using namespace CabVoiceTools;

double FCabSightVoice::FRing::Next(double Hit, double Hz, double RingS)
{
	const double R = FMath::Exp(-Step / RingS), Y = Hit + 2 * R * FMath::Cos(Tau * Hz * Step) * A - R * R * B;
	B = A;
	A = Y;
	return Y * FMath::Sin(Tau * Hz * Step); // So that every ring is as loud
}

// It sticks and slips, many times a second, and each slip lets the steel ring. That is all that a creak is
void FCabSightVoice::Creak(TArrayView<int16> Out, FName Kind)
{
	struct FSteel { double EachS, LongS, SlowHz, FastHz, Hz[3], RingS, Rumble; };
	static const FSteel Scale = { 7, 2.6, 13, 34, { 288, 655, 1130 }, 0.030, 0 }, Wheel = { 5, 1.7, 22, 58, { 410, 930, 1720 }, 0.022, 0 }, Slant = { 13, 6, 4, 11, { 58, 97, 173 }, 0.11, 0.5 };
	const FSteel& Its = Kind == "slant" ? Slant : Kind == "wheel" ? Wheel : Scale;
	for (int16& Sample : Out)
	{
		Clock += Step;
		// Each one is a little different, and the second of two is shorter
		const double Turn = Clock / Its.EachS, Mine = FMath::Frac(FMath::Sin(FMath::FloorToDouble(Turn) * 12.9898) * 43758.5453);
		const double U = FMath::Frac(Turn) * Its.EachS / (Its.LongS * (0.6 + 0.4 * Mine));
		const double Loud = U < 1 ? FMath::Square(FMath::Sin(UE_DOUBLE_PI * U)) * (0.5 + 0.5 * Mine) : 0;
		const double Before = Phase;
		Wrap(Phase, FMath::Lerp(Its.SlowHz, Its.FastHz, FMath::Clamp(FMath::Sin(UE_DOUBLE_PI * FMath::Min(1.0, U) * (0.6 + 0.5 * Mine)), 0.0, 1.0)) * (1 + 0.25 * Dice.FRandRange(-1.f, 1.f)));
		const double Hit = Phase < Before ? Loud * Dice.FRandRange(0.6f, 1.f) : 0;
		double Sum = 0;
		for (int32 i = 0; i < 3; ++i) { Sum += Rings[i].Next(Hit, Its.Hz[i] * (0.96 + 0.08 * Mine), Its.RingS / (1 + 0.5 * i)) * (1 - 0.28 * i); }
		Low += (Dice.FRandRange(-1.f, 1.f) - Low) * Keep(70);
		Sample = Out16(0.8 * Sum + Its.Rumble * Low * (0.4 + Loud));
	}
}

void FCabSightVoice::Make(TArrayView<int16> Out, FName Kind)
{
	if (Kind == "scale" || Kind == "wheel" || Kind == "slant") { Creak(Out, Kind); return; }
	for (int16& Sample : Out)
	{
		Clock += Step;
		const double Noise = Dice.FRandRange(-1.f, 1.f);
		double Sum = 0;
		if (Kind == "neon")
		{
			// The current goes to and fro 60 times a second, and the tube answers twice each time. Now and then it fails for a moment
			FailS -= Step;
			if (FailS < 0) { Lit = Lit > 0.5 ? 0 : 1; FailS = Lit > 0.5 ? (Dice.FRand() < 0.5 ? Dice.FRandRange(0.05f, 0.3f) : Dice.FRandRange(2.f, 7.f)) : Dice.FRandRange(0.03f, 0.16f); Low = 1; }
			Buzz += (Lit - Buzz) * Keep(60);
			Wrap(Phase, 120);
			const double Edge = FMath::Pow(FMath::Abs(FMath::Sin(UE_DOUBLE_PI * Phase)), 9);
			Buzz2 += (Noise - Buzz2) * Keep(3200);
			Low *= 1 - Step * 220; // The click as it goes out or on
			Sum = Buzz * (0.2 * FMath::Sin(Tau * Phase) + 0.13 * FMath::Sin(Tau * 2 * Phase) + 0.35 * Edge * (0.35 + Buzz2)) + 0.5 * Low * Noise;
		}
		else if (Kind == "ticker")
		{
			// Ten letters a second turn over. A price that changes gets a small bell
			const double Before = Phase;
			Wrap(Phase, 10);
			const double Hit = Phase < Before && Dice.FRand() < 0.85f ? Dice.FRandRange(0.4f, 1.f) : 0;
			Sum = 0.5 * Rings[0].Next(Hit, 1850, 0.004) + 0.35 * Rings[1].Next(Hit, 3400, 0.0025);
			if (Phase < Before && Dice.FRand() < 0.035f) { Buzz = 1; Buzz2 = Dice.FRand() < 0.5 ? 1318.5 : 987.8; }
			Buzz *= 1 - Step * 7;
			Wrap(NotePhase[0], Buzz2);
			Sum += 0.14 * Buzz * FMath::Sin(Tau * NotePhase[0]);
		}
		else if (Kind == "soap")
		{
			// Our own eight bars for a music box, clean and a little too sweet, and then she only turns
			static const int32 Tune[32] = { 7, 9, 12, -1, 9, 7, 4, -1, 5, 7, 9, 5, 7, -1, -1, -1, 7, 9, 12, -1, 14, 12, 9, -1, 7, 4, 2, 4, 0, -1, -1, -1 };
			constexpr double EachS = 0.27, Bars = 32, RestS = 7;
			const double T = FMath::Fmod(Clock, EachS * Bars + RestS);
			const int32 At = FMath::FloorToInt32(T / EachS);
			if (At < 32)
			{
				const double In = T - At * EachS;
				if (Tune[At] >= 0) { Buzz = 523.25 * FMath::Pow(2.0, Tune[At] / 12.0); if (In < Step * 1.5) { Buzz2 = 1; } }
			}
			Buzz2 *= 1 - Step * 5;
			Lit += (Buzz2 - Lit) * Keep(300); // Or each note would begin with a click
			Wrap(NotePhase[0], Buzz);
			Wrap(NotePhase[1], Buzz * 3.01);
			Sum = Lit * (0.3 * FMath::Sin(Tau * NotePhase[0]) + 0.07 * Lit * FMath::Sin(Tau * NotePhase[1]));
		}
		Sample = Out16(Sum);
	}
}
