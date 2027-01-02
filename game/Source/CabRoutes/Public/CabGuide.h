#pragma once

#include "CabRouteNetwork.h"

struct FCabGuideNumbers
{
	double OffRouteM = 0;
	double OffRouteS = 0;
	double NoRoadM = 0;
	double NoRoadS = 0; // Crossing a hidden way is not being on it
	double BackAheadM = 0, BackFromDeg = 0, BackUntilDeg = 0, BackAfterS = 0; // When it shows that the way leads back
	TArray<double> SpeakBeforeS; // The first time, then the last
	int32 QuietAfter = 0;        // Turning off this often in a row silences the voice until you settle
	double SettledS = 0;
	double ArrivingM = 0;
	double ArrivedM = 0;
	// Without roads: how far it looks for a way, how much of that is left when it looks again, and how often and by how much it is wrong
	double ShortM = 0, ShortAgainM = 0, WrongShare = 0, WrongM = 0, SeesWrongM = 0;

	static CABROUTES_API bool Read(const FCabContent& Content, FCabGuideNumbers& Out, FString& OutProblem);
};

// One thing for the GPS voice, or for the screen while the voices are not made.
struct FCabGuideLine
{
	FName Say;        // A trigger of content/script/gps.csv
	int32 Floor = 0;  // For climb_to and descend_to
	int32 Metres = 0; // How far ahead, rounded to what can be spoken. 0 for now
};

enum class ECabGuideState : uint8
{
	Off,        // No destination
	OnRoute,
	NoRoadData, // On an unofficial line, or too far from every official one
	NoCoverage  // In the Sump: a compass arrow, a distance and a floor difference
};

// What the cab should do next, for a symbol on the screen.
struct FCabTurnSign
{
	FName Say;          // As in FCabTurn, or u_turn
	bool bLeft = true;  // Which way round
	double AheadM = 0;
};

// The GPS of one player: shows the legal way, says when to turn, and finds a new way when ignored.
// docs/gameplay/exploration-and-progress.md, GPS. It knows nothing of the world.
class CABROUTES_API FCabGuide
{
public:
	FCabGuide(const FCabRouteFinder& InFinder, const FCabGuideNumbers& InNumbers) : Finder(InFinder), Numbers(InNumbers) {}

	FCabAirTest Clear; // Set by whoever knows the buildings

	void GoTo(const FVector& Place, const FString& InName);
	void Stop();
	// The shortest way through the air, whatever the roads do. It knows the next few hundred metres, and is sometimes wrong.
	void Shortcut(bool bNow);
	bool IsShortcut() const { return bShort; }

	// Call it every frame. Anything to say is added to Lines.
	void Update(const FCabRouteNetwork& Network, const FVector& Place, double Heading, double SpeedMs, double Seconds, TArray<FCabGuideLine>& Lines);

	// Call it after Update, with where the nose points. A way that starts behind the cab is out of sight, so this tells of it.
	void Point(const FVector& Place, double Nose, double SpeedMs, double Seconds);
	const TOptional<FCabTurnSign>& Sign() const { return Shows; }

	ECabGuideState State() const { return Now; }
	bool HasTarget() const { return Target.IsSet(); }
	const FVector& TargetPlace() const { return *Target; }
	const FString& TargetName() const { return Name; }
	const FCabRoute& Route() const { return Way; }
	double AlongM() const { return Along; }
	double MetresLeft() const { return FMath::Max(0.0, Way.Path.LengthM() - Along); }
	double SecondsLeft() const { return Way.SecondsLeft(Along); }
	// The next turn and how far it is, or null.
	const FCabTurn* NextTurn(double& OutAheadM) const;
	int32 NewRoutes() const { return Found; } // Since the destination was set
	const TCHAR* WhyNew() const { return Why; } // For the log
	bool IsQuiet() const { return InARow >= Numbers.QuietAfter && Numbers.QuietAfter > 0; }

private:
	FCabRouteFinder Finder;
	FCabGuideNumbers Numbers;
	TOptional<FVector> Target;
	FString Name;
	ECabGuideState Now = ECabGuideState::Off;
	FCabRoute Way;
	double Along = 0;
	double AwayS = 0;
	TOptional<FCabTurnSign> Shows;
	double BackS = 0; // For how long the way has led back
	double OnS = 0;
	double LostS = 0;
	int32 InARow = 0;        // Times off the route since the cab was last settled on it. Only the first is said
	bool bSaidBack = false; // The same for turning round
	int32 Found = 0;
	const TCHAR* Why = TEXT("");
	int32 NetworkVersion = -1;
	int32 Said = 0;       // How many turns are behind, or were said for the last time
	int32 SaidEarly = -1; // The turn that was said for the first time
	bool bShort = false;
	TOptional<FVector> WrongBy; // Where it thinks the place is, from where it is
	double ShortKnownM = 0;     // Further along, the way is only a guess
	double ShortWaitS = 0;
	bool bArriving = false;
	bool bArrived = false;

	bool IsOnLanes() const { return Way.Legs.Num() && Along >= Way.Legs[0].FromM && Along <= Way.Legs.Last().ToM; }
	void Arrive(const FVector& Place, TArray<FCabGuideLine>& Lines);
	void GoShort(const FVector& Place, double SpeedMs, double Seconds, TArray<FCabGuideLine>& Lines);
	void PlanShort(const FVector& Place, const FVector& Aim);
	void Plan(const FCabRouteNetwork& Network, const FVector& Place, double Heading);
};
