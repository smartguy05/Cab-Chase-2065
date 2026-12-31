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
