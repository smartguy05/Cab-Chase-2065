#pragma once

#include "CabControls.h"

// One player's choices for one device.
struct CABINPUT_API FCabLayout
{
	TMap<FCabSlot, FCabButton> Buttons; // Every slot always has one
	TSet<FName> Toggled;                // Holds changed to "tap instead of hold"
	bool bInvertClimb = false;
	float DeadZone = 0.f; // Used on the gamepad only
	bool bMouseFlies = true; // Used on the keyboard only, and so is the speed. If false, the mouse looks around
	float MouseSpeed = 1.f;

	bool operator==(const FCabLayout& Other) const;

	static FCabLayout Default(const FCabControls& Controls, ECabDevice Device);

	// Every slot has a button that suits it, on this device, and no two clash.
	bool IsSound(const FCabControls& Controls, ECabDevice Device) const;
};

struct FCabPlayerControls
{
	FCabLayout Gamepad;
	FCabLayout Keyboard;

	FCabLayout& For(ECabDevice Device) { return Device == ECabDevice::Gamepad ? Gamepad : Keyboard; }
	const FCabLayout& For(ECabDevice Device) const { return Device == ECabDevice::Gamepad ? Gamepad : Keyboard; }
};

struct FCabRemapCheck
{
	// Free: nothing else uses it. Clash: Clashes do. Refused: it cannot be used for this at all.
	enum EAnswer : uint8 { Free, Clash, Refused } Answer = Refused;
	TArray<FCabSlot> Clashes;
	bool bCanSwap = false;
};

// Rules for changing a button:
// - Refused: a button of the other device, Esc on the keyboard for anything but pause, mouse movement for anything but look,
//   and things that are not buttons.
// - A swap exchanges everything on the two buttons. So a tap and a hold that share a button move together, and no new clash appears.
// - A swap that would give somebody a refused button is not possible.
namespace CabRemap
{
	// Whether an action could use a button at all, whoever has it now.
	CABINPUT_API bool Suits(ECabDevice Device, const FCabSlot& Slot, const FCabButton& Button);

	CABINPUT_API FCabRemapCheck Check(const FCabControls& Controls, ECabDevice Device, const FCabLayout& Layout, const FCabSlot& Slot, const FCabButton& Button);

	// Changes nothing, and gives false, if refused, or if it clashes and bSwap is false or not possible.
	CABINPUT_API bool Apply(const FCabControls& Controls, ECabDevice Device, FCabLayout& Layout, const FCabSlot& Slot, const FCabButton& Button, bool bSwap);
}

// The choices of every player on this computer. Kept in one file, apart from the game saves:
//
// { "version": 1, "players": { "0": {
//     "gamepad": { "buttons": { "boost": "Gamepad_FaceButton_Bottom", "steer.left": "Gamepad_LeftX-" },
//                  "toggled": ["go_dark"], "invert_climb": false, "dead_zone": 0.08 },
//     "keyboard": { "buttons": { "boost": "LeftShift" }, "toggled": [], "invert_climb": false,
//                  "mouse_flies": true, "mouse_speed": 1 } } } }
//
// Beside "players", "options" holds what they set: "all" for the whole computer, and "0", "1" for each of them. Only what somebody
// chose is in it, so a better start in a new version reaches everybody else.
//
// An update, or a pack that comes or goes, may change the controls. So this is not damage:
// - An action the file lacks gets its default, and one the game lacks is left out.
// - Two actions that may no longer share a button: one keeps it, and the other gets its default, or a free button.
//   If there are too few buttons, that device of that player gets the default buttons.
// - A toggle for something that is not held is left out, a dead zone above the most comes down to it, and a mouse speed comes
//   to the nearest that can be chosen.
// Anything else that is wrong is damage: every player gets the defaults, and the player is told.
class CABINPUT_API FCabControlSettings
{
public:
	// Controls must outlive this.
	explicit FCabControlSettings(const FCabControls& InControls) : Controls(&InControls) {}

	// Starts with the defaults the first time a player is asked for.
	FCabPlayerControls& Player(int32 Index);
	void Reset(int32 PlayerIndex, ECabDevice Device);

	// What was set, by its id in settings of tuning.json. Everybody's own, or Shared
	static constexpr int32 Shared = -1;
	TMap<int32, TMap<FName, double>> Options;

	FString ToText() const;
	// False if damaged. OutMessage is then ready to show, from problem.controls in text.csv.
	bool FromText(const FString& Text, FString& OutMessage);

	// Writes a new file beside the old one, then replaces it, so that a failure leaves the old one whole.
	// OutMessage is from problem.controls_save.
	bool Save(const FString& Path, FString& OutMessage) const;
	// No file yet is not damage.
	bool Load(const FString& Path, FString& OutMessage);
	static FString DefaultPath();

private:
	const FCabControls* Controls;
	TMap<int32, FCabPlayerControls> Players;
};
