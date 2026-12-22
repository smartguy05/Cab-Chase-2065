#pragma once

#include "Async/Future.h"
#include "CityLook.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "CabTestGame.generated.h"

class ACameraActor;
class ACityLoader;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

// Starts the test asked for on the command line. There is nothing to play.
UCLASS()
class ACabTestGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACabTestGameMode();
	virtual void BeginPlay() override;
};

// Runs one test from start to finish: builds the scene, waits, records, reports and exits.
UCLASS()
class ACabTestRun : public AActor
{
	GENERATED_BODY()

public:
	ACabTestRun();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	enum class EPhase : uint8 { Loading, Starting, Recording, Writing, Finished };

	bool SetUp(FString& Error);
	void MakeLights();
	void MakePlayers();
	bool MakeTraffic(FString& Error);
	void UseQuality() const;
	void PrintSettings() const;

	// Moves the cameras, cabs, traffic, sun and loading to this time.
	void Show(double Time);
	void ShowTraffic(double Time);
	ACityLook::FMover CabAt(int32 Player, double Time) const;

	int32 NotReady(FString& What) const;
	FIntPoint WindowSize() const;
	void FixWindow(double Now);
	void WarnAboutWindow() const;
	void Finish(CabTest::EExit Exit, const FString& Line);

	CabTest::FSettings Settings;
	CabTest::FSceneSettings Scene;
	CabTest::FLookSettings Look;
	CabTest::FDressSettings Dress;
	CabTest::FRunOptions Options;
	CabTest::FTrafficCounts Counts;
	TArray<CabTest::FViewer> Viewers;
	TOptional<CabTest::FStartWait> Wait;
	CabTest::FLateBlocks Late;
	CabTest::FLateBlocks LateAdverts;
	CabTest::FLateBlocks LateDetail;

	EPhase Phase = EPhase::Loading;
	double PhaseStarted = 0;
	double LastReport = 0;
	double NextShot = -1;
	double WindowWrongSince = -1;
	bool bWindowAsked = false;
	int32 BlockingLoads = 0;
	int32 PiecesReadBefore = 0;
	FString RecordingPath;
	TSharedFuture<FString> Written;
	FDelegateHandle BlockingLoadHandle;

	UPROPERTY()
	TObjectPtr<ACityLoader> City;

	// Only with -Effects=on.
	UPROPERTY()
	TObjectPtr<ACityLook> Effects;

	UPROPERTY()
	TArray<TObjectPtr<ACameraActor>> Cameras;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Cabs;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> NearCars;

	// One group for each paint colour. Simple car I is in group I % PaintCount.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> SimpleCars;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;

	UPROPERTY()
	TObjectPtr<USkyLightComponent> Sky;

	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	TArray<int32> Trips;
	TArray<ACityLook::FMover> NearPlaces;
	TArray<TArray<FTransform>> SimplePlaces;
	TArray<TArray<FTransform>> SimplePlacesBefore;
};
