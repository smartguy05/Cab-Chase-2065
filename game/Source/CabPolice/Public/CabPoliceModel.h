#pragma once

#include "CabHeat.h"
#include "CabRouteNetwork.h"

class FCabContent;

enum class ECabUnit : uint8 { Wrench, Snake, Drip, Count };

struct FCabUnitKind
{
	FString Id;
	double TopMs = 0;
	double TurnDegS = 0;
	FVector SizeM = FVector::OneVector; // Length, width and height
	int32 HitsToDisable = 1;
	double NarrowestM = 0; // Will not go where it is tighter
};

struct CABPOLICE_API FCabPoliceNumbers
{
	FCabUnitKind Kinds[(int32)ECabUnit::Count];
	TMap<FString, int32> Patrols;      // For each layer, within 1 km
	TMap<FString, double> ArrivalS;
	TArray<TStaticArray<int32, 3>> Most; // For each level
	double BeamM = 0, BeamDeg = 0, SweepDeg = 0, SweepS = 1, BeamTurnDegS = 0; // A searchlight, and how far it goes to each side
	double EyesM = 0, EyesDeg = 0, ScanM = 0, DroneM = 0, DroneDeg = 0, WarmAfterDarkS = 0;
	double CameraM = 0, CameraDeg = 0, CameraAgainS = 0;
	double DarkM = 0, HiddenM = 0;
	double LowProfileBase = 0, LowProfilePer = 0;
	double DroneIdPerS = 0, AlongsideIdPerS = 0, CameraId = 0, GateId = 0;
	FVector2D TailAside = FVector2D::ZeroVector; // How far to the side and above a car without signs follows
	double FollowM = 0, FollowS = 0;
	double PassEveryS[2] = {}, RecoverS = 0, PassMs = 0;
	double DroneCheckS = 0;
	double KnockSpring = 1, KnockFadePerS = 0, KnockWallMs = 0; // Rammed by a cab. docs: Police units
	int32 KnockWallHits = 0;
	double DisableMs = 0;
	double NoSpawnM = 0, CatchUpM = 0, CatchUp = 0;
	int32 AttackersPerS = 0;
	double BoostMs = 0, BoostFromM = 0, BoostS = 0, BoostRefillS = 0; // A Wrench's boost, for a cab that pulls away
	double LookAheadS[3] = {}; // How far ahead each kind looks for walls. The Snake looks least, so corners beat it
	double GuessS = 0;       // For this long after losing sight, they guess right where it went
	double JoinAheadM[2] = {}; // Wrench and Snake: how far ahead of the cab new ones come from
	double ShareAfterS = 0;
	double DecideEveryS = 1;
	double NudgeEveryS = 0, NudgeM = 0, NudgeMs = 0;
	// Who gives up: slower than this at all, or braking this hard from below that. It counts for a little longer
	double StopsSlowMs = 0, StopsBelowMs = 0, StopsMs2 = 0, StopsHoldS = 0;
	double WallSlideDeg = 0, StuckS = 0, SpeedUpMs2 = 0;
	double DeadPullMs2 = 0, DeadMostMs = 0; // In a dead zone. They have no stabiliser
	double BoxedKmh = 0, BoxedM = 0;

	static bool Read(const FCabContent& Content, FCabPoliceNumbers& Out, FString& OutProblem);
	// How much further or closer than normal this cab is noticed.
	double LowProfileTimes(int32 LowProfile) const { return LowProfileBase + LowProfilePer * LowProfile; }
};

// What the police ask the world. The tests answer without one.
struct FCabPoliceWorld
{
	// Nothing solid between two places.
	TFunction<bool(const FVector& From, const FVector& To)> Clear;
	// Moves a box. Returns how much of the way it got, from 0 to 1, and which way the surface faces.
	TFunction<double(const FVector& From, const FVector& To, const FVector& HalfM, double Heading, FVector& OutNormal)> Sweep;
};

// One player's cab, as the police see it.
struct FCabSuspect
{
	int32 Id = 0;
	FVector Place = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	FVector SizeM = FVector(5, 2, 2);
	int32 LowProfile = 5;
	double DroneIdTimes = 1; // As with a scanner lead
	bool bStops = false;     // Filled by the model: it slows down, so nobody pushes it any more
	double DroneRangeTimes = 1; // As with a police radio
	double AlongsideIdTimes = 1; // As in a cab that nobody suspects
	bool bSmoke = false;     // Nobody behind it sees through that
	bool bLikeOthers = false; // Drones take it for an ordinary vehicle
	FVector Ahead = FVector::ForwardVector;
	bool bDark = false;
	double DarkS = 0;        // How long already
	bool bHidden = false;
	int32 Level = 0;
	ECabHunt Hunt = ECabHunt::None;
	bool bChecked = false;   // Asked to stop
	double RangeTimes = 1;   // Weather and light, added up
	double EyesLess = 0;     // The same, for eyes only
	double LimitM = 1e9;     // Smog: nobody sees further than this, except along a searchlight
	TArray<FVector> Hides;   // Places nearby where a drone would look, the likeliest first

	// Filled by the model
	bool bSeen = false;
	bool bPatrolNear = false;
	bool bBoxed = false;
	double IdGained = 0;
};

enum class ECabDuty : uint8 { Patrol, Follow, Chase, Search, Leave, Disabled };

struct FCabPoliceUnit
{
	int32 Id = 0;
	ECabUnit Kind = ECabUnit::Wrench;
	ECabDuty Duty = ECabDuty::Patrol;
	int32 Suspect = 0;  // Whom it is after
	FVector Place = FVector::ZeroVector;
	FVector Way = FVector::ForwardVector;
	double SpeedMs = 0;
	int32 Hits = 0;
	double DutyS = 0;
	bool bSees = false;
	double LastSawS = 1e9;

	// Its own way there
	FCabPath Path;
	double AlongM = 0;
	double PlanS = 0;
	int32 Trail = INDEX_NONE;
	FVector Goal = FVector::ZeroVector;
	double Clogged = 0;  // By smog
	bool bBeam = false;  // Its searchlight is on, and
	FVector Beam = FVector::ForwardVector; // where it points
	bool bGoal = false;
	double GoalS = 0;
	double AttackS = 0;   // Until its next pass or nudge
	bool bAttacking = false;
	double RecoverS = 0;
	double StuckS = 0;
	double HitAgainS = 0;
	double BoostedS = 0;  // Of a Wrench's boost, used up
	double Side = 1;      // Which side of the cab it likes
	bool bPassing = false;
	bool bPlain = false;  // It looks like anybody's car until it has somebody to chase
	double TailsS = 0;    // It follows its suspect for this long, whatever they did
	double StunS = 0;     // Of a drone: it hangs there and sees nothing for this long

	double LureS = 0;     // It goes after something shiny for this long, and sees nobody
	FVector Lure = FVector::ZeroVector, LureMs = FVector::ZeroVector; // Where that is, and how it falls

	double FallsMs = 0;   // In a dead zone, on top of its own speed
	FVector Thrown = FVector::ZeroVector; // On top of its own speed, after a cab rammed it

	FVector Velocity() const { return Way * SpeedMs + Thrown; }
	double Heading() const { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); }
};

// Every police unit in the city, and the Foreman who directs them. docs/gameplay/traffic-police-and-gps.md, Police units.
class CABPOLICE_API FCabPoliceModel
{
public:
	FCabPoliceModel(const FCabPoliceNumbers& InNumbers, const FCabRouteFinder& InFinder, int32 Seed) : Numbers(InNumbers), Finder(InFinder), Random(Seed) {}

	void Step(const FCabRouteNetwork& Network, const FCabPoliceWorld& World, TArray<FCabSuspect>& Suspects, double Seconds);

	const FCabPoliceNumbers& Tuned() const { return Numbers; }
	const TArray<FCabPoliceUnit>& Units() const { return All; }
	const FCabPoliceUnit* Find(int32 Id) const { return All.FindByPredicate([Id](const FCabPoliceUnit& One) { return One.Id == Id; }); }
	// A cab or a wall hit it this hard. It is disabled after enough of them.
	void Hit(int32 Id, const FVector& Push);
	// A cab rammed it, and they go on with Share of that speed. It is thrown, perhaps into a building.
	void Knock(int32 Id, const FVector& Push, double Share);
	double WeightOf(const FCabPoliceUnit& Unit) const { const FVector& S = Numbers.Kinds[(int32)Unit.Kind].SizeM; return S.X * S.Y * S.Z; }
	// Switches off the drones around a place for a while. How many there were.
	int32 Stun(const FVector& Place, double ReachM, double Seconds, bool bAll = false); // All, or drones only
	// Pushes them away from a place, at this speed.
	void Scatter(const FVector& Place, double ReachM, double Ms);
	// The nearest that is after this cab and can still do something, with at most ReachM between the two. 0 is nobody.
	int32 Nearest(int32 Suspect, const FVector& Place, double LongM, double ReachM, bool bWhoSees) const;
	// What a passenger does to it: something shiny that falls away, a push, or the end of it
	void Tempt(int32 Id, const FVector& Place, const FVector& Ms, double Seconds);
	void Shove(int32 Id, const FVector& Ms);
	void Disable(int32 Id);
	// Where the police think this cab is. Nothing if they never saw it.
	TOptional<FVector> LastSeen(int32 Suspect) const;
	int32 Put(ECabUnit Kind, const FVector& Place, double Heading, ECabDuty Duty = ECabDuty::Patrol, int32 Suspect = 0);
	// A car that stands still and looks that way for so long, because this cab will come out there.
	int32 PutWaiting(const FVector& Place, double Heading, int32 Suspect, double ForS);
	// A car without signs, which follows this cab for that long, with nothing against it.
	int32 PutTail(const FVector& Place, double Heading, int32 Suspect, double ForS);
	bool IsTailed(int32 Suspect) const { return All.ContainsByPredicate([Suspect](const FCabPoliceUnit& One) { return One.Suspect == Suspect && One.TailsS > 0 && One.bSees; }); }
	// Somebody told them where a cab is, so they search there.
	void Tip(int32 Suspect, const FVector& Place);
	// Those who search for this one and notice what it left behind: each goes to look at the newest that it noticed. It adds nothing to what they know.
	int32 Notice(int32 Suspect, int32 Many, TFunctionRef<TOptional<FVector>(const FVector& From)> Newest);
	void Clear() { All.Reset(); Known.Reset(); }
	int32 CountAfter(int32 Suspect, ECabUnit Kind) const;

private:
	// What the Foreman knows of one cab
	struct FKnown
	{
		TArray<FVector> Trail;
		int32 TrailFrom = 0; // The number of the first one kept
		FVector LastSeen = FVector::ZeroVector;
		FVector LastVelocity = FVector::ZeroVector;
		double SeenS = 1e9;
		double ArriveS[3] = {};
		int32 NextHide = 0;
		double WasMs = 0, StopsS = 0; // How fast it was, and for how long it has been giving up
		double SightS = 0; // Seen for this long, before the others know
	};
	FCabPoliceNumbers Numbers;
	FCabRouteFinder Finder;
	FRandomStream Random;
	TArray<FCabPoliceUnit> All;
	TMap<int32, FKnown> Known;
	int32 LastId = 0;
	double DecideS = 0;
	double AttackWaitS = 0;

	void Shine(FCabPoliceUnit& Unit, const FCabSuspect* After, double Seconds) const;
	bool Sees(const FCabPoliceUnit& Unit, const FCabSuspect& Suspect, const FCabPoliceWorld& World) const;
	void Decide(const FCabRouteNetwork& Network, const FCabPoliceWorld& World, TArray<FCabSuspect>& Suspects);
	bool SpawnPlace(const FCabRouteNetwork& Network, const FCabPoliceWorld& World, const TArray<FCabSuspect>& Suspects, const FVector& Around, double FromM, double ToM, FVector& Out, double& OutHeading);
	FVector Aim(FCabPoliceUnit& Unit, const FCabRouteNetwork& Network, const FCabPoliceWorld& World, const FCabSuspect* Suspect, double Seconds, double& OutSpeedMs);
	void Fly(FCabPoliceUnit& Unit, const FCabPoliceWorld& World, const FVector& To, double WantMs, double Seconds);
};
