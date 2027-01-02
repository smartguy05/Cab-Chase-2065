#pragma once

#include "CabLedges.h"
#include "CabMouths.h"
#include "CabLaneAssist.h"
#include "CabRouteNetwork.h"

class FCabContent;

// A kind of vehicle in traffic. Its model is in Content/Vehicles/Traffic, by its ID.
struct FCabTrafficKind
{
	FString Id;
	FVector SizeM = FVector(5, 2, 2); // Length, width and height
};

struct CABTRAFFIC_API FCabTrafficNumbers
{
	double FullM = 0;
	double SimpleM = 0;
	int32 MostFull = 0;
	int32 MostSimple = 0;
	// Those that fly between the lanes and the buildings
	int32 MostLocal = 0;
	double LocalWithinM = 0, LocalLongestM = 0, LocalHeightM = 0, LocalReachM = 0, LocalMs = 0;
	TArray<double> LocalWaitsS;
	double LocalToLedges = 0;    // The share who stop at a drop-off place and not at any wall
	double LocalJoins = 0;       // The share who go to a lane when they leave a building
	double LocalLeavesEveryS = 0; // So often somebody leaves a lane for a building
	double MouthWideM = 0, InsideM = 0; // Parking garages: how wide one is, and how far in a vehicle appears and vanishes
	double MouthEveryS = 0;             // About how often one comes out of each
	double GoesIn = 0;                  // How many of those who leave a lane go into one
	TMap<FString, double> LocalOf;
	double GapS = 0;
	double CrawlShare = 0;   // Nobody new appears in a lane that is slower than this share of its limit
	double WaitingMs = 0;    // Where ways become one, each second that somebody stands counts as so many metres nearer
	double QueueS = 0;       // What a driver reckons for each one who wants the same exit
	double SwerveS = 0;
	double WaitsM = 0;       // How far behind a player's cab it stops, so that the camera stays free
	double Fill = 0;         // Of what the gaps would allow
	TMap<FString, double> FillOf; // and how full each layer is, compared with the fullest
	// Trips. docs/gameplay/traffic-police-and-gps.md, Traffic
	double OtherTrips = 0;   // The share of trips that go neither to work nor out nor home
	TMap<FString, double> Work;      // For somebody who lives in that layer, the share of outings that are for work
	TMap<FString, double> WorkIn;    // How likely each layer is to have what they go to
	TMap<FString, double> LeisureIn;
	double SpeedSpread = 0;  // How much drivers differ
	double HornAgainS = 0;
	double NearMissAgainS = 0;
	double NearMissM = 0;
	double NearMissMs = 0;
	double HitSpring = 1;    // How much faster it flies off than what hit it goes on
	double WreckMs = 0;      // Thrown into a building this fast, it is wrecked
	double WreckGoneS = 0;
	double HitFadePerS = 0;
	double HitKeeps = 0;     // How much of the crumpling stays
	double CrushS = 0;       // As for the player's cab
	double CrushDeep = 0;
	double CrushFullMs = 0;
	double SpringBackS = 0;
	int32 CabKind = 0;       // The first of traffic.cabs
	double HonkReachM = 0;   // How far ahead the player's horn is minded
	double HonkBesideM = 0;
	double HonkForS = 0;
	double HonkAsideM = 0;
	double HonkHurry = 1;    // Those ahead going the same way speed up by this
	double HonkSlow = 1;     // and the others slow down
	double SlideMs = 0;      // How fast they move over to the side, with the nose straight ahead
	double HonkGapM = 0;     // Free room before and behind that it takes to change lanes for a horn
	double HonkAnswers = 0;  // The share who sound theirs too
	double TurnMs2 = 0;      // How hard it dares to turn
	double SharpMs = 0;      // Where there is no ramp
	double StoppedS = 0;     // How long a hit vehicle waits before it may be cleared away
	TArray<FCabTrafficKind> Kinds;
	TMap<FString, TArray<TPair<int32, double>>> Mix; // For each layer, kinds and how common each is

	// Size is asked for each kind, because it comes from the model.
	static bool Read(const FCabContent& Content, bool bSteamDeck, FCabTrafficNumbers& Out, FString& OutProblem);
};

enum class ECabTrip : uint8 { Home, Work, Leisure, Other };

enum class ECabDriver : uint8
{
	Flying,
	Local,    // Outside the lanes, on the way to or from a building, or waiting at one
	Wobbling, // Just hit
	Stopped,  // With its hazard lights on, until nobody sees it
	Wrecked   // Falling out of the air
};

struct FCabTrafficVehicle
{
	int32 Id = 0;
	int32 Kind = 0;
	int32 Line = INDEX_NONE;
	bool bForwards = true;
	double AlongM = 0;    // From the end it came in by
	int32 Home = INDEX_NONE; // The point where it lives, or its depot
	int32 Goal = INDEX_NONE; // and the one where it goes now
	ECabTrip Purpose = ECabTrip::Home;
	int32 Row = 0;        // 0 is the inner one
	// Outside the lanes: a curve from here to a door or into a lane, and how far along it is, from 0 to 1
	FVector Curve[4];
	double Done = 0;
	double WaitS = 0;     // At a door
	double StuckS = 0;
	double LetsInS = 0;   // Has stood at the end of its lane for this long
	int32 ToLine = INDEX_NONE; // If it goes to a lane
	bool bToForwards = true;
	bool bGoesIn = false; // Into a parking garage,
	bool bGone = false;   // and there it vanishes
	double ToAlongM = 0;
	double Pace = 1;      // This driver's share of the speed limit
	double SpeedMs = 0;
	int32 Next = INDEX_NONE; // The line it will take
	bool bNextForwards = true;
	FCabLaneWay Last;        // and the one it came from
	FVector Place = FVector::ZeroVector;
	FVector Way = FVector::ForwardVector;
	double Heading = 0;   // Where its nose points, in degrees. In a column it is not where it goes
	double Aside = 0;     // Swerving, to the right
	ECabDriver Driver = ECabDriver::Flying;
	double StateS = 0;
	double HornS = 0;
	double NearMissS = 0;
	double StalledS = 0;  // Its engine is out for this long
	double HonkedS = 0;   // Still minding somebody's horn for this long
	double HonkSide = 0;  // Where it makes room, right above 0
	double HonkPace = 1;
	bool bGaveWay = false; // Changed lanes for this horn, and not back again
	FVector Thrown = FVector::ZeroVector; // After a hit, in metres a second
	FVector Dent = FVector::ForwardVector; // Towards what hit it
	double DentDeep = 0;  // Shown only. How much it crumples at most
	bool bNear = false;   // Close enough to a player to be solid
	double AwayM = 0;     // From the nearest player

	FCabLaneTrip Trip() const { return { Last, { Line, bForwards }, { Next, bNextForwards } }; }
	// Up a slope the nose points along it. Straight up or down it stays level, as the player's does
	CABTRAFFIC_API FVector Nose() const;
	FVector Velocity() const { return Driver == ECabDriver::Flying || Driver == ECabDriver::Local ? Way * SpeedMs : Thrown; }
};

// One player's cab, or anything else that traffic should not fly into.
struct FCabTrafficWatcher
{
	FVector Place = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	FVector Ahead = FVector::ForwardVector;
	FVector SizeM = FVector(5, 2, 2);
	bool bPlayer = true; // Traffic exists around players only
	bool bSiren = false; // Pulled aside for
	bool bHonks = false;
};

struct FCabTrafficEvent
{
	enum class EKind : uint8 { Horn, NearMiss, Wreck } Kind = EKind::Horn;
	int32 Vehicle = 0;
	int32 Watcher = 0;
};

// The vehicles that fly along the official lines around the players. docs/gameplay/traffic-police-and-gps.md, Traffic.
// It knows nothing of the world. The same seed gives the same traffic.
class CABTRAFFIC_API FCabTrafficModel
{
public:
	FCabTrafficModel(const FCabTrafficNumbers& InNumbers, int32 Seed) : Numbers(InNumbers), Random(Seed) {}

	void Step(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, double Seconds, TArray<FCabTrafficEvent>& Events);

	const TArray<FCabTrafficVehicle>& Vehicles() const { return All; }
	const FCabTrafficNumbers& Tuned() const { return Numbers; }
	const FCabTrafficVehicle* Find(int32 Id) const { return All.FindByPredicate([Id](const FCabTrafficVehicle& One) { return One.Id == Id; }); }
	// Something hit it. Push is what it gets, in metres a second.
	// How much of its length has gone, for the picture.
	double CrumpledNow(const FCabTrafficVehicle& V) const;
	// Share is how much of that speed the two go on with together.
	void Hit(int32 Id, const FVector& Push, double Share = 0.5);
	// Stops every engine around a place. How many.
	int32 Stall(const FVector& Place, double ReachM, double Seconds);
	// Pushed along by something that keeps touching it.
	void Shove(int32 Id, const FVector& Push, double Share);
	double WeightOf(const FCabTrafficVehicle& V) const { const FVector& S = Numbers.Kinds[V.Kind].SizeM; return S.X * S.Y * S.Z; }
	// Buildings, for vehicles that are thrown: how much of the way is free, and the wall. Without it nothing is in the way.
	TFunction<double(const FVector& From, const FVector& To, const FVector& SizeM, const FVector& Way, FVector& OutNormal)> Sweep;
	// The parking garages that they come from and go to. May be empty.
	TArray<FCabMouth> Mouths;
	// Where they let somebody out, or pick somebody up
	TArray<FCabLedge> Ledges;
	// Puts traffic everywhere around the players at once, except close to them. For the start and after a teleport.
	void Fill(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers);
	void Clear() { All.Reset(); }
	// Puts one vehicle at a spot, as tests and missions do. Its ID.
	int32 Put(const FCabRouteNetwork& Network, int32 Kind, int32 Line, bool bForwards, double AlongM, int32 Row = 0);

private:
	FCabTrafficNumbers Numbers;
	FRandomStream Random;
	TArray<FCabTrafficVehicle> All;
	int32 LastId = 0;
	bool bFilled = false;
	double SpawnS = 0;
	double LeaveS = 0;
	TArray<int32> MouthsNear, LedgesNear; // Of a player
	// Beside that ledge, the way that it flies there. False if somebody else has it, or is on the way
	bool SpotAt(const FCabLedge& Ledge, const FVector& Going, const FVector& SizeM, FVector& OutPlace, FVector& OutWay) const;
	double MouthsS = 0;       // Until they are looked up again
	double FillS = 0; // Just after the start, or a jump, locals may appear anywhere
	int32 WantNow = 0;

	void Spawn(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, double NearestM, double FurthestM, int32 Most);
	void Throw(FCabTrafficVehicle& V, double Seconds, TArray<FCabTrafficEvent>& Events);
	// People who go home, to work or to the shops. docs/gameplay/traffic-police-and-gps.md, Outside the lanes
	void StepLocals(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, double Seconds);
	void StepLocal(const FCabRouteNetwork& Network, FCabTrafficVehicle& V, const TArray<FCabTrafficWatcher>& Watchers, double Seconds);
	// A place beside a wall that can be reached from there, and which way it lies
	bool FindDoor(const FCabRouteNetwork& Network, const FVector& From, const FVector& Way, const FVector& SizeM, FVector& OutPlace, FVector& OutWay);
	bool GoTo(FCabTrafficVehicle& V, const FVector& Place, const FVector& Way, const FVector* Mouth = nullptr);
	bool GoIn(FCabTrafficVehicle& V);
	void ComeOut(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, int32 Have, double Seconds);
	bool GoToDoor(const FCabRouteNetwork& Network, FCabTrafficVehicle& V);
	bool GoToLane(const FCabRouteNetwork& Network, FCabTrafficVehicle& V, const FVector* Mouth = nullptr);
	// Who queues with whom
	int32 LaneKey(const FCabRouteNetwork& Network, int32 Line, bool bForwards, int32 Row) const { return Line * 4 + (bForwards ? 0 : 1) + (Network.Lines()[Line].Rows > 1 ? Row * 2 : 0); }
	void ChooseNext(const FCabRouteNetwork& Network, FCabTrafficVehicle& One, int32 Avoid = INDEX_NONE);
	int32 KindFor(const FString& Layer);
	bool Belongs(int32 Kind, const FString& Layer) const;
	// Where it goes next: out from home, and then nearly always back.
	void NewGoal(const FCabRouteNetwork& Network, FCabTrafficVehicle& One);
	int32 PlaceIn(const FCabRouteNetwork& Network, int32 Kind, const TMap<FString, double>& Layers);
	TMap<FString, TArray<int32>> PlacesOf; // The points of each layer
	int32 PlacesFor = 0;
	// Seconds to Goal from every point, by the official lines. Worked out once for each goal
	const TArray<double>& SecondsTo(const FCabRouteNetwork& Network, int32 Goal);
	TMap<int32, TArray<double>> Ways;
	int32 WaysFor = -1; // The state of the network that they are for
	TMap<int32, int32> Heading; // How many are on their way to each line and way, as those in front of its entrance
	static double LengthOf(const FCabRouteNetwork& Network, int32 Line) { return Network.Lines()[Line].Path.LengthM(); }
	static FVector Spot(const FCabRouteNetwork& Network, int32 Line, bool bForwards, double AlongM, FVector& OutWay);
};
