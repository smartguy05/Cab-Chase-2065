#pragma once

#include "CoreMinimal.h"

// A landmark that is heard from close by. scale and wheel, big things that creak as they move; slant, a tower that leans and groans; neon, a tube that buzzes
// and sometimes fails; ticker, letters that click round a block; soap, a few notes of an advert, over and over; birds,
// a dome full of them; peacock, one that thinks it is alone; terminal, airships that wait, and three notes before a call; needle, a light that pulses with the lift grid
// and stutters; glass, a chandelier in a draught; old_radio, a waltz behind a locked door. Our own, made here.
class CABFLIGHT_API FCabSightVoice
{
public:
	void Make(TArrayView<int16> Out, FName Kind);

private:
	void Creak(TArrayView<int16> Out, FName Kind);
	double Birds();
	double Peacock();
	double Terminal(double Noise);
	double Needle();
	double Glass();
	double OldRadio(double Noise);
	// Something that rings when it is hit
	struct FRing { double A = 0, B = 0; double Next(double Hit, double Hz, double RingS); };
	FRing Rings[3], Drops[7];
	struct FBird { double WaitS = 0, InS = 1, LongS = 0.1, Hz = 3000, ToHz = 3000, Phase = 0, Loud = 0; int32 Left = 0; };
	FBird Flock[6];
	double Waves[4] = {}, Soft[3] = {}, WaitS = 2, InS = 100;
	int32 Left = 0, Beat = -1;
	double Clock = 0, Phase = 0, Buzz = 0, Buzz2 = 0, Lit = 1, FailS = 3, Low = 0, NotePhase[2] = {};
	FRandomStream Dice{ 31 };
};
