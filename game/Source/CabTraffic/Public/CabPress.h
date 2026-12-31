#pragma once

#include "CoreMinimal.h"

// The compactor of a rubbish chute: open for so long, then shut for so long. docs/gameplay/systems-reference.md, Compactors.
struct FCabPress
{
	double OpenS = 5, ShutS = 3, SlidesS = 0.5, WarnsS = 1;

	double At(double ClockS) const { return FMath::Fmod(ClockS, OpenS + ShutS); }
	// How far its jaws are shut, from 0 to 1. They begin to slide when their time is over
	double Shut(double ClockS) const
	{
		const double T = At(ClockS);
		return T < OpenS ? 1 - FMath::Clamp(T / SlidesS, 0.0, 1.0) : FMath::Clamp((T - OpenS) / SlidesS, 0.0, 1.0);
	}
	// It is shut, or will be before anybody can count to one
	bool Warns(double ClockS) const { return At(ClockS) > OpenS - WarnsS; }
};

// What falls down a rubbish chute, light things only. It never lands on a compactor that is shut.
struct FCabRubbish
{
	double EveryS = 60, WarnsS = 5, FallMs = 32, SpreadS = 1.4;
	double SinceS = 0;   // the last time that it began
	double FallS = -1;   // For how long it has been falling, or below 0
	static constexpr double Gravity = 9.8;

	// Faster and faster, until the air holds it
	double Fell(double Seconds) const
	{
		const double Until = FallMs / Gravity;
		return Seconds <= 0 ? 0 : Seconds < Until ? Gravity * Seconds * Seconds / 2 : FallMs * (Seconds - Until / 2);
	}
	double ReachS(double Metres) const
	{
		const double Until = FallMs / Gravity, Fast = FallMs * Until / 2;
		return Metres < Fast ? FMath::Sqrt(2 * Metres / Gravity) : Metres / FallMs + Until / 2;
	}
	bool Warns() const { return SinceS > EveryS - WarnsS; }
	bool Falls() const { return FallS >= 0; }
	// Nobody is there to see it. It waits, ready to warn
	void Wait(double Seconds) { if (!Falls() && !Warns()) { SinceS = FMath::Min(SinceS, EveryS - WarnsS - Seconds); } }
	// Somebody arrives, and shall see it: it warns at once. False if it fell a moment ago, and then they must ask again
	bool Hurry(double AgainS)
	{
		if (Falls() || (!Warns() && SinceS < AgainS)) { return false; }
		if (!Warns()) { SinceS = EveryS - WarnsS + 0.001; }
		return true;
	}
	// PressM is how far it falls to the compactor, and LongM to the end. True when it begins
	bool Step(double Seconds, const FCabPress& Press, double PressS, double PressM, double LongM)
	{
		SinceS += Seconds;
		if (Falls())
		{
			FallS += Seconds;
			if (FallS > ReachS(LongM) + SpreadS) { FallS = -1; }
			return false;
		}
		if (SinceS < EveryS) { return false; }
		const double There = ReachS(PressM);
		for (double At = There - 0.1; At <= There + SpreadS + 0.1; At += 0.1) { if (Press.Shut(PressS + At) > 0) { return false; } }
		SinceS = FallS = 0;
		return true;
	}
};
