#include "CabGrapple.h"

#include "CabFlightModel.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabObstacle.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabGrapple, Log, All);

namespace
{
	FVector WayOf(double Degrees) { return FVector(FMath::Cos(FMath::DegreesToRadians(Degrees)), FMath::Sin(FMath::DegreesToRadians(Degrees)), 0); }
}

FVector FCabGrapple::Step(FCabFlightState& State, double Dt)
{
	constexpr double PullPerS = 3; // How soon it takes back what it stretched
	ForS += Dt;
	FVector Off = To - State.Place;
	if (!bTows) { Off.Z = 0; }
	const double Far = Off.Size();
	if (Far < UE_KINDA_SMALL_NUMBER) { return FVector::ZeroVector; }
	const FVector In = Off / Far;
	if (bRound) { return FVector::ZeroVector; }
	RopeM = FMath::Min(RopeM, FMath::Max(LeastM, Far));
	if (Far < RopeM - 0.01) { return FVector::ZeroVector; }
	const double Back = FMath::Min(Far - RopeM, 5.0) * PullPerS;
	if (bTows) { return In * FMath::Max(0.0, Back - FVector::DotProduct(State.Velocity() - Moving, In)); }
	const FVector Now = WayOf(State.Travel) * State.Speed;
	const double Out = -FVector::DotProduct(Now, In);
	if (State.Speed < 1 || Out <= 0) { return FVector::ZeroVector; }
	const FVector Along = Now + In * Out;
	if (Along.Size() < State.Speed * 0.1) { return FVector::ZeroVector; } // Straight away from it, so neither side is the right one
	const FVector Next = Along.GetSafeNormal() * State.Speed + In * Back;
	double Turned = FMath::FindDeltaAngleDegrees(State.Travel, FMath::RadiansToDegrees(FMath::Atan2(Next.Y, Next.X)));
	if (Side != 0)
	{
		// Fast on a short line it turns ten degrees in one frame, so this cannot wait for the next
		const double Left = FMath::FindDeltaAngleDegrees(State.Travel, Heading) * Side;
		bRound = Turned * Side >= Left;
		if (bRound) { Turned = FMath::Max(0.0, Left) * Side; }
	}
	State.Travel = FMath::UnwindDegrees(State.Travel + Turned);
	State.Nose = FMath::UnwindDegrees(State.Nose + Turned);
	SwungDeg += FMath::Abs(Turned);
	return FVector::ZeroVector;
}

// The most open way round a corner, close to a right angle if it can. False if there is none.
bool ACabPawn::WayRound(const FVector& Corner, double Side, double RopeM, double ClearM, double& OutHeading) const
{
	constexpr double StepDeg = 5, LikesRightAngle = 0.4; // Metres for each degree
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(CabGrapple), false, this);
	double Best = 0;
	for (double Turn = GrappleFromDeg; Turn <= GrappleMostDeg; Turn += StepDeg)
	{
		// There the cab leaves the circle round the corner
		const double Heading = Model->State.Travel + Side * Turn;
		FVector From = Corner + WayOf(Heading - Side * 90) * RopeM;
		From.Z = Model->State.Place.Z;
		FHitResult Hit;
		const bool bWall = GetWorld()->SweepSingleByObjectType(Hit, CabUnits::ToUnreal(From), CabUnits::ToUnreal(From + WayOf(Heading) * GrappleClearM * 2), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(Model->Numbers().SizeM.X / 2 * CabUnits::CmPerM), Params);
		const double Open = bWall ? Hit.Distance / CabUnits::CmPerM : GrappleClearM * 2;
		const double Worth = Open - FMath::Abs(Turn - 90) * LikesRightAngle;
		if (Open < ClearM || Worth <= Best) { continue; }
		Best = Worth;
		OutHeading = Heading;
	}
	return Best > 0;
}

// What it would catch now: the corner on the side the player steers to, or something large ahead.
bool ACabPawn::FindLine(double ReachM, FLine& Out) const
{
	if (!Model || bExploded || Clamped) { return false; }
	const FVector From = GetActorLocation(), Place = CabUnits::FromUnreal(From);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabGrapple), false, this);
	auto Walls = [&](double Heading, FVector& At)
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByObjectType(Hit, From, CabUnits::ToUnreal(Place + WayOf(Heading) * (ReachM + GrappleGapM)), FCollisionObjectQueryParams(ECC_WorldStatic), Params)) { return ReachM + GrappleGapM; }
		At = CabUnits::FromUnreal(Hit.Location);
		return Hit.Distance / CabUnits::CmPerM;
	};
	const double Travel = Model->State.Travel;
	double Ways[2] = {}; // Out of each corner
	auto Corner = [&](double Side) // -1 is the right
	{
		constexpr double StepDeg = 2;
		FVector Last = Place, At = Place;
		double Before = Walls(Travel + Side * 96, Last);
		for (double Turn = 96 - StepDeg; Turn >= 6; Turn -= StepDeg)
		{
			const double Far = Walls(Travel + Side * Turn, At);
			if (Before < ReachM && Far > Before + GrappleGapM)
			{
				// Closer to the very edge
				double On = Turn + StepDeg, Off = Turn;
				for (int32 i = 0; i < 5; ++i)
				{
					const double Half = (On + Off) / 2, There = Walls(Travel + Side * Half, At);
					if (There > Before + GrappleGapM) { Off = Half; } else { On = Half; Last = At; }
				}
				const double Beside = FMath::Abs(FVector::DotProduct(Last - Place, WayOf(Travel + 90)));
				if (WayRound(Last, Side, FMath::Max(GrappleLeastM, Beside), GrappleClearM, Ways[Side > 0 ? 0 : 1])) { return TOptional<FVector>(Last); }
			}
			Before = Far;
			Last = At;
		}
		return TOptional<FVector>();
	};
	const double Side = LastSteer < 0 ? 1 : -1;
	const bool bAsks = FMath::Abs(LastSteer) > 0.3;
	auto Take = [&](const TOptional<FVector>& At, double Whose) { Out = FLine(); Out.Rope.Side = Whose; if (At) { Out.Rope.To = *At; Out.Rope.Heading = Whose > 0 ? Ways[0] : Ways[1]; } return At.IsSet(); };
	if (bAsks) { return Take(Corner(Side), Side); }

	// Something large that flies, ahead and with nothing in between
	TArray<FOverlapResult> Near;
	GetWorld()->OverlapMultiByChannel(Near, From, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(ReachM * CabUnits::CmPerM), Params);
	double Best = ReachM + 1;
	for (const FOverlapResult& One : Near)
	{
		UPrimitiveComponent* Part = One.GetComponent();
		const ICabObstacle* Other = Cast<ICabObstacle>(One.GetActor());
		if (!Part || !Other || (Other->KindOf(Part) != "giant" && Other->WeightOf(Part) < GrappleTowM3) || Other->KindOf(Part) == "police") { continue; }
		FVector At;
		if (Part->GetClosestPointOnCollision(From, At) <= 0) { continue; }
		const FVector Off = CabUnits::FromUnreal(At) - Place;
		if (Off.Size() >= Best || FVector::DotProduct(Off.GetSafeNormal(), WayOf(Model->State.Nose)) < 0.4) { continue; }
		FHitResult Between;
		if (GetWorld()->LineTraceSingleByObjectType(Between, From, At, FCollisionObjectQueryParams(ECC_WorldStatic), Params)) { continue; }
		Best = Off.Size();
		Out = FLine();
		Out.Rope.To = CabUnits::FromUnreal(At);
		Out.Rope.bTows = true;
		Out.On = Part;
		Out.Local = Part->GetComponentTransform().InverseTransformPosition(At);
	}
	if (Best <= ReachM) { return true; }
	const TOptional<FVector> Left = Corner(1), Right = Corner(-1);
	const bool bLeft = Left && (!Right || FVector::Dist(*Left, Place) < FVector::Dist(*Right, Place));
	return Take(bLeft ? Left : Right, bLeft ? 1 : -1);
}

bool ACabPawn::CanGrapple(double ReachM) const
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - AskedAt > 0.15 || Now < AskedAt)
	{
		AskedAt = Now;
		FLine Any;
		bCouldGrapple = !Line && FindLine(ReachM, Any);
	}
	return bCouldGrapple;
}

bool ACabPawn::Grapple(double ReachM, double MissShare)
{
	if (Line) { DropLine(); return true; }
	FLine Made;
	if (!FindLine(ReachM, Made))
	{
		if (Model) { Model->State.Speed *= FMath::Clamp(1 - MissShare, 0.0, 1.0); }
		CabHorn::Thud(this, GetActorLocation(), 0.05);
		UE_LOG(LogCabGrapple, Log, TEXT("The line caught nothing"));
		return false;
	}
	Made.Rope.LeastM = GrappleLeastM;
	Made.Rope.RopeM = FMath::Max(GrappleLeastM, FVector::Dist(Made.Rope.To, Model->State.Place));
	Line = Made;
	Shakes.Tap("lane_on");
	CabHorn::Thud(this, CabUnits::ToUnreal(Made.Rope.To), 0.15);
	UE_LOG(LogCabGrapple, Log, TEXT("The line holds %s, %.0f m away"), Made.Rope.bTows ? *GetNameSafe(Made.On->GetOwner()) : TEXT("a corner"), Made.Rope.RopeM);
	return true;
}

void ACabPawn::DropLine()
{
	if (!Line) { return; }
	UE_LOG(LogCabGrapple, Log, TEXT("Let go after %.1f s and %.0f degrees, at %s, nose %.0f, going %.0f, wanted %.0f, line %.0f m to %s"), Line->Rope.ForS, Line->Rope.SwungDeg, *Model->State.Place.ToCompactString(), Model->State.Nose, Model->State.Travel, Line->Rope.Heading, Line->Rope.RopeM, *Line->Rope.To.ToCompactString());
	Line.Reset();
	Shakes.Tap("lane_off");
}

// Once in a frame: whether it still holds, and where.
void ACabPawn::HoldLine(const FCabFlightInput& In, double Seconds)
{
	FCabGrapple& Rope = Line->Rope;
	if (Rope.bTows)
	{
		constexpr double SameM = 4;
		const FVector Expected = Rope.To + Rope.Moving * Seconds;
		auto Where = [this]() { return Line->On.IsValid() && Line->On->IsCollisionEnabled() ? CabUnits::FromUnreal(Line->On->GetComponentTransform().TransformPosition(Line->Local)) : FVector(UE_BIG_NUMBER); };
		FVector At = Where();
		if (FVector::Dist(At, Expected) > SameM)
		{
			// Traffic and trains use their bodies again somewhere else, so another one is there now
			TArray<FOverlapResult> Near;
			GetWorld()->OverlapMultiByChannel(Near, CabUnits::ToUnreal(Expected), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(SameM * CabUnits::CmPerM / 2), FCollisionQueryParams(SCENE_QUERY_STAT(CabGrapple), false, this));
			const FOverlapResult* Its = Near.FindByPredicate([](const FOverlapResult& One) { return One.GetComponent() && Cast<ICabObstacle>(One.GetActor()); });
			Line->On = Its ? Its->GetComponent() : nullptr;
			if (Its) { Line->Local = Its->GetComponent()->GetComponentTransform().InverseTransformPosition(CabUnits::ToUnreal(Expected)); }
			At = Where();
		}
		const UPrimitiveComponent* On = Line->On.Get();
		const ICabObstacle* Other = On ? Cast<ICabObstacle>(On->GetOwner()) : nullptr;
		if (!Other || FVector::Dist(At, Expected) > SameM || In.bBoost) { DropLine(); return; }
		Rope.To = At;
		Rope.Moving = Other->VelocityOf(On);
		return;
	}
	bool bRound = Rope.bRound || Rope.ForS >= GrappleMostS;
	if (!Line->bTaut && Rope.SwungDeg > 0)
	{
		Line->bTaut = true;
		bRound |= !WayRound(Rope.To, Rope.Side, Rope.RopeM, GrappleClearM / 2, Rope.Heading);
	}
	if (bRound) { DropLine(); }
}

void ACabPawn::ShowLine()
{
	if (!Line)
	{
		if (Cord) { Cord->SetVisibility(false); }
		if (Hook) { Hook->SetVisibility(false); }
		return;
	}
	if (!Cord)
	{
		Cord = NewObject<UStaticMeshComponent>(this, TEXT("GrappleLine"));
		CabMoves(*Cord);
		Cord->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		Cord->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Cord->SetCanEverAffectNavigation(false);
		Cord->SetCastShadow(false);
		if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
		{
			UMaterialInstanceDynamic* Its = UMaterialInstanceDynamic::Create(Paint, this);
			Its->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.02f, 0.02f, 0.02f));
			Its->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.55f, 0.15f));
			Its->SetScalarParameterValue(TEXT("GlowPower"), 1.5f);
			Cord->SetMaterial(0, Its);
		}
		Cord->SetUsingAbsoluteLocation(true);
		Cord->SetUsingAbsoluteRotation(true);
		Cord->SetUsingAbsoluteScale(true);
		Cord->SetupAttachment(RootComponent);
		Cord->RegisterComponent();

		Hook = NewObject<UStaticMeshComponent>(this, TEXT("GrappleHook"));
		CabMoves(*Hook);
		Hook->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Places/grapple_hook/SM_grapple_hook.SM_grapple_hook")));
		if (!Hook->GetStaticMesh()) { UE_LOG(LogCabGrapple, Error, TEXT("The hook has no model: run tools/import_vehicles.sh grapple_hook")); }
		Hook->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hook->SetCanEverAffectNavigation(false);
		Hook->SetUsingAbsoluteLocation(true);
		Hook->SetUsingAbsoluteRotation(true);
		Hook->SetUsingAbsoluteScale(true);
		Hook->SetupAttachment(RootComponent);
		Hook->RegisterComponent();
	}
	const FVector Size = Model->Numbers().SizeM * CabUnits::CmPerM;
	const FVector From = GetActorLocation() + GetActorQuat().RotateVector(FVector(Size.X * 0.3, 0, -Size.Z * 0.35)), To = CabUnits::ToUnreal(Line->Rope.To);
	Cord->SetVisibility(true);
	Cord->SetWorldTransform(FTransform(FQuat::FindBetweenVectors(FVector::UpVector, To - From), (From + To) / 2, FVector(0.08, 0.08, FVector::Dist(From, To) / 100)));
	if (const UStaticMesh* Mesh = Hook->GetStaticMesh())
	{
		// Its point is the end of the model that looks along x
		const FBox Its = Mesh->GetBoundingBox();
		const FQuat Turn = FRotationMatrix::MakeFromX(To - From).ToQuat();
		Hook->SetVisibility(true);
		Hook->SetWorldTransform(FTransform(Turn, To - Turn.RotateVector(FVector(Its.Max.X, Its.GetCenter().Y, Its.GetCenter().Z)) * HookSizeX, FVector(HookSizeX)));
	}
}
