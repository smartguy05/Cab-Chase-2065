#include "CabEcho.h"

#include "CabContent.h"
#include "CabLaw.h"
#include "CabMouths.h"
#include "CabMoving.h"
#include "CabRouteNetwork.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

TArray<FCabEchoFrame> FCabEchoFrame::All(const FCabRouteNetwork& Network, const TArray<FCabHidePlace>& Hides)
{
	constexpr double InsideM = 4, WidestM = 30; // Wider is a square, not a gap
	TArray<FCabEchoFrame> Out;
	for (const FCabRouteLine& Line : Network.Lines())
	{
		if (Line.IsRoad() || Line.WidthM > WidestM || (Line.Kind != "alley" && Line.Kind != "street" && Line.Kind != "tunnel")) { continue; }
		for (const double Along : { FMath::Min(InsideM, Line.Path.LengthM() / 2), FMath::Max(Line.Path.LengthM() - InsideM, Line.Path.LengthM() / 2) })
		{
			FCabEchoFrame One;
			One.Place = Line.Path.At(Along, &One.Out);
			One.Out.Z = 0;
			One.WideM = Line.WidthM;
			One.HighM = Line.HeightM;
			Out.Add(One);
		}
	}
	const TArray<double> Mouth = FCabContent::Current()->TuningList(TEXT("traffic.garages.mouth_m"));
	if (Mouth.Num() == 3) { for (const FCabMouth& Its : CabMouths::All()) { if (Its.bOpen) { Out.Add({ Its.Place + Its.Out * 0.5, Its.Out, Mouth[0], Mouth[1], Garage }); } } }
	const TArray<double> Size = FCabContent::Current()->TuningList(TEXT("police.echo.hide_m"));
	if (Size.Num() == 2) { for (const FCabHidePlace& Its : Hides) { Out.Add({ Its.Place, FVector::ZeroVector, Size[0], Size[1], Hide }); } }
	return Out;
}

void UCabEcho::Show(const FVector& Cab, double WithinM, double Seconds)
{
	constexpr double EveryS = 0.2, ThickM = 0.18;
	WaitS -= Seconds;
	if (WaitS > 0) { return; }
	WaitS = EveryS;
	if (Bars.IsEmpty())
	{
		UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
		const FLinearColor Colours[FCabEchoFrame::Kinds] = { FLinearColor(0.1f, 0.9f, 1.f), FLinearColor(1.f, 0.75f, 0.15f), FLinearColor(0.3f, 1.f, 0.35f) };
		for (const FLinearColor& Colour : Colours)
		{
			UInstancedStaticMeshComponent* One = NewObject<UInstancedStaticMeshComponent>(GetOwner());
			CabMoves(*One);
			One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			One->SetCanEverAffectNavigation(false);
			One->SetCastShadow(false);
			One->SetOnlyOwnerSee(true); // The other player has none
			One->SetUsingAbsoluteLocation(true);
			One->SetUsingAbsoluteRotation(true);
			One->SetUsingAbsoluteScale(true);
			if (Paint)
			{
				UMaterialInstanceDynamic* Its = UMaterialInstanceDynamic::Create(Paint, this);
				Its->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
				Its->SetVectorParameterValue(TEXT("Glow"), Colour);
				Its->SetScalarParameterValue(TEXT("GlowPower"), 3);
				One->SetMaterial(0, Its);
			}
			One->SetupAttachment(this);
			One->RegisterComponent();
			One->SetWorldTransform(FTransform::Identity);
			Bars.Add(One);
		}
	}
	TArray<FTransform> Now[FCabEchoFrame::Kinds];
	for (const FCabEchoFrame& One : Frames)
	{
		if (FVector::DistSquared(One.Place, Cab) > WithinM * WithinM) { continue; }
		FVector Out = One.Out.IsNearlyZero() ? Cab - One.Place : One.Out;
		Out.Z = 0;
		const FVector Facing = FVector(Out.X, -Out.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FQuat Turn = FRotationMatrix::MakeFromXZ(Facing, FVector::UpVector).ToQuat();
		const FVector Side = Turn.GetRightVector() * One.WideM / 2 * CabUnits::CmPerM, Up = FVector::UpVector * One.HighM / 2 * CabUnits::CmPerM, Middle = CabUnits::ToUnreal(One.Place);
		for (const double Each : { -1.0, 1.0 })
		{
			Now[One.What].Add(FTransform(Turn, Middle + Side * Each, FVector(ThickM, ThickM, One.HighM + ThickM)));
			Now[One.What].Add(FTransform(Turn, Middle + Up * Each, FVector(ThickM, One.WideM + ThickM, ThickM)));
		}
	}
	for (int32 i = 0; i < Bars.Num(); ++i)
	{
		if (Now[i].Num() == Bars[i]->GetInstanceCount())
		{
			if (!Now[i].IsEmpty()) { Bars[i]->BatchUpdateInstancesTransforms(0, Now[i], true, true, true); }
			continue;
		}
		Bars[i]->ClearInstances();
		if (!Now[i].IsEmpty()) { Bars[i]->AddInstances(Now[i], false, true); }
	}
}
