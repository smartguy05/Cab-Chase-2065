#include "CabDust.h"

#include "CabContent.h"
#include "CabDeadZones.h"
#include "CabMoving.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace { double DustOf(const TCHAR* Name) { return FCabContent::Current()->Tuning(FString(TEXT("dead_zones.dust.")) + Name).Get(0); } }

ACabDust::ACabDust()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PrimaryActorTick.bCanEverTick = true;
}

void ACabDust::BeginPlay()
{
	Super::BeginPlay();
	FarM = DustOf(TEXT("far_m"));
	UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* const Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (!Cube || !Paint) { return; }
	UMaterialInstanceDynamic* Pale = UMaterialInstanceDynamic::Create(Paint, this);
	Pale->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.35f, 0.4f, 0.4f));
	Pale->SetVectorParameterValue(TEXT("Glow"), FLinearColor(0.5f, 0.85f, 0.8f));
	Pale->SetScalarParameterValue(TEXT("GlowPower"), DustOf(TEXT("glow")));
	FRandomStream Dice(77);
	for (const FCabDeadZone& Zone : CabDeadZones::All())
	{
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
		CabMoves(*Part);
		Part->SetStaticMesh(Cube);
		Part->SetMaterial(0, Pale);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetupAttachment(RootComponent);
		Part->SetWorldLocation(CabUnits::ToUnreal(Zone.Middle));
		Part->RegisterComponent();
		TArray<FMote>& Its = Motes.AddDefaulted_GetRef();
		// As many for each square metre, whatever its size
		const int32 Many = FMath::RoundToInt32(DustOf(TEXT("per_100_m2")) * PI * Zone.RadiusM * Zone.RadiusM / 100);
		TArray<FTransform> Places;
		for (int32 i = 0; i < Many; ++i)
		{
			const double Turn = Dice.FRandRange(0.f, 2 * UE_PI), Out = Zone.RadiusM * FMath::Sqrt(Dice.FRand());
			Its.Add({ FVector(FMath::Cos(Turn) * Out, FMath::Sin(Turn) * Out, 0), Dice.FRand() * Zone.TallM, Dice.FRandRange(0.7f, 1.3f) * DustOf(TEXT("fall_ms")), Dice.FRandRange(0.5f, 1.5f) * DustOf(TEXT("long_m")) });
			Places.Add(FTransform(FVector(Its.Last().Off.X, -Its.Last().Off.Y, 0) * CabUnits::CmPerM));
		}
		Part->AddInstances(Places, false);
		Part->SetVisibility(false);
		Shown.Add(Part);
	}
}

void ACabDust::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double WideM = DustOf(TEXT("wide_m"));
	for (int32 i = 0; i < Shown.Num(); ++i)
	{
		const FCabDeadZone& Zone = CabDeadZones::All()[i];
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It && !bNear; ++It)
		{
			const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
			bNear = Who && FVector::Dist(CabUnits::FromUnreal(Who->GetActorLocation()), Zone.Middle) < FarM + Zone.RadiusM;
		}
		if (Shown[i]->IsVisible() != bNear) { Shown[i]->SetVisibility(bNear); }
		if (!bNear) { continue; }
		TArray<FTransform> Now;
		Now.Reserve(Motes[i].Num());
		const double High = Zone.Middle.Z + Zone.TallM / 2 - Zone.BottomM();
		for (FMote& One : Motes[i])
		{
			One.Down = FMath::Fmod(One.Down + One.SpeedMs * DeltaSeconds, High);
			// Thin at the top, where it only begins to fall
			const double Is = FMath::Clamp(One.Down / 6, 0.05, 1.0);
			Now.Add(FTransform(FQuat::Identity, FVector(One.Off.X, -One.Off.Y, Zone.TallM / 2 - One.Down) * CabUnits::CmPerM, FVector(WideM, WideM, One.LongM * Is)));
		}
		Shown[i]->BatchUpdateInstancesTransforms(0, Now, false, true, true);
	}
}
