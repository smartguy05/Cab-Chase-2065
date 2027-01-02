#pragma once

#include "CabGadgets.h"
#include "CabHeat.h"
#include "CabPawn.h"
#include "CabPoliceModel.h"
#include "Components/ActorComponent.h"
#include "CabWanted.generated.h"

class SWidget;
class UCabLaw;
class UCabWanted;

DECLARE_MULTICAST_DELEGATE_TwoParams(FCabWantedEvent, UCabWanted*, FName What);

// What counts as an offence, how to hide, and what the police know. heat.noticed and escape in tuning.json.
struct CABPOLICE_API FCabWantedNumbers
{
	double SpeedingFrom = 0, OffLaneM = 0, OffLaneS = 0, AgainstS = 0, InLaneMs = 0;
	double HideM = 0, HideMs = 0, HaulerM = 0, SteamM = 0, CrowdM = 0, CrowdMs = 0, CrowdScatterS = 0, FoundM = 0;
	FVector RoomM = FVector::ZeroVector; // Of an open parking garage: wide, high and deep
	double SteamHealthPerS = 0, SteamLeast = 0;
	double CaughtS = 0;
	double SmogM = 0;
	double SmogUnlitM = 0;  // Without headlights
	double UnlitRange = 0;
	double LaneGraceS = 0;
	double BlendM = 0, BlendOthers = 0, BlendFromShare = 0, BlendAfterS = 0, BlendRange = 0;

	static bool Read(const FCabContent& Content, FCabWantedNumbers& Out, FString& OutProblem);
};

// What a cab does in its lane that somebody could mind. Worked out without a world, so that tests can check it.
struct CABPOLICE_API FCabLaneManners
{
	bool bSpeeding = false;
	bool bAgainst = false;
	bool bLeft = false; // In this step only
	bool bOnRoad = false; // In a lane or on a ramp, at any speed. Where there are no lanes, everywhere
	bool bInLane = false; // Flying along one the right way, or a moment ago
	bool bRoams = false;  // Flying outside them, where there are lanes to use. Hovering is not roaming
	double LimitMs = 0;   // Of the lane it is in

	bool IsLawful() const { return !bSpeeding && !bAgainst && !bRoams; }
	// As calm as a ride can be. Where there are no lanes, nobody can expect one.
	bool IsOrderly() const { return IsLawful() && (bInLane || bNoLanes); }

	void Step(const FCabRouteNetwork& Network, const FCabWantedNumbers& Numbers, const FVector& Place, const FVector& Velocity, double Seconds);

private:
	double AgainstS = 0;
	double OffS = 0;
	double SinceS = 1e9; // Since it last flew along a lane
	bool bWasIn = false;
	bool bNoLanes = false;
};

// Among the traffic, at its speed, a cab is hard to pick out. escape.blend in tuning.json.
struct CABPOLICE_API FCabBlend
{
	double ForS = 0;
	// Others are where the other vehicles are.
	void Step(const FCabWantedNumbers& Numbers, const FCabLaneManners& Manners, double SpeedMs, const FVector& Place, TConstArrayView<FVector> Others, bool bSeen, bool bMade, double Seconds);
	bool Works(const FCabWantedNumbers& Numbers) const;
};

class UCabEcho;
class UCabWantedBoards;

// One player's trouble with the police: Heat, ID, hiding and being caught. The game mode puts it on each cab.
UCLASS()
class CABPOLICE_API UCabWanted : public UActorComponent
{
	GENERATED_BODY()

public:
	UCabWanted();
	static UCabWanted* Of(const APawn* Pawn);

	// Null until the city is open.
	FCabHeat* Heat() { return Hunted.Get(); }
	const FCabHeat* Heat() const { return Hunted.Get(); }
	const ACabPawn* Cab() const;

	// pursuit, search, escaped, caught and the rest of FCabHeat::Step, as they happen.
	FCabWantedEvent OnEvent;
	// Caught, and it has been looked at long enough. Whoever runs the game says what happens next.
	FCabPawnEvent OnCaughtOver;
	// A new start: no Heat, no ID, and the Foreman forgets where this cab hid.
	void Forget();

	// A chase begins now, at this Heat or more, with a patrol right behind the cab that sees it already.
	// Otherwise the police take their time, and the chase may end before they come.
	// The patrol starts at most FromM away, or nearer where there is no room.
	bool StartChase(double AtHeat, double FromM = 60);
	// A free place behind the cab, at most this far away.
	TOptional<FVector> SpotBehind(double FromM) const;
	// Whether it did nothing in this step that the police would mind, seen or not.
	bool IsLawful() const { return Manners.IsLawful(); }
	bool IsAgainstTraffic() const { return Manners.bAgainst; }
	// Some passengers make a gate look twice.
	double GateIdTimes = 1;
	bool bPassed = false;
	double IdTimes() const; // How much anybody who looks at the cab learns
	// Some are the police, on their way home: everything it does counts as seen.
	bool bAlwaysWitnessed = false;
	// Calm flying in a lane, which passengers like.
	bool IsOrderly() const { return Manners.IsOrderly(); }
	// From how much further away drones and cameras see what glows round the cab. 1 is no further.
	double ShieldSeen() const;
	// The police have lost it, and it goes with the traffic.
	bool IsBlending() const { return Blend.Works(Numbers); }

	// On the road, also while it waits there.
	bool IsOnRoad() const { return Manners.bOnRoad; }
	bool IsSpeeding() const { return Manners.bSpeeding; }
	// Nobody at a gate or a camera looks twice at this cab. jobs.cover in tuning.json.
	bool bWavedThrough = false;
	// A car without signs comes from behind and follows for this long. False if there was no room for it.
	bool SendTail(double FromM, double ForS);
	// It follows, and sees what the cab does.
	bool IsTailed() const;

	// Tells the police where this cab is now, as a tip-off does.
	void TipOff();
	// Something in the cab says where it is, for as long as this is called. Whoever searches for it comes there.
	void Heard();
	bool IsSeen() const { return bSeen; }
	// The kind of hiding place it is in now, or None. It may not work: see IsHidden.
	FName HidingIn() const { return Hide; }
	bool IsHidden() const { return bHidden; }
	bool HasFound(const FString& HideId) const { return Found.Contains(HideId); }

	// What the two accessory buttons set off, in their order. Empty without any.
	const TArray<FCabGadget>& Gadgets() const { return Fitted; }
	// Ready, and it would do something here and now.
	bool CanUse(const FCabGadget& One) const;
	// The very moment for it.
	bool IsHandy(const FCabGadget& One) const;
	// How much of its time is left while it works, from 0 to 1.
	double WorkingShare(const FCabGadget& One) const;
	bool HasUsed(const FString& Id) const { return EverUsed.Contains(Id); }
	bool HasUsedAny() const { return EverUsed.Num() > 0; }
	// Whether the game can do it yet. Nobody is promised what it cannot
	static bool KnowsHelp(const FString& Kind);
	// What their passenger can do for them, once in a job, by "assist" in fares.json. False if it would be wasted now.
	bool CanHelp(const FString& Kind, const TMap<FString, double>& Values) const;
	bool Help(const FString& Kind, const TMap<FString, double>& Values);
	// Anders stops one that is this near and in sight. False if there is none.
	bool Shoot(double ReachM, double AddsHeat);
	// Everything as new, at the start of a job and in the garage.
	void Refill();

	// For UCabLaw, before and after the police move.
	FCabSuspect Suspect() const;
	void Told(const FCabSuspect& Seen, double Seconds);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TUniquePtr<FCabHeat> Hunted;
	double FeltS = 0; // Until a camera is felt again
	int32 SetAs = INDEX_NONE; // What the player set, when it was read last
	FCabWantedNumbers Numbers;
	FCabPoliceNumbers Senses;
	FCabLaneManners Manners;
	FCabBlend Blend;
	TArray<FCabGadget> Fitted;
	UPROPERTY()
	TObjectPtr<UCabEcho> Echo; // Once it had an Echo map
	void ShowEcho(double Seconds);
	UPROPERTY()
	TObjectPtr<UCabWantedBoards> WantedBoards;
	// What it tore open in the smog a moment ago
	struct FTorn { FVector Place; double NoticedM = 0, LeftS = 0; };
	TArray<FTorn> Torn;
	double TornInS = 0, SniffInS = 0;
	void TearSmog(double Seconds);
	TArray<FString> FittedAs; // The build that they were read from
	TSet<FString> EverUsed;
	double LitS = 0;          // A flash gives the cab away for this long, even with its engine off
	double SmokeS = 0, GhostS = 0, DecoyS = 0;
	int32 Decoy = 0;          // The vehicle that the police take for this cab
	const struct FCabTrafficVehicle* Fake() const;
	bool SendDecoy();
	bool BreakOut(double Ms, double ForS);
	bool bSeen = false;
	bool bHidden = false;
	bool bCaught = false;
	bool bWatched = false; // By the camera that was heard last
	double CaughtForS = 0;
	double DarkS = 0;
	FName Hide;
	FName LastHide;
	double ScatteredS = 0;
	bool bWasInCrowd = false;
	TMap<FName, int32> Used;
	TSet<FString> Found;
	TMap<int32, double> CameraWaitS;
	TArray<double> GateSide;
	TSharedPtr<SWidget> Screen;
	TWeakObjectPtr<ULocalPlayer> ScreenFor;

	UCabLaw* Law() const;
	void LookForHides(double Seconds);
	void RideLift();
	int32 LiftSeen = INDEX_NONE; // Somebody saw it go into this freight lift
	bool bAwaited = false; // It is on its way to where they wait
	bool Watch(double Seconds);
	void UseGadgets(double Seconds);
	bool SetOff(const FCabGadget& One);
	bool IsUnitNear(double WithinM, bool bDronesOnly) const;
	int32 Pursuer(double ReachM, bool bWhoSees) const;
	void Crashed(ACabPawn* Pawn, const FCabPawnHit& Hit);
	void ShowScreen();
	void HideScreen();
};
