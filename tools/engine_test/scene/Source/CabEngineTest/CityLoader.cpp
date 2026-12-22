#include "CityLoader.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "SceneAssets.h"

using namespace CabTest;

namespace
{
	// None of the towers can be hit or walked on, so skip the work for that.
	void MakePlain(UStaticMeshComponent* Component)
	{
		Component->SetMobility(EComponentMobility::Static);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetGenerateOverlapEvents(false);
	}
}

bool ACityLoader::Start(const FSettings& InSettings, const FSceneSettings& InScene, const FLookSettings* InLook)
{
	Settings = InSettings;
	Scene = InScene;
	if (InLook)
	{
		Look = *InLook;
		Strips.Add(LoadObject<UMaterialInterface>(nullptr, *LookPath(TEXT("MI_StripDead"))));
		for (int32 I = 0; I < UE_ARRAY_COUNT(NeonColours); ++I)
		{
			Strips.Add(LoadObject<UMaterialInterface>(nullptr, *LookPath(FString::Printf(TEXT("MI_Strip_%d"), I))));
		}
	}
	First = BlockAt(FVector(-Settings.CityHalfWidth, -Settings.CityHalfWidth, 0), Settings);
	Size = {-2 * First.X, -2 * First.Y, FMath::RoundToInt32(Settings.CityHeight / Settings.BlockSize.Z)};
	States.SetNum(Size.X * Size.Y * Size.Z);

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *OutlinePath());
	if (!Mesh)
	{
		ProblemText = TEXT("the generated assets are missing. Run generate.sh first");
		return false;
	}
	for (int32 I = OutlineGroupCount(Settings, Scene); I > 0; --I)
	{
		Outlines.Add(MakeInstances(Mesh));
	}
	for (const FWantedBlock& Wanted : WantedBlocks({FViewer()}, Settings))
	{
		for (const FPiece& Piece : PiecesIn(Wanted.Block))
		{
			States[IndexOf(Wanted.Block)].Instances.Add(OutlinesFor(Wanted.Block)->AddInstanceById(Piece.Place, true));
		}
	}
	return true;
}

int32 ACityLoader::IndexOf(const FBlock& Block) const
{
	return ((Block.X - First.X) * Size.Y + Block.Y - First.Y) * Size.Z + Block.Z;
}

TArray<ACityLoader::FPiece, TInlineAllocator<2>> ACityLoader::PiecesIn(const FBlock& Block) const
{
	TArray<FPiece, TInlineAllocator<2>> Pieces;
	for (const FTower& Tower : TowersIn(Block, Settings))
	{
		Pieces.Add({FTransform(FQuat::Identity, Tower.Centre * 100, Tower.Size / PieceSize), AssetFor(Tower, Block, Settings, Scene)});
	}
	return Pieces;
}

UInstancedStaticMeshComponent* ACityLoader::OutlinesFor(const FBlock& Block) const
{
	return Outlines[OutlineGroupOf(Block, Settings, Scene)];
}

UInstancedStaticMeshComponent* ACityLoader::MakeInstances(UStaticMesh* Mesh)
{
	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
	MakePlain(Component);
	Component->SetStaticMesh(Mesh);
	Component->RegisterComponent();
	return Component;
}

void ACityLoader::UseStrips(UStaticMeshComponent* Component, int32 Asset) const
{
	constexpr int32 StripSlot = 1; // See MakeTower and MakeSimple
	if (Look)
	{
		Component->SetMaterial(StripSlot, Strips[StripsWork(Asset, Settings, Scene, *Look) ? 1 + Asset % UE_ARRAY_COUNT(NeonColours) : 0]);
	}
}

void ACityLoader::Request(FBlockState& State, const FBlock& Block, EDetail Detail)
{
	if (State.LoadingHandle)
	{
		State.LoadingHandle->CancelHandle();
		State.LoadingHandle.Reset();
	}
	TArray<FSoftObjectPath> Paths;
	for (const FPiece& Piece : PiecesIn(Block))
	{
		const FString Path = Detail == EDetail::Full ? TowerPath(Piece.Asset) : SimplePath(Piece.Asset);
		Paths.AddUnique(FSoftObjectPath(Path));
		if (Detail == EDetail::Full && !Reading.Contains(Piece.Asset) && !FindObject<UStaticMesh>(nullptr, *Path))
		{
			Reading.Add(Piece.Asset);
			++ReadCount;
		}
	}
	State.Loading = Detail;
	State.LoadingHandle = Streamable.RequestAsyncLoad(MoveTemp(Paths), FStreamableDelegate(),
		Detail == EDetail::Full ? FStreamableManager::AsyncLoadHighPriority : FStreamableManager::DefaultAsyncLoadPriority);
}

bool ACityLoader::IsLoaded(FBlockState& State, const FBlock& Block)
{
	if (!State.LoadingHandle)
	{
		ProblemText = FString::Printf(TEXT("the assets for %s cannot be read"), *BlockName(Block));
		return false;
	}
	if (!State.LoadingHandle->HasLoadCompleted())
	{
		return false;
	}
	for (const FPiece& Piece : PiecesIn(Block))
	{
		const FString Path = State.Loading == EDetail::Full ? TowerPath(Piece.Asset) : SimplePath(Piece.Asset);
		const UStaticMesh* Mesh = FindObject<UStaticMesh>(nullptr, *Path);
		if (!Mesh)
		{
			ProblemText = FString::Printf(TEXT("%s is missing. Run generate.sh first"), *Path);
			return false;
		}
		if (Mesh->IsCompiling()) // Only before packaging
		{
			return false;
		}
	}
	return true;
}

void ACityLoader::Change(FBlockState& State, const FBlock& Block, EDetail Detail)
{
	const TArray<TObjectPtr<UStaticMeshComponent>, TInlineAllocator<2>> OldComponents = MoveTemp(State.Components);
	const TArray<FPrimitiveInstanceId, TInlineAllocator<2>> OldInstances = MoveTemp(State.Instances);
	const EDetail Old = State.Shown;
	State.Components.Reset();
	State.Instances.Reset();

	const TArray<FPiece, TInlineAllocator<2>> Pieces = PiecesIn(Block);
	for (const FPiece& Piece : Pieces)
	{
		if (Detail == EDetail::Full)
		{
			UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
			MakePlain(Component);
			Reading.Remove(Piece.Asset);
			Component->SetStaticMesh(FindObjectChecked<UStaticMesh>(nullptr, *TowerPath(Piece.Asset)));
			UseStrips(Component, Piece.Asset);
			Component->SetWorldTransform(Piece.Place);
			Component->RegisterComponent();
			State.Components.Add(Component);
			continue;
		}
		UInstancedStaticMeshComponent* Group = OutlinesFor(Block);
		if (Detail == EDetail::Simple)
		{
			TObjectPtr<UInstancedStaticMeshComponent>& Found = Simple.FindOrAdd(Piece.Asset);
			if (!Found)
			{
				Found = MakeInstances(FindObjectChecked<UStaticMesh>(nullptr, *SimplePath(Piece.Asset)));
				UseStrips(Found, Piece.Asset);
			}
			Group = Found;
		}
		State.Instances.Add(Group->AddInstanceById(Piece.Place, true));
	}

	for (UStaticMeshComponent* Component : OldComponents)
	{
		Component->DestroyComponent();
	}
	for (int32 I = 0; I < OldInstances.Num(); ++I)
	{
		if (Old == EDetail::Outline)
		{
			OutlinesFor(Block)->RemoveInstanceById(OldInstances[I]);
			continue;
		}
		UInstancedStaticMeshComponent* Group = Simple.FindChecked(Pieces[I].Asset);
		Group->RemoveInstanceById(OldInstances[I]);
		if (Group->GetInstanceCount() == 0)
		{
			// Nothing uses this mesh now, so let it leave memory.
			Group->DestroyComponent();
			Simple.Remove(Pieces[I].Asset);
		}
	}

	FullCount += (Detail == EDetail::Full) - (Old == EDetail::Full);
	State.Shown = Detail;
	State.ShownHandle = MoveTemp(State.LoadingHandle);
	State.LoadingHandle.Reset();
}

void ACityLoader::Update(const TArray<FViewer>& Viewers)
{
	int32 FullLeft = Scene.FullBlocksPerFrame;
	int32 SimpleLeft = Scene.SimpleBlocksPerFrame;
	UnfinishedCount = 0;
	for (const FWantedBlock& Wanted : WantedBlocks(Viewers, Settings))
	{
		FBlockState& State = States[IndexOf(Wanted.Block)];
		if (State.Shown == Wanted.Detail)
		{
			if (State.LoadingHandle)
			{
				State.LoadingHandle->CancelHandle(); // It is not wanted any more
				State.LoadingHandle.Reset();
			}
			continue;
		}
		++UnfinishedCount;
		if (Wanted.Detail == EDetail::Outline)
		{
			if (State.LoadingHandle)
			{
				State.LoadingHandle->CancelHandle();
				State.LoadingHandle.Reset();
			}
		}
		else
		{
			if (!State.LoadingHandle || State.Loading != Wanted.Detail)
			{
				Request(State, Wanted.Block, Wanted.Detail);
			}
			if (!IsLoaded(State, Wanted.Block))
			{
				continue;
			}
		}
		int32& Left = Wanted.Detail == EDetail::Full || State.Shown == EDetail::Full ? FullLeft : SimpleLeft;
		if (Left > 0)
		{
			--Left;
			Change(State, Wanted.Block, Wanted.Detail);
			--UnfinishedCount;
		}
	}
}

TArray<FBlock> ACityLoader::LateBlocks(const TArray<FViewer>& Viewers) const
{
	TArray<FBlock> Late = NearBlocks(Viewers, Settings);
	Late.RemoveAllSwap([&](const FBlock& Block)
	{
		const FBlockState& State = States[IndexOf(Block)];
		for (const UStaticMeshComponent* Component : State.Components)
		{
			if (!Component->IsRenderStateCreated() || !Component->GetStaticMesh()->AreRenderingResourcesInitialized())
			{
				return false;
			}
		}
		return State.Shown == EDetail::Full;
	});
	return Late;
}
