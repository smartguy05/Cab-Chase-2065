#pragma once

#include "CabBuild.h"
#include "CoreMinimal.h"

class FCabContent;

// How one cab flies, worked out from its stats in cabs.csv and the flight block of tuning.json.
// docs/gameplay/flight-feel.md. Metres, seconds and degrees, never km/h.
struct CABFLIGHT_API FCabFlightNumbers
{
	FString Cab;
	double StepS = 0;            // One step of flight
	double TopMs = 0;
	double BoostTopMs = 0;
	double PushMs2 = 0;          // At a standstill. Less near top speed, so 0 to 100 takes the time in the doc
	double BoostPushMs2 = 0;     // From top speed to boosted top speed
	double BrakeMs2 = 0;
	double CoastMs2 = 0; // Neither accelerating nor braking
	double GlideMs2 = 0; // The same while dark
	double BoostFadeMs2 = 0;     // Back to top speed after a boost
	double ReverseMs = 0;
	double ReverseAfterS = 0;
	double TurnDegS = 0;
	double TurnShareAtTop = 0;
	double TurnFullBelowMs = 0;
	double ClimbMs = 0;
	double BoostClimbMs = 0;
	double DiveMs = 0;
	double ClimbEaseS = 0;
	double DropMs = 0;
	double DropReachS = 0;
	double DropCatchM = 0;
	double FollowDelayS = 0;     // Already shorter or longer for this cab's Handling
	double DriftTurn = 0;
	double DriftSpeedCost = 0;
	double DriftPush = 0;
	double BoostSeconds = 0;
	double BoostMinSeconds = 0;
	double BoostRefillSeconds = 0;
	double DarkSinkMs = 0;
	double PerchBelowMs = 0;
	double PerchWithinM = 0;
	double LevelS = 0;
	double WallGlideDeg = 0;
	double SteadyAfterHitS = 0;
	double Bounce = 0;           // Of the speed into the surface, once the cab has crumpled
	double BounceMostMs = 0;
	double CrushS = 0;           // How long the cab presses into what it hit
	double CrushDeep = 0;        // Shown only: how much shorter it gets, in the hardest hit
	double CrushFullKmh = 0;
	double SpringBackS = 0;
	double ScrapeLossPerS = 0;
	double CrashFromKmh = 0;     // Slower hits do no damage, so they do not count as crashes
	double TuckLookAheadS = 0;
	double TuckRollS = 0;
	double ChuteLeads = 0;
	double TiltDegS = 0;     // How fast the player's own tilt goes
	double LaneTurn = 1;     // The same while lane assist holds it, by its upgrade
	bool bLaneBoost = false; // Lane assist does not let go for a boost
	double DeadPullMs2 = 0;  // In a dead zone, with what a stabiliser leaves of it
	double DeadLift = 0;     // and how much of it climbing holds up
	double DeadShare = 0;    // How much of a dead zone this cab feels, 1 without a stabiliser
	double TiltTurn = 1;     // How much quicker it turns towards the side it is banked to
	FVector SizeM = FVector::ZeroVector; // Length, width and height, in the order of Unreal's X, Y and Z

	// Lift for each layer, from the top down, with the lowest floor of each.
	TArray<TPair<double, double>> LiftFromFloor;

	// False, with the reason, if the cab or one of its numbers is missing.
	static bool Read(const FCabContent& Content, FStringView CabId, FCabFlightNumbers& Out, FString& OutProblem);
	// With its upgrades and accessories.
	static bool Read(const FCabContent& Content, const FCabBuilt& Built, FCabFlightNumbers& Out, FString& OutProblem);

	// 0 to 1 for a height in metres. Strongest at the top of the city.
	double Lift(double HeightM) const;
	// Degrees a second at a speed, before drifting.
	double TurnRate(double SpeedMs) const;
	// The same for this cab as it is now, with its drift and its bank. Right is above 0.
	double TurnRate(const struct FCabFlightState& State, double Steer) const;
	double BankTurn(const FCabFlightState& State, double Steer) const;
};

// What somebody heavy in the back changes, each as so many times what it was. docs/gameplay/flight-feel.md, Passengers and cargo.
struct FCabLoad
{
	double Climb = 1;
	double TurnRadius = 1;
	double Ram = 1; // How hard it pushes whatever it hits
	bool IsHeavy() const { return Climb < 1 || TurnRadius > 1; }
};

// What the player asks for in one step. Right and up are positive.
struct FCabFlightInput
{
	double Steer = 0;      // -1 to 1
	double Climb = 0;      // -1 to 1
	double Accelerate = 0; // 0 to 1
	double Brake = 0;      // 0 to 1
	bool bBoost = false;   // Held
	bool bHardDrop = false;
	double Tilt = 0;       // Below 0 rolls onto the left side, above 0 onto the right, for as long as it is held
	bool bDrift = false;
	bool bDark = false;
	bool bHonk = false;
	bool bLift = false;       // Going up or down with a trigger or key, not by pointing there. The nose tilts less
	bool bStraightUp = false; // Climbing with a key. Without accelerating, the cab stops going forward and only rises
	bool bRolls = false; // Something else will stop it at the right place, so letting go hardly slows it
	double MostForwardMs = 0; // Slows to this for a steep dive. 0 for no limit
	double LiftMs = 0;     // A lift carries the cab this fast, up above 0. Climb then counts for nothing. 0 outside a lift
	double LiftMs2 = 0;    // and changes its speed by this in a second
	double LaneTurn = 1;   // While lane assist holds the cab, it turns this many times as quickly
	double MostTurnMs = 0; // Slows to this for a tight bend, while lane assist steers. 0 for no limit
	double Bank = 0;       // How far lane assist banks the cab into a bend, from -1 on its left side to 1. The player's own tilt goes first
	FVector Draw = FVector::ZeroVector; // Drawn gently this way as well, in metres a second, to where it should stop
	bool bSmog = false;          // It clogs the cab
	bool bDead = false;          // In a dead zone, where lift hardly works
	double Grid = 1;             // How much of the lift grid there is. Less at the edge of the city, and none outside
	double PullDegS = 0;         // A badly hurt cab turns this much by itself. Right is positive
	double BoostRefillTimes = 1; // and its boost takes this many times as long to come back. In a lane it is quicker, so this can be below 1
};

// Something that happened in one step, for the camera, sounds and the crash count.
struct FCabFlightHit
{
	bool bCrash = false;     // Hard enough to count. Glancing hits only scrape
	double IntoKmh = 0;      // Only the part of the speed going into the surface
	FVector Normal = FVector::UpVector;
};

// Where a cab is and what it is doing. Data measurements: x east, y north, z up, in metres. Headings are degrees
// from east towards north, so turning right makes them smaller.
struct FCabFlightState
{
	FVector Place = FVector::ZeroVector;
	double Nose = 0;      // Where the cab points
	double Travel = 0;    // Where it is going. It follows the nose a moment later
	double Speed = 0;     // Along Travel. Below 0 in reverse
	double Rise = 0;      // Up is positive
	FVector Drawn = FVector::ZeroVector; // Beside its own speed, in metres a second
	double BoostLeftS = 0;
	bool bBoosting = false;
	bool bBoostHeld = false; // In the step before
	bool bDropping = false;
	bool bCatching = false;
	bool bFalling = false;  // In a dead zone
	bool bOffGrid = false;  // At the edge of the city, where the lift fades
	double Clogged = 0;     // By smog, from 0 to 1
	double DriftCapMs = -1; // Below 0 when not drifting
	double DriftEntryMs = 0;
	double StandstillS = 0; // Holding the brake at a standstill
	double ThrownS = 0;     // Left of being thrown up or down, whatever the player asks for
	double SteadyS = 0;     // Left of the steadying after a heavy hit
	double CrushS = 0;      // Left of pressing into what it hit
	FVector CrushOut = FVector::UpVector; // Out of that surface
	FVector CrushMoving = FVector::ZeroVector;
	double ReboundMs = 0;   // What it comes off with afterwards
	double CrushMost = 0;
	double Crush = 0;       // Shown only. How much of its length has gone
	double Roll = 0;        // Shown only. Right side down is positive
	double Pitch = 0;       // Shown only. Nose up is positive
	double Tuck = 0;        // 0 flat, 1 on its side
	double TuckSide = 1;    // -1 for the left side down, 1 for the right
	bool bPerched = false;

	CABFLIGHT_API FVector Velocity() const;
	double Kmh() const { return Speed * 3.6; }
};

// One cab's flight. It knows nothing of the world: whoever owns it moves the cab, and tells it what it hit.
// Every step is the same length, so the cab handles the same at any frame rate.
class CABFLIGHT_API FCabFlightModel
{
public:
	explicit FCabFlightModel(const FCabFlightNumbers& InNumbers);

	const FCabFlightNumbers& Numbers() const { return Tuned; }
	// Keeps the place and the speed, as when a cab is swapped in the debug menu.
	void SetNumbers(const FCabFlightNumbers& InNumbers);
	// Without what it carries, to change something in them and give them back.
	const FCabFlightNumbers& Bare() const { return Empty; }
	// Until something else is carried. Numbers() has it in them, so that lane assist reckons with it.
	void Carry(const FCabLoad& InLoad);
	const FCabLoad& Load() const { return Carried; }

	FCabFlightState State;

	// One step. Returns how far the cab wants to move, in metres. Call Moved, then Hit for whatever stopped it.
	FVector Step(const FCabFlightInput& Input);
	void Moved(const FVector& NewPlace) { State.Place = NewPlace; }
	// Normal points out of the surface, in data measurements. Moving is the speed of the surface itself.
	FCabFlightHit Hit(const FVector& Normal, const FVector& Moving = FVector::ZeroVector, double Share = 0); // Share is how much of its speed the cab keeps, because what it hit gives way
	// A near miss gives some boost back.
	void AddBoost(double Seconds) { State.BoostLeftS = FMath::Min(Tuned.BoostSeconds, State.BoostLeftS + Seconds); }
	// Settles the cab onto a ledge below it while it is dark. Distance is down to the ledge, in metres.
	void LedgeBelow(double DistanceM);
	// Throws it up, or down below 0, at this speed for so long.
	void Throw(double UpMs, double ForS) { State.Rise = UpMs; State.ThrownS = ForS; }
	// Rolls the cab onto its side while true, to fit a slot.
	void WantTuck(bool bTuck);
	// Holds its nose straight down while true, to fit a hole that is too short for it.
	void WantNose(bool bDown) { bWantsNose = bDown; }

	// For the flight tests: steps until it has flown for Seconds.
	void Run(const FCabFlightInput& Input, double Seconds);

	// How many steps to take for a frame, keeping the rest for the next. Never more than a few, so a long pause
	// does not freeze the game while it catches up.
	static int32 StepsFor(double FrameS, double StepS, double& Carry);

private:
	FCabFlightNumbers Tuned, Empty; // With and without what it carries
	FCabLoad Carried;
	bool bWasDark = false;
	bool bWantsTuck = false;
	bool bWantsNose = false;
	double CatchMs2 = 0;
	double Level = 0; // How far self-levelling has gone, 0 to 1

	void Go(const FVector& Velocity);
	void Speeds(const FCabFlightInput& Input, double Dt);
	void Turn(const FCabFlightInput& Input, double Dt, double Lift);
	void Height(const FCabFlightInput& Input, double Dt, double Lift);
	void Looks(const FCabFlightInput& Input, double Dt);
};

namespace CabFlight
{
	// The difference from A to B, from -180 to 180.
	CABFLIGHT_API double TurnBetween(double A, double B);
	// How many degrees the camera swings up or down round the cab, where a ceiling or a floor leaves it no room behind.
	// Free gives the share of its usual distance that is free that many degrees further up
	CABFLIGHT_API double SwingCamera(TFunctionRef<double(double)> Free);
	// A step that is the same however long it is, towards Target, with Seconds to get most of the way.
	// How a crumpled body is stretched, along its own axes. Into is towards what it hit, and the sides bulge a little.
	CABFLIGHT_API FVector Crumpled(const FVector& Into, double Deep);
	CABFLIGHT_API double Ease(double Now, double Target, double Dt, double Seconds);
}
