#pragma once

#include "CabBuild.h"

// A cab that somebody owns.
struct FCabOwned
{
	FCabBuild Build;
	FCabLook Spare;        // The paint that they are not showing. From driver rank 5
	TArray<double> Damage; // Percent for each area of the cab. Empty if there is none

	double Health() const { double Lost = 0; for (const double One : Damage) { Lost += One; } return FMath::Clamp(100 - Lost, 0.0, 100.0); }
};

// Somewhere the player told the GPS to go.
struct FCabStop
{
	FString Id;
	FString Name;
	FVector Place = FVector::ZeroVector;
};

// Everything the game remembers of one player. It knows nothing of the world or of files.
// docs/production/technical-plan.md, Saves.
class CABPROGRESS_API FCabProgress
{
public:
	static constexpr int32 Version = 2; // 1 did not count experience

	int32 Marks = 0;
	int32 Experience = 0;
	int32 JobsDone = 0;
	double PlayedS = 0;
	TArray<FCabOwned> Cabs;
	FString Driving;             // Which of them
	TArray<FString> Accessories; // Owned, fitted or not
	TMap<FString, int32> Reputation; // Of each faction, from 0 to 100
	TArray<FString> Missions;     // Those that are finished
	TArray<FString> Achievements;

	TArray<FString> Shortcuts, HidesFound, HiddenFound; // By their IDs on the map
	TArray<FString> ParkingFound; // Open parking garages, by FCabMouth::Id
	TArray<FString> Hints; // Hidden things that somebody told them about, by ID
	int32 Photos = 0; // ID that the next criminal fare begins with, because a tourist took pictures
	FString Garage; // The last one they were in, by its place on the map. The game goes on from there
	FString Favour; // Who of the help owes them one, by ID
	TArray<FString> Learned; // Prompts that they need no more, by ID
	TArray<FCabStop> Stops;                // Of the GPS, in order

	// On the way to an achievement
	int32 CleanJobs = 0;          // In a row, without being recognised
	TArray<FString> HidesUsed, Districts, Carried;

	// A new game: the cab that costs nothing, and no marks.
	static FCabProgress New(const FCabContent& Content);

	FCabOwned* Cab(const FString& Id) { return Cabs.FindByPredicate([&](const FCabOwned& One) { return One.Build.Cab.Equals(Id); }); }
	const FCabOwned* Cab(const FString& Id) const { return const_cast<FCabProgress*>(this)->Cab(Id); }
	FCabOwned* Mine() { return Cab(Driving); }

	// Going up from rank n costs n times the same amount. exploration-and-progress.md, Experience and driver rank.
	int32 Rank(const FCabContent& Content) const;
	int32 ToNextRank(const FCabContent& Content) const; // 0 at the last one
	// Every rank that this brings, one by one. What a rank gives for nothing is theirs at once.
	TArray<int32> Earn(const FCabContent& Content, int32 More);
	int32 Known(const FString& Faction) const { return Reputation.FindRef(Faction); }
	void ChangeReputation(const FString& Faction, int32 By) { if (!Faction.IsEmpty()) { Reputation.Add(Faction, FMath::Clamp(Known(Faction) + By, 0, 100)); } }

	FString ToText() const;
	enum class ERead { Good, Damaged, TooNew };
	// What this game does not know, as from a pack that was removed, is kept and written again.
	static ERead FromText(const FString& Text, const FCabContent& Content, FCabProgress& Out);

private:
	TSharedPtr<FJsonObject> Unknown; // The save as it was read
};

// What can be bought and fitted, and what it costs. Every function gives No, and changes nothing, if it is not allowed.
namespace CabGarage
{
	enum class ENo { Fine, NotThere, Poor, Owned, Locked, Full, TwoButtons, Done };

	// What they pay for something with this price, with the discount of their rank. Repairs have none.
	CABPROGRESS_API int32 Price(const FCabContent& Content, const FCabProgress& Me, int32 Full);
	CABPROGRESS_API int32 UpgradeCost(const FCabContent& Content, const FCabProgress& Me, int32 Track); // Below 0 if there is no further tier
	CABPROGRESS_API ENo Upgrade(const FCabContent& Content, FCabProgress& Me, int32 Track);
	CABPROGRESS_API int32 SlotCost(const FCabContent& Content, const FCabProgress& Me);
	CABPROGRESS_API ENo BuySlot(const FCabContent& Content, FCabProgress& Me);
	CABPROGRESS_API ENo BuyCab(const FCabContent& Content, FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo Drive(FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo BuyAccessory(const FCabContent& Content, FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo Fit(const FCabContent& Content, FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo TakeOff(FCabProgress& Me, const FString& Id);
	CABPROGRESS_API int32 RepairCost(const FCabContent& Content, const FCabOwned& Cab);
	CABPROGRESS_API ENo Repair(const FCabContent& Content, FCabProgress& Me);
	// One price for any change of paint. Done if it looks like that already.
	CABPROGRESS_API int32 RepaintCost(const FCabContent& Content, const FCabProgress& Me);
	CABPROGRESS_API ENo Repaint(const FCabContent& Content, FCabProgress& Me, const FCabLook& Look);
	// Each cab keeps two looks from the rank that brings it. Changing between them costs nothing.
	CABPROGRESS_API ENo SwapPaint(const FCabContent& Content, FCabProgress& Me);
	// The rank that brings something, as it is called in rank_rewards. 0 if none does.
	CABPROGRESS_API int32 RankFor(const FCabContent& Content, const FString& Reward);
	CABPROGRESS_API bool HasReward(const FCabContent& Content, const FCabProgress& Me, const FString& Reward);
	// Paint, patterns and horns that are not for sale but theirs, as they are called in text.csv
	CABPROGRESS_API TArray<FString> EarnedLooks(const FCabContent& Content, const FCabProgress& Me);
	// shop, start, rank:N, mission:ID, achievement:ID, fare:ID or reputation:FACTION:N, as in cabs.csv, accessories.csv and paint.from.
	CABPROGRESS_API bool IsOpen(const FCabContent& Content, const FCabProgress& Me, const FString& Unlock);
}

// Where to look for the last few of each set of hidden things. Nothing before the rank that brings it.
namespace CabSearch
{
	struct FArea
	{
		FString Id, Set, Layer;
		FVector Centre = FVector::ZeroVector; // Not where it is, but never so far that it is outside
		double RadiusM = 0;
		int32 Floor = 0; // Only about
	};
	CABPROGRESS_API TArray<FArea> Areas(const FCabContent& Content, const FCabProgress& Me);
}
