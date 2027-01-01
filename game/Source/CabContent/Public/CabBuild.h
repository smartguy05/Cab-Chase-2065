#pragma once

#include "CabContent.h"

// How a cab is painted, by the names in tuning.json, paint. Empty means as it came.
struct CABCONTENT_API FCabLook
{
	FString Main;
	FString Second;
	FString Finish;
	FString Pattern; // In the second colour, over the first
	FString Glow;    // A colour, under the cab
	FString Horn;
	FString Trail;   // What a boost leaves behind
	FString Sign;    // What the roof sign says: a name, or their own words after an =
	struct FPart { const TCHAR* Name; FString FCabLook::* Is; };
	static TConstArrayView<FPart> Parts(); // With their names in a save
	bool operator==(const FCabLook& Other) const;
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

struct FCabPattern { int32 Kind = 0; double SizeCm = 0; }; // The kinds are in tools/import_vehicles.py

// What a boost leaves behind: a line for each colour, or paper if it has bits.
struct FCabTrail
{
	TArray<FLinearColor> Colours;
	double WideM = 0;
	double ApartM = 0;   // From line to line, or how wide the paper flies
	double LastsS = 1;
	double Glow = 0;
	double BitsPerS = 0;
	bool bTakesGlow = false; // The colour of the underglow, if there is one
	bool bNarrows = false;   // The lines come together as they fade, so that no gap shows between them
};

// Where the letters of a roof sign go, in metres from the middle of the model on the ground.
struct FCabSignBoard { double FrontM = 0, BackM = 0, UpM = 0, WideM = 0, HighM = 0; };

// Chords that follow each other for as long as a horn is held.
struct FCabTune
{
	TArray<double> Low, High; // In hertz
	double EachS = 1;
	double LengthS() const { return Low.Num() * EachS; }
};

namespace CabPaint
{
	// Those that anybody can buy, in the order of the file, and those that are earned where Open says yes to where they come from.
	using FOpen = TFunctionRef<bool(const FString& From)>;
	CABCONTENT_API bool Nobody(const FString& From);
	CABCONTENT_API TArray<FString> Colours(const FCabContent& Content, FOpen Open = Nobody);
	CABCONTENT_API TArray<FString> Finishes(const FCabContent& Content, FOpen Open = Nobody);
	CABCONTENT_API TArray<FString> Patterns(const FCabContent& Content, FOpen Open = Nobody);
	CABCONTENT_API TArray<FString> Horns(const FCabContent& Content, FOpen Open = Nobody);
	CABCONTENT_API TArray<FString> Trails(const FCabContent& Content, FOpen Open = Nobody);
	// achievement:ID, fare:ID or reputation:FACTION:N, or empty for one that is for sale
	CABCONTENT_API FString From(const FCabContent& Content, const FString& Id);
	// Unset for one that does not exist, as from a pack that was removed.
	CABCONTENT_API TOptional<FLinearColor> Colour(const FCabContent& Content, const FString& Id);
	CABCONTENT_API TOptional<FCabFinish> Finish(const FCabContent& Content, const FString& Id);
	CABCONTENT_API TOptional<FCabPattern> Pattern(const FCabContent& Content, const FString& Id);
	CABCONTENT_API TOptional<FCabTrail> Trail(const FCabContent& Content, const FString& Id);
	CABCONTENT_API TOptional<FCabTrail> TrailIn(const FCabContent& Content, const FString& Path); // By where it is in tuning.json
	// Signs are for everybody from some rank on, so they are no list of things to earn
	CABCONTENT_API TArray<FString> Signs(const FCabContent& Content, FOpen Open = Nobody);
	CABCONTENT_API FString SignsFrom(const FCabContent& Content);
	CABCONTENT_API int32 SignLetters(const FCabContent& Content);
	CABCONTENT_API FString SignAlphabet(const FCabContent& Content);
	// Their own words as they are kept: capitals that a sign has, no more than fit, and nothing at the ends. Empty for no words
	CABCONTENT_API FString OwnSign(const FCabContent& Content, const FString& Words);
	CABCONTENT_API bool IsOwnSign(const FString& Sign);
	// What stands on the roof. That of the company for a sign that does not exist
	CABCONTENT_API FString SignWords(const FCabContent& Content, const FString& Sign);
	CABCONTENT_API TOptional<FCabSignBoard> SignBoard(const FCabContent& Content, const FString& CabId);
	CABCONTENT_API TOptional<FCabTune> Horn(const FCabContent& Content, const FString& Id);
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
