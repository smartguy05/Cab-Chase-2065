#pragma once

#include "CoreMinimal.h"

class FCabContent;

// A way in metres, as straight pieces from place to place: x east, y north, z up.
struct CABROUTES_API FCabPath
{
	TArray<FVector> Places;
	TArray<double> Along; // How far along each place is

	void Add(const FVector& Place);
	double LengthM() const { return Along.Num() ? Along.Last() : 0; }
	// Where it is after so many metres, and which way it goes there. Stays at the ends beyond them.
	FVector At(double AlongM, FVector* OutWay = nullptr) const;
	// The nearest part between two distances along it. Returns how far away that is.
	double Nearest(const FVector& Place, double& OutAlongM, double FromM = 0, double ToM = UE_DOUBLE_BIG_NUMBER) const;
};

struct FCabRoutePoint
{
	FString Id;
	FString Name;
	FString Layer;
	FString District; // Empty outside every district
	FVector Place = FVector::ZeroVector;
	TArray<int32> Lines;
};

// One line of content/map/routes.json. docs/gameplay/traffic-police-and-gps.md, The route network.
struct FCabRouteLine
{
	FString Id;
	FString Name;
	FString Kind;  // lane, ramp, shaft, alley, chute, lift, tunnel, street or tram
	FString Layer; // Of the point it starts at
	int32 From = INDEX_NONE;
	int32 To = INDEX_NONE;
	bool bOfficial = false;
	bool bOneWay = false;
	double SpeedMs = 0; // 0 for no legal speed
	double WidthM = 0;
	double HeightM = 0;
	FCabPath Path;
	FBox Around = FBox(ForceInit);

	int32 Other(int32 Point) const { return Point == From ? To : From; }
};

struct FCabLaneSpot
{
	int32 Line = INDEX_NONE;
	double AlongM = 0;
	double AwayM = UE_DOUBLE_BIG_NUMBER;
	bool IsSet() const { return Line != INDEX_NONE; }
};

// Whether a cab can fly straight from one place to the other without meeting a building. Metres.
using FCabAirTest = TFunction<bool(const FVector& From, const FVector& To)>;

// How roads join. docs/gameplay/traffic-police-and-gps.md, Ramps.
struct FCabRampNumbers
{
	double RadiusM = 0;  // As wide as this, where the buildings leave room
	double LooseM = 0;   // It may always leave the lanes by this much
	double SharpDeg = 0; // No ramp for a turn sharper than this
};

// A bend from one straight way into another: a part of a circle that touches both.
struct CABROUTES_API FCabRamp
{
	FVector Corner = FVector::ZeroVector;
	FVector In = FVector::ForwardVector;
	FVector Side = FVector::RightVector; // Towards where it turns
	double AngleRad = 0;
	double RadiusM = 0;
	double CutM = 0; // It begins this far before the corner, and ends as far after it

	bool IsSet() const { return RadiusM > 0; }
	double LengthM() const { return RadiusM * AngleRad; }
	FVector At(double Share, FVector* OutWay = nullptr) const;
	double Nearest(const FVector& Place, double& OutShare) const;
	static FCabRamp Make(const FVector& Corner, const FVector& In, const FVector& Out, double MostCutM, const FCabRampNumbers& Numbers, const FCabAirTest& Clear);
};

// A line, and which way along it.
struct FCabLaneWay
{
	int32 Line = INDEX_NONE;
	bool bForwards = true;
	bool IsSet() const { return Line != INDEX_NONE; }
};

// The hidden network that traffic flies along, the GPS searches and the police plan with. It belongs to no player.
// What is open can change during play. Everything else stays as it was read.
class CABROUTES_API FCabRouteNetwork
{
public:
	// False, with the reason, if the map or one of the numbers is missing.
	static bool Read(const FCabContent& Content, FCabRouteNetwork& Out, FString& OutProblem);

	const TArray<FCabRoutePoint>& Points() const { return PointList; }
	const TArray<FCabRouteLine>& Lines() const { return LineList; }
	int32 FindPoint(FStringView Id) const;
	int32 FindLine(FStringView Id) const;

	bool IsOpen(int32 Line) const { return Open[Line]; }
	void SetOpen(int32 Line, bool bOpen) { if (Open.IsValidIndex(Line)) { Open[Line] = bOpen; ++Changes; } }
	// Goes up whenever something opens or shuts, so that whoever keeps a route knows to look again.
	int32 Version() const { return Changes; }

	// Only lines within WithinM are looked at. Not set if there is none.
	FCabLaneSpot Nearest(const FVector& Place, TFunctionRef<bool(int32 Line)> Want, double WithinM = UE_DOUBLE_BIG_NUMBER) const;
	FCabLaneSpot NearestOfficial(const FVector& Place, double WithinM = UE_DOUBLE_BIG_NUMBER) const;
	const FCabRampNumbers& RampTuning() const { return RampNumbers; }
	// Lets the ramps look at the buildings. Without it they stay about inside the lanes.
	void SetAir(FCabAirTest Clear) { Air = MoveTemp(Clear); Ramps.Reset(); }
	// From the end of one line into another. Not set if they go straight on, or if the turn is too sharp.
	const FCabRamp& Ramp(const FCabLaneWay& A, const FCabLaneWay& B) const;
	double BendDeg(const FCabLaneWay& A, const FCabLaneWay& B) const;
	// How far away the nearest official ramp is, of the junctions within WithinM.
	double NearestRamp(const FVector& Place, double WithinM, FVector* OutWay = nullptr) const;
	// Halo, glassline, middles, shade or sump.
	FString LayerAt(double HeightM) const;

private:
	TArray<FCabRoutePoint> PointList;
	TArray<FCabRouteLine> LineList;
	TArray<bool> Open;
	TArray<TPair<double, FString>> Layers; // The lowest metre of each, from the top down
	int32 Changes = 0;
	FCabRampNumbers RampNumbers;
	FCabAirTest Air;
	mutable TMap<int64, FCabRamp> Ramps; // Worked out when somebody asks
};

// Something to say or show on the way.
struct FCabTurn
{
	double AtM = 0;     // Along the route
	FName Say;          // turn_left, turn_right, climb_to or descend_to, as in content/script/gps.csv
	int32 Floor = 0;    // For climb_to and descend_to
};

struct FCabRouteLeg
{
	int32 Line = INDEX_NONE;
	bool bForwards = true; // From its first point to its second
	double FromM = 0;      // Along the whole route
	double ToM = 0;
};

struct FCabRoute
{
	FCabPath Path;
	TArray<double> SecondsAt; // For each place of Path, at lane speed and with the cost of turns
	TArray<FCabRouteLeg> Legs;
	TArray<FCabTurn> Turns;

	bool IsSet() const { return Path.Places.Num() > 1; } // Legs is empty if it goes straight there, without a lane
	double Seconds() const { return SecondsAt.Num() ? SecondsAt.Last() : 0; }
	double CABROUTES_API SecondsLeft(double AlongM) const;
};

// A way through the air between buildings, for the parts of a trip that have no lane. Its first place is From and its last is To.
// Empty if none is found.
CABROUTES_API TArray<FVector> CabFindAirWay(const FVector& From, const FVector& To, const FCabAirTest& Clear);

// The quickest legal way: official, open lines only, at their speed limits. docs, GPS routes.
struct CABROUTES_API FCabRouteFinder
{
	double TurnCostS = 0;
	double SharpCostS = 0;    // For a turn too sharp for a ramp
	double UTurnCostS = 0;    // For setting off against the way you face
	double TurnFromDeg = 0;   // A bend sharper than this is a turn
	double JoinWithinM = 0;   // Any lane this much further than the nearest one can be the first
	double OffLaneMs = 0;     // How fast you get along between buildings
	double StraightWithinM = 0; // A place this close is reached without a lane
	double ClimbFromM = 0;    // and a leg that ends this much higher or lower is said

	static bool Read(const FCabContent& Content, FCabRouteFinder& Out, FString& OutProblem);
	// Heading is in degrees from east towards north. With Clear, it starts on a lane ahead and goes round buildings to and from the lanes. Not set if there is no way.
	FCabRoute Find(const FCabRouteNetwork& Network, const FVector& From, TOptional<double> Heading, const FVector& To, const FCabAirTest& Clear = nullptr) const;
};
