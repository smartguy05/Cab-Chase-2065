#pragma once

#include "CoreMinimal.h"
#include "CabFlightModel.h"

class FCabContent;

// Where a cab is in, or just above, a chute or a pipe. Data metres.
struct FCabTube
{
	bool bChute = false;
	bool bStops = false; // A chute that no pipe goes on from. The cab comes to rest at its end
	bool bUnderChute = true; // A pipe that a chute ends in. Others are flown into from in front
	bool bMail = false; // Letters lie in it, and whirl up behind a cab
	bool bLinen = false; // and sheets
	bool bFunnel = false; // Narrow, so whoever goes in is brought to its middle first
	double BlowsMs = 0;  // Air comes down it, and blows out at this speed whoever flies against it
	FVector Middle = FVector::ZeroVector; // The nearest place on its middle line. For a chute that is straight below or above
	FVector Way = FVector::ForwardVector; // Where it goes there, from its start to its end
	FVector Out = FVector::ForwardVector; // Level, where whoever leaves it is going
	double AlongM = 0;                    // From the start. Below 0 above a chute, and before the mouth of a pipe
	double LeftM = 0;                     // To the end
	double BendM = UE_DOUBLE_BIG_NUMBER;  // To the nearest sharp bend, ahead or behind
	double FreeM = UE_DOUBLE_BIG_NUMBER;  // To something shut in the way that will not open in time
};

struct CABFLIGHT_API FCabTubeNumbers
{
	double CatchM = 0;    // This near the middle, and this far above its opening, a chute takes a cab that goes down
	double AboveM = 0;
	double HoverM = 0;    // It waits so high until it is over the middle
	double WithinM = 0;   // and this near counts as that
	double AlignMs = 0;
	double EnterMs = 0;
	double DownMs = 0;
	double OutMs = 0;     // At the lower end of a chute, and at the end of a pipe
	double SlowMs2 = 0;
	double KeepM = 0;     // Before something shut
	double LipM = 0;        // The last metres of a chute have no walls
	double PipeLeastMs = 0; // Without brakes it goes on at least this fast
	double PipeMostMs = 0;
	double PipeBoostMs = 0; // and with a boost
	double BendMs = 0;      // Round a sharp bend
	static bool Read(const FCabContent& Content, FCabTubeNumbers& Out, FString& OutProblem);
};

// Carries a cab into and through chutes and pipes, as a lift does. Nobody can keep to the middle of them by hand.
class CABFLIGHT_API FCabTubeRide
{
public:
	// Once in every step, with what the player asks for. True while it carries the cab
	bool Step(const FCabTube& Tube, const FCabTubeNumbers& Numbers, bool bOnNose, double Dt, FCabFlightState& Cab, FCabFlightInput& Input);
	// Once in every step in which nothing carries the cab. Whoever still holds down at the end of a chute would fall on what is below it,
	// so that counts again only after they let go of it
	void Rest(FCabFlightInput& Input);
	void Leave() { bCaught = bOver = bAlong = bEnters = bInside = false; }
	// A chute has it, but it is not over the middle yet
	bool IsAligning() const { return bCaught && !bOver; }
	bool IsEntering() const { return bEnters; } // Over the middle and going in, or between the walls. Nothing may tip the cab level again
	bool IsInside() const { return bInside; }   // Between the walls of a chute. It leads the cab, which must be nose down
	bool IsAlong() const { return bAlong; }

private:
	bool bCaught = false; // By a chute
	bool bOver = false;   // and over its middle
	bool bAlong = false;  // In a pipe
	bool bEnters = false;
	bool bInside = false;
	bool bRests = false;  // At the end of a chute, until they let go of down
	double MostMs = 0;    // In a pipe, now. After a boost it goes back slowly
	int32 Goes = 1;       // To its end, or back
};
