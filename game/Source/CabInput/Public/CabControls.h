#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

// What can be done, and the buttons it starts with. Read from content/, given to this module as text,
// so that a pack can change it first and nothing here needs a world or a player.

// A mouse counts as part of the keyboard.
enum class ECabDevice : uint8 { Gamepad, Keyboard };

// Which part of an action a button works. Most actions have only one.
enum class ECabPart : uint8 { Whole, Left, Right, Up, Down };

// One thing that a player can press or push. Each direction of a stick or of the mouse is a button of its own.
struct CABINPUT_API FCabButton
{
	FKey Key;
	int8 Way = 0; // -1 or +1 along a stick, trigger or mouse axis. 0 for an ordinary key

	bool IsValid() const { return Key.IsValid(); }
	bool operator==(const FCabButton& Other) const { return Key == Other.Key && Way == Other.Way; }

	// Unreal reports one push in two ways, such as Gamepad_LeftStick_Left and Gamepad_LeftX at -1.
	// Both give the same button here, always the axis: { Gamepad_LeftX, -1 }. Triggers are { ..TriggerAxis, +1 }.
	// Not valid for an axis at 0, or for anything that is not a real key, button or direction.
	static FCabButton From(FKey Key, float Value = 1.f);

	// "SpaceBar", "Gamepad_LeftX-", "Gamepad_LeftTriggerAxis+". Used in the settings file, never on the screen.
	FString ToText() const;
	static bool FromText(const FString& Text, FCabButton& Out);

	ECabDevice Device() const { return Key.IsGamepadKey() ? ECabDevice::Gamepad : ECabDevice::Keyboard; }
};
inline uint32 GetTypeHash(const FCabButton& Button) { return HashCombine(GetTypeHash(Button.Key), (uint32)(uint8)Button.Way); }

// What a button can be given to: an action, or one direction of it.
struct FCabSlot
{
	FName Action;
	ECabPart Part = ECabPart::Whole;

	bool operator==(const FCabSlot& Other) const { return Action == Other.Action && Part == Other.Part; }
};
inline uint32 GetTypeHash(const FCabSlot& Slot) { return HashCombine(GetTypeHash(Slot.Action), (uint32)Slot.Part); }

// Numbers from content/tuning.json.
struct CABINPUT_API FCabInputTuning
{
	float DeadZone = 0.f;            // flight.stick_dead_zone. What a new player starts with
	float KeyboardEaseSeconds = 0.f; // flight.keyboard_ease_s

	// In a new block, "controls". First draft, not tested.
	float HoldSeconds = 0.f;      // controls.hold_s. Shorter is a tap, on a button that does both
	float DoubleTapSeconds = 0.f; // controls.double_tap_s. From letting go to pressing again
	float SlipSeconds = 0.f;      // controls.slip_s. Two ways of the D-pad this close together are one press by a thumb that slipped
	float PressAt = 0.f;          // controls.press_at. How far a stick or trigger goes to count as pressed
	float ReleaseAt = 0.f;        // controls.release_at. Lower, so that a shaking hand is not many presses
	float DeadZoneMost = 0.f;     // controls.dead_zone_most. The largest a player can choose
	float DeadZoneStep = 0.f;     // controls.dead_zone_step
	float SteerPower = 0.f;       // controls.steer_power. Shapes the steering
	float MousePush = 0.f;        // controls.mouse_push. Pixels, before the Remap screen takes it as an answer
	float MouseSpeed = 0.f;       // controls.mouse_speed. What a new player starts with. 1 is as it comes
	float MouseSpeedLeast = 0.f;  // controls.mouse_speed_least. The slowest and fastest a player can choose
	float MouseSpeedMost = 0.f;   // controls.mouse_speed_most
	float MouseSpeedStep = 0.f;   // controls.mouse_speed_step
	bool bGamepadUpsideDown = false; // controls.gamepad_upside_down. What a new player starts with

	// False if a number is missing, not a number, or cannot work. OutProblem then names it.
	static bool Read(const FString& TuningJson, FCabInputTuning& Out, FString& OutProblem);
};

struct FCabAction
{
	FName Id;
	FString Name;
	FString GamepadHow; // As written in controls.csv: Press, Hold, Tap, Push or Move. None if a gamepad does not need it
	FString KeyboardHow;
	TArray<ECabPart> Parts; // In the order Left, Right, Up, Down, or only Whole
	bool bCanToggle = false; // KeyboardHow is Hold. So not the roof light, which is a switch already
};

class CABINPUT_API FCabControls
{
public:
	// ControlsCsv is content/controls.csv. Its buttons are named as in Words, so a pack that renames one must use the new name there too.
	// Words is id to text from content/text.csv.
	// False if anything is missing, repeated or not understood. OutProblem then names the action, and Out is unchanged.
	static bool Read(const FString& ControlsCsv, const TMap<FString, FString>& Words, const FCabInputTuning& Tuning, FCabControls& Out, FString& OutProblem);

	const TArray<FCabAction>& Actions() const { return ActionList; }
	const FCabAction* Find(FName Id) const;
	const FCabInputTuning& Tuning() const { return Numbers; }

	// Every slot, in the order of the file.
	TArray<FCabSlot> Slots() const;
	// Those that need a button on this device. Looking without turning is only for the mouse.
	TArray<FCabSlot> Slots(ECabDevice Device) const;
	FCabButton DefaultButton(ECabDevice Device, const FCabSlot& Slot) const;

	// True only for a tap and a hold that share a button in controls.csv, such as headlights and go dark on a gamepad.
	bool MayShare(ECabDevice Device, const FCabSlot& A, const FCabSlot& B) const;

	// Empty if there is no such text.
	FString Word(const FString& Id) const;

	// What the player reads. "Left stick left", "Space", "D-pad up".
	FString ButtonName(const FCabButton& Button) const;
	// The row in text.csv with that name. Empty for keys whose own name will do: letters, digits and F1 to F12.
	static FString ButtonWordId(const FCabButton& Button);
	// "Boost", or with a direction, "Steer: left".
	FString SlotName(const FCabSlot& Slot) const;

private:
	TArray<FCabAction> ActionList;
	FCabInputTuning Numbers;
	TMap<FString, FString> WordList;
	TMap<FCabSlot, FCabButton> Defaults[2];
};
