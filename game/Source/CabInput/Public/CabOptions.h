#pragma once

#include "CoreMinimal.h"

class FCabContent;

// One thing that a player can set, from settings.pages in content/tuning.json. Its value is a number: how much, or one of Values.
struct CABINPUT_API FCabOption
{
	FName Id;           // set.<id> in text.csv is its name
	bool bShared = false; // For the whole computer, like how loud it is. Otherwise each player has their own
	bool bOwnStart = false; // Start is for this machine, and not what the engine does by itself
	double Start = 0, Least = 0, Most = 0, Step = 0;
	TArray<double> Values; // To choose from, instead of Least to Most
	TArray<FString> Words; // What each is called. A plain number if there are none
	TArray<FString> About; // A few words on each, if there are any

	// The value that a player means with this one, whatever a file says.
	double Sound(double Value) const;
	// Goes one up or down. Round and round if there are Values and bRound.
	double Next(double Value, int32 By, bool bRound) const;
	FString Says(double Value) const;
	FString Tells(double Value) const;
};

struct FCabOptionPage
{
	FName Id;
	TArray<FCabOption> Options;
};

struct CABINPUT_API FCabOptionList
{
	TArray<FCabOptionPage> Pages;
	TMap<FName, TArray<double>> Quality; // For each overall quality, by the name of Unreal's own level

	const FCabOption* Find(FName Id) const;
	static bool Read(const FCabContent& Content, FCabOptionList& Out, FString& OutProblem);
};
