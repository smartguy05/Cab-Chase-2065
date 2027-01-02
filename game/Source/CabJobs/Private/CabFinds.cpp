#include "CabFinds.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabHidden.h"
#include "CabHorn.h"
#include "CabJobs.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr double JumpS = 0.7, FlashS = 0.55, ShelfM = 0.8;

	double Of(const FString& Name) { return FCabContent::Current()->Tuning(TEXT("finds.") + Name).Get(0); }
	bool OnRoof(const FString& Set)
	{
		const TSharedPtr<FJsonValue> On = FCabContent::Current()->Value(TEXT("tuning"), TEXT("finds.sets.") + Set + TEXT(".on"));
		return On && On->AsString() == TEXT("roof");
	}
	// The middle of the thing itself, where the glint is and where the cab must be near
	FVector MiddleOf(const FCabHidden& Its) { return OnRoof(Its.Set) ? Its.Place + FVector(0, 0, Of(TEXT("mast_m"))) : Its.Place + Its.Out * ShelfM + FVector(0, 0, Its.Set == TEXT("signs") ? 0 : 0.7); }
}

bool CabWallBetween(const UWorld& World, const FVector& From, const FVector& To, const AActor* Cab, FHitResult* Unreal)
{
	FCollisionQueryParams Skip;
	Skip.AddIgnoredActor(Cab);
	FHitResult Hit;
	for (int32 Boxes = 0; Boxes < 8 && World.LineTraceSingleByObjectType(Hit, CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FCollisionObjectQueryParams(ECC_WorldStatic), Skip); ++Boxes)
	{
		const UPrimitiveComponent* Part = Hit.GetComponent();
		if (!Part || Part->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
		{
			if (Unreal) { *Unreal = Hit; }
			return true;
		}
		Skip.AddIgnoredComponent(Part);
	}
	return false;
}

ACabFinds::ACabFinds()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabFinds::Show(const FCabHidden& Its, bool bFound)
{
	const TCHAR* const Model = Its.Set == TEXT("dogs") ? TEXT("find_dog") : Its.Set == TEXT("cats") ? TEXT("find_cat") : Its.Set == TEXT("signs") ? TEXT("find_sign") : TEXT("find_booster");
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), Model, Model, Model));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Mesh || !Paint || !Cube) { UE_LOG(LogCabJobs, Error, TEXT("The model %s is missing"), Model); return; }
	FShown& One = Shown.AddDefaulted_GetRef();
	One.Its = &Its;
	auto Ready = [this](UStaticMeshComponent* Part)
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetOnlyOwnerSee(true); // The other player may still have to find it
		Part->SetCastShadow(false);
		Part->SetupAttachment(RootComponent);
		Part->RegisterComponent();
	};
	const bool bShelf = Its.Set == TEXT("dogs") || Its.Set == TEXT("cats");
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetStaticMesh(Mesh);
	Ready(Body);
	// Models look at their own -Y, which comes in as Unreal's +Y
	Body->SetWorldLocationAndRotation(CabUnits::ToUnreal(Its.Place + Its.Out * (bShelf ? ShelfM : 0)), FRotator(0, -Its.Yaw - 90, 0));
	One.Model = Body;
	if (bShelf)
	{
		UStaticMeshComponent* Shelf = NewObject<UStaticMeshComponent>(this);
		Shelf->SetStaticMesh(Cube);
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Paint, this);
		Look->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.05f, 0.09f, 0.08f));
		Look->SetVectorParameterValue(TEXT("Glow"), FLinearColor::Black);
		Shelf->SetMaterial(0, Look);
		Shelf->SetOnlyOwnerSee(true);
		Ready(Shelf);
		Shelf->SetWorldLocationAndRotation(CabUnits::ToUnreal(Its.Place + Its.Out * ShelfM - FVector(0, 0, 0.07)), FRotator(0, -Its.Yaw, 0));
		Shelf->SetWorldScale3D(FVector(ShelfM * 2, 1.8, 0.14));
		Shelf->AttachToComponent(Body, FAttachmentTransformRules::KeepWorldTransform); // Goes when it goes
	}
	if (bFound) { return; }
	UInstancedStaticMeshComponent* Star = NewObject<UInstancedStaticMeshComponent>(this);
	Star->SetStaticMesh(Cube);
	UMaterialInstanceDynamic* Light = UMaterialInstanceDynamic::Create(Paint, this);
	Light->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
	Light->SetVectorParameterValue(TEXT("Glow"), FLinearColor(0.12f, 1.f, 0.85f));
	Light->SetScalarParameterValue(TEXT("GlowPower"), 9);
	Star->SetMaterial(0, Light);
	Ready(Star);
	for (const TPair<double, double>& Ray : { TPair<double, double>(0, 1), TPair<double, double>(90, 1), TPair<double, double>(45, 0.45), TPair<double, double>(-45, 0.45) })
	{
		Star->AddInstance(FTransform(FRotator(0, 0, Ray.Key), FVector::ZeroVector, FVector(0.02, 0.07, 1.8 * Ray.Value)));
	}
	Star->SetWorldLocation(CabUnits::ToUnreal(MiddleOf(Its) + Its.Out * 0.6));
	Star->SetVisibility(false);
	One.Glint = Star;
}

// Two arrows, one over the other. The shape alone tells it from the glint of a hidden thing
void ACabFinds::MarkDares()
{
	bMarked = true;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	const UCabCity* City = UCabCity::Of(this);
	if (!Cube || !Paint || !City) { return; }
	UMaterialInstanceDynamic* Light = UMaterialInstanceDynamic::Create(Paint, this);
	Light->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
	Light->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.3f, 0.01f));
	Light->SetScalarParameterValue(TEXT("GlowPower"), 4);
	for (const TPair<FString, FVector>& One : City->GapMarks())
	{
		UInstancedStaticMeshComponent* Mark = NewObject<UInstancedStaticMeshComponent>(this);
		Mark->SetStaticMesh(Cube);
		Mark->SetMaterial(0, Light);
		Mark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mark->SetOnlyOwnerSee(true);
		Mark->SetCastShadow(false);
		Mark->SetupAttachment(RootComponent);
		Mark->RegisterComponent();
		for (const double Up : { -25.0, 25.0 })
		{
			for (const double Side : { -1.0, 1.0 }) { Mark->AddInstance(FTransform(FRotator(0, 0, 45 * Side), FVector(0, 25 * Side, Up), FVector(0.03, 0.8, 0.12))); }
		}
		Mark->SetWorldLocation(CabUnits::ToUnreal(One.Value));
		Mark->SetVisibility(false);
		Dares.Add({ One.Key, Mark });
	}
}

void ACabFinds::Drop(int32 Index)
{
	if (UStaticMeshComponent* Body = Shown[Index].Model.Get())
	{
		TArray<USceneComponent*> With;
		Body->GetChildrenComponents(false, With);
		for (USceneComponent* One : With) { One->DestroyComponent(); }
		Body->DestroyComponent();
	}
	if (UInstancedStaticMeshComponent* Star = Shown[Index].Glint.Get()) { Star->DestroyComponent(); }
	Shown.RemoveAt(Index);
}

const FCabHidden* ACabFinds::Look(const FVector& Here, double Kmh, const TArray<FString>& Found)
{
	const double FarM = Of(TEXT("far_m"));
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto Takes = [&](const FCabHidden& Its) { return Content->TuningFlag(TEXT("finds.sets.") + Its.Set + TEXT(".takes")).Get(false); };
	for (int32 i = Shown.Num() - 1; i >= 0; --i)
	{
		// Another save may have begun, where it is found already
		if (Shown[i].TakenS < 0 && (FVector::Dist(Shown[i].Its->Place, Here) > FarM * 1.1 || (Shown[i].Glint.IsValid() && Found.Contains(Shown[i].Its->Id)))) { Drop(i); }
	}
	const UCabCity* City = UCabCity::Of(this);
	if (!bMarked && City && City->IsOpen()) { MarkDares(); }
	for (FDare& One : Dares) { One.bFlown = Found.Contains(One.Id); }
	const FCabHidden* Taken = nullptr;
	for (const FCabHidden& Its : CabHidden::All())
	{
		if (FVector::Dist(Its.Place, Here) > FarM) { continue; }
		const bool bFound = Found.Contains(Its.Id);
		int32 At = Shown.IndexOfByPredicate([&](const FShown& One) { return One.Its == &Its; });
		if (At == INDEX_NONE)
		{
			// Signs and boosters stay where they are. Dogs and cats have gone with the cab
			if (bFound && Takes(Its)) { continue; }
			Show(Its, bFound);
			At = Shown.Num() - 1;
		}
		if (bFound || Taken || !Shown.IsValidIndex(At) || Shown[At].Its != &Its || Shown[At].TakenS >= 0) { continue; }
		const FString Set = TEXT("sets.") + Its.Set;
		const FVector Middle = MiddleOf(Its);
		if (FVector::Dist(Middle, Here) > Of(Set + TEXT(".reach_m")) || Kmh > Of(Set + TEXT(".below_kmh"))) { continue; }
		FHitResult Hit;
		if (CabWallBetween(*GetWorld(), Here, Middle + Its.Out * 0.5, GetOwner(), &Hit))
		{
			if (!Shown[At].bBlocked) { UE_LOG(LogCabJobs, Display, TEXT("%s is near, but %s is in between, %.1f m before it"), *Its.Id, *GetNameSafe(Hit.GetComponent()), FVector::Dist(Hit.ImpactPoint, Hit.TraceEnd) / CabUnits::CmPerM); }
			Shown[At].bBlocked = true;
			continue;
		}
		Taken = &Its;
		if (UInstancedStaticMeshComponent* Star = Shown[At].Glint.Get()) { Star->DestroyComponent(); }
		if (Takes(Its)) { Shown[At].TakenS = 0; }
		CabHorn::Chime(this, CabUnits::ToUnreal(Middle), true);
	}
	return Taken;
}

FString ACabFinds::NearestSet(const FVector& Here, double M, double CatM, const TArray<FString>& Found) const
{
	FString Set;
	for (const FShown& One : Shown)
	{
		const double Away = FVector::Dist(One.Its->Place, Here);
		if (One.TakenS >= 0 || Found.Contains(One.Its->Id)) { continue; }
		if (One.Its->Set == TEXT("cats") && Away < CatM) { return One.Its->Set; }
		// A cat that is far away is only something hidden
		if (Away < M) { M = Away; Set = One.Its->Set == TEXT("cats") ? FString(TEXT("some")) : One.Its->Set; }
	}
	return Set;
}

void ACabFinds::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	DaresS = FMath::Fmod(DaresS + DeltaSeconds, UE_DOUBLE_TWO_PI * 10);
	const AActor* Cab = GetOwner();
	if (!Cab) { return; }
	const FVector To = Cab->GetActorLocation();
	const double DareFarM = Of(TEXT("dare_far_m")), DareNearM = Of(TEXT("dare_near_m"));
	for (const FDare& One : Dares)
	{
		UInstancedStaticMeshComponent* Mark = One.Mark.Get();
		if (!Mark) { continue; }
		const FVector At = Mark->GetComponentLocation();
		const double AwayM = FVector::Dist(At, To) / CabUnits::CmPerM;
		// Out of the way for whoever flies through
		const bool bSeen = !One.bFlown && AwayM < DareFarM && AwayM > DareNearM;
		Mark->SetVisibility(bSeen);
		if (bSeen) { Mark->SetWorldTransform(FTransform(FRotationMatrix::MakeFromX((To - At).GetSafeNormal2D()).ToQuat(), At, FVector(FMath::Clamp(AwayM / 32, 1.0, 5.5) * (1 + 0.12 * FMath::Sin(DaresS * 3))))); }
	}
	const double Every = FMath::Max(1.0, Of(TEXT("glint_every_s"))), GlintFar = Of(TEXT("glint_far_m"));
	for (int32 i = Shown.Num() - 1; i >= 0; --i)
	{
		FShown& One = Shown[i];
		UStaticMeshComponent* Body = One.Model.Get();
		if (!Body) { Drop(i); continue; }
		if (One.TakenS >= 0)
		{
			// It jumps in
			One.TakenS += DeltaSeconds;
			const double U = One.TakenS / JumpS;
			if (U >= 1) { Drop(i); continue; }
			const FVector From = CabUnits::ToUnreal(One.Its->Place + One.Its->Out * ShelfM);
			TArray<USceneComponent*> With;
			Body->GetChildrenComponents(false, With);
			for (USceneComponent* Shelf : With) { Shelf->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform); Shelf->DestroyComponent(); }
			Body->SetWorldLocation(FMath::Lerp(From, To, U) + FVector(0, 0, FMath::Sin(U * UE_DOUBLE_PI) * 200));
			Body->SetWorldScale3D(FVector(1 - 0.6 * U * U));
			continue;
		}
		UInstancedStaticMeshComponent* Star = One.Glint.Get();
		if (!Star) { continue; }
		const FVector At = Star->GetComponentLocation();
		const double Away = FVector::Dist(At, To) / CabUnits::CmPerM, Before = One.GlintS;
		One.GlintS = FMath::Fmod(Before + DeltaSeconds, Every);
		const bool bLit = One.GlintS < FlashS && Away < GlintFar;
		if (bLit && One.GlintS < Before && Away < GlintFar * 0.6) { CabHorn::Hint(this, At, *One.Its->Set); }
		Star->SetVisibility(bLit);
		// As large from far away as from near, or it would be a single point
		if (bLit) { Star->SetWorldTransform(FTransform((To - At).ToOrientationQuat() * FRotator(0, 0, One.GlintS * 60).Quaternion(), At, FVector(FMath::Sin(One.GlintS / FlashS * UE_DOUBLE_PI) * FMath::Clamp(Away / 14, 1.3, 7.0)))); }
	}
}
