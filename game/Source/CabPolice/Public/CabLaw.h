#pragma once

#include "CabCity.h"
#include "CabObstacle.h"
#include "CabPoliceModel.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "CabVoices.h"
#include "CabLaw.generated.h"

class UBoxComponent;
class UCabWanted;
class UStaticMesh;
class UStaticMeshComponent;

// Shows the police units and makes them solid. Their models are in Content/Vehicles/Police.
class UInstancedStaticMeshComponent;

UCLASS()
class CABPOLICE_API ACabPoliceUnits : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabPoliceUnits();
	void Show(const FCabPoliceModel& Model, double ClockS);
	// A ring of light that spreads from a place, for the bug zapper.
	void Flash(const FVector& Place, double ReachM, double ClockS);
	// Null if it was never brought in. The dented one shows from the first hard hit.
	static UStaticMesh* ModelOf(ECabUnit Kind, bool bDented);

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "police"; }
	virtual double WeightOf(const UPrimitiveComponent* Part) const override;
	virtual void WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, double Share, bool bCrash) override;

private:
	struct FBody
	{
		int32 Unit = 0;
		TWeakObjectPtr<UBoxComponent> Solid;
		TWeakObjectPtr<UStaticMeshComponent> Look, Red, Blue, Beam, Lamp;
		bool bDented = false;
		FVector Velocity = FVector::ZeroVector;
	};
	TArray<FBody> Bodies;
	int32 Made = 0;
	// Those that are close enough to be heard. Which kind it is can be told without looking
	struct FSiren { int32 Unit = 0; FCabLoop Loop; FCabSirenVoice Voice; };
	FSiren Sirens[4];
	void Glitter(const FCabPoliceModel& Model, double ClockS);
	void Sound(const FCabPoliceModel& Model);
	void Shine(FBody& Body, const FCabPoliceUnit& Unit, const FCabPoliceNumbers& Numbers);
	struct FRing { FVector Place = FVector::ZeroVector; double ReachM = 0, FromS = 0; };
	TArray<FRing> Rings;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Jewels;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Sparks;

	FBody Build(const FCabPoliceUnit& Unit, const FCabUnitKind& Kind);
	const FBody* BodyOf(const UPrimitiveComponent* Part) const;
};

// A street camera or a scanner gate of content/map/places.json.
struct FCabWatchPlace
{
	FVector Place = FVector::ZeroVector;
	double Facing = 0; // Cameras only
	FString Id, Name;  // Cameras only
	int32 Line = INDEX_NONE; // Gates only
	double AlongM = 0;
	double SawS = -1e9; // When it last saw or scanned somebody, by the clock of the police
	FVector SawAt = FVector::ZeroVector;
};

struct FCabHidePlace
{
	FString Id;
	FName Kind;
	FVector Place = FVector::ZeroVector;
	FCabHideSpot Shape; // Only with a size for a building that a cab can be in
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
	// Switches off the drones around a place, and shows it. How many.
	int32 Zap(const FVector& Place, double ReachM, double Seconds);
	// The same for everything that flies there: police and traffic.
	int32 Stall(const FVector& Place, double ReachM, double Seconds);
	// Something hit one of them there. Only for the look and the sound of it.
	void Struck(const FVector& Place);
	// Only for the look of them. What it does to a player is in UCabWanted.
	void CameraSaw(int32 Camera, const FVector& Place) { CameraList[Camera].SawS = ClockS; CameraList[Camera].SawAt = Place; }
	void GateScanned(int32 Gate) { GateList[Gate].SawS = ClockS; }
	const TArray<FCabWatchPlace>& Cameras() const { return CameraList; }
	const TArray<FCabWatchPlace>& Gates() const { return GateList; }
	const TArray<FCabHidePlace>& Hides() const { return HideList; }
	// A place on an official road in full view of the nearest camera of this layer that watches one, about AwayM from it.
	// Null if no camera does.
	const FCabWatchPlace* WatchedRoad(const FVector& Near, double AwayM, FVector& OutSpot) const;
	// Nothing solid between two places, in data measurements.
	bool Clear(const FVector& From, const FVector& To) const;
	// Among trees, close enough to be hidden by them
	bool IsInTrees(const FVector& Place) const;
	// Draws what each unit can see. For the debug menu.
	bool bShowSight = false;

	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCabLaw, STATGROUP_Tickables); }

private:
	TUniquePtr<FCabPoliceModel> Units;
	UPROPERTY()
	TObjectPtr<ACabPoliceUnits> Shown;
	UPROPERTY()
	TObjectPtr<class ACabWatchers> Watchers;
	TArray<FCabWatchPlace> CameraList, GateList;
	TArray<FCabHidePlace> HideList;
	FCabPoliceWorld World;
	double ClockS = 0;
};
