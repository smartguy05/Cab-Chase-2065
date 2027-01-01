#pragma once

#include "CabFlightModel.h"
#include "CabPointing.h"
#include "CabRouteNetwork.h"

struct FCabLaneAssistNumbers
{
	double JoinWithinM = 0;
	double JoinWithinDeg = 0;
	double ReturnDeg = 0;   // How steeply it goes back to the middle of the lane
	double ReturnS = 0;     // About how long that takes
	double JoinBackDeg = 0; // A way that turns the cab one way and then back by more than this is not joined
	double EaseInS = 0;
	double LeaveStick = 0;
	double LeaveHoldS = 0;
	double ChangeStick = 0;    // A push of this much towards the lane beside changes to it,
	double ChangeMouseDeg = 0; // or pointing so far that way
	double ChangeHoldS = 0;    // Going on with it for longer than this after that is leaving
	double RejoinAfterS = 0;
	double MouseLeaveDeg = 0;  // Pointing further than this from the cab's nose is leaving
	double MouseReturnS = 0;   // How soon a smaller move of the mouse is forgotten
	double MouseShiftM = 0;    // The most that such a move shifts the cab inside its lane
	double TurnAheadS = 0;     // This long before a bend, a push to its side takes it and is not leaving
	double ColumnEnterMs = 0;  // As fast as this into a column
	double ColumnWithinM = 0;  // This close to its middle, the cab only rises or sinks
	double ColumnCatchMs = 0;  // Whoever is in or beside one, no faster than this, is carried
	double ColumnCatchM = 0;   // As far as this from its middle
	double ColumnMs2 = 0;      // How quickly it gets to its speed there and slows again
	double BankMost = 0;       // How far it banks into a bend, as a share of the cab's side

	static CABROUTES_API bool Read(const FCabContent& Content, FCabLaneAssistNumbers& Out, FString& OutProblem);
};

enum class ECabAssist : uint8 { Off, Light, Full };

// A vehicle's way from the line before, over this one, to the next, with the ramps between them and on its own side.
struct CABROUTES_API FCabLaneTrip
{
	FCabLaneWay Last, Now, Next;

	// Metres are counted along the lines themselves, as if there were no ramp. Further than this line is on the next.
	FVector At(const FCabRouteNetwork& Network, double AlongM, FVector& OutWay) const;
	double AlongOf(const FCabRouteNetwork& Network, const FVector& Place) const;
};

// Holds one cab in its lane while its player lets go of the stick. docs/gameplay/flight-feel.md, Lane assist.
// It only steers and climbs, by pushing the same stick as the player.
class CABROUTES_API FCabLaneAssist
{
public:
	explicit FCabLaneAssist(const FCabLaneAssistNumbers& InNumbers) : Numbers(InNumbers) {}

	ECabAssist Setting = ECabAssist::Full;
	// The most that the cab may do behind whoever is ahead of a place on this way, in metres a second. Only asked for near a column
	// It looks UntilM ahead, for a cab that goes at Ms.
	TFunction<double(const FVector& Place, const FVector& Way, double UntilM, double Ms)> MostBehind;
	// The same for one other vehicle, To away. Whoever only crosses, or is turning out of the way, holds nobody up.
	static double Behind(const FVector& To, const FVector& Velocity, const FVector& Way, double UntilM, double Ms);

	// Changes Input for one step. Route is the way of the GPS, or null.
	void Step(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabFlightInput& Input);
	// The same for a player who points with the mouse. Input is what the pointer asks for. Gives whether the cab is held, and
	// then the caller keeps the pointer as far from the nose as it is now while the cab turns.
	bool StepPointed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, FCabPointer& Pointer, bool bMouseStill, FCabFlightInput& Input);
	void LetGo();

	// How fast this cab should be now: the limit of the lane that it is in, or less for a curve ahead. Also while the player
	// steers or boosts. False away from the lanes. OutSignMs is the limit itself, or what the curve takes.
	bool SafeSpeed(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabRoute* Route, double& OutNowMs, double& OutSignMs, bool& bOutCurve) const;

	bool IsHolding() const { return Line != INDEX_NONE; }
	int32 HeldLine() const { return Line; }
	int32 HeldRow() const { return Row; }
	// How far to the right of Trip() the lane that it holds is there. Only while it holds
	double HeldAside(const FCabRouteNetwork& Network, double AlongM) const;
	FCabLaneTrip Trip() const { return { Last, { Line, bForwards }, Next }; } // Only while it holds

private:
	FCabLaneAssistNumbers Numbers;
	int32 Line = INDEX_NONE;
	bool bForwards = true;
	int32 Row = 0;          // Which of the lanes beside each other, from the inner one
	double ChangedSide = 0; // The side of the push that changed lanes, until it is let go: -1 for left, 1 for right
	double ChangedS = 0;    // and how long ago that was
	FCabLaneWay Last, Next; // Before and after this line, for the ramps between them
	double HeldS = 0;
	double PushedS = 0;
	double WaitS = 0;
	FVector WasAt = FVector::ZeroVector; // In the last step
	FCabLaneWay Chosen;     // The exit that the player pushed towards. It goes before the one of the GPS
	double AnsweredSide = 0; // The side of that push, until it is let go: -1 for left, 1 for right
	bool bRides = false;    // Straight up or down in a column
	bool bTurnsIn = false;  // Was still steering when a column took it, which is not leaving until the stick is let go
	bool bLooks = false;    // The player looks around on the way, and the cab does not turn with them. Until it nears the end
	double RideLeftM = 0;   // To the end of the column
	FVector2D Shift = FVector2D::ZeroVector; // Inside the lane, for the mouse. Right and up, from -1 to 1

	// The way of the GPS, or else straight on. Or with a Side, the exit that is most to that side, if there is one.
	FCabLaneWay NextLine(const FCabRouteNetwork& Network, const FCabRoute* Route, double Side = 0) const;
	// Whether a push to that side means a turn. If so, it takes that exit.
	bool Answers(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side);
	// Changes to the lane on that side, if there is one. True also while that same push goes on for a moment.
	bool Changes(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side);
	// The exit on that side, while it can still be reached. Not set if there is none.
	FCabLaneWay ExitAhead(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route, double Side) const;
	void Join(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabRoute* Route);
	// The fastest that this cab gets round a bend which turns it so much for each metre, with this share of its turning.
	double Dares(const FCabFlightNumbers& Flight, double DegPerM, double Share) const;
	// The column whose shaft the cab is in, if it is slow enough to be carried. INDEX_NONE if there is none.
	int32 ColumnHere(const FCabRouteNetwork& Network, const FCabFlightState& Cab) const;
	// In a column between two levels it carries the cab in, straight up or down and out again by itself, behind whoever is ahead. The brake stops it.
	// False where the cab flies on as in any lane. Before the column it slows down.
	bool Ride(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, double Along, FCabFlightInput& Input);
	// Banks into the bend, and slows down for one that is too tight for this speed.
	void Bend(const FCabRouteNetwork& Network, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, double Along, FCabFlightInput& Input) const;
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
