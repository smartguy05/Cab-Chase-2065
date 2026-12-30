#pragma once

#include "CoreMinimal.h"

class FCabContent;
class FCabProgress;

// What a cab does in one step, from whoever knows the world.
struct FCabDeedStep
{
	double Kmh = 0;
	double Id = 0;
	int32 HeatLevel = 0;
	bool bHunted = false;
	bool bMade = false;
	bool bLetGo = false;   // Now, after a check
	bool bEscaped = false; // Now
	bool bAgainst = false; // Against the traffic
	bool bCrashed = false;
	int32 NearMisses = 0;
	FString HidesIn;  // The kind of place, if hiding there works
	FString Layer;
	FString District;
};

// Notices the achievements of achievements.csv that can be earned by flying and by side jobs. Those of the story and of hidden things come
// with them. It knows nothing of the world. The numbers are achievements in tuning.json.
class CABPROGRESS_API FCabDeeds
{
public:
	static bool Read(const FCabContent& Content, FCabDeeds& Out, FString& OutProblem);

	// A job begins.
	void Begin();
	// Each adds what is new to Earned, and to the progress of the player.
	void Step(const FCabDeedStep& Seen, double Seconds, FCabProgress& Me, TArray<FString>& Earned);
	void Done(const FString& Fare, double Mood, double Health, FCabProgress& Me, TArray<FString>& Earned);
	void Failed(FCabProgress& Me);

private:
	int32 NearMissesInJob = 0, CleanInARow = 0, EscapeLevel = 0;
	double AgainstForS = 0, HealthBelow = 0, CheckId = 0, CooledToId = 0, StandsBelowKmh = 0;
	TSet<FString> Hides, AllDistricts;

	bool bRiding = false;
	bool bHot = false, bWasMade = false; // In this job
	int32 Misses = 0;
	int32 WorstLevel = 0; // Of this hunt
	double AgainstS = 0, SinceAgainstS = 0;
	bool bFromHalo = false;

	static void Earn(const TCHAR* Id, FCabProgress& Me, TArray<FString>& Earned);
};
