#pragma once

#include "GameFramework/Actor.h"
#include "CabFinds.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
struct FCabHidden;

// Whether a wall stands between two places, in metres. Unreal shows what it hit.
// Landmarks stand in a plain box for whoever looks for a way. Cabs fly through that box, so it is no wall here: what was hidden on them could never be taken
bool CabWallBetween(const UWorld& World, const FVector& From, const FVector& To, const AActor* Cab, FHitResult* Unreal = nullptr);

// The dogs, cats, signs and boosters that one player has not found yet. Its owner is that player's cab, and nobody else sees it.
UCLASS()
class ACabFinds : public AActor
{
	GENERATED_BODY()

public:
	ACabFinds();
	// Shows those that are near, and gives the one that is taken now, or nothing
	const FCabHidden* Look(const FVector& Here, double Kmh, const TArray<FString>& Found);
	// The set of the nearest one that is not found yet. A cat goes first within CatM. Empty if there is none within M
	FString NearestSet(const FVector& Here, double M, double CatM, const TArray<FString>& Found) const;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FShown
	{
		const FCabHidden* Its = nullptr;
		TWeakObjectPtr<UStaticMeshComponent> Model;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Glint;
		double TakenS = -1; // Since it jumped, or below 0
		double GlintS = 0;
		bool bBlocked = false; // Something stood in between, and the log says what
	};
	TArray<FShown> Shown;
	// A small mark at each Daredevil Gap that they have not flown yet
	struct FDare { FString Id; TWeakObjectPtr<UInstancedStaticMeshComponent> Mark; bool bFlown = false; };
	TArray<FDare> Dares;
	void MarkDares();
	bool bMarked = false;
	double DaresS = 0;
	void Show(const FCabHidden& Its, bool bFound);
	void Drop(int32 Index);
};
