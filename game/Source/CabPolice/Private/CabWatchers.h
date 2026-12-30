#pragma once

#include "CabLaw.h"
#include "GameFramework/Actor.h"
#include "CabWatchers.generated.h"

class FCabRouteNetwork;
class UStaticMesh;
class UStaticMeshComponent;

// The street cameras and scanner gates, as players see them. What they notice is decided in UCabWanted.
UCLASS()
class ACabWatchers : public AActor
{
	GENERATED_BODY()

public:
	ACabWatchers();
	void Build(const FCabRouteNetwork& Network, const TArray<FCabWatchPlace>& Cameras, const TArray<FCabWatchPlace>& Gates);
	void Show(const TArray<FCabWatchPlace>& Cameras, const TArray<FCabWatchPlace>& Gates, double ClockS);

private:
	enum ELook { Calm, Warning, Alarm, Looks };
	struct FCamera
	{
		TWeakObjectPtr<UStaticMeshComponent> Mount, Head;
		double Turned = 0, Tilted = 0; // Degrees, from the way it faces
		bool bSees = false;
		bool bHung = false;
	};
	// A road whose two ways are at different heights has a frame around each
	struct FGate
	{
		int32 Of = 0;
		int32 Wide = 0;
		double AcrossM = 12; // How wide it stands
		FVector Place = FVector::ZeroVector, Way = FVector::ForwardVector;
		TWeakObjectPtr<UStaticMeshComponent> Frame, Back, Sheet; // Back faces the other way of the road, if both go through it
		int32 Look = Calm;
	};
	TArray<FCamera> CameraBodies;
	TArray<FGate> GateBodies;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> Models; // Kept, because the looks change all the time
	double CameraTimes = 1, SweepDeg = 0, SweepS = 1, WarnM = 0, AlarmS = 0;
	double LastS = 0;

	UStaticMesh* Model(const FString& Name);
	UStaticMeshComponent* Add(const FString& Name, const FVector& Place, const FQuat& Turn, double Times = 1);
	// A bar to the nearest building, so that a camera does not float.
	void Hang(FCamera& Camera, const FCabWatchPlace& One);
};
