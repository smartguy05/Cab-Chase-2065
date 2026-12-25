#pragma once

#include "CabDebugSources.h"

enum class ECabDebugOutcome : uint8
{
	Done,
	NotBuilt,       // The command is planned, but its system does not exist
	UnknownCommand,
	BadPlayer,      // Nobody by that number is playing
	WrongCount,     // Too many or too few values
	BadValue,       // Not of its type, out of range or not one of the choices
	Refused         // The command ran, and could not do it
};

struct FCabDebugResult
{
	ECabDebugOutcome Outcome = ECabDebugOutcome::Done;
	TArray<FString> Lines; // What to show. Never empty
};

enum class ECabDebugType : uint8
{
	Whole,
	Number,
	Choice
};

struct FCabDebugValue
{
	int64 Whole = 0;
	double Number = 0;
	FString Choice;
};

// One value that a command asks for.
struct FCabDebugValueSpec
{
	FString Word; // ID in text.csv
	ECabDebugType Type = ECabDebugType::Number;
	// For Whole and Number. Both ends are allowed.
	double Min = 0;
	double Max = 0;
	double Start = 0; // Shown first
	double Step = 1;  // One press of left or right
	// For Choice. Asked each time, because the choices can change when data is reloaded.
	TFunction<TArray<FString>()> Choices;
};

using FCabDebugRun = TFunction<FCabDebugResult(int32 Player, const TArray<FCabDebugValue>& Values)>;

struct FCabDebugCommand
{
	FName Id;
	FString Word;              // ID in text.csv
	bool bNeedsPlayer = true;
	TArray<FCabDebugValueSpec> Values;
	FCabDebugRun Run;          // Missing means "not built yet"
};

// Every command of the debug menu. Later systems add theirs with Add, and take them away with
// Remove when they shut down.
class CABDEBUG_API FCabDebugRegistry
{
public:
	// Starts with every command in the technical plan and all those that work already.
	explicit FCabDebugRegistry(FCabDebugSources InSources);

	// False, with the reason, if the command makes no sense or its ID is taken. A command that is
	// not built yet gives way to the real one, which keeps its place in the list.
	bool Add(const FCabDebugCommand& Command, FString& Why);

	// A planned command goes back to "not built yet". Any other disappears.
	void Remove(FName Id);

	const TArray<FCabDebugCommand>& Commands() const { return All; }
	const FCabDebugCommand* Find(FName Id) const;

	// The values are as typed. Numbers use a point, whatever the computer's language. The command
	// only runs if everything about them is right.
	FCabDebugResult Run(FName Id, int32 Player, const TArray<FString>& Typed) const;

	FString Word(const FString& WordId) const;
	TArray<int32> Players() const;

private:
	FCabDebugSources Sources;
	TArray<FCabDebugCommand> All;
	TSet<FName> Planned;
};

namespace CabDebug
{
	// Every ID in text.csv that the menu itself uses, for commands, values and messages.
	CABDEBUG_API TArray<FString> WordIds();

	// Words from a pack on one line, so that they cannot pretend to be something else.
	CABDEBUG_API FString OneLine(const FString& Text);
}
