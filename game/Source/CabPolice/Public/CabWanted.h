#pragma once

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
	double SteamHealthPerS = 0, SteamLeast = 0;
	double CaughtS = 0;
	double SmogM = 0;

	static bool Read(const FCabContent& Content, FCabWantedNumbers& Out, FString& OutProblem);
};

// What a cab does in its lane that somebody could mind. Worked out without a world, so that tests can check it.
struct CABPOLICE_API FCabLaneManners
{
	bool bSpeeding = false;
	bool bAgainst = false;
	bool bLeft = false; // In this step only

	void Step(const FCabRouteNetwork& Network, const FCabWantedNumbers& Numbers, const FVector& Place, const FVector& Velocity, double Seconds);

private:
	double AgainstS = 0;
	double OffS = 0;
	bool bWasIn = false;
};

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

	// Tells the police where this cab is now, as a tip-off does.
	void TipOff();
	bool IsSeen() const { return bSeen; }
	// The kind of hiding place it is in now, or None. It may not work: see IsHidden.
	FName HidingIn() const { return Hide; }
	bool IsHidden() const { return bHidden; }
	bool HasFound(const FString& HideId) const { return Found.Contains(HideId); }

	// For UCabLaw, before and after the police move.
	FCabSuspect Suspect() const;
	void Told(const FCabSuspect& Seen, double Seconds);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TUniquePtr<FCabHeat> Hunted;
	FCabWantedNumbers Numbers;
	FCabPoliceNumbers Senses;
	FCabLaneManners Manners;
	bool bSeen = false;
	bool bHidden = false;
	bool bCaught = false;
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
	bool Watch(double Seconds);
	void Crashed(ACabPawn* Pawn, const FCabPawnHit& Hit);
	void ShowScreen();
	void HideScreen();
};
