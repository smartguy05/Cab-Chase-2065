#pragma once

#include "CabBuild.h"

// A cab that somebody owns.
struct FCabOwned
{
	FCabBuild Build;
	TArray<double> Damage; // Percent for each area of the cab. Empty if there is none

	double Health() const { double Lost = 0; for (const double One : Damage) { Lost += One; } return FMath::Clamp(100 - Lost, 0.0, 100.0); }
};

// Everything the game remembers of one player. It knows nothing of the world or of files.
// docs/production/technical-plan.md, Saves.
class CABPROGRESS_API FCabProgress
{
public:
	static constexpr int32 Version = 1;

	int32 Marks = 0;
	int32 Experience = 0;
	int32 JobsDone = 0;
	double PlayedS = 0;
	TArray<FCabOwned> Cabs;
	FString Driving;             // Which of them
	TArray<FString> Accessories; // Owned, fitted or not

	// A new game: the cab that costs nothing, and no marks.
	static FCabProgress New(const FCabContent& Content);

	FCabOwned* Cab(const FString& Id) { return Cabs.FindByPredicate([&](const FCabOwned& One) { return One.Build.Cab.Equals(Id); }); }
	const FCabOwned* Cab(const FString& Id) const { return const_cast<FCabProgress*>(this)->Cab(Id); }
	FCabOwned* Mine() { return Cab(Driving); }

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

	CABPROGRESS_API int32 UpgradeCost(const FCabContent& Content, const FCabBuild& Build, int32 Track); // Below 0 if there is no further tier
	CABPROGRESS_API ENo Upgrade(const FCabContent& Content, FCabProgress& Me, int32 Track);
	CABPROGRESS_API int32 SlotCost(const FCabContent& Content);
	CABPROGRESS_API ENo BuySlot(const FCabContent& Content, FCabProgress& Me);
	CABPROGRESS_API ENo BuyCab(const FCabContent& Content, FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo Drive(FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo BuyAccessory(const FCabContent& Content, FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo Fit(const FCabContent& Content, FCabProgress& Me, const FString& Id);
	CABPROGRESS_API ENo TakeOff(FCabProgress& Me, const FString& Id);
	CABPROGRESS_API int32 RepairCost(const FCabContent& Content, const FCabOwned& Cab);
	CABPROGRESS_API ENo Repair(const FCabContent& Content, FCabProgress& Me);
	// One price for any change of paint. Done if it looks like that already.
	CABPROGRESS_API int32 RepaintCost(const FCabContent& Content);
	CABPROGRESS_API ENo Repaint(const FCabContent& Content, FCabProgress& Me, const FCabLook& Look);
	// Only what is always for sale. Reputation, missions and rank open the rest once those are built.
	CABPROGRESS_API bool IsOpen(const FString& Unlock);
}
