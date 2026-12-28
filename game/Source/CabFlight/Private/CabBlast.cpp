#include "CabBlast.h"

#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	// Shown only. First draft, not tested
	constexpr double AllGoneS = 2.9;
	constexpr double FlashS = 0.45;
	constexpr float FlashCandelas = 2000;
	constexpr double FlameGlow = 3.5;
	constexpr double FallMs2 = 14;
	constexpr double KeepsOfSpeed = 0.25;
	constexpr double DragPerS[] = { 3.5, 0.7, 0.7 };
}

UCabBlast::UCabBlast()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
}

void UCabBlast::Make()
{
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	const FLinearColor Colours[] = { FLinearColor::Black, FLinearColor(0.55f, 0.38f, 0.04f), FLinearColor(0.02f, 0.02f, 0.02f) };
	for (int32 i = 0; i < Parts; ++i)
	{
		UInstancedStaticMeshComponent* One = NewObject<UInstancedStaticMeshComponent>(this);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, i == Fire ? TEXT("/Engine/BasicShapes/Sphere.Sphere") : TEXT("/Engine/BasicShapes/Cube.Cube")));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCastShadow(i >= Pieces);
		One->SetUsingAbsoluteLocation(true);
		One->SetUsingAbsoluteRotation(true);
		One->SetUsingAbsoluteScale(true);
		if (Paint)
		{
			UMaterialInstanceDynamic* Its = UMaterialInstanceDynamic::Create(Paint, this);
			Its->SetVectorParameterValue(TEXT("Colour"), Colours[i]);
			if (i == Fire)
			{
				Its->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.22f, 0.02f));
				Flame = Its;
			}
			One->SetMaterial(0, Its);
		}
		One->SetupAttachment(this);
		One->RegisterComponent();
		Shapes.Add(One);
	}
	Lamp = NewObject<UPointLightComponent>(this);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetLightColor(FLinearColor(1.f, 0.55f, 0.25f));
	Lamp->SetAttenuationRadius(60 * CabUnits::CmPerM);
	Lamp->SetCastShadows(false);
	Lamp->SetupAttachment(this);
	Lamp->RegisterComponent();
}

void UCabBlast::Start(const FVector& PlaceM, const FVector& VelocityMs)
{
	if (Shapes.IsEmpty()) { Make(); }
	Middle = PlaceM;
	ForS = 0;
	const FVector On = VelocityMs * KeepsOfSpeed;
	auto Fill = [this](EPart Part, int32 Count, TFunctionRef<FBit()> One)
	{
		Bits[Part].Reset();
		for (int32 i = 0; i < Count; ++i) { Bits[Part].Add(One()); }
	};
	auto Between = [](double From, double To) { return FMath::FRandRange(From, To); };
	Fill(Fire, 46, [&] { return FBit{ On + FMath::VRand() * Between(3, 24), FVector(Between(0.8, 3)), FRotator::ZeroRotator, 0.1, Between(0.6, 1.6) }; });
	auto Piece = [&]
	{
		return FBit{ On + FMath::VRand() * Between(10, 28) + FVector(0, 0, 5), FVector(Between(0.3, 1.3), Between(0.2, 0.8), Between(0.05, 0.25)), FRotator(Between(-500, 500), Between(-500, 500), Between(-500, 500)), 0.02, Between(2, AllGoneS) };
	};
	Fill(Pieces, 16, Piece);
	Fill(Dark, 14, Piece);
	Lamp->SetWorldLocation(CabUnits::ToUnreal(Middle));
	SetComponentTickEnabled(true);
	Draw();
}

void UCabBlast::Stop()
{
	ForS = -1;
	SetComponentTickEnabled(false);
	for (UInstancedStaticMeshComponent* One : Shapes) { One->ClearInstances(); }
	if (Lamp) { Lamp->SetIntensity(0); }
}

void UCabBlast::Draw()
{
	for (int32 i = 0; i < Parts; ++i)
	{
		TArray<FTransform> Now;
		for (const FBit& One : Bits[i])
		{
			// The air slows it down, and pieces fall
			const double Went = (1 - FMath::Exp(-DragPerS[i] * ForS)) / DragPerS[i];
			FVector Place = Middle + One.Velocity * Went;
			if (i >= Pieces) { Place.Z -= FallMs2 * ForS * ForS / 2; }
			const double Grown = FMath::Clamp(ForS / One.GrowS, 0.05, 1.0), Left = FMath::Clamp((One.GoneS - ForS) / (One.GoneS * 0.6), 0.0, 1.0);
			Now.Add(FTransform((One.Spin * ForS).Quaternion(), CabUnits::ToUnreal(Place), One.SizeM * FMath::Max(0.001, Grown * Left)));
		}
		if (Shapes[i]->GetInstanceCount() != Now.Num())
		{
			Shapes[i]->ClearInstances();
			Shapes[i]->AddInstances(Now, false, true);
		}
		else { Shapes[i]->BatchUpdateInstancesTransforms(0, Now, true, true, true); }
	}
	if (Flame) { Flame->SetScalarParameterValue(TEXT("GlowPower"), FlameGlow * FMath::Exp(-ForS * 1.3)); }
	Lamp->SetIntensity(FlashCandelas * FMath::Square(FMath::Clamp(1 - ForS / FlashS, 0.0, 1.0)));
}

void UCabBlast::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self)
{
	Super::TickComponent(DeltaSeconds, Kind, Self);
	if (!IsOn()) { return; }
	ForS += DeltaSeconds;
	if (ForS > AllGoneS) { Stop(); }
	else { Draw(); }
}
