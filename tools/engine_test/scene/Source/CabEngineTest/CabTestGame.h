#pragma once

#include "Async/Future.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "SceneRules.h"
#include "CabTestGame.generated.h"

class ACameraActor;
class ACityLoader;
class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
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

	int32 NotReady(FString& What) const;
	void Finish(CabTest::EExit Exit, const FString& Line);

	CabTest::FSettings Settings;
	CabTest::FSceneSettings Scene;
	CabTest::FRunOptions Options;
	CabTest::FTrafficCounts Counts;
	TArray<CabTest::FViewer> Viewers;
	TOptional<CabTest::FStartWait> Wait;
	CabTest::FLateBlocks Late;

	EPhase Phase = EPhase::Loading;
	double PhaseStarted = 0;
	double LastReport = 0;
	bool bShotTaken = false;
	int32 BlockingLoads = 0;
	int32 PiecesReadBefore = 0;
	FString RecordingPath;
	TSharedFuture<FString> Written;
	FDelegateHandle BlockingLoadHandle;

	UPROPERTY()
	TObjectPtr<ACityLoader> City;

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

	TArray<int32> Trips;
	TArray<TArray<FTransform>> SimplePlaces;
	TArray<TArray<FTransform>> SimplePlacesBefore;
};
