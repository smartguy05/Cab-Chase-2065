#pragma once

#include "CabContent.h"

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
