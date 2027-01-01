#pragma once

#include "GameFramework/Actor.h"
#include "CabDens.generated.h"

class FJsonObject;
class UBoxComponent;
class UStaticMeshComponent;

// The doors of the factions' hidden garages. They open for whoever asks, and who may ask is UCabJobs::KnockAtDen's business.
// The rooms behind them are ACabRooms'. tools/rooms/dens.py makes the models, and tools/grey_district/hides.py finds their places.
UCLASS()
class CABTRAFFIC_API ACabDens : public AActor
{
	GENERATED_BODY()

public:
	ACabDens();
	void Build(const FJsonObject& Hides);
	virtual void Tick(float DeltaSeconds) override;

	struct FDen
	{
		FString Id, Faction;
		FTransform At;                     // The middle of its doorstep, as the model has it
		double DeepM = 0, HalfWideM = 0;
		TArray<UStaticMeshComponent*> Leaves;
		UBoxComponent* Plate = nullptr;    // What anybody hits while it is not open
		double Open = 0, AskedS = 0;       // From 0 to 1, and for how much longer somebody wants it open
		bool bPlate = true;
	};
	const TArray<FDen>& All() const { return Dens; }
	// The garage that a cab is in, or within NearM in front of, or INDEX_NONE. Out is metres to the right of its middle, inwards from its front, and up
	int32 At(const FVector& CabM, double NearM, FVector& Out) const;
	void Ask(int32 Index);
	bool IsShut(const FString& Id) const;

	enum class EAnswer : uint8 { Opens, NotKnown, Seen, Poor };
	static EAnswer Answer(int32 Known, int32 Needed, bool bSeen, bool bPaid, int32 Marks, int32 Cost);

private:
	bool IsSomebodyIn(const FDen& Den) const;
	TArray<FDen> Dens; // Their parts are components of this actor, which keep them alive
	double SlideS = 1, HalfM = 0;
};
