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

// Everyone in there has a song of a few short calls, and then listens
double FCabSightVoice::Birds()
{
	double Sum = 0;
	for (int32 i = 0; i < int32(UE_ARRAY_COUNT(Flock)); ++i)
	{
		FBird& One = Flock[i];
		One.InS += Step;
		if (One.InS > One.LongS && (One.WaitS -= Step) < 0)
		{
			if (One.Left <= 0) { One.Left = Dice.RandRange(3, 9); One.Hz = (i == 0 ? 900 : 2100 + 420 * i) * Dice.FRandRange(0.9f, 1.1f); One.Loud = Dice.FRandRange(0.35f, 1.f); }
			One.ToHz = One.Hz * Dice.FRandRange(0.72f, 1.4f);
			One.LongS = i == 0 ? 0.16 : Dice.FRandRange(0.05f, 0.11f);
			One.InS = 0;
			One.WaitS = --One.Left > 0 ? Dice.FRandRange(0.03f, 0.09f) : Dice.FRandRange(0.6f, 4.f);
		}
		const double U = One.InS / One.LongS;
		if (U >= 1) { continue; }
		Wrap(One.Phase, FMath::Lerp(One.Hz, One.ToHz, U) * (1 + 0.03 * FMath::Sin(Tau * 42 * One.InS)));
		const double Wave = FMath::Sin(Tau * One.Phase);
		// The first is a large one, and hoarse
		Sum += 0.16 * One.Loud * FMath::Square(FMath::Sin(UE_DOUBLE_PI * U)) * (i == 0 ? FMath::Tanh(3 * Wave) * 0.6 : Wave);
	}
	return Sum;
}

// It calls two to four times, up and then far down, and waits for an answer that does not come
double FCabSightVoice::Peacock()
{
	constexpr double LongS = 0.72;
	InS += Step;
	if (InS > LongS && (WaitS -= Step) < 0)
	{
		if (Left <= 0) { Left = Dice.RandRange(2, 4); }
		InS = 0;
		WaitS = --Left > 0 ? Dice.FRandRange(0.12f, 0.25f) : Dice.FRandRange(7.f, 16.f);
	}
	const double U = InS / LongS;
	if (U >= 1) { return 0; }
	Wrap(Phase, U < 0.35 ? FMath::Lerp(640.0, 1010.0, FMath::Sqrt(U / 0.35)) : FMath::Lerp(1010.0, 560.0, FMath::Square((U - 0.35) / 0.65)));
	const double Open = FMath::Sin(UE_DOUBLE_PI * FMath::Min(1.0, U * 1.05)); // Its beak
	double Sum = 0;
	for (int32 i = 1; i <= 5; ++i) { Sum += FMath::Sin(Tau * i * Phase) * (i == 2 ? 1.1 : 0.8 / i) * (i > 2 ? Open : 1); }
	return 0.3 * Sum * FMath::Sqrt(FMath::Max(0.0, Open)) * (1 + 0.15 * FMath::Sin(Tau * 31 * InS));
}

// Four large propellers that hardly turn and never quite together, and now and then the three notes before a call
double FCabSightVoice::Terminal(double Noise)
{
	static constexpr double Props[] = { 46, 46.7, 61.3, 62.2 }, Notes[] = { 659.3, 523.3, 392 };
	double Sum = 0;
	for (int32 i = 0; i < 4; ++i) { Wrap(Waves[i], Props[i]); Sum += 0.13 * (FMath::Sin(Tau * Waves[i]) + 0.5 * FMath::Sin(Tau * 2 * Waves[i]) + 0.3 * FMath::Sin(Tau * 3 * Waves[i])); }
	Soft[0] += (Noise - Soft[0]) * Keep(420);
	Sum += 0.5 * Soft[0] * (0.6 + 0.4 * FMath::Sin(Tau * Waves[0]));
	if ((WaitS -= Step) < 0) { WaitS = Dice.FRandRange(22.f, 40.f); InS = 0; }
	InS += Step;
	const int32 At = FMath::FloorToInt32(InS / 0.55);
	if (At < 6)
	{
		const double In = InS - FMath::Min(At, 2) * 0.55;
		Wrap(NotePhase[0], Notes[FMath::Min(At, 2)]);
		Sum += 0.26 * FMath::Min(1.0, In / 0.008) * FMath::Exp(-In * 2.4) * (At < 2 ? FMath::Min(1.0, (0.55 - In) / 0.01) : 1) * (FMath::Sin(Tau * NotePhase[0]) + 0.25 * FMath::Sin(Tau * 2 * NotePhase[0]));
	}
	return Sum;
}

// One pulse every two seconds, as steady as the lift grid should be. Every few pulses it catches, three or four times, and goes on
double FCabSightVoice::Needle()
{
	InS += Step;
	if (InS > WaitS)
	{
		InS = 0;
		if (Left <= 0 && Dice.FRand() < 0.22f) { Left = Dice.RandRange(3, 5); }
		WaitS = Left > 0 ? Dice.FRandRange(0.09f, 0.2f) : 2;
		--Left;
	}
	const double To = FMath::Min(1.0, InS / 0.04) * FMath::Exp(-InS * (WaitS < 1 ? 9 : 1.9));
	Buzz += (To - Buzz) * Keep(90);
	Wrap(Waves[0], 110);
	Wrap(Waves[1], 110.6);
	Wrap(Waves[2], 440 + 30 * Buzz);
	return (0.12 + 0.5 * Buzz) * (0.5 * FMath::Sin(Tau * Waves[0]) + 0.4 * FMath::Sin(Tau * 2 * Waves[1])) + 0.16 * Buzz * Buzz * FMath::Sin(Tau * Waves[2]);
}

// A draught comes, and the drops touch each other
double FCabSightVoice::Glass()
{
	if ((WaitS -= Step) < 0) { WaitS = Dice.FRandRange(1.5f, 5.f); Lit = Dice.FRandRange(0.f, 1.f); }
	Low += (Lit - Low) * Keep(0.35);
	static constexpr double Hz[] = { 1976, 2310, 2637, 3136, 3470, 4186, 4890 };
	double Sum = 0;
	for (int32 i = 0; i < 7; ++i)
	{
		const double Hit = Dice.FRand() < (0.12 + 1.6 * Low * Low) * Step ? Dice.FRandRange(0.2f, 1.f) : 0;
		Sum += 0.3 * Drops[i].Next(Hit, Hz[i], 0.26 - 0.02 * i);
	}
	return Sum;
}

// Our own sixteen bars, on a small loudspeaker, through a door that nobody opens
double FCabSightVoice::OldRadio(double Noise)
{
	static const int32 Tune[48] = { 4, -1, 7, 12, -1, -1, 11, -1, 9, 7, -1, -1, 5, -1, 9, 12, -1, 14, 11, -1, -1, 7, -1, -1,
		4, -1, 7, 12, -1, -1, 16, -1, 14, 12, -1, 9, 5, 9, 12, 11, -1, 7, 12, -1, -1, -1, -1, -1 };
	static const int32 Bass[16] = { 0, 0, 7, 0, 5, 5, 7, 7, 0, 0, 7, 9, 5, 7, 0, 0 };
	constexpr double EachS = 0.36;
	InS += Step;
	if (Beat < 0 || InS > EachS)
	{
		InS = 0;
		Beat = (Beat + 1) % 48;
		if (Tune[Beat] >= 0) { Buzz = 523.25 * FMath::Pow(2.0, Tune[Beat] / 12.0); Buzz2 = 1; }
	}
	const double Root = 130.8 * FMath::Pow(2.0, Bass[Beat / 3] / 12.0), Plays = FMath::Min(1.0, InS / 0.01) * FMath::Exp(-InS * 7) * FMath::Min(1.0, (EachS - InS) / 0.01);
	Buzz2 *= 1 - Step * 1.7;
	Lit += (Buzz2 - Lit) * Keep(40);
	Wrap(NotePhase[0], Buzz * (1 + 0.007 * FMath::Sin(Tau * 5.3 * Clock))); // The record is a little bent
	double Sum = 0.5 * Lit * (FMath::Sin(Tau * NotePhase[0]) + 0.5 * FMath::Sin(Tau * 2 * NotePhase[0]) + 0.3 * FMath::Sin(Tau * 3 * NotePhase[0]));
	if (Beat % 3 == 0) { Wrap(Waves[0], Root); Sum += 0.8 * Plays * FMath::Sin(Tau * Waves[0]); }
	else { for (int32 i = 1; i < 4; ++i) { Wrap(Waves[i], Root * 2 * (i == 1 ? 1 : i == 2 ? 1.26 : 1.498)); Sum += 0.28 * Plays * FMath::Sin(Tau * Waves[i]); } }
	Sum += 0.05 * Noise + (Dice.FRand() < 9 * Step ? 2 * Noise : 0); // Dust in the groove
	Soft[0] += (Sum - Soft[0]) * Keep(900);
	Soft[1] += (Soft[0] - Soft[1]) * Keep(900);
	Soft[2] += (Soft[1] - Soft[2]) * Keep(110); // No bass comes out of a speaker as small as that
	return 1.3 * (Soft[1] - 0.7 * Soft[2]);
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
		else if (Kind == "birds") { Sum = Birds(); }
		else if (Kind == "peacock") { Sum = Peacock(); }
		else if (Kind == "terminal") { Sum = Terminal(Noise); }
		else if (Kind == "needle") { Sum = Needle(); }
		else if (Kind == "glass") { Sum = Glass(); }
		else if (Kind == "old_radio") { Sum = OldRadio(Noise); }
		Sample = Out16(Sum);
	}
}
