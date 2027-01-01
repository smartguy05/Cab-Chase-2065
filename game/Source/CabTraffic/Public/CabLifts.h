#pragma once

#include "GameFramework/Actor.h"
#include "CabLifts.generated.h"

class ACabPawn;
class FCabContent;
class FJsonObject;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

struct CABTRAFFIC_API FCabLiftNumbers
{
	double ArrivesS = 0, CalledM = 0, OpensM = 0, ShutsS = 0, SpeedMs = 0, StaysS = 0, SlideS = 0, ComesFromM = 0, DrawsMs = 0;
	static FCabLiftNumbers Read(const FCabContent& Content);
};

// Where one freight lift is and what its doors do. docs/gameplay/systems-reference.md, Freight lifts.
struct CABTRAFFIC_API FCabLiftCar
{
	TArray<double> Stops; // Metres, from the bottom up
	double Z = 0, Ms = 0;
	double Open = 0;      // From 0 to 1
	int32 At = 0;         // The stop it stands at or goes to
	int32 Way = 1;        // Up or down, after that
	bool bGoes = false;
	bool bRidden = false; // Somebody is on board
	double InS = 0, StayS = 0;

	// Called is the stop where somebody waits, or INDEX_NONE. bNear: they are right before the doors. bIn: a cab is in it. bDoorway: something is between the doors
	void Step(const FCabLiftNumbers& N, int32 Called, bool bNear, bool bIn, bool bDoorway, double Dt);
	// Whoever honks on board stops somewhere else next. False if there is nothing to choose
	bool Change();
	int32 Next() const;   // The stop where its doors open next, if it leaves now
	bool IsShut() const { return Open <= 0; }
	// How far behind the doors the middle of a cab of that length has to be, so that they can shut
	static double FarInM(double LongM);
	// Whether it helps a cab in that has only its nose in there. InM: how far its middle is behind the doors. Ahead and InMs: how much it looks and flies inwards
	static bool DrawsIn(const FCabLiftNumbers& N, double InM, double LongM, double Ahead, double InMs);
};

// The four freight lifts. They come when a cab is near, take it to another layer and hide it on the way.
// tools/middles/routes made the carriage, tools/rooms/lifts.py what it runs on, and tools/grey_district/lifts.py finds their places.
UCLASS()
class CABTRAFFIC_API ACabLifts : public AActor
{
	GENERATED_BODY()

public:
	ACabLifts();
	void Build(const FJsonObject& Streets);
	virtual void Tick(float DeltaSeconds) override;

	struct FLift
	{
		FString Id, Name;
		FTransform Foot;             // The middle of its way at height 0, looking inwards
		TArray<int32> Floors;
		FCabLiftCar Car;
		USceneComponent* Carriage = nullptr;
		UBoxComponent* Plate = nullptr; // The doors, for whoever flies into them
		TArray<TPair<UStaticMeshComponent*, double>> Leaves; // and how far each slides, in cm
		UMaterialInstanceDynamic* Lamps = nullptr;
		UTextRenderComponent* Says = nullptr, * SaysOut = nullptr;
		int32 Said = INDEX_NONE;
		bool bHonked = false;
		int32 Watched = INDEX_NONE;  // The stop where the police wait
	};
	const TArray<FLift>& All() const { return Lifts; }
	// The lift whose carriage a cab is in, or INDEX_NONE
	int32 In(const FVector& CabM) const;
	// The same, if its doors are shut. Nobody sees a cab in there
	bool Hides(const FVector& CabM) const;
	// The police never follow into one. Whether this place, of somebody of that length, is in it or in its doors, and the way out
	bool KeepsOut(const FVector& PlaceM, double LongM, FVector& OutWay) const;
	// Where somebody would wait in front of a stop, and which way they would look. Data metres
	FVector Before(int32 Lift, int32 Stop, double M, double& OutHeading) const;
	// Whether one of them has a stop this near
	bool Near(const FVector& CabM, double M) const;
	void Watch(int32 Lift, int32 Stop) { Lifts[Lift].Watched = Stop; }

private:
	FVector Local(const FLift& Lift, const FVector& CabM) const; // Right of its middle, inwards from its doors, above its deck
	void Show(FLift& Lift);
	TArray<FLift> Lifts; // Their parts are components of this actor, which keep them alive
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
	FCabLiftNumbers Numbers;
};
