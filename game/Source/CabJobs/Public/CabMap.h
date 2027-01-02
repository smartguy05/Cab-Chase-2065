#pragma once

#include "CabProgress.h"
#include "InputCoreTypes.h"

class FCabContent;
class FCabRouteNetwork;

struct FCabMapNumbers
{
	int32 StopsMost = 0;
	double ArrivedM = 0;      // From a stop, in any direction
	double SnapM = 0;         // A marker this close to a road is put on it
	double HidingWithinM = 0; // A hiding place this close is found
	FVector RoomM = FVector::ZeroVector; // Of an open parking garage. Being inside finds it
	double ShortcutShare = 0; // As much of a shortcut has to be flown to find it
	double PickPixels = 0;    // How near the pointer has to be to a place
	double ZoomLeast = 0;     // Pixels for each metre
	double ZoomMost = 0;
	double ZoomFirst = 0;
	double NamesFrom = 0;     // Smaller places show from this zoom on
	double MovePixels = 0;    // In a second
	double ZoomTimes = 0;     // In a second

	static CABJOBS_API bool Read(const FCabContent& Content, FCabMapNumbers& Out, FString& OutProblem);
};

// Where the GPS leads next: the player's own stops first, one by one, then the job. gameplay-systems.md, City map.
class CABJOBS_API FCabStops
{
public:
	enum class EDo { Nothing, Go, Job, Nowhere };

	// Go leads to the first of Stops. Reached is the name of one that the cab just came to, which is no longer in Stops.
	EDo Step(TArray<FCabStop>& Stops, const FVector& Cab, bool bJob, const FCabMapNumbers& Numbers, FString& Reached);
	// Something else took the GPS.
	void Forget() { To.Reset(); }

private:
	FString To;
};

// Driver rank 12: where a cab stands that starts at a passenger stop. exploration-and-progress.md, Driver rank.
namespace CabStarts
{
	// Where cabs hover for that stop, along its edge like at a kerb, or looking out of its garage. False if it is no passenger stop.
	CABJOBS_API bool At(const FCabContent& Content, const FString& Stop, FVector& Place, double& Heading);
}

// Notices the ways that are on no GPS, while the cab flies through them.
class CABJOBS_API FCabShortcuts
{
public:
	// The line that was found now, or INDEX_NONE.
	int32 Step(const FCabRouteNetwork& Network, const FVector& Cab, const FCabMapNumbers& Numbers);

private:
	int32 Line = INDEX_NONE;
	double FromM = 0, ToM = 0;
};

enum class ECabMapKind : uint8 { Garage, Goal, Job, Hiding, Booth, Parking, Hint, Stop, Landmark, LiftUp, LiftDown, Chute, Freight, Marker };

struct FCabMapPlace
{
	FString Id;
	FString Name;
	FString Layer;
	FVector Place = FVector::ZeroVector;
	ECabMapKind Kind = ECabMapKind::Stop;
	int32 Job = -1; // On the board
	bool IsLift() const { return Kind == ECabMapKind::LiftUp || Kind == ECabMapKind::LiftDown; }
	bool IsSmall() const { return Kind == ECabMapKind::Stop || Kind == ECabMapKind::Landmark; }
};

struct FCabMapLayer
{
	FString Id;
	FString Name;
	double LowM = 0;
	double HighM = 0;
	double LaneM = 0; // Where its roads are, or its middle if it has none
};

struct FCabMapChoice
{
	enum class EKind : uint8 { Go, Add, Garage, Tow, Jobs, Clear, Back };
	EKind Kind = EKind::Back;
	FCabMapPlace Place; // For Go, Add and Tow
};

// The rules of the city map, without drawing anything. North is up. Always the same keys, like the pause screen.
class CABJOBS_API FCabMapMenu
{
public:
	FCabMapMenu(const FCabMapNumbers& InNumbers, const FCabRouteNetwork& InNetwork, TArray<FCabMapLayer> InLayers, TArray<FCabMapPlace> InPlaces, const FVector& Cab, TSet<FKey> InOwnKeys);

	// Pixels are counted from the middle of the map, x to the right and y down.
	FVector2D ToPixels(const FVector& Place) const { return FVector2D(Place.X - Centre.X, Centre.Y - Place.Y) * Zoom; }
	FVector2D ToMetres(const FVector2D& Pixels) const { return FVector2D(Centre.X + Pixels.X / Zoom, Centre.Y - Pixels.Y / Zoom); }

	const TArray<FCabMapLayer>& Layers() const { return LayerList; }
	const TArray<FCabMapPlace>& Places() const { return PlaceList; }
	// The ones worth a row of their own, the nearest first. Small ones are not, nor lifts that begin on another level.
	const TArray<int32>& Listed() const { return RowList; }
	int32 Layer() const { return Shown; }
	double Scale() const { return Zoom; }
	FVector2D Pointer() const { return At; }
	bool OnGamepad() const { return bGamepad; }
	void SetGamepad(bool bIs) { bGamepad = bIs; } // What they flew with until now, or the keys of the keyboard are shown to a gamepad
	bool IsSeen(const FCabMapPlace& One) const { return One.Layer == LayerList[Shown].Id && (!One.IsSmall() || Zoom >= Numbers.NamesFrom); }
	// The place under the pointer, or null.
	const FCabMapPlace* Under() const;
	// That, or a marker at the pointer.
	FCabMapPlace Picked() const;

	void Down(FKey Key, bool bRepeat = false);
	void Up(FKey Key) { Held.Remove(Key); }
	void Axis(FKey Key, double Value);
	void Point(const FVector2D& Pixels) { At = Pixels; bGamepad = false; }
	void Drag(const FVector2D& Pixels) { Move(FVector2D(-Pixels.X, -Pixels.Y)); }
	void Wheel(double Notches) { ZoomBy(FMath::Pow(1.25, Notches)); }
	void Click(bool bAdd);
	void ClickRow(int32 Row);
	void ClickLayer(int32 Which) { Shown = FMath::Clamp(Which, 0, LayerList.Num() - 1); }
	void Tick(double Seconds);
	void ReleaseAll() { Held.Reset(); Stick = FVector2D::ZeroVector; ZoomStick = 0; }
	// What was chosen, once every key is up, or the game would take the end of the press as its own.
	TOptional<FCabMapChoice> Next();

private:
	FCabMapNumbers Numbers;
	const FCabRouteNetwork& Network;
	TArray<FCabMapLayer> LayerList;
	TArray<FCabMapPlace> PlaceList;
	TArray<int32> RowList;
	TSet<FKey> OwnKeys;
	TSet<FKey> Held;
	int32 Shown = 0;
	int32 Row = -1;
	FVector2D Centre;
	FVector2D At = FVector2D::ZeroVector;
	double Zoom = 1;
	FVector2D Stick = FVector2D::ZeroVector;
	double ZoomStick = 0;
	bool bGamepad = false;
	TOptional<FCabMapChoice> Waiting;

	void Move(const FVector2D& Pixels);
	void ZoomBy(double Times);
	void ToRow(int32 Which);
};
