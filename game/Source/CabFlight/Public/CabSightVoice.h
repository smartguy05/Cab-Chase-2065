#pragma once

#include "CoreMinimal.h"

// A landmark that is heard from close by. scale and wheel, big things that creak as they move; slant, a tower that leans and groans; neon, a tube that buzzes
// and sometimes fails; ticker, letters that click round a block; soap, a few notes of an advert, over and over. Our own, made here.
class CABFLIGHT_API FCabSightVoice
{
public:
	void Make(TArrayView<int16> Out, FName Kind);

private:
	void Creak(TArrayView<int16> Out, FName Kind);
	// Something that rings when it is hit
	struct FRing { double A = 0, B = 0; double Next(double Hit, double Hz, double RingS); };
	FRing Rings[3];
	double Clock = 0, Phase = 0, Buzz = 0, Buzz2 = 0, Lit = 1, FailS = 3, Low = 0, NotePhase[2] = {};
	FRandomStream Dice{ 31 };
};
