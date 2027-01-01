#pragma once

#include "CoreMinimal.h"

class FCabContent;

// Daredevil Gaps: whether somebody flew through one, between one moment and the next. docs/gameplay/exploration-and-progress.md, Daredevil Gaps.
namespace CabGaps
{
	// A word of gaps.those in content/tuning.json: the kind of one, or the model it is in
	CABTRAFFIC_API FString Word(const FCabContent& Content, const FString& Id, const TCHAR* Which);
	// From and To as seen from the middle of the opening: X through it, Y across and Z up
	CABTRAFFIC_API bool ThroughSlot(const FVector& From, const FVector& To, double WideM, double HighM);
	// As seen from the axle of a wheel, which is X, turned with it. The first spoke lies along Y
	CABTRAFFIC_API bool BetweenSpokes(const FVector& From, const FVector& To, int32 Spokes, double HubM, double RimM, double ClearM);
	// In and out between posts in a row. Openings are counted from 0
	struct FWeave
	{
		// Somebody came through an opening, from one side or the other. Whether that was the last that the row asks for.
		// Ends is how near to an end it begins and finishes, and Skip how many openings they may leave out each time
		CABTRAFFIC_API bool Step(int32 Opening, bool bToFront, int32 Openings, int32 Ends, int32 Skip);
		void Leave() { Last = INDEX_NONE; }

	private:
		int32 Last = INDEX_NONE, Way = 0;
		bool bFront = false;
	};
	// A whole way that has to be flown at one go
	struct FRun
	{
		// Whether it is done now: so much of the way since they last left it or were too slow
		CABTRAFFIC_API bool Step(double AlongM, double LongM, double Share, bool bQuick);
		void Leave() { bIn = false; }
		// The last of two doors that somebody came through, and how often it had opened
		int32 Door = INDEX_NONE;
		FWeave Weave;
		int64 Turn = 0;

	private:
		double FromM = 0, ToM = 0;
		bool bIn = false;
	};
	// From the end of one way into the beginning of the next, as one number: below 0 on the first, above on the second
	CABTRAFFIC_API double Joined(bool bSecond, double AlongM, double LongM, double EachM);
	// How far each has come, one for each player
	using FRuns = TMap<FString, FRun>;
	// Between two that pass each other. Each is where somebody is as seen from it: X the way it goes
	CABTRAFFIC_API bool BetweenTwo(const FVector& FromA, const FVector& FromB, double LongM, double HighM, double AsideM);
}
