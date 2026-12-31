#pragma once

#include "CabDebugRegistry.h"
#include "InputCoreTypes.h"

// The menu's own keys. They are not in controls.csv, because players never see this menu.
struct FCabDebugKeys
{
	TArray<FKey> Open; // Held together. Pressing them again closes the menu
	FKey Up, Down, Left, Right, Accept, Back;
};

namespace CabDebug
{
	CABDEBUG_API FCabDebugKeys GamepadKeys();
	CABDEBUG_API FCabDebugKeys KeyboardKeys();
	// Starts a chase at once, without the menu. The gamepad's View button is free until there is a city map to open
	CABDEBUG_API bool IsChaseKey(const FKey& Key);
	// Shows the next style of the speedometer, until the developer has chosen one
	CABDEBUG_API bool IsStyleKey(const FKey& Key);
	// Keeps a picture of the screen, to show something strange
	CABDEBUG_API FKey PictureKey();
}

enum class ECabDebugRow : uint8
{
	Player,  // Left and right choose whom the commands act on
	Command, // Accept runs it, or opens its values if it has any
	Value    // Left and right change it. Accept runs the command
};

struct FCabDebugRow
{
	ECabDebugRow Kind = ECabDebugRow::Command;
	FName Command;
	int32 Value = INDEX_NONE; // Which of the command's values
	FString Text;             // With the value, or "not built yet", beside the name
};

// One player's debug menu, without the drawing. Every player has their own, and theirs is the only
// input it takes. It opens on a list: the chosen player first, then every command. A command with
// values has a page of its own, and Back returns to the list, then closes the menu.
// Up and down go round at the ends of the list, and so do choices. Numbers stop at the ends of their range.
// Holding left or right goes faster after a while.
class CABDEBUG_API FCabDebugMenu
{
public:
	FCabDebugMenu(TSharedRef<FCabDebugRegistry> InRegistry, int32 InOwner);

	// Give it every key event of every player before the game sees it. True means the game must not
	// see it. A release goes where its press went, so nothing sticks when the menu opens or closes.
	bool HandleKey(int32 Player, const FKey& Key, EInputEvent Event);

	// What the game sees of a stick, trigger or mouse. Nothing from the owner while the menu is open.
	double FilterAxis(int32 Player, double Value) const;

	// For when releases go somewhere else: the window lost, or another screen opened. Forgets what is held.
	void LetGo();

	bool IsOpen() const { return bOpen; }
	int32 Target() const { return Chosen; } // The owner, until another is chosen
	TArray<FCabDebugRow> Rows() const;
	int32 Selected() const;
	const TOptional<FCabDebugResult>& LastResult() const { return Last; }

private:
	TSharedRef<FCabDebugRegistry> Registry;
	int32 Owner;
	int32 Chosen;
	int32 Row = 0;
	bool bOpen = false;
	TOptional<FCabDebugResult> Last;
	TSet<FKey> InMenu; // Held, and the menu took the press
	TSet<FKey> InGame; // Held, and the game took it
	FName Page;        // The command whose values are shown. None for the list
	TArray<FString> Typed;
	int32 ListRow = 0; // Where Back returns to
	int32 Repeats = 0;

	const FCabDebugCommand* PageCommand() const;
	void Do(const FKey& Key);
	void Accept();
	void Change(int32 Way);
};
