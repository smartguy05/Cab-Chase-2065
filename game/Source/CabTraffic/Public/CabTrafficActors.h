#pragma once

#include "CabAir.h"
#include "CabFreightWay.h"
#include "CabObstacle.h"
#include "CabTrafficModel.h"
#include "GameFramework/Actor.h"
#include "CabTrafficActors.generated.h"

class UBoxComponent;
class UCabCity;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

class UCabBlast;

// Shows the traffic around every player, and makes the nearest vehicles solid.
UCLASS()
class CABTRAFFIC_API ACabTraffic : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabTraffic();

	bool Start(FString& OutProblem);
	void Fly(const FCabRouteNetwork& Network, float DeltaSeconds);

	FCabTrafficModel* Model() { return Vehicles.Get(); }
	const FCabTrafficModel* Model() const { return Vehicles.Get(); }
	// Others that traffic makes room for, such as police. Asked for in every frame.
	TArray<TFunction<void(TArray<FCabTrafficWatcher>&)>> Others;

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "vehicle"; }
	virtual double WeightOf(const UPrimitiveComponent* Part) const override;
	virtual void WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, double Share, bool bCrash) override;

private:
	// The smog that traffic and police tear open near a player
	void Stir(const TArray<FCabTrafficWatcher>& Watchers, double Seconds);
	UPROPERTY()
	TObjectPtr<class UCabFumes> Smog;
	static constexpr int32 MostBlasts = 3; // At once
	UPROPERTY()
	TArray<TObjectPtr<UCabBlast>> Blasts;
	int32 NextBlast = 0;
	TUniquePtr<FCabTrafficModel> Vehicles;
	double CountS = 10; // Until it says in the log how many there are
	// One for each kind, in the order of the kinds
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Shown;
	TArray<FVector> Middles; // Of each model, in Unreal's measurements
	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> Boxes;
	TMap<int32, FTransform> Before; // Where each vehicle was shown in the last frame
	TArray<int32> BoxVehicle; // The vehicle of each box, or 0

	void Show();
	FCabPassers Heard; // Those closest to a player
	void Sound(const TArray<FCabTrafficWatcher>& Watchers);
};

// The enormous slow freighters. Where one is depends only on the clock.
UCLASS()
class CABTRAFFIC_API ACabGiants : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabGiants();

	bool Start(FString& OutProblem);
	void Fly(double ClockS);

	int32 Count() const { return Ships.Num(); }
	// Where one is, and its size, in data measurements. For hiding underneath
	FVector PlaceOf(int32 Ship) const { return Ships[Ship].Place; }
	FVector SizeOf(int32 Ship) const { return Ships[Ship].SizeM; }
	FVector WayOf(int32 Ship) const { return Ships[Ship].Facing; }
	FVector SpeedOf(int32 Ship) const { return Ships[Ship].Velocity; }
	const FString& IdOf(int32 Ship) const { return Ships[Ship].Id; }

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "giant"; }

private:
	struct FShip
	{
		FString Id;
		FVector Facing = FVector::ForwardVector;
		int32 Way = 0;
		double StartS = 0;
		FVector Middle = FVector::ZeroVector;
		FVector SizeM = FVector::ZeroVector;
		FVector Place = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		bool bWarns = false; // It goes up or down a lock, or is about to
	};
	double HornHeardM = 0, HornBeforeS = 0;
	TArray<FCabFreightWay> Ways;
	TArray<FShip> Ships;
	// The lights of the locks, and the ring of lights that goes up and down with each ship
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> LockLights;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Arrows; // Up and down
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Rings; // For each ship, or null
	void BuildLocks();
	UInstancedStaticMeshComponent* Lamps(const TCHAR* Name, const FLinearColor& Colour);
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Hulls;
};

// Long trains of linked cars on lines of their own, two tracks each. Where one is depends only on the clock.
UCLASS()
class CABTRAFFIC_API ACabTrains : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabTrains();

	bool Start(FString& OutProblem);
	void Fly(double ClockS);

	int32 Count() const { return Trains.Num(); }
	int32 Cars() const;
	struct FCar { FVector Place, Facing; };
	// Where the cars of a train are, in data measurements, from the first to the last. Gives how fast it is, in metres a second
	double CarsOf(int32 Train, double ClockS, TArray<FCar>& Out) const;

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "giant"; }

private:
	struct FTrain
	{
		int32 Way = 0;
		int32 Cars = 0;
		double StartS = 0;
		bool bBack = false; // On the other track, the other way round
		double HornAt = -1000;
		TArray<int32> Models; // For each car, the index of its model
	};
	TArray<FCabFreightWay> Ways;
	TArray<FTrain> Trains;
	double CarM = 0, TracksM = 0, HornS = 0, HornAgainS = 0;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Shown; // One for each model
	TArray<FVector> Middles; // Of each model, in Unreal's measurements
	TArray<FVector> Sizes;
	// The nearest cars are solid
	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> Boxes;
	TArray<FVector> BoxVelocity;
	FCabPassers Heard;
	int32 ModelFor(const FString& Id, const FVector& SizeM);
};

// The lights in the air that show where the official lanes are and which way they go.
UCLASS()
class CABTRAFFIC_API ACabLaneMarkers : public AActor
{
	GENERATED_BODY()

public:
	ACabLaneMarkers();
	void Build(const FCabRouteNetwork& Network);
	virtual void Tick(float DeltaSeconds) override;
	int32 Count() const;
	int32 InStreams() const;

private:
	// The traffic too far away to be there: lights that the graphics card moves along the lanes, only beyond the real traffic
	void BuildStreams(const FCabRouteNetwork& Network);
	void BuildMouths(const FCabRouteNetwork& Network);
	// Along the freight ways and under the tracks of the trains
	void BuildWays(TFunctionRef<void(const FString&, const TArray<FTransform>&, const FLinearColor&, float)> Make);
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Streams;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> ArrowsUp; // Of the columns
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> ArrowsDown;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Lights;
};
