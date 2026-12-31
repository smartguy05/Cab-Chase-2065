#pragma once

#include "CabRouteNetwork.h"

class FCabContent;
struct FCabItem;

// A lock: a ship stops in it, goes straight up or down, and flies on.
struct FCabLock
{
	FVector Place = FVector::ZeroVector; // At the height where ships come in
	FVector Way = FVector::ForwardVector;
	double AlongM = 0;
	double FromZ = 0;
	double ToZ = 0;
	double WaitS = 0; // Before it rises, and again after
	double RiseS = 0; // 0 at a station, where nothing rises
};

// A closed loop for giants. Where a ship is depends only on the time. docs/gameplay/traffic-police-and-gps.md, Giants.
// content/map/freight.py does the same for the checks.
class CABTRAFFIC_API FCabFreightWay
{
public:
	static bool Read(const FCabContent& Content, const FCabItem& Item, FCabFreightWay& Out, FString& OutProblem);

	double PeriodS() const { return Period; }
	double Speed() const { return SpeedMs; }
	double LengthM() const { return Flat.LengthM(); }
	const TArray<FCabLock>& Locks() const { return LockList; }
	// Where a ship is, which way it points and how it moves. Lock is the one it is in, or none.
	FVector At(double TimeS, FVector& OutFacing, FVector& OutVelocity, int32& OutLock) const;
	// The same in two steps: how far along it is at that time, and what is there
	double AlongAt(double TimeS, double& OutHeight, double& OutSpeedMs, double& OutRiseMs, int32& OutLock) const;
	FVector Where(double AlongM, FVector& OutFacing) const;
	double FloorZ() const { return Z; }

private:
	FCabPath Flat; // At height 0
	TArray<FCabLock> LockList;
	double Z = 0;
	double SpeedMs = 0;
	double BendM = 0;
	double SlowMs2 = 0;
	double Period = 0;

	FVector On(double AlongM) const;
};
