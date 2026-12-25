#pragma once

#include "DressRules.h"
#include "GameFramework/Actor.h"
#include "Misc/Optional.h"
#include "CityLook.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USkyLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

// Draws everything that -Effects=on adds: fog, smog trails, adverts and their light, building detail,
// walkways, cables, lane markers, headlights and searchlights. LookRules.h and DressRules.h say what and where.
UCLASS()
class ACityLook : public AActor
{
	GENERATED_BODY()

public:
	// A vehicle that lights or stirs the fog.
	struct FMover
	{
		FTransform Place;
		FVector Position; // Metres
		FVector Velocity;
	};

	// False if the generated assets are missing.
	bool Start(const CabTest::FSettings& InSettings, const CabTest::FLookSettings& InLook, const CabTest::FDressSettings& InDress, CabTest::EQuality InQuality,
		UDirectionalLightComponent* InSun, USkyLightComponent* InSky, UExponentialHeightFogComponent* InFogPart, int32 Players, FString& Error);

	// CabAt gives the place of a player's cab at any time, so that its trail is where it has been.
	// Cars are the near traffic, and the first ones are the police: see PoliceFor.
	void Update(double Time, const TArray<CabTest::FViewer>& Viewers, TFunctionRef<FMover(int32 Player, double Time)> CabAt, const TArray<FMover>& Cars);

	// Blocks that should have their adverts and detail but do not yet.
	int32 Unfinished() const { return bPlanned ? FarQueue.Num() + NearQueue.Num() : 1; }
	const TArray<CabTest::FBlock>& LateAdverts() const { return FarQueue; } // Billboards
	const TArray<CabTest::FBlock>& LateDetail() const { return NearQueue; } // Signs, building detail, walkways and cables

	// How many of the near cars of each player are police with a searchlight.
	static int32 PoliceFor(int32 Players, int32 Near, const CabTest::FLookSettings& Look);

	FString Summary() const;

private:
	// The adverts of one block, or its signs, detail and links.
	struct FDressed
	{
		TArray<TObjectPtr<UInstancedStaticMeshComponent>, TInlineAllocator<2>> Parts;
		TArray<CabTest::FBoard> Boards;
		TArray<FPrimitiveInstanceId> BoardIds;
		TBitArray<> Moving;
		int32 MovingCount = 0;
	};

	struct FAdvertLight
	{
		CabTest::FBlock Block;
		int32 Board = -1;
		double Seed = 0;
		float State = 0;
		float Power = 0;  // Now
		float Target = 0;
	};

	UInstancedStaticMeshComponent* NewPart(UStaticMesh* Mesh, UMaterialInterface* First, int32 OwnData, bool bShadow);
	void AddPart(FDressed& To, UStaticMesh* Mesh, UMaterialInterface* First, int32 OwnData, bool bShadow, const TArray<FTransform>& Places, const TArray<float>& Data, double Reach = 0);
	FDressed DressFar(const CabTest::FBlock& Block);
	void AddMarkers(FDressed& To, const CabTest::FBlock& Block);
	FDressed DressNear(const CabTest::FBlock& Block);
	static void Drop(FDressed& Dressed);
	void Plan(const TArray<CabTest::FViewer>& Viewers);
	void ShowMood(const TArray<CabTest::FViewer>& Viewers);
	void ChooseLights(const TArray<CabTest::FViewer>& Viewers);
	void ShowLights(double Time, double Step);
	void ShowBeams(double Time, const TArray<FMover>& Cabs, const TArray<FMover>& Cars);
	void ShowPuffs(double Time, const TArray<CabTest::FViewer>& Viewers, TFunctionRef<FMover(int32, double)> CabAt, const TArray<FMover>& Cars);
	double Seed(const CabTest::FBlock& Block, int32 Index) const;

	CabTest::FSettings Settings;
	CabTest::FLookSettings Look;
	TArray<CabTest::FBoard> Giants; // The giant boards of the Gorge
	CabTest::FDressSettings Dress;
	CabTest::EFogKind FogKind = CabTest::EFogKind::Plain;
	bool bLow = false;
	TMap<CabTest::FBlock, FDressed> Far;  // Billboards
	TMap<CabTest::FBlock, FDressed> Near; // The rest
	TArray<CabTest::FBlock> FarQueue;
	TArray<CabTest::FBlock> NearQueue;
	TArray<FAdvertLight> AdvertLights;
	bool bPlanned = false;
	bool bPlannedLastFrame = false;
	double PlannedAt = 0;
	double DressedAt = 0;
	double Before = 0;
	double MoodLowest = -1e9;
	double MoodHighest = -1e9;
	CabTest::FMood Mood;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY()
	TObjectPtr<USkyLightComponent> Sky;
	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> Fog;

	UPROPERTY()
	TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Clocks; // Board, sign, halo, marker and marker sign
	UPROPERTY()
	TObjectPtr<UMaterialInterface> CleanWall;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> AdvertLamps;
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> RoofLamps;
	UPROPERTY()
	TArray<TObjectPtr<USpotLightComponent>> Headlights;
	UPROPERTY()
	TArray<TObjectPtr<USpotLightComponent>> Searchlights;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Beams;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Puffs;
	TArray<FTransform> PuffPlaces;
	TArray<float> PuffData;
};
