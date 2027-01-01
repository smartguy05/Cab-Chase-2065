#include "CabTrail.h"

#include "CabMoving.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr double PieceCm = 250, JumpCm = 3000; // Nobody flies that far in a frame, so the cab was put somewhere else
	constexpr double ThinShare = 0.18;
	constexpr double PaperDrag = 2.2, PaperFallCms = 130;
	const FTransform Gone(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

void UCabTrail::Use(const TOptional<FCabTrail>& Its, const TOptional<FLinearColor>& Under)
{
	Clear();
	Now = Its;
	if (!Now) { return; }
	Make(Now->Colours.Num());
	for (int32 i = 0; i < Now->Colours.Num(); ++i)
	{
		const FLinearColor Colour = Now->bTakesGlow && Under ? *Under : Now->Colours[i];
		Paints[i]->SetVectorParameterValue(TEXT("Colour"), Colour);
		Paints[i]->SetVectorParameterValue(TEXT("Glow"), Colour * (1 / FMath::Max(0.05f, Colour.GetMax())));
		Paints[i]->SetScalarParameterValue(TEXT("GlowPower"), Now->Glow);
	}
}

void UCabTrail::Make(int32 Colours)
{
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	TArray<FTransform> None;
	None.Init(Gone, Most);
	while (Lines.Num() < Colours)
	{
		UInstancedStaticMeshComponent* One = NewObject<UInstancedStaticMeshComponent>(this);
		CabMoves(*One);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Paints.Add(UMaterialInstanceDynamic::Create(Paint, this));
		One->SetMaterial(0, Paints.Last());
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCastShadow(false);
		One->SetUsingAbsoluteLocation(true);
		One->SetUsingAbsoluteRotation(true);
		One->SetUsingAbsoluteScale(true);
		One->SetupAttachment(this);
		One->RegisterComponent();
		One->SetWorldTransform(FTransform::Identity);
		One->AddInstances(None, false, true);
		One->SetVisibility(false);
		Lines.Add(One);
	}
}

void UCabTrail::Clear()
{
	Points.Reset();
	Bits.Reset();
	Next = 0;
	Owed = 0;
	bWasOn = bShown = false;
	for (UInstancedStaticMeshComponent* One : Lines) { One->SetVisibility(false); }
}

int32 UCabTrail::Count() const
{
	int32 Left = 0;
	for (const FPoint& One : Points) { Left += Now && One.AgeS < Now->LastsS; }
	for (const FBit& One : Bits) { Left += One.AgeS < One.LastS; }
	return Left;
}

void UCabTrail::Step(const FTransform& Tail, const FVector& VelocityCms, const FVector& DriftCms, bool bOn, double Seconds)
{
	if (!Now || (!bOn && !bShown)) { return; }
	const int32 Colours = Now->Colours.Num();
	const FVector Here = Tail.GetLocation(), Side = Tail.GetUnitAxis(EAxis::Y), Up = Tail.GetUnitAxis(EAxis::Z);
	TArray<TArray<FTransform>> Its;
	Its.SetNum(Colours);
	for (TArray<FTransform>& One : Its) { One.Init(Gone, Most); }
	bool bAny = bOn;
	if (Now->BitsPerS > 0)
	{
		if (Bits.IsEmpty()) { Bits.SetNum(Most * Colours); }
		Owed = bOn ? Owed + Seconds * Now->BitsPerS : 0;
		for (; Owed >= 1; --Owed)
		{
			// One colour after the other, and the oldest of each goes first
			const int32 Colour = Next % Colours, Slot = (Next / Colours) % Most;
			Next = (Next + 1) % (Most * Colours);
			FBit& One = Bits[Colour * Most + Slot];
			One.Place = Here + Side * FMath::FRandRange(-0.5, 0.5) * Now->ApartM * CabUnits::CmPerM - VelocityCms * FMath::FRandRange(0.0, Seconds);
			One.Velocity = VelocityCms * 0.55 + DriftCms + FMath::VRand() * 450;
			One.Turned = FRotator(FMath::FRandRange(-180.0, 180.0), FMath::FRandRange(-180.0, 180.0), 0);
			One.Spins = FRotator(FMath::FRandRange(-500.0, 500.0), FMath::FRandRange(-300.0, 300.0), FMath::FRandRange(-500.0, 500.0));
			One.AgeS = 0;
			One.LastS = Now->LastsS * FMath::FRandRange(0.6, 1.0);
		}
		for (int32 i = 0; i < Bits.Num(); ++i)
		{
			FBit& One = Bits[i];
			One.AgeS += Seconds;
			if (One.AgeS >= One.LastS) { continue; }
			bAny = true;
			One.Velocity = FMath::Lerp(FVector(0, 0, -PaperFallCms), One.Velocity, FMath::Exp(-PaperDrag * Seconds));
			One.Place += One.Velocity * Seconds;
			One.Turned += One.Spins * Seconds;
			const double Size = Now->WideM * FMath::Min(1.0, 3 * (1 - One.AgeS / One.LastS));
			Its[i / Most][i % Most] = FTransform(One.Turned, One.Place, FVector(Size, Size * 0.65, 0.01));
		}
	}
	else
	{
		if (Points.IsEmpty()) { Points.SetNum(Most); for (FPoint& One : Points) { One.AgeS = Now->LastsS; } }
		for (FPoint& One : Points) { One.AgeS += Seconds; One.Place += DriftCms * Seconds; }
		auto At = [this](int32 i) -> FPoint& { return Points[((i % Most) + Most) % Most]; };
		const FPoint& Last = At(Next - 1);
		const bool bGoesOn = bWasOn && FVector::Dist(Last.Place, Here) < JumpCm;
		if (bOn && (!bGoesOn || FVector::Dist(Last.Place, Here) >= PieceCm))
		{
			At(Next) = { Here, Side, Up, 0, bGoesOn };
			Next = (Next + 1) % Most;
		}
		auto Piece = [&](int32 Slot, const FPoint& A, const FPoint& B)
		{
			const FVector Way = B.Place - A.Place;
			const double Long = Way.Size(), Left = 1 - (A.AgeS + B.AgeS) / 2 / Now->LastsS;
			if (Long < 1 || Left <= 0) { return; }
			bAny = true;
			const FQuat Turned = FRotationMatrix::MakeFromXZ(Way, B.Up).ToQuat();
			// The pieces overlap a little, so that no gap shows on the outside of a bend
			const FVector Size(Long / 100 + Now->WideM * 0.5, Now->WideM * Left, Now->WideM * ThinShare * Left);
			for (int32 i = 0; i < Colours; ++i)
			{
				const double Out = (i - (Colours - 1) / 2.0) * Now->ApartM * CabUnits::CmPerM * (Now->bNarrows ? Left : 1);
				Its[i][Slot] = FTransform(Turned, (A.Place + B.Place) / 2 + (A.Side + B.Side) / 2 * Out, Size);
			}
		};
		for (int32 i = 0; i < Most; ++i) { if (i != Next && Points[i].bJoins) { Piece(i, At(i - 1), Points[i]); } }
		// The newest piece grows with the cab. It has the place that the next point will take
		if (bOn) { Piece(Next, At(Next - 1), { Here, Side, Up, 0, true }); }
	}
	bWasOn = bOn;
	for (int32 i = 0; i < Colours; ++i)
	{
		if (bAny) { Lines[i]->BatchUpdateInstancesTransforms(0, Its[i], true, true, true); }
		if (bAny != bShown) { Lines[i]->SetVisibility(bAny); }
	}
	bShown = bAny;
}
