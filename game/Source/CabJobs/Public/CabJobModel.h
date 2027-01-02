#pragma once

#include "CabFlightModel.h"

#include "CabRouteNetwork.h"

class FCabContent;

// The numbers of jobs, mood, cargo and pay in tuning.json.
struct CABJOBS_API FCabJobNumbers
{
	double HoverM = 0, BelowKmh = 0, HoldS = 0;
	int32 BoardOffers = 0, SameType = 0, SameFare = 0, NoRepeat = 0, DecoyLevel = 0;
	double RefreshS = 0, OfferWaitS = 0;
	double TargetExtra = 0, NearestKm = 0, FurthestKm = 0;
	double CallFromS = 0, CallToS = 0;
	// Until the story opens jobs one by one
	int32 TrialMissions = 0;
	double TrialFirstS = 0, TrialNextS = 0;

	double MoodStart = 0, MoodWarnAt = 0, CrashPer = 0, CrashLeast = 0, HardDrop = 0, ChasedPerS = 0, NearMiss = 0, Smooth = 0, Escape = 0, OnTime = 0;
	double CargoStart = 0, CargoCrashPer = 0, CargoCrashLeast = 0, CargoHardDrop = 0, CargoLowAt = 0, CargoPerfectAt = 0;

	double Clean = 0, Quick = 0, Unscratched = 0, UnscratchedUnder = 0, MostTip = 0, Base = 0, PerKm = 0, MostBase = 0, Better = 1;
	TMap<FString, double> LayerBonus, TypeTimes;
	double FinePerLevel = 0, FineMostShare = 0, PatchedTo = 0;
	double ArriveM = 0;
	double StopFromM = 0, StopBrake = 0, StopDrawMs = 0; // How the cab helps to stop at a place
	double TipAfterS = 0, TipHeat = 0, BeforeCameraM = 0; // How somebody who wants to be chased is helped to it
	double HotFromM = 0; // How far away the police are when a hot passenger gets in
	// Whoever looks like an ordinary cab is not looked at. jobs.cover in tuning.json
	double CoverEmptiesS = 0, CoverFillsS = 0, CoverWavedFrom = 0, CoverAfterChase = 0, CoverSafeS = 0, CoverHeat = 0, CoverAroundM = 0;
	double TailAfterS = 0, TailStaysS = 0, TailStartsM = 0, TailTimes = 1;
	int32 Experience = 0;
	// Ordinary people who wave
	double OrdinaryLeast = 0, OrdinaryMost = 0;
	double HailFromM = 0, HailWithinM = 0, HailUpM = 0, HailGoneM = 0, HailStaysS = 0, HailFromS = 0, HailToS = 0, HailQuirkS = 0;

	static bool Read(const FCabContent& Content, FCabJobNumbers& Out, FString& OutProblem);
};

struct FCabJobPlace
{
	FString Id;
	FString Name;
	FString Layer;
	FVector Place = FVector::ZeroVector;
};

struct FCabJobStep
{
	FName Id;
	FName Type;
	double HoldS = -1; // Below 0 for the usual time
	bool bSetsHeat = false;
	bool bAtStart = false; // Whether its place is where the job begins. If not, it is where it ends
};

// One job with its journey chosen. It never changes once it is offered.
struct FCabJob
{
	FString Id;    // The template
	FString Title;
	FString Type;
	FString Fare;  // Empty for cargo or an empty cab
	FString Cargo;
	FString Faction; // Who it is for, if anybody
	FCabJobPlace From, To;
	TArray<FCabJobPlace> Stops;
	TArray<FCabJobStep> Steps;
	TSet<FName> FailIf;
	double Heat = 0;
	double TwistHeat = 0;  // The last stop goes wrong. Decided already, so that nobody can load it again
	double ChaseS = 0;
	bool bCover = false;   // The police look for the passenger, and must not find a reason to look at this cab
	double CoverFromM = 0, CoverToM = 0; // So near to where it begins and ends, nobody can expect it to be on the road
	double Km = 0;
	double OfficialS = 0;
	double TargetS = 0;    // For the quick bonus
	double LimitS = 0;     // Rush only. Later than this fails
	double LimitShare = 0; // and which part of the legal time that is
	bool bChangesEnd = false; // Halfway they want to go to another place of the same list
	int32 Pay = 0;         // Bonuses and the tip are worked out on this,
	double BaseShare = 1;  // but the help pay only part of the base
	bool bOrdinary = false; // Somebody who waved. They have no idea what sort of cab this is

	bool IsSet() const { return !Id.IsEmpty(); }
	bool HasEnd() const { return !To.Id.IsEmpty(); }
	int32 Offered() const { return FMath::RoundToInt(Pay * BaseShare); }
};

// How a player wants to see the board.
enum class ECabJobSort : uint8 { Pay, Faction, Layer, Count };

// Thinks up jobs, and keeps those on the board. One for each player.
class CABJOBS_API FCabJobBoard
{
public:
	FCabJobBoard(const FCabJobNumbers& InNumbers, const FCabRouteFinder& InFinder, int32 Seed) : Numbers(InNumbers), Finder(InFinder), Dice(Seed) {}

	// A new job that may stand beside those on the board, or none if this try did not work out. A try looks for one journey only, so it never holds up a frame.
	// One for the radio need not suit the board, but it is never one of the last few that were called out.
	FCabJob Think(const FCabContent& Content, const FCabRouteNetwork& Network, bool bForRadio = false);
	// The same for one template, whatever stands on the board.
	FCabJob ThinkOf(const FCabContent& Content, const FCabRouteNetwork& Network, const FString& TemplateId);
	// Somebody at From who wants to go to a stop. One try looks for one journey only.
	FCabJob ThinkOrdinary(const FCabContent& Content, const FCabRouteNetwork& Network, const FCabJobPlace& From);
	// Where somebody goes who has remembered the address wrong. Not set if this try did not work out. Seconds is what the way takes.
	FCabJobPlace OtherEnd(const FCabContent& Content, const FCabRouteNetwork& Network, const FCabJob& Job, const FVector& Here, double& OutSeconds, double& OutKm);
	// Where somebody goes who changes their mind: another end of the same template. Not set if none can be reached.
	FCabJobPlace ChangedEnd(const FCabContent& Content, const FCabRouteNetwork& Network, const FCabJob& Job, const FVector& Here, double& OutSeconds);
	void Pin(const FCabJob& Job) { Pinned.Add(Job); }
	// Somebody took it, from wherever, so it is not called out again soon.
	void Took(const FString& Id) { Called.Remove(Id); Called.Add(Id); }
	void Remove(int32 Index) { Pinned.RemoveAt(Index); }
	// Somebody left it, so it hangs there again, before the others. On a full board the last one makes room.
	void Return(const FCabJob& Job)
	{
		Pinned.RemoveAll([&](const FCabJob& One) { return One.Id == Job.Id; });
		if (IsFull()) { Pinned.Pop(); }
		Pinned.Insert(Job, 0);
	}
	void Clear() { Pinned.Reset(); }
	bool IsFull() const { return Pinned.Num() >= Numbers.BoardOffers; }
	const TArray<FCabJob>& Jobs() const { return Pinned; }

	// The places of the jobs in the order to show them: best paid first, by who they are for with nobody last, or highest pickup first.
	static TArray<int32> Order(const TArray<FCabJob>& Jobs, ECabJobSort By);

	// What the player has with each faction. Some jobs need more of it.
	TMap<FString, int32> Reputation;
	// Whom they have carried. Some jobs come first, until they were done once.
	TArray<FString> Carried;
	// Whether any of these places lies on the official way of a job.
	bool Passes(const FCabRouteNetwork& Network, const FCabJob& Job, const TArray<FVector>& Places) const;
	// Only what can work already: of the help, those whose favour is built. Whether it may be offered now.
	static bool CanUse(const FCabContent& Content, const struct FCabItem& Template, int32 Missions, const TMap<FString, int32>& Reputation);
	static double PayFor(const FCabJobNumbers& Numbers, const FString& Type, double Km, const TArray<FString>& Layers, bool bBetter);

private:
	FCabJobNumbers Numbers;
	FCabRouteFinder Finder;
	FRandomStream Dice;
	TArray<FCabJob> Pinned;
	TArray<FString> Recent, Called, Met;
};

// Helps a cab to stop at a place: it brakes in time, and is drawn the last metres, up or down too.
// Pushing forward, boosting, dropping and going dark go first. systems-reference.md, Job rules.
CABJOBS_API void CabStopHelp(const FCabJobNumbers& Numbers, const FVector& Place, const FCabFlightState& State, const FCabFlightNumbers& Flight, FCabFlightInput& Input);

// What happened to the cab in one step, from whoever knows the world.
struct FCabRideStep
{
	FVector Place = FVector::ZeroVector;
	double Kmh = 0;
	bool bPursuit = false;
	bool bHunted = false; // A pursuit or a search
	bool bSeen = false;
	bool bOrderly = true; // Lawful, and in a lane where there are any
	bool bOnRoad = true;   // In a lane or on a ramp, also while it waits there
	bool bSpeeding = false;
	bool bTailed = false;  // A car without signs watches it
	bool bMade = false;
	int32 HeatLevel = 0;
	double CrashLost = 0;  // Percent of health, by a crash in this step
	double MoodMore = 0;   // At the start, for a comfortable cab
	double ShakeTimes = 1; // How much of a crash or drop those aboard feel, as with a shock cradle
	bool bHardDrop = false; // One began
	int32 NearMisses = 0;
};

// One line of the results.
struct FCabPayLine
{
	FName Words; // results.WORDS in text.csv
	int32 Marks = 0;
};

// What gives away a cab that must look ordinary.
enum class ECabSlip : uint8 { None, OffRoad, Fast, Known, Chased };

// A job that is being done: which step it is at, how the passenger feels and what it will pay. It knows nothing of the world.
class CABJOBS_API FCabRide
{
public:
	FCabRide(const FCabJobNumbers& InNumbers, const FCabJob& InJob, const FCabContent& Content);

	const FCabJob& Job() const { return Mine; }
	const FCabJob& Given() const { return First; } // As it was taken, before anybody changed their mind. For starting again
	bool IsOver() const { return bDone || !Why.IsNone(); }
	bool IsDone() const { return bDone; }
	FName Failed() const { return Why; } // Why it failed, as in failed.WHY of text.csv
	void Fail(FName Reason);

	const FCabJobStep* Step() const { return !IsOver() && Mine.Steps.IsValidIndex(At) ? &Mine.Steps[At] : nullptr; }
	// Where to go now, or null while there is nowhere to go.
	const FCabJobPlace* Target() const;
	// Where the cab should come to a stop, seen from Where. None while there is nothing to stop for.
	TOptional<FVector> StopPlace(const FVector& Where) const;
	// Of the stops that are left, the GPS shows this one. The order is up to the player.
	void NextStop();
	// They want to go somewhere else after all.
	void ChangeEnd(const FCabJobPlace& To, double MoreS);
	int32 StopsDone() const { return Done.Num(); }
	bool IsStopDone(int32 Stop) const { return Done.Contains(Stop); }
	// From 0 to 1, while the cab hovers at the place.
	double HoldShare() const;
	// It hovers at the place, but nobody gets out during a pursuit.
	bool IsWaitingForPolice() const { return bWaiting; }
	// It is time to be chased, but nobody is after them.
	bool IsUnnoticed() const { return bUnnoticed; }
	double ChaseLeftS() const { return Mine.ChaseS - ChasedS; }

	bool IsAboard() const { return bAboard; }  // The passenger or the cargo
	bool HasPassenger() const { return bAboard && Mine.Cargo.IsEmpty() && !Mine.Fare.IsEmpty(); }
	double Mood() const { return MoodNow; }    // Or how the cargo is, from 0 to 100
	double RideS() const { return Clock; }     // Since they got in
	bool WasMade() const { return bMade; }
	// Cargo that tells the police where it is, now and then, until its battery dies. Below 0 for any other.
	double BatteryLeftS() const { return BatteryS > 0 && bAboard ? FMath::Max(0.0, BatteryS - TalkedS) : -1; }
	bool IsTelling() const { return BatteryLeftS() > 0 && TalkedS >= PingEveryS && FMath::Fmod(TalkedS, PingEveryS) < PingForS; }

	bool HasCover() const { return Mine.bCover && HasPassenger(); }
	double Cover() const { return CoverNow; } // From 0 to 1
	double CoverSafeS() const { return SafeS; } // After a chase it does not go for so long
	ECabSlip Slip() const { return Slips; }
	// Gates and cameras let it pass.
	bool IsWavedThrough() const { return HasCover() && !bWasHunted && !bKnown && CoverNow >= Numbers.CoverWavedFrom; }

	// Of an ordinary passenger: what makes the ride hard.
	const FString& Complication() const { return Hard; }
	double HardValue(const TCHAR* Name) const { return HardValues.FindRef(Name); }

	// Adds what happened to Events as "step,trigger" for the lines of content/script, heat when the police should come,
	// quirk once when an ordinary passenger's complication shows,
	// tip when nobody has noticed them for too long,
	// cover_back when they have lost it again, cover_gone when the police know who is aboard, and tail when a car without signs should follow.
	void Step(const FCabRideStep& Seen, double Seconds, TArray<FString>& Events);

	// What it pays. Health is the cab's, and each percent of damage costs RepairEach.
	TArray<FCabPayLine> Pay(double Health, double RepairEach, int32& OutTotal) const;

private:
	FCabJobNumbers Numbers;
	FCabJob First;
	FCabJob Mine;
	TMap<FString, double> Times; // The fare's own mood multipliers
	double CargoCrash = 1, CargoDrop = 1;
	double PingEveryS = 0, PingForS = 0, BatteryS = 0, TalkedS = 0;
	double CoverNow = 1, KnownS = 0, SafeS = 0;
	bool bKnown = false, bTail = false;
	ECabSlip Slips = ECabSlip::None;
	void Hide(const FCabRideStep& Seen, double Seconds, TArray<FString>& Events);
	FString Hard;
	TMap<FString, double> HardValues;
	bool bQuirked = false;
	bool ShowsQuirk(const FCabRideStep& Seen) const;
	int32 At = -1;
	int32 Next = 0; // The stop that the GPS shows
	TSet<int32> Done;
	double HeldS = 0;
	double StepS = 0;
	double ChasedS = 0;
	double UnnoticedS = 0;
	bool bUnnoticed = false;
	double Clock = 0;
	double MoodNow = 0, MoodFrom = 0;
	double SmoothS = 0;
	bool bAboard = false;
	bool bWaiting = false;
	bool bDone = false;
	bool bMade = false;
	bool bWarned = false;
	bool bHalf = false;
	bool bWasHunted = false;
	bool bOnTime = false;
	FName Why;

	void Begin(int32 Index, TArray<FString>& Events);
	void Finish(TArray<FString>& Events);
	void Feel(const TCHAR* What, double Amount);
	bool Hovers(const FCabRideStep& Seen, const FVector& Where, double Seconds, double Need);
	bool IsCargo() const { return !Mine.Cargo.IsEmpty(); }
};
