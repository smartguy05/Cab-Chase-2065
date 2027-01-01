#pragma once

#include "CoreMinimal.h"

class FCabContent;

struct CABPOLICE_API FCabHeatNumbers
{
	TArray<double> Levels;
	TMap<FName, double> Offences; // Those that end in _per_s are for each second
	double CrashLeast = 0, CrashHardFromKmh = 0, CrashHardLeast = 0, CrashId = 0; // Flying into a police unit
	double FallsPerS = 0;
	double PressureHeat = 0;
	double PressureEveryS = 0;
	double SameObjectS = 0;
	double FlaggedAt = 0, MadeAt = 0, MadeMinHeat = 0;
	double CheckWaitS = 0, CheckId = 0, LeftAloneS = 0, CheckAnswerS = 0;
	double UnseenS = 0;
	TArray<double> SearchS;
	double HidingSpeed = 1;
	double BoxedKmh = 0, BoxedM = 0, BoxedS = 0, BoxedEmpties = 1;
	double Gain = 1, SearchTimes = 1; // The difficulty

	static bool Read(const FCabContent& Content, FStringView Difficulty, FCabHeatNumbers& Out, FString& OutProblem);
};

enum class ECabHunt : uint8
{
	None,    // Clear, or only watched
	Pursuit,
	Search,
	Caught
};

// What happened to the hunted cab in one step, from whoever knows the world.
struct FCabHeatStep
{
	bool bSeen = false;     // By a police unit
	bool bLawful = true;    // No offence, seen or not
	bool bHidden = false;   // In a hiding place that still works
	bool bBoxed = false;    // Slow, with police close enough. See FCabHeat::Boxed
	bool bPatrolNear = false; // Somebody who could check the cab
	double Kmh = 0;
	bool bAwaited = false;  // They know where it must come out, so the search does not end before it does
	bool bCarried = false;  // A lift or a pipe takes it along, where nobody can pull over
};

// How much the police want one cab, and how sure they are of who is in the back.
// docs/gameplay/systems-reference.md, Heat and ID details. It knows nothing of the world.
class CABPOLICE_API FCabHeat
{
public:
	explicit FCabHeat(const FCabHeatNumbers& InNumbers) : Numbers(InNumbers) {}

	const FCabHeatNumbers& Tuned() const { return Numbers; }
	// What has happened stays
	void SetNumbers(const FCabHeatNumbers& InNumbers) { Numbers = InNumbers; }
	double Heat() const { return HeatNow; }
	double Id() const { return IdNow; }
	int32 Level() const; // 0 to 5
	ECabHunt Hunt() const { return Now; }
	bool IsHunted() const { return Now == ECabHunt::Pursuit || Now == ECabHunt::Search; }
	bool IsMade() const { return bMade; }
	bool IsAskedToStop() const { return CheckLeftS > 0; } // Flagged: a patrol wants a look
	bool CheckWaits() const { return bCheckWaits; } // until the cab is out of the lift or pipe
	double CheckShare() const { return CheckedS / FMath::Max(0.01, Numbers.CheckWaitS); }
	double SearchLeftS() const { return SearchLeft; }
	double SearchAllS() const { return SearchAll; }
	double UnseenS() const { return Unseen; }
	double BoxedShare() const { return Boxed; } // The ring that fills around the cab
	void BreakFree() { Boxed = 0; }

	// Only while a criminal is in the back, and from mission 2 on.
	bool bTracksId = false;

	// An offence that somebody saw. Seconds is for those that go on. True if it counted.
	bool Offence(FName Kind, double Seconds = 0, uint32 Object = 0);
	// The cab flew into a police unit. That is never only a warning: they give chase at once.
	void HitPolice(double IntoKmh, uint32 Object = 0);
	void AddId(double Amount);
	void SetHeat(double To);
	void SetId(double To);
	// Whoever they were looking for is no longer in the cab. The Heat stays.
	void Unload();
	// Everything back to nothing, as after being caught or for a new job.
	void Clear();

	// Adds what happened to Events: level_1 to level_5, pursuit, search, spotted, escaped, calm, flagged, made, let_go, ran and caught.
	void Step(const FCabHeatStep& Seen, double Seconds, TArray<FName>& Events);

private:
	FCabHeatNumbers Numbers;
	double HeatNow = 0, IdNow = 0;
	ECabHunt Now = ECabHunt::None;
	bool bMade = false, bFlagged = false;
	double Unseen = 0, SearchLeft = 0, SearchAll = 0, Pressure = 0, Boxed = 0;
	double CheckLeftS = 0, CheckedS = 0, AloneS = 0;
	bool bCheckWaits = false;
	int32 SaidLevel = 0;
	double Clock = 0;
	TMap<uint32, double> LastHit;
	TArray<FName> Waiting;
};
