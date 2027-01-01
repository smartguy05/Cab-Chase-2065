#pragma once

#include "CoreMinimal.h"

class FCabContent;
struct FCabGreyBlock;

// How much of what hangs on the towers of one layer. docs/world/city.md, How each layer looks.
struct FCabLayerLook
{
	using FMix = TArray<TPair<FName, double>>; // What, and how common it is or how likely
	double LowM = 0, HighM = 0;
	FMix Panels, Fronts, Extras, Roofs;
	double PanelShare = 0, FrontShare = 0;
	double RoofEveryM2 = 0;
	double BoardShare = 0, BoardBroken = 0, BoardDead = 0;
	double BoardLowM = 0, BoardHighM = 0;
	FMix Trees;
	double RoofGardens = 0; // The share of roofs with one
	double LiftEveryM = 0; // Beside the lifts, or 0 for none
	TArray<int32> Adverts; // The ones that hang here
};

struct CABGREY_API FCabCityLookNumbers
{
	TArray<FCabLayerLook> Layers; // From the bottom up
	double PanelWideM = 0, PanelHighM = 0, PanelOutM = 0, PanelOpenM = 0, PieceOpenM = 0;
	double BoardsOpenM = 0, BoardSlotM = 0;
	// The upright part of a way between two layers, with adverts that hover round it
	struct FLift { FVector Foot; double TopZ = 0; double Yaw = 0; };
	TArray<FLift> Lifts;
	double TreeEveryM2 = 0, TreeApartM = 0, ShrubEveryM2 = 0, BedEveryM2 = 0, BenchEveryM2 = 0, TuftEveryM2 = 0, IvyShare = 0;
	double LiftAwayM = 0, LiftEndsM = 0, LiftLongM = 0;
	struct FAdvert { FName Id; bool bWide = true; };
	TArray<FAdvert> Adverts;
	struct FArea { FBox Around; double Share = 0; };
	// The murals to collect, each on a wall that nothing else may cover. Picture is its number on the sheet, from 0
	struct FMural { FVector Place; double Yaw = 0; int32 Picture = 0; };
	TArray<FMural> Murals;
	double MuralM = 0;
	// The mouths of parking garages need the same, by the square of the map that they are in
	TMap<FIntPoint, TArray<FMural>> Mouths;
	double MouthWideM = 0, MouthHighM = 0, RoomDeepM = 0, RoomHighM = 0; // Picture is 1 where a mouth is open
	bool IsOnMural(const FVector& At, double MoreM) const; // Or on such a mouth, or beside such a pipe
	// Pipes that cabs fly in run close along the walls, so nothing may stick out there
	struct FTube { TArray<FVector> Places; double AwayM = 0; };
	TArray<FTube> Tubes;
	struct FClear { FVector Middle, Half; double Yaw = 0; };
	TArray<FClear> Clear; // Rooms that an alley goes through, and zigzags with walls of their own
	TMap<FIntPoint, TArray<int32>> ClearNear; // Which of them are near, by squares
	TArray<FArea> BoardsIn; // Districts with more billboards than their layer
	// A district whose walls have a pattern of their own, repeated along the wall and upwards, one bay wide and one floor high each
	struct FStyle
	{
		FBox Around;
		double Share = 0; // Of the walls. The rest looks like its layer
		TArray<TArray<TArray<TArray<FName>>>> Rows; // Floor, bay, all that hangs there, and which of these it may be
	};
	TArray<FStyle> Styles;
	static constexpr int32 StyleFloors = 12; // A stretch of wall with a pattern is that high
	TMap<FName, FVector2D> Shifts; // To the right and outwards, in metres
	int32 Heaps = 0, HeapLow = 0, HeapHigh = 0, Loose = 0;
	double HeapM = 0, Wrecks = 0;
	FCabLayerLook::FMix Litter;
	TArray<FName> WrecksOf;

	static bool Read(const FCabContent& Content, FCabCityLookNumbers& Out, FString& OutProblem);
	const FCabLayerLook* LayerAt(double Z) const;
};

struct FCabBillboard
{
	int32 Advert = 0;
	FVector Place = FVector::ZeroVector; // The middle, in metres
	double Yaw = 0;                      // Where it faces, in degrees from east towards north
	double WideM = 0, HighM = 0;
	int32 State = 0;                     // 0 works, 1 half broken, 2 dead
	float Seed = 0;
};

// Works out what hangs on every tower: windows, balconies, pipes, billboards and litter. The same city each time.
// It knows only the plain boxes. Nothing is put where another box is in the way. Safe to ask from any thread once made.
class CABGREY_API FCabCityLook
{
public:
	FCabCityLook(const FCabCityLookNumbers& InNumbers, const TArray<FCabGreyBlock>& InBlocks);

	// What stands in one part of the city, by the name of the piece. In Unreal's measurements.
	TMap<FName, TArray<FTransform>> PiecesIn(const FBox& Part) const;
	const TArray<FCabBillboard>& Billboards() const { return Boards; }
	// Everything that grows on the parks between the towers and on roofs, in Unreal's measurements. lawn is the grass of a roof, as boxes
	TMap<FName, TArray<FTransform>> Greenery() const;
	const FCabCityLookNumbers& Tuned() const { return Numbers; }
	bool IsBlocked(const FVector& Place) const;
	// What a wall's material needs to know: its width both ways, a number of its own, and 1 for a loose wall.
	static TArray<float, TInlineAllocator<4>> WallData(const FCabGreyBlock& Block);
	// Small blocks that touch are one building, so they get one colour. A stack of thin ones was striped like a deck chair
	static void PaintAlike(TArray<FCabGreyBlock>& All);

private:
	FCabCityLookNumbers Numbers;
	TArray<FCabGreyBlock> Blocks;
	TMap<FIntPoint, TArray<int32>> Near;
	TArray<FCabBillboard> Boards;
	TMap<FIntPoint, TArray<int32>> BoardsNear;

	struct FFace { FVector Middle; FVector2D Out, Right; double WideM = 0; double Yaw = 0; };
	static FFace FaceOf(const FCabGreyBlock& Block, int32 Which);
	bool IsOpen(const FFace& Face, double AcrossM, double Z, double AwayM) const;
	const FCabCityLookNumbers::FStyle* StyleAt(const FCabGreyBlock& Block, int32 Which, double Z) const;
	FName PanelAt(const FCabGreyBlock& Block, const FFace& Face, int32 Which, int32 Column, int32 Row) const;
	void HangBillboards();
	void HangBesideLifts();
	bool HasGarden(const FCabGreyBlock& Block) const;
	bool IsGarageFloor(const FCabGreyBlock& Block) const; // Its top is the floor of an open garage and no roof
	void Plant(const FCabGreyBlock& Under, bool bPark, TMap<FName, TArray<FTransform>>& Out) const;
	void AddBoard(const FCabBillboard& Board);
	void Litter(const FBox& Part, TMap<FName, TArray<FTransform>>& Out) const;
};
