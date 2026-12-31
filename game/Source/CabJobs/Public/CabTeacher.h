#pragma once

#include "CoreMinimal.h"

class FCabContent;

// When a player is told how to do something: one prompt at a time, not while anybody speaks, and never what they have done already.
// The numbers are rules in content/prompts.json. docs/gameplay/screens.md, Prompts.
class CABJOBS_API FCabTeacher
{
public:
	bool Read(const FCabContent& Content);
	// Due are those that would help now, the most urgent first. bHeldBack is while somebody speaks or something else is shown there.
	// Learned is what this player needs no more, and grows here when a prompt was shown often enough.
	void Step(double Seconds, const TArray<FString>& Due, bool bHeldBack, TArray<FString>& Learned);
	const FString& Showing() const { return Now; }

private:
	struct FTold { int32 Times = 0; double AgainInS = 0; };
	double WaitAfterLineS = 0, ShownS = 0, GapS = 0, AgainAfterS = 0;
	int32 MostTimes = 0;
	TMap<FString, FTold> Told;
	FString Now;
	double NowS = 0, QuietS = 0, GapLeftS = 0;

	void Hide(bool bCounts, TArray<FString>& Learned);
};
