#pragma once

#include "GameFramework/Actor.h"
#include "CabRooms.generated.h"

class FJsonObject;
class UInstancedStaticMeshComponent;

// The rooms that an alley goes straight through, with everybody in them: they look up, step aside or go on dancing.
// tools/rooms makes the models, and tools/grey_district/rooms.py finds their places and writes Grey/rooms.json.
UCLASS()
class ACabRooms : public AActor
{
	GENERATED_BODY()

public:
	ACabRooms();
	void Build(const FJsonObject& Rooms);
	virtual void Tick(float DeltaSeconds) override;

	// Where somebody looks, in degrees to the left of the way: at a cab that is near, and never further round than this from their own side
	static double Look(double Face, const FVector2D& From, const FVector2D& Cab, double WithinM, double MostDeg);
	// How far somebody stands aside, from 0 to 1, for a cab at this distance
	static double Aside(double FarM, double WithinM);

private:
	enum class EDoes : uint8 { Looks, Steps, Dances };
	struct FPerson { int32 Kind = 0, Index = 0; FVector2D At = FVector2D::ZeroVector; double Up = 0, Face = 0, Now = 0, By = 0; EDoes Does = EDoes::Looks; bool bPartner = false; };
	struct FRoom { FTransform At; FVector Middle = FVector::ZeroVector; double FarM = 0; FQuat Upright = FQuat::Identity; TArray<FPerson> People; };
	FTransform Stand(const FRoom& Room, const FPerson& Person) const;
	TArray<FRoom> Rooms;
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Kinds;
	double ClockS = 0, LookM = 0, MostDeg = 0, TurnDeg = 0, StepM = 0, StepWithinM = 0, StepsPerS = 0, DanceDeg = 0, DanceM = 0, StirM = 0;
};
