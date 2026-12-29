#pragma once

#include "CabFlightModel.h"
#include "CabPointing.h"
#include "CabRouteNetwork.h"

struct FCabLaneAssistNumbers
{
	double JoinWithinM = 0;
	double JoinWithinDeg = 0;
	double EaseInS = 0;
	double LeaveStick = 0;
	double LeaveHoldS = 0;
	double RejoinAfterS = 0;
	double MouseLeaveDeg = 0;  // Pointing further than this from the cab's nose is leaving
	double MouseReturnS = 0;   // How soon a smaller move of the mouse is forgotten
	double MouseShiftM = 0;    // The most that such a move shifts the cab inside its lane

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
	// The same for a player who points with the mouse. Input is what the pointer asks for. Gives whether the cab is held, and
	// then the caller keeps the pointer as far from the nose as it is now while the cab turns.
	bool StepPointed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabPointer& Pointer, bool bMouseStill, FCabFlightInput& Input);
	void LetGo();

	bool IsHolding() const { return Line != INDEX_NONE; }
	int32 HeldLine() const { return Line; }

private:
	FCabLaneAssistNumbers Numbers;
	int32 Line = INDEX_NONE;
	bool bForwards = true;
	FCabLaneWay Last, Next; // Before and after this line, for the ramps between them
	double HeldS = 0;
	double PushedS = 0;
	double WaitS = 0;
	FVector2D Shift = FVector2D::ZeroVector; // Inside the lane, for the mouse. Right and up, from -1 to 1

	FCabLaneWay NextLine(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Steer) const;
};

// A vehicle's way from the line before, over this one, to the next, with the ramps between them and on its own side.
struct CABROUTES_API FCabLaneTrip
{
	FCabLaneWay Last, Now, Next;

	// Metres are counted along the lines themselves, as if there were no ramp. Further than this line is on the next.
	FVector At(const FCabRouteNetwork& Network, double AlongM, FVector& OutWay) const;
	double AlongOf(const FCabRouteNetwork& Network, const FVector& Place) const;
};

namespace CabLane
{
	// How far to the right of the middle to fly, so that two ways fit in one lane. 0 for one way.
	CABROUTES_API double AsideM(const FCabRouteLine& Line);
	// To the right of a way, level.
	CABROUTES_API FVector Right(const FVector& Way);
	// The place of a vehicle on its own side and at the height of its way, after so many metres of it.
	CABROUTES_API FVector Spot(const FCabRouteLine& Line, bool bForwards, double AlongM, FVector* OutWay = nullptr);
	inline int64 TurnKey(const FCabLaneWay& A, const FCabLaneWay& B) { return (int64(A.Line * 2 + A.bForwards) << 32) | (B.Line * 2 + B.bForwards); }
	// Makes every corner of a route a ramp, and lifts it to the heights of its ways.
	void Round(FCabRoute& Route, const FCabRouteNetwork& Network, const FCabAirTest& Clear);
}
