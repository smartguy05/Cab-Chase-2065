#pragma once

#include "CoreMinimal.h"

class FCabContent;
struct FCabCab;

// The six places where a cab can be hurt. docs/gameplay/gameplay-systems.md, Visible damage.
enum class ECabArea : uint8 { Front, Rear, Left, Right, Roof, Underside, Count };

namespace CabDamage
{
	constexpr int32 Areas = (int32)ECabArea::Count;
	// As in the names of the damage shapes of the models: front, rear, left, right, roof, underside.
	CABDAMAGE_API const TCHAR* Name(ECabArea Area);
	// Where something hits, from its direction as the cab sees it: X ahead, Y to the right, Z up.
	CABDAMAGE_API ECabArea AreaFor(const FVector& TowardsHit);
}

// What a cab's health does to it, from one row of damage.stages in tuning.json.
struct FCabDamageStage
{
	double FromHealth = 0;
	int32 LowProfile = 0;
	double BoostRefillTimes = 1; // The boost takes this many times as long to come back
	double PullDegS = 0;         // The cab turns this much by itself, towards its worse side
};

struct CABDAMAGE_API FCabDamageNumbers
{
	struct FBand { double FromKmh = 0, ToKmh = 0, FromPercent = 0, ToPercent = 0; };
	struct FShape { const TCHAR* Name = TEXT(""); double From = 0, Full = 0; bool bSidesOnly = false; };

	TArray<FBand> Bands;
	double CapPercent = 0;      // The most one crash can do, before Toughness
	double GivesWay = 1;        // The share of the damage when the other thing can be pushed
	double SameCrashS = 0;      // Hits this soon after the first are part of the same crash
	double ScrapePerS = 0;
	double ScrapeFromKmh = 0;   // Slower than this along a wall does nothing
	double Taken = 1;           // Toughness and difficulty together
	double WreckedS = 0;        // How long the explosion is looked at before the cab is put back
	double BackS = 0;           // It comes back where it was this long before
	double BackRoomM = 0;       // with this much room on every side
	TArray<FCabDamageStage> Stages; // From the best health down
	TArray<FShape> Shapes;

	// False, with the reason, if the cab or one of its numbers is missing.
	// The name in tuning.json of what the player set
	static FStringView Hardness(double Set) { return Set < 0.5 ? TEXTVIEW("easy") : Set > 1.5 ? TEXTVIEW("hard") : TEXTVIEW("standard"); }
	static bool Read(const FCabContent& Content, FStringView CabId, FStringView Difficulty, FCabDamageNumbers& Out, FString& OutProblem);
	static bool Read(const FCabContent& Content, const FCabCab& Cab, FStringView Difficulty, FCabDamageNumbers& Out, FString& OutProblem);

	// What a crash costs before Toughness, from the part of the speed going into the surface.
	double Percent(double IntoKmh) const;
};

// How hurt one cab is, and where. It knows nothing of the world.
class CABDAMAGE_API FCabDamageModel
{
public:
	explicit FCabDamageModel(const FCabDamageNumbers& InNumbers) : Tuned(InNumbers) {}

	const FCabDamageNumbers& Numbers() const { return Tuned; }
	// Keeps the damage, as when a cab is swapped in the debug menu.
	void SetNumbers(const FCabDamageNumbers& InNumbers) { Tuned = InNumbers; }

	double Health() const { return HealthNow; } // 0 to 100
	bool IsWrecked() const { return HealthNow <= 0; }
	// 90 or more counts as unscratched.
	bool IsUnscratched() const { return Tuned.Stages.Num() > 0 && HealthNow >= Tuned.Stages[0].FromHealth; }
	double At(ECabArea Area) const { return Hurt[(int32)Area]; } // Percent of damage that landed there
	const FCabDamageStage& Stage() const;
	// Degrees a second that the cab turns by itself. Right is positive.
	double Pull() const;

	// Time goes by, so that the next hit can be a new crash.
	void Pass(double Seconds);
	// Something round the cab takes this share of each hit, until it has taken Most. It is back BackS after the last hit. 0 is none.
	void SetShield(double Most, double Takes, double BackS);
	bool HasShield() const { return ShieldMost > 0; }
	double ShieldShare() const { return ShieldMost > 0 ? ShieldNow / ShieldMost : 0; } // From 0 to 1
	// A crash is still going on, so another hit is part of it.
	bool IsCrashing() const { return CrashLeftS > 0; }

	// Both return the percent of health lost. A crash costs as much as its hardest hit, however many it has.
	// Something that gives way hurts less than a wall.
	double Crash(double IntoKmh, ECabArea Area, bool bGivesWay = false);
	double Scrape(double Seconds, double AlongKmh, ECabArea Area);
	// Damage that Toughness has nothing to do with, as from a test or an accessory.
	double Take(double Percent, ECabArea Area);
	// Back up to this health, everywhere alike. Never makes it worse.
	void RepairTo(double Health);

	// Every damage shape of the model and how far it is on, from 0 to 1, such as front_Dent.
	void ForEachShape(TFunctionRef<void(FName Shape, double Weight)> Do) const;

private:
	FCabDamageNumbers Tuned;
	double HealthNow = 100;
	double CrashLeftS = 0;
	double ShieldMost = 0, ShieldTakes = 0, ShieldBackS = 0, ShieldNow = 0, UnhurtS = 0;
	double Shielded(double Percent);
	double CrashCost = 0; // Of the crash that is going on, before Toughness
	double Hurt[CabDamage::Areas] = {};
};
