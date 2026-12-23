#pragma once

#include "VehicleRules.h"

class AActor;
class UInstancedStaticMeshComponent;

// Draws every vehicle but the players' cabs. All vehicles of one kind and detail are one group of
// instances. Each frame: Show for each vehicle, then Send.
class FFleet
{
public:
	// The plain scene has only the simple shapes. False if a generated asset is missing.
	bool Start(AActor* InOwner, bool bPlain);

	// Id counts from 0 and stays with one vehicle. bJumped means that it is somewhere else now, so it must not blur.
	void Show(int32 Id, CabTest::EVehicle Vehicle, bool bFar, const FTransform& Place, int32 Paint, bool bJumped);
	void Send();

	FString Summary() const;

private:
	struct FGroup
	{
		UInstancedStaticMeshComponent* Part = nullptr; // Its owner keeps it alive
		TArray<FTransform> Places;
		TArray<FTransform> Before;
		TArray<int32> Free; // Empty places, which have no size
		bool bPaints = false;
	};

	struct FPlace
	{
		int32 Group = -1;
		int32 Index = -1;
		int32 Paint = -1;
	};

	int32 GroupFor(CabTest::EVehicle Vehicle, bool bFar) const { return int32(Vehicle) * 2 + bFar; }
	void Leave(FPlace& Place);

	AActor* Owner = nullptr;
	bool bPlainScene = false;
	TArray<FGroup> Groups;
	TArray<FPlace> Vehicles;
};
