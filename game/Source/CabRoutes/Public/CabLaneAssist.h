#pragma once

#include "CabFlightModel.h"
#include "CabRouteNetwork.h"

struct FCabLaneAssistNumbers
{
	double JoinWithinM = 0;
	double JoinWithinDeg = 0;
	double EaseInS = 0;
	double LeaveStick = 0;
	double LeaveHoldS = 0;
	double RejoinAfterS = 0;

	static CABROUTES_API bool Read(const FCabContent& Content, FCabLaneAssistNumbers& Out, FString& OutProblem);
};

enum class ECabAssist : uint8 { Off, Light, Full };

// Holds one cab in its lane while its player lets go of the stick. docs/gameplay/flight-feel.md, Lane assist.
// It only steers and climbs, by pushing the same stick as the player.
class CABROUTES_API FCabLaneAssist
{
public:
	explicit FCabLaneAssist(const FCabLaneAssistNumbers& InNumbers) : Numbers(InNumbers) {}

	ECabAssist Setting = ECabAssist::Full;

	// Changes Input for one step. Route is the way of the GPS, or null.
	void Step(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabFlightInput& Input);
	void LetGo();

	bool IsHolding() const { return Line != INDEX_NONE; }
	int32 HeldLine() const { return Line; }

private:
	FCabLaneAssistNumbers Numbers;
	int32 Line = INDEX_NONE;
	bool bForwards = true;
	double HeldS = 0;
	double PushedS = 0;
	double WaitS = 0;

	int32 NextLine(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Steer, bool& bOutForwards) const;
};

namespace CabLane
{
	// How far to the right of the middle to fly, so that two ways fit in one lane. 0 for one way.
	CABROUTES_API double AsideM(const FCabRouteLine& Line);
	// To the right of a way, level.
	CABROUTES_API FVector Right(const FVector& Way);
}
