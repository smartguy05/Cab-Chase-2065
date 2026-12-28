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
	double StickSideDegS = 0; // How fast the right stick moves where you point
	double StickUpDegS = 0;
	double StickPower = 1;    // Above 1 is gentler near the middle
	double StickTakesOver = 0; // How far the left stick must be pushed to fly the cab instead

	// A stick held like this for so long moves the pointer as far as a mouse that moves this many pixels. Up is positive.
	FVector2D Pixels(FVector2D Stick, double Seconds) const;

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

	// Points straight ahead and level.
	void Reset(const FCabFlightState& Cab);

	// The mouse moved this many pixels, right and up positive. Gives how far the view turned, in degrees, left and up positive.
	FVector2D Move(FVector2D Pixels, bool bLookAround, const FCabFlightState& Cab, const FCabPointNumbers& Point);

	// Fills in the steering and climbing for one step. A key that is held flies the cab instead, and the pointer moves with it.
	void Fly(FCabFlightInput& Input, bool bSteerKey, bool bClimbKey, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabPointNumbers& Point);
};
