#pragma once

#include "CoreMinimal.h"

class FCabContent;

// What a player feels in their controller. docs/gameplay/flight-feel.md, Controller. It only mixes; the cab hands it to the player.
class CABFLIGHT_API FCabRumble
{
public:
	// False if Content has no rumble. Then nothing is felt.
	bool Read(const FCabContent& Content);

	// One of the names in rumble of tuning.json. Share is how much of it, and Side goes from -1 for the left to 1 for the right.
	void Tap(FName What, double Share = 1, double Side = 0);
	// The same in every frame in which it goes on.
	void Hold(FName What, double Share = 1);
	void Stop() { Taps.Reset(); Held = FVector2D::ZeroVector; }

	// The heavy motor on the left and the light one on the right, from 0 to 1.
	FVector2D Step(double Seconds);

private:
	struct FTap
	{
		FVector2D Much;
		double LeftS, WholeS;
	};
	TMap<FName, FVector> Kinds; // Heavy, light, and how many seconds
	TArray<FTap> Taps;
	FVector2D Held = FVector2D::ZeroVector;
};
