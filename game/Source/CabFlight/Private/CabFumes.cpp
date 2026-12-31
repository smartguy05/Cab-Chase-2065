#include "CabFumes.h"

#include "CabContent.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CabMoving.h"
#include "CabSmog.h"

namespace
{
	constexpr double FallMs2 = 12;
	constexpr double SmokeDrag = 1.6, SmokeRiseMs = 2.2;
	constexpr double SparkM = 0.05;
	constexpr int32 MostPuffs = 140, MostSparks = 160; // The oldest go first

	double Of(const TCHAR* Name) { return FCabContent::Current()->Tuning(FString(TEXT("fumes.")) + Name).Get(0); }
	double Between(double From, double To) { return FMath::FRandRange(From, To); }
}

UCabFumes::UCabFumes()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

bool UCabFumes::Make()
{
	if (Clouds && Streaks) { return true; }
	UMaterialInterface* Soft = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Puff.M_Puff"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (!Soft || !Paint) { return false; }
	auto Part = [this](const TCHAR* Shape, UMaterialInterface* Its, int32 Floats)
	{
		UInstancedStaticMeshComponent* One = NewObject<UInstancedStaticMeshComponent>(this);
		CabMoves(*One);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, Shape));
		One->SetMaterial(0, Its);
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCastShadow(false);
		One->SetNumCustomDataFloats(Floats);
		One->SetUsingAbsoluteLocation(true);
		One->SetUsingAbsoluteRotation(true);
		One->SetUsingAbsoluteScale(true);
		One->SetupAttachment(this);
		One->RegisterComponent();
		One->SetWorldTransform(FTransform::Identity);
		return One;
	};
	Clouds = Part(TEXT("/Engine/BasicShapes/Sphere.Sphere"), Soft, 3);
	UMaterialInstanceDynamic* Hot = UMaterialInstanceDynamic::Create(Paint, this);
	Hot->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
	Hot->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.5f, 0.12f));
	Hot->SetScalarParameterValue(TEXT("GlowPower"), 9);
	Streaks = Part(TEXT("/Engine/BasicShapes/Cube.Cube"), Hot, 0);
	return true;
}

void UCabFumes::Puff(const FVector& Place, const FVector& Velocity, double SizeM, double GrownM, double LastS, double Heat, double Thick)
{
	if (Puffs.Num() >= MostPuffs) { Puffs.RemoveAt(0); }
	Puffs.Add({ Place, Velocity, LastS, SizeM, GrownM, Heat, Thick, Between(0, 100) });
	SetComponentTickEnabled(true);
}

void UCabFumes::Spark(const FVector& Place, const FVector& Velocity)
{
	if (Sparks.Num() >= MostSparks) { Sparks.RemoveAt(0); }
	Sparks.Add({ Place, Velocity, Between(0.25, 0.8) });
	SetComponentTickEnabled(true);
}

void UCabFumes::Hurting(double Health, const FVector& PlaceM, const FVector& VelocityMs, double Seconds)
{
	auto Near = [&](double WithinM) { return PlaceM + FMath::VRand() * Between(0, WithinM); };
	if (Health < Of(TEXT("sparks_below")))
	{
		SparksInS -= Seconds;
		if (SparksInS <= 0)
		{
			SparksInS = Of(TEXT("sparks_every_s")) * Between(0.4, 1.6);
			const FVector From = Near(0.3);
			for (int32 i = FMath::RandRange(5, 12); i > 0; --i) { Spark(From, VelocityMs * 0.85 + FMath::VRand() * Between(2, 7) + FVector(0, 0, 2)); }
		}
	}
	// The worse it is, the thicker
	const double SmokeBelow = FMath::Max(1.0, Of(TEXT("smoke_below"))), FlamesBelow = Of(TEXT("flames_below"));
	SmokeOwed = Health < SmokeBelow ? SmokeOwed + Seconds * Of(TEXT("smoke_per_s")) * (0.5 + 0.5 * (1 - Health / SmokeBelow)) : 0;
	for (; SmokeOwed >= 1; --SmokeOwed) { Puff(Near(0.3), VelocityMs * 0.7 + FMath::VRand() * 0.8 + FVector(0, 0, 1.5), Between(0.4, 0.7), Between(1.8, 3.2), Between(0.9, 1.7), 0, Of(TEXT("smoke_thick"))); }
	FlameOwed = Health < FlamesBelow ? FlameOwed + Seconds * Of(TEXT("flames_per_s")) : 0;
	for (; FlameOwed >= 1; --FlameOwed) { Puff(Near(0.45), VelocityMs * 0.93 + FMath::VRand() * 0.8 + FVector(0, 0, 2), Between(0.5, 0.9), Between(0.6, 1.2), Between(0.2, 0.45), 1, 0.8); }
}

void UCabFumes::Screen(const FVector& PlaceM, const FVector& VelocityMs, double Seconds)
{
	for (ScreenOwed += Seconds * Of(TEXT("screen_per_s")); ScreenOwed >= 1; --ScreenOwed)
	{
		Puff(PlaceM + FMath::VRand() * 0.8, VelocityMs * 0.15 + FMath::VRand() * 2, Between(1, 1.6), Between(6, 9), Between(2, 3), 0, 0.85);
	}
}

void UCabFumes::Stir(const FVector& PlaceM, const FVector& VelocityMs, double Much, double Seconds)
{
	const FVector Side = FVector::CrossProduct(VelocityMs, FVector::UpVector).GetSafeNormal();
	for (StirOwed += Seconds * FMath::Lerp(Of(TEXT("stir_per_s.least")), Of(TEXT("stir_per_s.most")), Much); StirOwed >= 1; --StirOwed)
	{
		// Curls away to both sides
		const double Way = FMath::RandBool() ? 1 : -1;
		Puff(PlaceM + Side * Way * 0.8 + FMath::VRand() * 0.5, VelocityMs * 0.08 + Side * Way * Between(1, 2 + 4 * Much) + FMath::VRand() * 1.2, Between(0.8, 1.4), Between(3, 4 + 4 * Much), CabSmog::Numbers().LastsS * Between(0.7, 1), -1, FMath::Lerp(0.3, 0.7, Much));
	}
}

void UCabFumes::Knock(const FVector& PlaceM, const FVector& AwayM, const FVector& VelocityMs, double Hard)
{
	for (int32 i = FMath::RoundToInt32(6 + 60 * Hard); i > 0; --i) { Spark(PlaceM, VelocityMs * 0.5 + (AwayM * 0.7 + FMath::VRand()) * Between(3, 8 + 14 * Hard)); }
	for (int32 i = FMath::RoundToInt32(5 * Hard); i > 0; --i) { Puff(PlaceM, VelocityMs * 0.4 + (AwayM + FMath::VRand()) * Between(1, 3), 0.5, Between(1.5, 2.8), Between(0.5, 1), 0, 0.3); }
}

void UCabFumes::Burst(const FVector& PlaceM, const FVector& VelocityMs)
{
	const FVector On = VelocityMs * 0.25;
	for (int32 i = 0; i < 34; ++i) { Puff(PlaceM + FMath::VRand() * 0.6, On + FMath::VRand() * Between(2, 13), Between(1, 2), Between(3, 6), Between(0.5, 1.2), 1, 0.9); }
	for (int32 i = 0; i < 40; ++i) { Puff(PlaceM + FMath::VRand(), On + FMath::VRand() * Between(2, 9), Between(0.8, 1.6), Between(4, 8), Between(1.4, 2.9), 0.8, 0.75); }
	for (int32 i = 0; i < 90; ++i) { Spark(PlaceM, On + FMath::VRand() * Between(8, 34)); }
}

void UCabFumes::Clear()
{
	Puffs.Reset();
	Sparks.Reset();
	SmokeOwed = FlameOwed = 0;
	if (Clouds) { Clouds->ClearInstances(); }
	if (Streaks) { Streaks->ClearInstances(); }
	SetComponentTickEnabled(false);
}

void UCabFumes::Draw()
{
	if (!Make()) { return; }
	auto Fit = [](UInstancedStaticMeshComponent& Its, const TArray<FTransform>& Now)
	{
		if (Its.GetInstanceCount() == Now.Num()) { Its.BatchUpdateInstancesTransforms(0, Now, true, true, true); return; }
		Its.ClearInstances();
		Its.AddInstances(Now, false, true);
	};
	TArray<FTransform> Now;
	TArray<float> About;
	for (const FBit& One : Puffs)
	{
		const double U = One.AgeS / One.LastS;
		Now.Add(FTransform(FQuat::Identity, CabUnits::ToUnreal(One.Place), FVector(FMath::Lerp(One.SizeM, One.GrownM, FMath::Sqrt(U)))));
		// Fire cools down into smoke
		About.Append({ float(One.Heat < 0 ? One.Heat : One.Heat * FMath::Square(1 - U)), float(One.Thick * FMath::Min(1.0, One.AgeS / 0.06) * (1 - U) * (1 - 0.3 * U)), float(One.Seed) });
	}
	Fit(*Clouds, Now);
	for (int32 i = 0; i < Puffs.Num(); ++i) { Clouds->SetCustomData(i, MakeArrayView(&About[i * 3], 3), i == Puffs.Num() - 1); }
	Now.Reset();
	for (const FBit& One : Sparks)
	{
		const FVector Way(One.Velocity.X, -One.Velocity.Y, One.Velocity.Z);
		const double Left = 1 - One.AgeS / One.LastS;
		Now.Add(FTransform(Way.ToOrientationQuat(), CabUnits::ToUnreal(One.Place), FVector(FMath::Clamp(Way.Size() * 0.03, 0.08, 0.9) * SparkSize, SparkM * Left * SparkSize, SparkM * Left * SparkSize)));
	}
	Fit(*Streaks, Now);
}

void UCabFumes::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self)
{
	Super::TickComponent(DeltaSeconds, Kind, Self);
	auto Age = [&](TArray<FBit>& All) { All.RemoveAll([&](FBit& One) { One.AgeS += DeltaSeconds; return One.AgeS >= One.LastS; }); };
	Age(Puffs);
	Age(Sparks);
	for (FBit& One : Puffs)
	{
		One.Velocity = FMath::Lerp(FVector(0, 0, SmokeRiseMs), One.Velocity, FMath::Exp(-SmokeDrag * DeltaSeconds));
		One.Place += One.Velocity * DeltaSeconds;
	}
	for (FBit& One : Sparks)
	{
		One.Velocity.Z -= FallMs2 * DeltaSeconds;
		One.Place += One.Velocity * DeltaSeconds;
	}
	Draw();
	if (!Count()) { SetComponentTickEnabled(false); }
}
