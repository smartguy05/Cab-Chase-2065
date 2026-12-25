#pragma once

#include "CoreMinimal.h"

#if UE_BUILD_SHIPPING
#error The debug menu must not be in a Shipping build.
#endif

class APawn;

// What the debug menu needs from the rest of the game. Each is a function, so that the menu's rules
// can be tested without a world, a controller or data files. The game fills them in from CabContent
// and CabInput. A command whose function is missing says "not built yet" and does nothing.

enum class ECabDebugPackState : uint8
{
	On,
	Off,    // Switched off by the player
	Broken  // Switched off by the checks
};

struct FCabDebugPack
{
	FString Id;
	FString Version;
	ECabDebugPackState State = ECabDebugPackState::On;
	TArray<FString> Messages;
};

struct FCabDebugTuning
{
	FString Value;              // As written in the data
	FString Pack;               // The pack it came from
	TArray<FString> Overridden; // The packs that also set it, but lost
};

struct FCabDebugBinding
{
	FString Action; // The action's name, from controls.csv
	FString Gamepad;
	FString Keyboard;
};

struct FCabDebugFrames
{
	int32 Count = 0;
	double AverageMs = 0;
	double WorstMs = 0;
};

struct FCabDebugSources
{
	// The text for an ID in text.csv. Empty if there is none, and the menu then shows the ID.
	TFunction<FString(const FString& WordId)> Word;
	// Everybody playing on this computer.
	TFunction<TArray<int32>()> Players;
	// The limits of the city, in metres.
	TFunction<FBox()> City;
	// Moves the player's pawn. The place is in metres. If it cannot, it returns false. Why is then an ID in
	// text.csv, or the words themselves.
	TFunction<bool(int32 Player, const FVector& Metres, FString& Why)> MovePawn;
	TFunction<TArray<FString>()> TuningNames;
	TFunction<TOptional<FCabDebugTuning>(const FString& Name)> Tuning;
	// In the order they load, so the last one wins.
	TFunction<TArray<FCabDebugPack>()> Packs;
	// Reads all the data again. False if the old data had to be kept.
	TFunction<bool(TArray<FString>& Messages)> Reload;
	// The player's own buttons as they are now.
	TFunction<TArray<FCabDebugBinding>(int32 Player)> Layout;
	TFunction<FCabDebugFrames()> Frames;
};

namespace CabDebug
{
	// The usual MovePawn, for a pawn that may be missing. CabUnits.h turns the place into Unreal's.
	CABDEBUG_API bool TeleportPawn(APawn* Pawn, const FVector& Metres, FString& Why);
}

// The last few frame times. Give it the real time of each frame, not the game's.
class CABDEBUG_API FCabDebugFrameTimes
{
public:
	explicit FCabDebugFrameTimes(int32 InKeep = 120);
	void Add(double Seconds); // Ignores anything that is not a time
	FCabDebugFrames Get() const;

private:
	int32 Keep;
	TArray<double> Times;
};
