#pragma once

#include "CabContent.h"

// How a cab is painted, by the names in tuning.json, paint. Empty means as it came.
struct FCabLook
{
	FString Main;
	FString Second;
	FString Finish;
	bool operator==(const FCabLook& Other) const { return Main.Equals(Other.Main) && Second.Equals(Other.Second) && Finish.Equals(Other.Finish); }
};

struct FCabFinish
{
	double Metal = 0;
	double Rough = 0;
	double Rust = 0;     // How much of it, from 0 to 1
	double Shift = 0;    // How far it goes to another colour when seen from the side, from 0 to 1
	double ShiftDeg = 0; // To which one, around the colour circle
	double Pale = 0;     // And how pale that one is
};

namespace CabPaint
{
	// Those that can be bought, in the order of the file.
	CABCONTENT_API TArray<FString> Colours(const FCabContent& Content);
	CABCONTENT_API TArray<FString> Finishes(const FCabContent& Content);
	// Unset for one that does not exist, as from a pack that was removed.
	CABCONTENT_API TOptional<FLinearColor> Colour(const FCabContent& Content, const FString& Id);
	CABCONTENT_API TOptional<FCabFinish> Finish(const FCabContent& Content, const FString& Id);
}

// One cab as somebody has built it: which one, its upgrades and what is fitted. docs/gameplay/cabs-and-garage.md.
struct CABCONTENT_API FCabBuild
{
	static constexpr int32 Stats = 5; // The first tracks each raise one stat
	static constexpr int32 LaneKeeper = 5;
	static constexpr int32 Tracks = 6;
	// engine, thrusters, vanes, plating, muffling and lanes, as in text.csv.
	static const TCHAR* TrackName(int32 Track);

	FString Cab;
	int32 Tiers[Tracks] = {}; // 0 to 3 each
	int32 ExtraSlots = 0;
	TArray<FString> Fitted;   // Accessories
	FCabLook Look;

	static FCabBuild Stock(const FString& CabId) { FCabBuild Made; Made.Cab = CabId; return Made; }
	int32 Slots(const FCabCab& Kind) const { return FMath::Min(Kind.SlotsMax, Kind.SlotsStart + ExtraSlots); }
};

// What that comes to: the stats of the cab, and whatever else its parts change.
struct CABCONTENT_API FCabBuilt
{
	FCabCab Cab; // Stats from 1 to 10, with everything added
	int32 LaneTier = 0; // How good its lane assist is, from 0 to 3

	// False if there is no such cab. Parts that no longer exist, as from a pack that was removed, count for nothing.
	static bool Read(const FCabContent& Content, const FCabBuild& Build, FCabBuilt& Out, FString& OutProblem);
	// systems-reference.md, Accessories and damage: what is added comes first, then the percentages once.
	double Changed(FStringView Effect, double Usual) const;

private:
	struct FChange { FString Effect; double Add = 0; double Share = 0; };
	TArray<FChange> Changes;
	void Take(const FString& Effects);
};
