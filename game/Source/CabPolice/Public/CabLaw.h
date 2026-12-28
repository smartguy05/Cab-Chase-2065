#pragma once

#include "CabObstacle.h"
#include "CabPoliceModel.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "CabLaw.generated.h"

class UBoxComponent;
class UCabWanted;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// Shows the police units and makes them solid. Plain shapes stand in until their models are made.
UCLASS()
class CABPOLICE_API ACabPoliceUnits : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabPoliceUnits();
	void Show(const FCabPoliceModel& Model, double ClockS);

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "police"; }
	virtual void WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, bool bCrash) override;

private:
	struct FBody
	{
		int32 Unit = 0;
		TWeakObjectPtr<UBoxComponent> Solid;
		TWeakObjectPtr<UMaterialInstanceDynamic> Red, Blue;
		FVector Velocity = FVector::ZeroVector;
	};
	TArray<FBody> Bodies;
	int32 Made = 0;

	FBody Build(const FCabPoliceUnit& Unit, const FCabUnitKind& Kind);
	const FBody* BodyOf(const UPrimitiveComponent* Part) const;
};

// A street camera or a scanner gate of content/map/places.json.
struct FCabWatchPlace
{
	FVector Place = FVector::ZeroVector;
	double Facing = 0; // Cameras only
	int32 Line = INDEX_NONE; // Gates only
	double AlongM = 0;
};

struct FCabHidePlace
{
	FString Id;
	FName Kind;
	FVector Place = FVector::ZeroVector;
};

// The police of one game. Everybody in the game shares them. What they want of each player is in UCabWanted.
UCLASS()
class CABPOLICE_API UCabLaw : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCabLaw* Of(const UObject* Anything);

	// Call it once the city is open. False, with the reason, if there can be no police.
	bool Open(FString& OutProblem);
	FCabPoliceModel* Model() { return Units.Get(); }
	const FCabPoliceModel* Model() const { return Units.Get(); }
	const TArray<FCabWatchPlace>& Cameras() const { return CameraList; }
	const TArray<FCabWatchPlace>& Gates() const { return GateList; }
	const TArray<FCabHidePlace>& Hides() const { return HideList; }
	// Nothing solid between two places, in data measurements.
	bool Clear(const FVector& From, const FVector& To) const;
	// Draws what each unit can see. For the debug menu.
	bool bShowSight = false;

	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCabLaw, STATGROUP_Tickables); }

private:
	TUniquePtr<FCabPoliceModel> Units;
	UPROPERTY()
	TObjectPtr<ACabPoliceUnits> Shown;
	TArray<FCabWatchPlace> CameraList, GateList;
	TArray<FCabHidePlace> HideList;
	FCabPoliceWorld World;
	double ClockS = 0;
};
