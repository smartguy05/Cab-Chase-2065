#pragma once

#include "CoreMinimal.h"

// Smog clogs whoever flies in it, and shows where they were. docs/gameplay/systems-reference.md, Smog.
namespace CabSmog
{
	// The whole Sump, below this height in metres.
	CABCONTENT_API double TopM();
	inline bool In(const FVector& Place) { return Place.Z < TopM(); }

	struct FNumbers
	{
		double Loses = 0; // As much of the speed and the acceleration, once it is clogged
		double InS = 1, OutS = 1;
		double FromMs = 0, FullMs = 1;       // How fast to leave a trail, and the thickest one
		double NoticedM = 0, NoticedFullM = 0; // and from how far that is noticed
		double LastsS = 0;
	};
	CABCONTENT_API const FNumbers& Numbers();
	// How clogged it is, from 0 to 1, a moment later.
	CABCONTENT_API double Clog(double Before, bool bIn, double Seconds);
	// How much of a trail this speed tears open, from 0 to 1. Below 0 for none.
	CABCONTENT_API double Trail(double SpeedMs);
}
