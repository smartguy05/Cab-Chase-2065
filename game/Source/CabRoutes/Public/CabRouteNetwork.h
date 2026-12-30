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
	bool bOldRoad = false; // Traffic flies there and it has lights, but neither the GPS nor the law knows it. In the Sump
	bool bOneWay = false;
	double SpeedMs = 0; // 0 for no legal speed
	double WidthM = 0;
	double HeightM = 0;
	int32 Rows = 1;  // Lanes beside each other, each way
	double RowM = 0; // and how far apart they are
	FCabPath Path;
	FBox Around = FBox(ForceInit);
	// Each way has its own height at each junction, so that roads never cross on the level. First forwards, then back; each at From, then at To
	double Rises[2][2] = { { 0, 0 }, { 0, 0 } };
	double HoldM = 0; // It keeps that height for so far from the junction,
	double EaseM = 0; // and is back at its own height this far away
	bool bShort = false; // Too short for that
	// A column between two levels: level out to it, straight up or down, and level back. Its two corners are this wide. 0 for any other line
	double ColumnTurnM = 0;
	double ColumnFromM = 0; // Where along the line it is upright,
	double ColumnToM = 0;   // up to here

	double ColumnMs = 0;    // How fast it lifts everybody there, faster than a cab can climb or dive
	double AverageMs = 0;   // Over all of it. The same as SpeedMs for any other line

	bool IsRoad() const { return bOfficial || bOldRoad; }
	// From the middle to the outer edge of the outer lane
	double HalfM() const { return WidthM / 2 + (Rows - 1) * RowM; }
	// To the right of the inner lane
	double RowAside(int32 Row) const { return FMath::Clamp(Row, 0, Rows - 1) * RowM; }
	bool IsColumn() const { return ColumnTurnM > 0; }
	double LimitMs(double AlongM) const { return IsColumn() && AlongM >= ColumnFromM && AlongM <= ColumnToM ? ColumnMs : SpeedMs; }

	// How much higher than the middle of the line one of its ways is there. AlongM is counted from From.
	CABROUTES_API double RiseM(bool bForwards, double AlongM) const;
	bool HasRise() const { return Rises[0][0] != 0 || Rises[0][1] != 0 || Rises[1][0] != 0 || Rises[1][1] != 0; }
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
	double HoldM = 0;    // See FCabRouteLine
	double EaseM = 0;
	double GentleM = 0;  // A slight bend begins this far before the corner, so that it can climb gently
};

// How high a ramp begins and ends over the middles of its two lines, if it cuts off so much of them.
using FCabRampRise = TFunction<TPair<double, double>(double CutM)>;

// A bend from one straight way into another: a part of a circle that touches both.
struct CABROUTES_API FCabRamp
{
	FVector Corner = FVector::ZeroVector;
	FVector In = FVector::ForwardVector;
	FVector Side = FVector::RightVector; // Towards where it turns
	double AngleRad = 0;
	double RadiusM = 0;
	double CutM = 0; // It begins this far before the corner, and ends as far after it
	double RiseIn = 0;
	double RiseOut = 0;

	bool IsSet() const { return RadiusM > 0; }
	double LengthM() const { return RadiusM * AngleRad; }
	FVector At(double Share, FVector* OutWay = nullptr) const;
	double Nearest(const FVector& Place, double& OutShare) const;
	static FCabRamp Make(const FVector& Corner, const FVector& In, const FVector& Out, double MostCutM, const FCabRampNumbers& Numbers, const FCabAirTest& Clear, const FCabRampRise& Rise = nullptr);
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
	FCabLaneSpot Nearest(const FVector& Place, TFunctionRef<bool(int32 Line)> Want, double WithinM = UE_DOUBLE_BIG_NUMBER, bool bFlat = false) const;
	// From the way on that side of the line, at its own height. Or with bFlat, from the middle of the line.
	FCabLaneSpot NearestOfficial(const FVector& Place, double WithinM = UE_DOUBLE_BIG_NUMBER, bool bFlat = false) const;
	const FCabRampNumbers& RampTuning() const { return RampNumbers; }
	// Lets the ramps look at the buildings. Without it they stay about inside the lanes.
	void SetAir(FCabAirTest Clear) { Air = MoveTemp(Clear); Ramps.Reset(); }
	// From the end of one line into another. Not set if they go straight on, or if the turn is too sharp.
	const FCabRamp& Ramp(const FCabLaneWay& A, const FCabLaneWay& B) const;
	double BendDeg(const FCabLaneWay& A, const FCabLaneWay& B) const;
	// Too sharp for a ramp, or closed to traffic because it would meet others there. Only for whoever has no other way.
	bool IsHard(const FCabLaneWay& A, const FCabLaneWay& B) const;
	// How far away the nearest official ramp is, of the junctions within WithinM.
	double NearestRamp(const FVector& Place, double WithinM, FVector* OutWay = nullptr) const;
	// The same for a ramp that goes about the way of Travel, in degrees, with the ways that it joins and how much of it is behind.
	// Those that Prefers wants come first.
	double NearestRampAlong(const FVector& Place, double WithinM, double Travel, double WithinDeg, TFunctionRef<bool(const FCabLaneWay&, const FCabLaneWay&)> Prefers, FCabLaneWay& OutFrom, FCabLaneWay& OutOnto, double& OutShare) const;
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
	TSet<int64> Closed; // Turns from one way into another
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
	double StartM = 0;     // Where on the line it begins, counted the way it is flown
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
