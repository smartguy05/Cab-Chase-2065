#pragma once

#include "CoreMinimal.h"

class ACabPawn;
struct FCabPawnHit;

// Flies the cab along its GPS as a careful player would, for scripts: -CabScript with "auto". It sees only what a player sees, the line
// and what is before the cab, so whatever stops it would stop a player too. It writes down each crash and each place where it got stuck.
class FCabAutoDriver
{
public:
	~FCabAutoDriver();
	void Begin(ACabPawn& Cab, double MostS);
	void End();
	// Sets the cab's Script. False once the job is over, or the time is
	bool Step(double Seconds);

private:
	TWeakObjectPtr<ACabPawn> Mine;
	FString Job;
	FDelegateHandle Hits;
	double MostSeconds = 0, ClockS = 0, FlownM = 0, StillS = 0, BackS = 0, LostS = 0, WaitedS = 0, HealthLost = 0, OffS = 0, HeldS = 0;
	int32 Crashes = 0, Stuck = 0, Routes = 0;
	FVector Before = FVector::ZeroVector;
	double BlockedS = 0, OverS = 0; // Behind somebody, and on the way over them
	TMap<int32, double> Stands; // Vehicles in a lane that stand still, and since when
	TSet<int32> Jammed;
	double LeftBeforeM = 0;
	double CountS = 0, TellS = 0;
	void CountJams(const ACabPawn& Cab);
	FString Seen; // What is in the way

	void Hit(ACabPawn*, const FCabPawnHit& What);
	double RoomAhead(const ACabPawn& Cab, const FVector& Way, double FarM);
};
