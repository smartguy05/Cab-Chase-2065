#pragma once

#include "GameFramework/Actor.h"
#include "CabPassenger.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
struct FCabItem;

// Somebody who waits at a stop, gets into the cab or walks away from it. Stand-ins until each has a model of their own.
UCLASS()
class ACabPassenger : public AActor
{
	GENERATED_BODY()

public:
	ACabPassenger();
	// Those of a line of fares.json. Two for twins.
	void Dress(const FCabItem* Fare);
	bool IsShown() const { return bShown; }
	void Hide();
	// A light above them that only the owner's player sees, as large from far away as from near
	void Wave(bool bOn);
	// Beside the place where the cab stops, on the pier or in the garage there. False if there is nothing to stand on.
	bool WaitAt(const FString& PlaceId, const FVector& Place);
	// How far in they are, from 0 at the stop to 1 in the cab
	void Board(double Share, const FVector& Cab);
	// Out of the cab, across the stop and away
	void Leave(const FString& PlaceId, const FVector& Place, const FVector& Cab);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Bodies;
	FString Dressed;
	bool bShown = false;
	TArray<FVector> Way; // The ground under them, from the cab's side to the door
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Lamp;
	FVector WaitsFor = FVector::ZeroVector; // The place that Way was made for
	double WalkedM = -1; // Below 0 while nobody walks away
	bool bSteps = false; // Their legs move

	bool Find(const FString& PlaceId, const FVector& Place);
	void Stand(const FVector& Foot, const FVector& Looks);
	void Step(bool bOn);
};
