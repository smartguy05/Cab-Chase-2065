#pragma once

#include "Engine/StreamableManager.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "SceneRules.h"
#include "CityLoader.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

// Shows every block of the city at the detail WantedBlocks asks for. Assets are read from the drive
// in the background. A block keeps its old look until the new one is ready, so there are no holes.
UCLASS()
class ACityLoader : public AActor
{
	GENERATED_BODY()

public:
	// Puts outlines everywhere. False if the generated assets are missing.
	bool Start(const CabTest::FSettings& InSettings, const CabTest::FSceneSettings& InScene);

	void Update(const TArray<CabTest::FViewer>& Viewers);

	// Blocks that do not yet look as wanted.
	int32 Unfinished() const { return UnfinishedCount; }

	// Blocks within full detail distance that are not drawn at full detail.
	TArray<CabTest::FBlock> LateBlocks(const TArray<CabTest::FViewer>& Viewers) const;

	// Empty unless an asset could not be read.
	const FString& Problem() const { return ProblemText; }

	int32 FullShown() const { return FullCount; }

	// Detailed tower pieces that were not in memory when they were asked for.
	int32 PiecesRead() const { return ReadCount; }

private:
	struct FPiece
	{
		FTransform Place;
		int32 Asset;
	};

	struct FBlockState
	{
		CabTest::EDetail Shown = CabTest::EDetail::Outline;
		CabTest::EDetail Loading = CabTest::EDetail::Outline; // Only means something with a LoadingHandle
		TSharedPtr<FStreamableHandle> LoadingHandle;
		TSharedPtr<FStreamableHandle> ShownHandle; // Keeps the assets in memory
		TArray<TObjectPtr<UStaticMeshComponent>, TInlineAllocator<2>> Components;
		TArray<FPrimitiveInstanceId, TInlineAllocator<2>> Instances;
	};

	int32 IndexOf(const CabTest::FBlock& Block) const;
	TArray<FPiece, TInlineAllocator<2>> PiecesIn(const CabTest::FBlock& Block) const;
	void Request(FBlockState& State, const CabTest::FBlock& Block, CabTest::EDetail Detail);
	bool IsLoaded(FBlockState& State, const CabTest::FBlock& Block);
	void Change(FBlockState& State, const CabTest::FBlock& Block, CabTest::EDetail Detail);
	UInstancedStaticMeshComponent* OutlinesFor(const CabTest::FBlock& Block) const;
	UInstancedStaticMeshComponent* MakeInstances(UStaticMesh* Mesh);

	CabTest::FSettings Settings;
	CabTest::FSceneSettings Scene;
	FStreamableManager Streamable;
	TArray<FBlockState> States;
	CabTest::FBlock First;
	CabTest::FBlock Size;
	int32 UnfinishedCount = 0;
	int32 FullCount = 0;
	int32 ReadCount = 0;
	TSet<int32> Reading; // Counted already, but not in memory yet
	FString ProblemText;

	// One for each group of blocks. See OutlineGroupOf.
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Outlines;

	UPROPERTY()
	TMap<int32, TObjectPtr<UInstancedStaticMeshComponent>> Simple;
};
