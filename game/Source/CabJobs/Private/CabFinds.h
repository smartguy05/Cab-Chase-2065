#pragma once

#include "GameFramework/Actor.h"
#include "CabFinds.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
struct FCabHidden;

// The dogs, cats, signs and boosters that one player has not found yet. Its owner is that player's cab, and nobody else sees it.
UCLASS()
class ACabFinds : public AActor
{
	GENERATED_BODY()

public:
	ACabFinds();
	// Shows those that are near, and gives the one that is taken now, or nothing
	const FCabHidden* Look(const FVector& Here, double Kmh, const TArray<FString>& Found);
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FShown
	{
		const FCabHidden* Its = nullptr;
		TWeakObjectPtr<UStaticMeshComponent> Model;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Glint;
		double TakenS = -1; // Since it jumped, or below 0
		double GlintS = 0;
	};
	TArray<FShown> Shown;
	void Show(const FCabHidden& Its, bool bFound);
	void Drop(int32 Index);
};
