#pragma once

#include "CoreMinimal.h"

class FCabContent;

// How the city comes and goes around the players. docs/production/technical-plan.md, City loading. Metres and seconds.
struct CABLOADING_API FCabLoadNumbers
{
	FVector BlockM = FVector(250, 250, 175);
	double FullM = 0, SimpleM = 0;
	double KeepM = 0;    // What is this much further away than it need be goes again
	double AheadS = 0;   // How far ahead of a cab, along the way it flies
	double LateM = 0;    // Whatever is not there this close to a cab is late
	double BudgetMs = 0; // The most of one frame

	static bool Read(const FCabContent& Content, FCabLoadNumbers& Out, FString& OutProblem);
};

struct FCabLoadSource
{
	FVector Place = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
};

// Decides which parts of the city should be there, in what order. Distance counts the same in all three directions.
// It knows nothing of what a part is made of: whoever owns it does what Next says, a little in each frame.
class CABLOADING_API FCabBlockLoader
{
public:
	explicit FCabBlockLoader(const FCabLoadNumbers& InNumbers) : Numbers(InNumbers) {}

	// Something that should be there within this distance of any player. Returns its number, from 0 on.
	int32 Add(const FBox& Around, double WithinM);

	struct FJob
	{
		int32 Part = INDEX_NONE;
		bool bLoad = true;
	};
	// Works out again what is needed. Ten times a second is enough.
	void Think(TConstArrayView<FCabLoadSource> Players);
	// The most urgent thing to do, or none. It counts as done.
	TOptional<FJob> Next();

	bool IsLoaded(int32 Part) const { return Parts[Part].bLoaded; }
	int32 Count() const { return Parts.Num(); }
	int32 LoadedCount() const { return Loaded; }
	int32 Waiting() const { return Queue.Num(); }
	int32 Late() const { return LateNow; } // At the last Think

private:
	struct FPart
	{
		FBox Around;
		double WithinM = 0;
		bool bLoaded = false;
	};
	FCabLoadNumbers Numbers;
	TArray<FPart> Parts;
	TArray<FJob> Queue; // The most urgent last
	int32 Loaded = 0;
	int32 LateNow = 0;
};
