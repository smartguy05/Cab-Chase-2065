#include "Fleet.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "SceneAssets.h"

using namespace CabTest;

namespace
{
	const FTransform Nowhere(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	// How many places a new group gets, so that groups seldom grow while the game runs.
	constexpr int32 Spare = 16;

	FString MeshPath(EVehicle Vehicle, bool bFar, bool bPlain)
	{
		if (bPlain)
		{
			return bFar ? SimpleCabPath() : CabPath();
		}
		switch (Vehicle)
		{
		case EVehicle::Simple: return LookPath(bFar ? TEXT("SM_VanSimple") : TEXT("SM_Van"));
		case EVehicle::Police: return LookPath(TEXT("SM_Police"));
		default: return VehiclePath(VehicleInfo(Vehicle).Name, bFar);
		}
	}

	// How much of a vehicle's own colour its paint covers. Working vehicles and cabs keep their colours, and
	// half of the fancy cars do.
	float PaintCovers(EVehicle Vehicle, int32 Paint)
	{
		return Vehicle == EVehicle::Simple ? 1.f : Vehicle >= EVehicle::Diadem && Vehicle <= EVehicle::Vesper ? float(Paint % 2) : 0;
	}
}

bool FFleet::Start(AActor* InOwner, bool bPlain)
{
	Owner = InOwner;
	bPlainScene = bPlain;
	Groups.SetNum(VehicleCount * 2);
	bool bGood = true;
	for (int32 I = 0; I < Groups.Num(); ++I)
	{
		const EVehicle Vehicle = EVehicle(I / 2);
		if (bPlain && Vehicle != EVehicle::Simple)
		{
			continue;
		}
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath(Vehicle, I % 2 == 1, bPlain));
		if (!Mesh)
		{
			bGood = false;
			continue;
		}
		FGroup& Group = Groups[I];
		Group.bPaints = Vehicle == EVehicle::Simple || (Vehicle >= EVehicle::Diadem && Vehicle <= EVehicle::Vesper);
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(Owner);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetGenerateOverlapEvents(false);
		Part->SetStaticMesh(Mesh);
		Part->SetHasPerInstancePrevTransforms(true);
		Part->SetNumCustomDataFloats(Group.bPaints ? PaintData : 0);
		Part->RegisterComponent();
		Group.Part = Part;
	}
	return bGood;
}

void FFleet::Leave(FPlace& Place)
{
	if (Place.Group >= 0)
	{
		FGroup& Group = Groups[Place.Group];
		Group.Places[Place.Index] = Group.Before[Place.Index] = Nowhere;
		Group.Free.Add(Place.Index);
	}
	Place = FPlace();
}

void FFleet::Show(int32 Id, EVehicle Vehicle, bool bFar, const FTransform& Where, int32 Paint, bool bJumped)
{
	Vehicle = bPlainScene ? EVehicle::Simple : Vehicle;
	if (Id >= Vehicles.Num())
	{
		Vehicles.SetNum(Id + 1);
	}
	FPlace& Place = Vehicles[Id];
	const int32 Wanted = GroupFor(Vehicle, bFar);
	if (Place.Group != Wanted)
	{
		// Where it was before is still right if only its detail changes
		const FTransform Last = Place.Group >= 0 ? Groups[Place.Group].Places[Place.Index] : Where;
		Leave(Place);
		FGroup& Group = Groups[Wanted];
		if (Group.Free.IsEmpty())
		{
			const int32 First = Group.Places.Num();
			TArray<FTransform> More;
			More.Init(Nowhere, Spare);
			Group.Places.Append(More);
			Group.Before.Append(More);
			for (int32 I = Spare - 1; I >= 0; --I)
			{
				Group.Free.Add(First + I);
			}
			Group.Part->AddInstances(More, false, true, false);
		}
		Place.Group = Wanted;
		Place.Index = Group.Free.Pop(EAllowShrinking::No);
		Group.Places[Place.Index] = Last;
	}
	FGroup& Group = Groups[Place.Group];
	Group.Before[Place.Index] = bJumped ? Where : Group.Places[Place.Index];
	Group.Places[Place.Index] = Where;
	if (Group.bPaints && Place.Paint != Paint)
	{
		Place.Paint = Paint;
		const FLinearColor& Colour = Paints[Paint % PaintCount];
		const float Own[PaintData] = {Colour.R, Colour.G, Colour.B, PaintCovers(Vehicle, Paint)};
		Group.Part->SetCustomData(Place.Index, Own, false);
	}
}

void FFleet::Send()
{
	for (FGroup& Group : Groups)
	{
		if (!Group.Places.IsEmpty())
		{
			Group.Part->BatchUpdateInstancesTransforms(0, Group.Places, Group.Before, true, true);
		}
	}
}

FString FFleet::Summary() const
{
	int32 Used = 0;
	int32 Places = 0;
	for (const FGroup& Group : Groups)
	{
		Used += !Group.Places.IsEmpty();
		Places += Group.Places.Num();
	}
	return FString::Printf(TEXT("%d groups of vehicles with %d places"), Used, Places);
}
