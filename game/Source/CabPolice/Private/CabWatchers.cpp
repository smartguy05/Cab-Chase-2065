#include "CabWatchers.h"

#include "CabContent.h"
#include "CabFlightModel.h"
#include "CabLaneAssist.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabWatchers, Log, All);

namespace
{
	const TCHAR* LookNames[] = { TEXT("calm"), TEXT("warning"), TEXT("alarm") };
	constexpr double OpenHighM = 8, SideM = 1.28, TopM = 1.02, DeepM = 1.2, BehindM = 0.7; // The frame of a gate, as it was modelled
	constexpr double HangM = 60, NearM = 400;

	FQuat Facing(const FVector& Way) { return FRotationMatrix::MakeFromX(FVector(Way.X, -Way.Y, Way.Z)).ToQuat(); }
}

ACabWatchers::ACabWatchers() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

UStaticMesh* ACabWatchers::Model(const FString& Name)
{
	UStaticMesh* Found = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Police/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
	if (!Found) { UE_LOG(LogCabWatchers, Warning, TEXT("The model %s was not found, so it is not shown"), *Name); }
	else { Models.AddUnique(Found); }
	return Found;
}

UStaticMeshComponent* ACabWatchers::Add(const FString& Name, const FVector& Place, const FQuat& Turn, double Times)
{
	UStaticMeshComponent* Made = NewObject<UStaticMeshComponent>(this);
	Made->SetStaticMesh(Model(Name));
	Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Made->SetCanEverAffectNavigation(false);
	Made->SetupAttachment(RootComponent);
	Made->SetWorldTransform(FTransform(Turn, CabUnits::ToUnreal(Place), FVector(Times)));
	Made->RegisterComponent();
	return Made;
}

void ACabWatchers::Build(const FCabRouteNetwork& Network, const TArray<FCabWatchPlace>& Cameras, const TArray<FCabWatchPlace>& Gates)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("senses.")) + Name).Get(0); };
	CameraTimes = FMath::Max(1.0, G(TEXT("camera.look.times_size")));
	SweepDeg = G(TEXT("camera.look.sweep_deg"));
	SweepS = FMath::Max(1.0, G(TEXT("camera.look.sweep_s")));
	WarnM = G(TEXT("gate_look.warn_m"));
	AlarmS = G(TEXT("gate_look.alarm_s"));
	Model(TEXT("camera_head_detected"));
	for (const FCabWatchPlace& One : Cameras)
	{
		const double Turn = FMath::DegreesToRadians(One.Facing);
		const FQuat Way = Facing(FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0));
		FCamera Made;
		Made.Mount = Add(TEXT("camera_mount"), One.Place, Way, CameraTimes);
		Made.Head = Add(TEXT("camera_head_idle"), One.Place, Way, CameraTimes);
		CameraBodies.Add(Made);
	}
	for (int32 i = 0; i < Gates.Num(); ++i)
	{
		const FCabWatchPlace& One = Gates[i];
		const FCabRouteLine& Line = Network.Lines()[One.Line];
		FVector Way;
		Line.Path.At(One.AlongM, &Way);
		const double With = Line.RiseM(true, One.AlongM), Against = Line.bOneWay ? With : Line.RiseM(false, One.AlongM);
		TArray<TPair<double, FVector>> Frames = { { With, Way } };
		if (FMath::Abs(With - Against) > 1) { Frames.Add({ Against, -Way }); }
		for (const TPair<double, FVector>& Each : Frames)
		{
			FGate Made;
			Made.Of = i;
			Made.Wide = Line.WidthM > 14 || Line.Rows > 1 ? 16 : 12;
			// Across all lanes. The model is stretched to that
			Made.AcrossM = FMath::Max(double(Made.Wide), Line.HalfM() * 2);
			const FVector Stretch(1, Made.AcrossM / Made.Wide, 1);
			Made.Place = One.Place + FVector(0, 0, Each.Key);
			Made.Way = FVector(Each.Value.X, Each.Value.Y, 0).GetSafeNormal();
			const FQuat Turn = Facing(-Made.Way); // It looks at whoever comes
			for (const TCHAR* Look : LookNames)
			{
				Model(FString::Printf(TEXT("gate_%d_%s"), Made.Wide, Look));
				Model(FString::Printf(TEXT("gate_%d_%s_sheet"), Made.Wide, Look));
			}
			Made.Frame = Add(FString::Printf(TEXT("gate_%d_calm"), Made.Wide), Made.Place, Turn);
			Made.Frame->SetWorldScale3D(Stretch);
			if (Frames.Num() == 1 && !Line.bOneWay)
			{
				// Its back is bare, so there is another one behind it for whoever comes the other way
				Made.Frame->SetWorldLocation(CabUnits::ToUnreal(Made.Place - Made.Way * BehindM));
				Made.Back = Add(FString::Printf(TEXT("gate_%d_calm"), Made.Wide), Made.Place + Made.Way * BehindM, Facing(Made.Way));
				Made.Back->SetWorldScale3D(Stretch);
			}
			Made.Sheet = Add(FString::Printf(TEXT("gate_%d_calm_sheet"), Made.Wide), Made.Place, Turn);
			Made.Sheet->SetWorldScale3D(Stretch);
			Made.Sheet->SetCastShadow(false);
			// Only the frame is solid. It is no wall for the GPS, whose roads lead through it
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const bool bPost = Side < 2;
				const double To = Side % 2 ? 1 : -1;
				const FVector Middle = bPost ? FVector(0, To * (Made.AcrossM + SideM) / 2, 0) : FVector(0, 0, To * (OpenHighM + TopM) / 2);
				const FVector Half = bPost ? FVector(DeepM + BehindM * 2, SideM, OpenHighM + TopM * 2) / 2 : FVector(DeepM + BehindM * 2, Made.AcrossM, TopM) / 2;
				UBoxComponent* Solid = NewObject<UBoxComponent>(this);
				Solid->SetBoxExtent(Half * CabUnits::CmPerM, false);
				Solid->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
				Solid->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
				Solid->SetCanEverAffectNavigation(false);
				Solid->SetupAttachment(RootComponent);
				Solid->SetWorldLocationAndRotation(CabUnits::ToUnreal(Made.Place) + Turn.RotateVector(Middle * CabUnits::CmPerM), Turn);
				Solid->RegisterComponent();
			}
			GateBodies.Add(Made);
			UE_LOG(LogCabWatchers, Verbose, TEXT("Gate %d on %s at %s, along %s"), i, *Line.Id, *Made.Place.ToString(), *Made.Way.ToString());
		}
	}
	UE_LOG(LogCabWatchers, Display, TEXT("%d cameras and %d gate frames stand in the streets"), CameraBodies.Num(), GateBodies.Num());
}

void ACabWatchers::Hang(FCamera& Camera, const FCabWatchPlace& One)
{
	Camera.bHung = true;
	const FVector From = CabUnits::ToUnreal(One.Place);
	FVector Best = FVector::ZeroVector;
	double Least = HangM * CabUnits::CmPerM;
	for (int32 i = 0; i < 26; ++i)
	{
		// Sixteen ways around, eight sloping up, and straight up and down
		const double Turn = UE_DOUBLE_TWO_PI * i / (i < 16 ? 16 : 8);
		const FVector Way = i < 16 ? FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0) : i < 24 ? FVector(FMath::Cos(Turn), FMath::Sin(Turn), 1).GetSafeNormal() : FVector(0, 0, i == 24 ? 1 : -1);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, From, From + Way * Least, ECC_WorldStatic) && Hit.Distance < Least)
		{
			Least = Hit.Distance;
			Best = Hit.ImpactPoint;
		}
	}
	if (Best.IsZero()) { return; } // Nothing is built around it yet
	const FVector Plate = Camera.Mount->GetComponentTransform().TransformPosition(FVector(-47, 0, 0));
	const FVector Along = Best - Plate;
	UStaticMeshComponent* Bar = NewObject<UStaticMeshComponent>(this);
	Bar->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bar->SetCanEverAffectNavigation(false);
	Bar->SetupAttachment(RootComponent);
	Bar->SetWorldTransform(FTransform(FRotationMatrix::MakeFromX(Along).ToQuat(), Plate + Along / 2, FVector(Along.Size() / 100, 0.3, 0.3)));
	Bar->RegisterComponent();
	if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
	{
		UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Paint, this);
		Dark->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.04f, 0.055f, 0.07f));
		Bar->SetMaterial(0, Dark);
	}
}

void ACabWatchers::Show(const TArray<FCabWatchPlace>& Cameras, const TArray<FCabWatchPlace>& Gates, double ClockS)
{
	const double Seconds = FMath::Clamp(ClockS - LastS, 0.0, 0.1);
	LastS = ClockS;
	TArray<const FCabFlightState*> Cabs;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { if (It->Flight()) { Cabs.Add(&It->Flight()->State); } }
	auto Near = [&](const FVector& Place) { return Cabs.ContainsByPredicate([&](const FCabFlightState* One) { return FVector::Dist(One->Place, Place) < NearM; }); };

	for (int32 i = 0; i < CameraBodies.Num(); ++i)
	{
		FCamera& Body = CameraBodies[i];
		const FCabWatchPlace& One = Cameras[i];
		UStaticMeshComponent* Head = Body.Head.Get();
		if (!Head || !Near(One.Place)) { continue; }
		if (!Body.bHung) { Hang(Body, One); }
		const bool bSees = ClockS - One.SawS < 1;
		if (bSees != Body.bSees)
		{
			Body.bSees = bSees;
			Head->SetStaticMesh(Model(bSees ? TEXT("camera_head_detected") : TEXT("camera_head_idle")));
		}
		// It looks to and fro, and follows whoever it sees
		double Turn = SweepDeg * FMath::Sin(UE_DOUBLE_TWO_PI * (ClockS / SweepS + i * 0.37)), Tilt = -5;
		if (bSees)
		{
			const FVector To = One.SawAt - One.Place;
			Turn = CabFlight::TurnBetween(One.Facing, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
			Tilt = FMath::RadiansToDegrees(FMath::Atan2(To.Z, To.Size2D()));
		}
		const double Share = 1 - FMath::Exp(-Seconds * 5);
		Body.Turned += (Turn - Body.Turned) * Share;
		Body.Tilted += (Tilt - Body.Tilted) * Share;
		Head->SetWorldRotation(FRotator(Body.Tilted, -(One.Facing + Body.Turned), 0));
	}

	for (FGate& Body : GateBodies)
	{
		int32 Look = Calm;
		if (ClockS - Gates[Body.Of].SawS < AlarmS) { Look = Alarm; }
		else
		{
			for (const FCabFlightState* One : Cabs)
			{
				// Somebody is on the way into it
				const FVector To = Body.Place - One->Place;
				const double Ahead = FVector::DotProduct(To, Body.Way);
				// On a road with a frame for each way, only from the front
				if (FMath::Abs(Ahead) < WarnM && (Body.Back.IsValid() || Ahead > 0) && (To - Body.Way * Ahead).Size() < Body.AcrossM && Ahead * FVector::DotProduct(One->Velocity(), Body.Way) > 0) { Look = Warning; }
			}
		}
		if (Look == Body.Look || !Body.Frame.IsValid() || !Body.Sheet.IsValid()) { continue; }
		Body.Look = Look;
		Body.Frame->SetStaticMesh(Model(FString::Printf(TEXT("gate_%d_%s"), Body.Wide, LookNames[Look])));
		if (Body.Back.IsValid()) { Body.Back->SetStaticMesh(Body.Frame->GetStaticMesh()); }
		Body.Sheet->SetStaticMesh(Model(FString::Printf(TEXT("gate_%d_%s_sheet"), Body.Wide, LookNames[Look])));
	}
}
