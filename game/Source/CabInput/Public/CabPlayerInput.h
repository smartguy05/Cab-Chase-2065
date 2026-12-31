#pragma once

#include "CabLayout.h"

// What one action is doing now.
struct FCabActionState
{
	bool bActive = false;
	// Left and right are X, and up and down are Y. Right and up are positive. Actions without a direction use X, from 0 to 1.
	// Mouse movement is passed on as it comes, for one Tick. While the mouse flies the cab, it is not here but in MouseMoved.
	FVector2D Value = FVector2D::ZeroVector;
	// The same before steering is shaped, for rules about how far the stick is pushed, such as leaving a lane.
	FVector2D Push = FVector2D::ZeroVector;
};

struct FCabInputEvent
{
	FName Action;
	bool bStarted = true; // False when it ends
	FVector2D Value = FVector2D::ZeroVector;
};

// Turns one player's buttons into actions. Each player has one, with their own layouts. Needs no world.
class CABINPUT_API FCabPlayerInput
{
public:
	// Controls must outlive this.
	FCabPlayerInput(const FCabControls& InControls, const FCabPlayerControls& InChoices) : Controls(&InControls), Choices(InChoices) {}

	// Takes effect at once. Everything held is let go first.
	void SetChoices(const FCabPlayerControls& InChoices);

	// What a key, trigger or axis reads now: 0 or 1 for a key, -1 to 1 for a stick, the movement for a mouse.
	void Raw(FKey Key, float Value);
	void Tick(float Seconds);

	FCabActionState Get(FName Action) const;
	// Whether the mouse points the way now: this player chose it, and used the keyboard or mouse last.
	bool MouseFlies() const { return Choices.Keyboard.bMouseFlies && Last == ECabDevice::Keyboard; }
	// Whether this player flies by pointing: with that mouse, or with the right stick.
	bool Points() const { return MouseFlies() || Last == ECabDevice::Gamepad; }
	bool StickIsUpsideDown() const { return Choices.Gamepad.bInvertClimb; }
	// How far the mouse moved in this Tick, in pixels at this player's speed. Right and up are positive, or down if inverted.
	FVector2D MouseMoved() const { return Moved; }
	// Since the last call, in order.
	TArray<FCabInputEvent> TakeEvents();

	// For a lost controller or window, or a menu opening. A menu may keep what was toggled on, such as going dark,
	// or opening it would give away a cab that is hiding.
	void ReleaseAll(bool bKeepToggles = false);

	// For the pictures on the screen. A stick that only drifts does not count.
	ECabDevice LastDevice() const { return Last; }

	// From -1 to 1. Gentle near the middle, and the last third does most of the turning.
	static float ShapeSteering(float Push, float Power);

private:
	const FCabControls* Controls;
	FCabPlayerControls Choices;
	ECabDevice Last = ECabDevice::Gamepad;

	// One button of one device, for one action
	struct FHeld
	{
		bool bDown = false;
		bool bUsed = false;      // This press has done what it does
		bool bWaiting = false;   // After a tap, for a second one
		bool bToggledOn = false;
		float Seconds = 0.f;     // Since it went down, or since the tap while waiting
		bool bPending = false;   // A tap of the D-pad that may turn out to be a slip
		double TapFrom = 0, TapTo = 0;
	};
	TMap<FKey, float> Reads;
	struct FPadPress { bool bDown = false; double From = -1000, To = -1000; };
	FPadPress Pad[4]; // The last press of each way of the D-pad
	double Clock = 0;
	TMap<FCabSlot, FHeld> Holds[2]; // By device
	TMap<FCabSlot, FVector2D> On;   // Started and not yet ended, and which way
	TMap<FName, FCabActionState> States;
	TArray<FCabInputEvent> Events;
	double Eased = 0.; // Steering with keys
	FVector2D Moved = FVector2D::ZeroVector;

	float Amount(ECabDevice Device, const FCabButton& Button) const;
	bool Press(FHeld& Held, bool bDown, bool bWasDown, bool bTap, bool bShares, bool bToggle, float Seconds);
	bool Settle(FHeld& Held, bool bTapped, int32 Way);
	void SetOn(const FCabSlot& Slot, bool bOn, const FVector2D& Way);
};

// The player's own buttons, in words.
namespace CabPrompt
{
	// "Press A", "Push Left stick left or right". Matches controls.csv word for word until something is changed.
	CABINPUT_API FString Action(const FCabControls& Controls, const FCabPlayerControls& Choices, ECabDevice Device, FName Action, bool bPictures = false);

	// With bPictures, each button is marked for SCabWords to draw.
	// Fills in {boost} and the other actions once. Leaves other brackets for whoever knows them.
	CABINPUT_API FString Fill(const FString& Text, const FCabControls& Controls, const FCabPlayerControls& Choices, ECabDevice Device, bool bPictures = false);
}
