#pragma once

#include "CabFlightModel.h"

// Numbers for flying by pointing, from flight.mouse and flight.stick in tuning.json.
struct CABFLIGHT_API FCabPointNumbers
{
	double DegPerPixel = 0; // At the usual mouse speed
	double SideDeg = 0;     // How far from the cab's nose you can point
	double UpDeg = 0;       // How far up
	double DownDeg = 0;     // How far down. Further than up, to dive steeply
	double SettleS = 0;     // Shorter turns the cab harder over the last few degrees
	double LookSideDeg = 0; // How far you can look around without turning
	double LookUpDeg = 0;
	double StickLeadDeg = 0;  // How far ahead of the cab's nose the right stick can turn the view
	double StickUpDegS = 0;   // How fast it moves up and down
	double StickUpDeg = 0;    // and how far
	double StickDownDeg = 0;
	double StickEaseS = 0;    // It starts and stops over this long
	double StickStraight = 0; // A push this much smaller than the other way is a crooked thumb
	double StickLevelDeg = 0; // Left this close to level, it levels itself
	double StickLookDegS = 0; // How fast it turns the view in a lift, where the cab does not follow
	double StickLooksFrom = 1; // How far the stick must be pushed to choose where to look, while it is held in
	double StickPower = 1;    // Above 1 is gentler near the middle
	double StickTakesOver = 0; // How far the left stick must be pushed to fly the cab instead

	static bool Read(const FCabContent& Content, FCabPointNumbers& Out, FString& OutProblem);
};

// Flying with the mouse or the right stick: the player points, and the cab follows. Turns where one player points into the same stick that a
// gamepad would push, so the cab is never faster with a mouse. Needs no world.
// docs/gameplay/gameplay-systems.md, Flying with the mouse.
struct CABFLIGHT_API FCabPointer
{
	double Heading = 0; // Where the player points. Degrees from east towards north
	double Pitch = 0;   // Up is positive
	FVector2D Around = FVector2D::ZeroVector; // Looking around without turning, in degrees. Left and up are positive
	bool bClimbsByKey = false;
	bool bSteersByKey = false;
	bool bLooks = false; // In a lift: only the view turns, all the way round, and the cab goes its own way
	FVector2D Push = FVector2D::ZeroVector; // Of the right stick, eased

	// Points straight ahead and level.
	void Reset(const FCabFlightState& Cab);

	// The mouse moved this many pixels, right and up positive. Gives how far the view turned, in degrees, left and up positive.
	FVector2D Move(FVector2D Pixels, bool bLookAround, const FCabFlightState& Cab, const FCabPointNumbers& Point);

	// The right stick is held like this, right and up positive. A mouse stops with the hand but a stick goes on pushing, so it
	// turns the view no faster than the cab can follow. Gives how far the view turned, like Move.
	FVector2D Stick(FVector2D Held, double Seconds, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabPointNumbers& Point);

	// Fills in the steering and climbing for one step. A key that is held flies the cab instead, and the pointer moves with it.
	void Fly(FCabFlightInput& Input, bool bSteerKey, bool bClimbKey, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabPointNumbers& Point);
};
