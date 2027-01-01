#include "CabDens.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabObstacle.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabDens, Log, All);

ACabDens::ACabDens()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACabDens::EAnswer ACabDens::Answer(int32 Known, int32 Needed, bool bSeen, bool bPaid, int32 Marks, int32 Cost)
{
	if (Known < Needed) { return EAnswer::NotKnown; }
	if (bSeen) { return EAnswer::Seen; }
	return bPaid || Marks >= Cost ? EAnswer::Opens : EAnswer::Poor;
}

void ACabDens::Build(const FJsonObject& Hides)
{
	SlideS = FMath::Max(0.1, FCabContent::Current()->Tuning(TEXT("dens.slides_s")).Get(0));
	for (const TSharedPtr<FJsonValue>& One : Hides.GetArrayField(TEXT("rooms")))
	{
		const FJsonObject& Its = *One->AsObject();
		const TArray<TSharedPtr<FJsonValue>>& Place = Its.GetArrayField(TEXT("at")), & Size = Its.GetArrayField(TEXT("size"));
		FDen Den;
		Den.Id = Its.GetStringField(TEXT("id")), Den.Faction = Its.GetStringField(TEXT("faction"));
		Den.At = CabFacing(FVector(Place[0]->AsNumber(), Place[1]->AsNumber(), Place[2]->AsNumber()), Place[3]->AsNumber(), 0);
		Den.HalfWideM = Size[0]->AsNumber() / 2, Den.DeepM = Size[1]->AsNumber();
		FBox Whole(ForceInit);
		for (const TCHAR* Side : { TEXT("left"), TEXT("right") })
		{
			const FString Name = FString::Printf(TEXT("%s_%s"), *Its.GetStringField(TEXT("model")), Side);
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
			if (!Mesh) { UE_LOG(LogCabDens, Error, TEXT("The model of %s was not found"), *Name); continue; }
			UStaticMeshComponent* Leaf = NewObject<UStaticMeshComponent>(this);
			CabMoves(*Leaf);
			Leaf->SetStaticMesh(Mesh);
			Leaf->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			Leaf->SetupAttachment(RootComponent);
			Leaf->SetWorldTransform(Den.At);
			Leaf->RegisterComponent();
			Den.Leaves.Add(Leaf);
			Whole += Mesh->GetBoundingBox();
		}
		if (Den.Leaves.Num() != 2) { continue; }
		HalfM = Whole.GetExtent().X / CabUnits::CmPerM;
		Den.Plate = NewObject<UBoxComponent>(this);
		Den.Plate->SetBoxExtent(Whole.GetExtent());
		Den.Plate->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Den.Plate->SetCollisionObjectType(ECC_WorldDynamic);
		Den.Plate->SetupAttachment(RootComponent);
		Den.Plate->SetWorldTransform(FTransform(FQuat::Identity, Whole.GetCenter()) * Den.At);
		Den.Plate->RegisterComponent();
		Dens.Add(Den);
	}
	UE_LOG(LogCabDens, Display, TEXT("%d hidden garages"), Dens.Num());
}

int32 ACabDens::At(const FVector& CabM, double NearM, FVector& Out) const
{
	for (int32 i = 0; i < Dens.Num(); ++i)
	{
		const FVector In = Dens[i].At.InverseTransformPosition(CabUnits::ToUnreal(CabM)) / CabUnits::CmPerM;
		Out = FVector(In.X, -In.Y, In.Z);
		if (FMath::Abs(Out.X) < Dens[i].HalfWideM && Out.Y > -NearM && Out.Y < Dens[i].DeepM && Out.Z > -3 && Out.Z < 9) { return i; }
	}
	return INDEX_NONE;
}

void ACabDens::Ask(int32 Index)
{
	// A little longer than a frame, so that it does not matter who ticks first
	if (Dens.IsValidIndex(Index)) { Dens[Index].AskedS = 0.3; }
}

bool ACabDens::IsShut(const FString& Id) const
{
	const FDen* Its = Dens.FindByPredicate([&](const FDen& One) { return One.Id == Id; });
	return Its && Its->Open < 0.02;
}

bool ACabDens::IsSomebodyIn(const FDen& Den) const
{
	// A cab is about five metres long, and nobody wants a door on its boot
	const FVector Room = Den.Plate->GetUnscaledBoxExtent() + FVector(0, 290, 0);
	TArray<FOverlapResult> In;
	FCollisionObjectQueryParams Kinds(ECC_Pawn);
	Kinds.AddObjectTypesToQuery(ECC_WorldDynamic);
	Kinds.AddObjectTypesToQuery(ECC_Vehicle);
	GetWorld()->OverlapMultiByObjectType(In, Den.Plate->GetComponentLocation(), Den.Plate->GetComponentQuat(), Kinds, FCollisionShape::MakeBox(Room));
	return In.ContainsByPredicate([](const FOverlapResult& One) { return Cast<ACabPawn>(One.GetActor()) || Cast<ICabObstacle>(One.GetActor()); });
}

void ACabDens::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	for (FDen& One : Dens)
	{
		One.AskedS = FMath::Max(0.0, One.AskedS - DeltaSeconds);
		const bool bWanted = One.AskedS > 0;
		if (bWanted ? One.Open >= 1 : One.Open <= 0) { continue; }
		if (!bWanted && IsSomebodyIn(One)) { continue; }
		const double Before = One.Open;
		One.Open = FMath::Clamp(Before + (bWanted ? 1 : -1) * DeltaSeconds / SlideS, 0.0, 1.0);
		const double By = FMath::SmoothStep(0.0, 1.0, One.Open) * HalfM * CabUnits::CmPerM;
		for (int32 i = 0; i < 2; ++i) { One.Leaves[i]->SetWorldLocation(One.At.TransformPosition(FVector(i ? By : -By, 0, 0))); }
		// While it moves nobody fits through
		if (const bool bPlate = One.Open < 0.85; bPlate != One.bPlate)
		{
			One.bPlate = bPlate;
			One.Plate->SetCollisionEnabled(bPlate ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
		if (Before <= 0 || One.Open <= 0) { CabHorn::Thud(this, One.Plate->GetComponentLocation(), Before <= 0 ? 0.3 : 0.7); }
	}
}
