#include "CabLaw.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabHeat.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabUnits.h"
#include "CabWanted.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabPolice, Log, All);

namespace
{
	FQuat Facing(const FVector& Way) { return FRotationMatrix::MakeFromXZ(FVector(Way.X, -Way.Y, Way.Z), FVector::UpVector).ToQuat(); }
	FVector ToData(const FVector& Unreal) { return FVector(Unreal.X, -Unreal.Y, Unreal.Z); }
}

// ---- The units

ACabPoliceUnits::ACabPoliceUnits() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

ACabPoliceUnits::FBody ACabPoliceUnits::Build(const FCabPoliceUnit& Unit, const FCabUnitKind& Kind)
{
	FBody Out;
	Out.Unit = Unit.Id;
	const FString Name = FString::Printf(TEXT("%s_%d"), *Kind.Id, ++Made);
	const FVector Size = Kind.SizeM * CabUnits::CmPerM;
	UBoxComponent* Box = NewObject<UBoxComponent>(this, *Name);
	Box->SetBoxExtent(Size / 2, false);
	Box->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Box->SetCanEverAffectNavigation(false);
	Box->SetupAttachment(RootComponent);
	Box->RegisterComponent();
	Out.Solid = Box;
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	auto Part = [&](const TCHAR* Shape, const FVector& At, const FVector& Of, const FLinearColor& Colour, const FLinearColor& Glow) -> UMaterialInstanceDynamic*
	{
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(this);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape)));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCanEverAffectNavigation(false);
		One->SetupAttachment(Box);
		One->SetRelativeLocation(At * Size);
		One->SetRelativeScale3D(Of * Kind.SizeM);
		One->RegisterComponent();
		if (!Paint) { return nullptr; }
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Paint, this);
		Look->SetVectorParameterValue(TEXT("Colour"), Colour);
		Look->SetVectorParameterValue(TEXT("Glow"), Glow);
		Look->SetScalarParameterValue(TEXT("GlowPower"), 0.f);
		One->SetMaterial(0, Look);
		return Look;
	};
	const FLinearColor Navy(0.01f, 0.03f, 0.12f), White(0.8f, 0.82f, 0.85f), Red(1.f, 0.02f, 0.02f), Blue(0.02f, 0.1f, 1.f);
	if (Unit.Kind == ECabUnit::Drip) // Round, with one eye
	{
		Part(TEXT("Sphere"), FVector::ZeroVector, FVector::OneVector, Navy, FLinearColor::Black);
		Out.Red = Part(TEXT("Sphere"), FVector(0.4, 0, 0), FVector(0.4), Red, Red);
		Out.Blue = Part(TEXT("Cylinder"), FVector(0, 0, 0.5), FVector(0.3, 0.3, 0.3), Blue, Blue);
	}
	else if (Unit.Kind == ECabUnit::Snake) // Long, low and thin
	{
		Part(TEXT("Cube"), FVector(0, 0, -0.15), FVector(1, 0.7, 0.6), Navy, FLinearColor::Black);
		Part(TEXT("Cube"), FVector(-0.2, 0, 0.2), FVector(0.45, 0.5, 0.35), White, FLinearColor::Black);
		Part(TEXT("Cube"), FVector(-0.35, 0, 0), FVector(0.2, 1, 0.12), White, FLinearColor::Black);
		Out.Red = Part(TEXT("Cube"), FVector(-0.2, -0.13, 0.42), FVector(0.05, 0.22, 0.14), Red, Red);
		Out.Blue = Part(TEXT("Cube"), FVector(-0.2, 0.13, 0.42), FVector(0.05, 0.22, 0.14), Blue, Blue);
	}
	else // Stubby and square, with a scanner arm
	{
		Part(TEXT("Cube"), FVector(0, 0, -0.18), FVector(1, 1, 0.55), Navy, FLinearColor::Black);
		Part(TEXT("Cube"), FVector(-0.05, 0, 0.2), FVector(0.6, 0.85, 0.35), White, FLinearColor::Black);
		Part(TEXT("Cylinder"), FVector(0.3, 0.3, 0.35), FVector(0.06, 0.1, 0.3), White, FLinearColor::Black);
		Out.Red = Part(TEXT("Cube"), FVector(-0.05, -0.22, 0.43), FVector(0.1, 0.4, 0.14), Red, Red);
		Out.Blue = Part(TEXT("Cube"), FVector(-0.05, 0.22, 0.43), FVector(0.1, 0.4, 0.14), Blue, Blue);
	}
	return Out;
}

void ACabPoliceUnits::Show(const FCabPoliceModel& Model, double ClockS)
{
	for (int32 i = Bodies.Num() - 1; i >= 0; --i)
	{
		if (Model.Find(Bodies[i].Unit)) { continue; }
		if (UBoxComponent* Box = Bodies[i].Solid.Get())
		{
			TArray<USceneComponent*> Parts;
			Box->GetChildrenComponents(true, Parts);
			for (USceneComponent* One : Parts) { One->DestroyComponent(); }
			Box->DestroyComponent();
		}
		Bodies.RemoveAt(i);
	}
	for (const FCabPoliceUnit& Unit : Model.Units())
	{
		FBody* Body = Bodies.FindByPredicate([&](const FBody& One) { return One.Unit == Unit.Id; });
		if (!Body) { Body = &Bodies.Add_GetRef(Build(Unit, Model.Tuned().Kinds[(int32)Unit.Kind])); }
		UBoxComponent* Box = Body->Solid.Get();
		if (!Box) { continue; }
		Body->Velocity = Unit.Duty == ECabDuty::Disabled ? FVector::ZeroVector : Unit.Velocity();
		FQuat Turn = Facing(Unit.Way);
		if (Unit.Duty == ECabDuty::Disabled) { Turn *= FRotator(-15, 0, 25).Quaternion(); }
		Box->SetWorldLocationAndRotation(CabUnits::ToUnreal(Unit.Place), Turn, false, nullptr, ETeleportType::TeleportPhysics);
		// Lights turn only when somebody is wanted. A disabled one goes out
		const bool bOn = Unit.Duty == ECabDuty::Chase || Unit.Duty == ECabDuty::Search;
		const bool bFirst = FMath::Fmod(ClockS + Unit.Id * 0.13, 0.5) < 0.25;
		const float Low = Unit.Duty == ECabDuty::Disabled ? 0.f : 0.5f;
		if (Body->Red.IsValid()) { Body->Red->SetScalarParameterValue(TEXT("GlowPower"), bOn && bFirst ? 30.f : Low); }
		if (Body->Blue.IsValid()) { Body->Blue->SetScalarParameterValue(TEXT("GlowPower"), bOn && !bFirst ? 40.f : Low); }
	}
}

const ACabPoliceUnits::FBody* ACabPoliceUnits::BodyOf(const UPrimitiveComponent* Part) const
{
	return Bodies.FindByPredicate([Part](const FBody& One) { return One.Solid.Get() == Part; });
}

FVector ACabPoliceUnits::VelocityOf(const UPrimitiveComponent* Part) const
{
	const FBody* Body = BodyOf(Part);
	return Body ? Body->Velocity : FVector::ZeroVector;
}

void ACabPoliceUnits::WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, bool bCrash)
{
	const FBody* Body = BodyOf(Part);
	UCabLaw* Law = UCabLaw::Of(this);
	if (Body && Law && Law->Model() && bCrash) { Law->Model()->Hit(Body->Unit, Push); }
}

// ---- The police of a game

UCabLaw* UCabLaw::Of(const UObject* Anything)
{
	const UWorld* In = Anything ? Anything->GetWorld() : nullptr;
	return In ? In->GetSubsystem<UCabLaw>() : nullptr;
}

bool UCabLaw::Clear(const FVector& From, const FVector& To) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabSight), false);
	Params.AddIgnoredActor(Shown);
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Params.AddIgnoredActor(*It); }
	return !GetWorld()->LineTraceTestByChannel(CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), ECC_Pawn, Params);
}

bool UCabLaw::Open(FString& OutProblem)
{
	if (Units) { return true; }
	UCabCity* City = UCabCity::Of(this);
	if (!City || !City->IsOpen())
	{
		OutProblem = TEXT("The city is not open.");
		return false;
	}
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabPoliceNumbers Numbers;
	FCabRouteFinder Finder;
	if (!FCabPoliceNumbers::Read(*Content, Numbers, OutProblem) || !FCabRouteFinder::Read(*Content, Finder, OutProblem)) { return false; }
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		const FString Kind = One->Text(TEXT("kind"));
		const FVector Place(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		if (Kind == TEXT("camera")) { CameraList.Add({ Place, One->Number(TEXT("facing_deg")).Get(0) }); }
		else if (Kind == TEXT("hiding")) { HideList.Add({ One->Id, FName(*One->Text(TEXT("hiding"))), Place }); }
		else if (Kind == TEXT("scanner_gate"))
		{
			FCabWatchPlace Gate{ Place, 0, City->Network().FindLine(One->Text(TEXT("line"))) };
			if (Gate.Line == INDEX_NONE) { UE_LOG(LogCabPolice, Warning, TEXT("The gate %s is on no line"), *One->Id); continue; }
			City->Network().Lines()[Gate.Line].Path.Nearest(Place, Gate.AlongM);
			GateList.Add(Gate);
		}
	}
	World.Clear = [this](const FVector& From, const FVector& To) { return Clear(From, To); };
	World.Sweep = [this](const FVector& From, const FVector& To, const FVector& Half, double Heading, FVector& OutNormal)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CabPoliceMove), false, Shown);
		for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Params.AddIgnoredActor(*It); }
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit, CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FRotator(0, -Heading, 0).Quaternion(), ECC_Pawn, FCollisionShape::MakeBox(Half * CabUnits::CmPerM), Params)) { return 1.0; }
		OutNormal = ToData(Hit.Normal);
		if (Hit.bStartPenetrating) { return FVector::DotProduct(To - From, OutNormal) >= 0 ? 1.0 : 0.0; }
		// Not quite touching, so that the next step does not begin inside
		return FMath::Max(0.0, Hit.Time - 1.0 / FMath::Max(1.0, FVector::Dist(Hit.TraceStart, Hit.TraceEnd)));
	};
	Shown = GetWorld()->SpawnActor<ACabPoliceUnits>();
	Units = MakeUnique<FCabPoliceModel>(Numbers, Finder, FMath::Rand());

	const TWeakObjectPtr<UCabLaw> Weak(this);
	if (City->Traffic())
	{
		City->Traffic()->Others.Add([Weak](TArray<FCabTrafficWatcher>& Out)
		{
			if (!Weak.IsValid() || !Weak->Units) { return; }
			for (const FCabPoliceUnit& One : Weak->Units->Units())
			{
				const bool bSiren = One.Duty == ECabDuty::Chase;
				Out.Add({ One.Place, One.Velocity(), One.Way, Weak->Units->Tuned().Kinds[(int32)One.Kind].SizeM, false, bSiren });
			}
		});
	}
	// Police a player knows of, each kind with its own shape, and the hiding places they found
	City->Blips.Add([Weak](const APawn* For, TArray<FCabBlip>& Out)
	{
		const UCabWanted* Wanted = UCabWanted::Of(For);
		if (!Weak.IsValid() || !Weak->Units || !Wanted || !Wanted->Cab() || !Wanted->Cab()->Flight()) { return; }
		const FVector Me = Wanted->Cab()->Flight()->State.Place;
		for (const FCabPoliceUnit& One : Weak->Units->Units())
		{
			if (One.Duty == ECabDuty::Disabled || FVector::Dist(One.Place, Me) > 400 || (!One.bSees && !Weak->Clear(Me, One.Place))) { continue; }
			FCabBlip Blip;
			Blip.Place = One.Place;
			const bool bAfter = One.Duty != ECabDuty::Patrol && One.Duty != ECabDuty::Leave;
			Blip.bKeepAtEdge = bAfter;
			Blip.Colour = bAfter ? FLinearColor(1.f, 0.15f, 0.15f) : FLinearColor(0.35f, 0.6f, 1.f);
			if (One.Kind == ECabUnit::Wrench) { Blip.Shape = { { -5, -5 }, { 5, -5 }, { 5, 5 }, { -5, 5 }, { -5, -5 } }; }
			else if (One.Kind == ECabUnit::Snake) { Blip.Shape = { { 0, -8 }, { 6, 6 }, { -6, 6 }, { 0, -8 } }; }
			else { Blip.Shape = { { 0, -5 }, { 4, 0 }, { 0, 5 }, { -4, 0 }, { 0, -5 } }; }
			Out.Add(Blip);
		}
		for (const FCabHidePlace& One : Weak->HideList)
		{
			if (!Wanted->HasFound(One.Id)) { continue; }
			// A little roof
			Out.Add({ One.Place, { { -6, 4 }, { -6, 0 }, { 0, -5 }, { 6, 0 }, { 6, 4 } }, FLinearColor(0.3f, 1.f, 0.6f), false });
		}
	});
	UE_LOG(LogCabPolice, Display, TEXT("The police are ready: %d cameras, %d gates, %d hiding places"), CameraList.Num(), GateList.Num(), HideList.Num());
	return true;
}

void UCabLaw::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UCabCity* City = UCabCity::Of(this);
	if (!Units || !City || DeltaSeconds <= 0) { return; }
	const double Seconds = FMath::Min(DeltaSeconds, 0.1f);
	ClockS += Seconds;
	TArray<FCabSuspect> Suspects;
	TArray<UCabWanted*> Theirs;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It)
	{
		UCabWanted* One = UCabWanted::Of(*It);
		if (!One || !One->Heat() || !It->Flight()) { continue; }
		Suspects.Add(One->Suspect());
		Theirs.Add(One);
	}
	if (Suspects.IsEmpty()) { return; }
	const int32 Steps = FMath::CeilToInt(Seconds * 30 - 0.01);
	TArray<double> Gained;
	Gained.Init(0, Suspects.Num());
	TArray<bool> Seen, Boxed;
	Seen.Init(false, Suspects.Num());
	Boxed.Init(false, Suspects.Num());
	for (int32 i = 0; i < FMath::Max(1, Steps); ++i)
	{
		Units->Step(City->Network(), World, Suspects, Seconds / FMath::Max(1, Steps));
		for (int32 s = 0; s < Suspects.Num(); ++s)
		{
			Gained[s] += Suspects[s].IdGained;
			Seen[s] |= Suspects[s].bSeen;
			Boxed[s] |= Suspects[s].bBoxed;
		}
	}
	for (int32 s = 0; s < Suspects.Num(); ++s)
	{
		Suspects[s].IdGained = Gained[s];
		Suspects[s].bSeen = Seen[s];
		Suspects[s].bBoxed = Boxed[s];
		Theirs[s]->Told(Suspects[s], Seconds);
	}
	if (Shown) { Shown->Show(*Units, ClockS); }
#if ENABLE_DRAW_DEBUG
	if (bShowSight)
	{
		for (const FCabPoliceUnit& One : Units->Units())
		{
			const bool bDrone = One.Kind == ECabUnit::Drip;
			const double Deg = bDrone ? Units->Tuned().DroneDeg : Units->Tuned().EyesDeg, M = bDrone ? Units->Tuned().DroneM : Units->Tuned().EyesM;
			DrawDebugCone(GetWorld(), CabUnits::ToUnreal(One.Place), Facing(One.Way).GetForwardVector(), M * CabUnits::CmPerM, FMath::DegreesToRadians(Deg / 2), FMath::DegreesToRadians(Deg / 2), 16, One.bSees ? FColor::Red : FColor::Cyan, false, -1, 0, 20);
		}
	}
#endif
}
