#pragma once

#include "CabGuide.h"
#include "CabLaneAssist.h"
#include "Components/ActorComponent.h"
#include "CabNavigator.generated.h"

class ACabPawn;
class SWidget;
class UCabCity;
class UInstancedStaticMeshComponent;
class ULocalPlayer;

// Where the danger is, as the cab sees it: X ahead, Y to the right, Z up.
struct FCabWarning
{
	FVector Towards = FVector::ZeroVector;
	double InS = 0;
};

// Everything that helps one player find the way: their GPS, lane assist, collision warning, mini-map and ribbon.
// The game mode puts it on each cab.
UCLASS()
class CABHUD_API UCabNavigator : public UActorComponent
{
	GENERATED_BODY()

public:
	UCabNavigator();
	// Whether there is room between two places for a ball of this radius, looking at buildings only.
	static FCabAirTest ClearAir(const AActor* Who, double ClearM);
	static UCabNavigator* Of(const APawn* Pawn);

	// Null until the city is open.
	FCabGuide* Guide() { return Way.Get(); }
	const FCabGuide* Guide() const { return Way.Get(); }
	FCabLaneAssist* Assist() { return Lane.Get(); }
	// Tells of everybody else in the air besides the traffic, whom a lane up or down must not carry the cab into.
	TFunction<void(TFunctionRef<void(const FVector& Place, const FVector& Velocity)> Tell)> Others;
	bool IsInLane() const { return Lane && Lane->IsHolding(); }
	const TOptional<FCabWarning>& Warning() const { return Danger; }
	// A place of content/map/places.json. False if there is none by that ID.
	bool GoTo(const FString& PlaceId);
	// Anywhere else. The ID only has to be different for each.
	bool GoTo(const FString& Id, const FVector& Place, const FString& Name);
	// Nowhere to go for now.
	void GoNowhere();
	// Off keeps the destination for when it is on again.
	void SwitchOff(bool bNow);
	// While somebody is aboard who must not be noticed off the road. Cousin Vik waits, and takes over again afterwards
	void KeepToRoads(bool bNow);
	bool IsOff() const { return bOff; }
	// Sends the player from one stop nearby to the next, as long as nothing else does.
	bool bTours = false;
	// What the voice would say now, as words. Empty most of the time.
	const FString& Subtitle() const { return Words; }
	// What the cab should do next as a symbol, or null. Words go away, and this stays until it is done.
	const FCabTurnSign* TurnSign() const { return bOff || !Way || !Way->Sign() ? nullptr : &*Way->Sign(); }
	// What is written beside it
	FString SignWords() const;
	const UCabCity* City() const;
	const ACabPawn* Cab() const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self) override;

private:
	TUniquePtr<FCabGuide> Way;
	TUniquePtr<FCabLaneAssist> Lane;
	TOptional<FCabWarning> Danger;
	// What the player set
	int32 SetAs = INDEX_NONE, LineAs = 2;
	bool bWarns = true;
	double DangerS = 0, DangerAgainS = 3; // And the one that is heard
	double PulseS = 0, PulseEvery = 0; // The warning in the controller
	double WarnAheadS = 0;
	static constexpr double SignEveryS = 0.1;
	double SignS = 0;
	double NoticeX = 1;
	double GlideDeg = 0;
	double CrashKmh = 0;
	FString Words;
	double WordsS = 0;
	FString Goal, GoalName;
	FVector GoalPlace = FVector::ZeroVector;
	bool bOff = false;
	bool bVik = true; // The shortcuts of Cousin Vik, if the cab has them, and not the ordinary GPS
	bool bRoads = false, bVikBefore = true;
	bool HasVik() const;
	void AskVik();
	bool bThere = false;
	double NextStopS = 0;
	TArray<FString> Toured;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Ribbon;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LaneMark;
	TSharedPtr<SWidget> Shown;
	TWeakObjectPtr<ULocalPlayer> ShownFor;

	void Say(const FCabGuideLine& Line);
	void NextStop();
	void LookAhead();
	void DrawRibbon();
	UInstancedStaticMeshComponent* MakeStrip(const TCHAR* Called, const FLinearColor& Glow, float Power);
	static void Show(UInstancedStaticMeshComponent& Strip, const TArray<FTransform>& Pieces);
	void ShowScreen();
	void HideScreen();
};
