#include "CabTrafficActors.h"

#include "CabContent.h"
#include "CabHorn.h"
#include "CabLaneAssist.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabTraffic, Log, All);

namespace
{
	UStaticMesh* ModelOf(const FString& Id)
	{
		return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Traffic/%s/SM_%s.SM_%s"), *Id, *Id, *Id), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	UStaticMesh* Cube() { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }

	// Points along Way, level across. Way is in data measurements
	FQuat Facing(const FVector& Way) { return FRotationMatrix::MakeFromXZ(FVector(Way.X, -Way.Y, Way.Z), FVector::UpVector).ToQuat(); }

	void NoTouch(UPrimitiveComponent& Part)
	{
		Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part.SetCanEverAffectNavigation(false);
	}
}

// ---- Traffic

ACabTraffic::ACabTraffic() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool ACabTraffic::Start(FString& OutProblem)
{
	FCabTrafficNumbers Numbers;
	if (!FCabTrafficNumbers::Read(*FCabContent::Current(), false, Numbers, OutProblem)) { return false; }
	for (FCabTrafficKind& Kind : Numbers.Kinds)
	{
		UStaticMesh* Mesh = ModelOf(Kind.Id);
		FVector Middle = FVector::ZeroVector, Scale = FVector::OneVector;
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *(TEXT("Traffic_") + Kind.Id));
		NoTouch(*Many);
		Many->SetupAttachment(RootComponent);
		if (Mesh)
		{
			const FBox Around = Mesh->GetBoundingBox();
			Kind.SizeM = Around.GetSize() / CabUnits::CmPerM;
			Middle = Around.GetCenter();
		}
		else { UE_LOG(LogCabTraffic, Warning, TEXT("The model of %s was not found, so it is a box"), *Kind.Id); }
		Many->SetStaticMesh(Mesh ? Mesh : Cube());
		Many->SetHasPerInstancePrevTransforms(true); // Or the picture smears whatever moves
		Many->RegisterComponent();
		Shown.Add(Many);
		Middles.Add(Middle);
	}
	for (int32 i = 0; i < Numbers.MostFull; ++i)
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("Solid_%d"), i));
		Box->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // Or a car behind the cab would push the camera into it
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->SetCanEverAffectNavigation(false);
		Box->SetupAttachment(RootComponent);
		Box->RegisterComponent();
		Boxes.Add(Box);
	}
	BoxVehicle.Init(0, Boxes.Num());
	Vehicles = MakeUnique<FCabTrafficModel>(Numbers, FMath::Rand());
	return true;
}

void ACabTraffic::Fly(const FCabRouteNetwork& Network, float DeltaSeconds)
{
	if (!Vehicles) { return; }
	TArray<FCabTrafficWatcher> Watchers;
	TArray<ACabPawn*> Cabs;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It)
	{
		const FCabFlightModel* Flight = It->Flight();
		if (!Flight) { continue; }
		const double Nose = FMath::DegreesToRadians(Flight->State.Nose);
		Watchers.Add({ Flight->State.Place, Flight->State.Velocity(), FVector(FMath::Cos(Nose), FMath::Sin(Nose), 0), Flight->Numbers().SizeM, true, false, It->IsHonking() });
		Cabs.Add(*It);
	}
	for (const TFunction<void(TArray<FCabTrafficWatcher>&)>& More : Others) { More(Watchers); }
	TArray<FCabTrafficEvent> Events;
	Vehicles->Step(Network, Watchers, FMath::Min(DeltaSeconds, 0.1f), Events);
	for (const FCabTrafficEvent& One : Events)
	{
		if (One.Kind == FCabTrafficEvent::EKind::NearMiss && Cabs.IsValidIndex(One.Watcher)) { Cabs[One.Watcher]->NearMiss(); }
		const FCabTrafficVehicle* Whose = One.Kind == FCabTrafficEvent::EKind::Horn ? Vehicles->Find(One.Vehicle) : nullptr;
		if (Whose) { CabHorn::Blast(this, CabUnits::ToUnreal(Whose->Place), Vehicles->Tuned().Kinds[Whose->Kind].SizeM.X); }
	}
	Show();
}

void ACabTraffic::Show()
{
	const TArray<FCabTrafficVehicle>& All = Vehicles->Vehicles();
	TArray<TArray<FTransform>> Where, Were;
	Where.SetNum(Shown.Num());
	Were.SetNum(Shown.Num());
	TMap<int32, FTransform> Now;
	Now.Reserve(All.Num());
	int32 Box = 0;
	for (const FCabTrafficVehicle& One : All)
	{
		FQuat Turn = Facing(One.Way);
		if (One.Driver == ECabDriver::Wobbling)
		{
			// Less and less, after it has crumpled
			const double Much = FMath::Exp(-One.StateS * 1.5);
			Turn *= FRotator(FMath::Sin(One.StateS * 7) * 6 * Much, FMath::Sin(One.StateS * 5) * 8 * Much, FMath::Sin(One.StateS * 8) * 10 * Much).Quaternion();
		}
		const FVector Place = CabUnits::ToUnreal(One.Place);
		const bool bModel = Shown[One.Kind]->GetStaticMesh() != Cube();
		const FVector SizeM = Vehicles->Tuned().Kinds[One.Kind].SizeM, Into = Turn.UnrotateVector(FVector(One.Dent.X, -One.Dent.Y, One.Dent.Z));
		const double Deep = Vehicles->CrumpledNow(One);
		const FVector Shape = CabFlight::Crumpled(Into, Deep);
		const FVector Shift = Into * Deep * FVector::DotProduct(Into.GetAbs(), SizeM * CabUnits::CmPerM / 2) - Middles[One.Kind] * Shape;
		const FTransform Here(Turn, Place + Turn.RotateVector(Shift), bModel ? Shape : SizeM * Shape);
		const FTransform* Was = Before.Find(One.Id);
		Where[One.Kind].Add(Here);
		Were[One.Kind].Add(Was ? *Was : Here);
		Now.Add(One.Id, Here);
		if (One.bNear && Boxes.IsValidIndex(Box))
		{
			UBoxComponent& Solid = *Boxes[Box];
			Solid.SetBoxExtent(Vehicles->Tuned().Kinds[One.Kind].SizeM * CabUnits::CmPerM / 2, false);
			Solid.SetWorldLocationAndRotation(Place, Turn, false, nullptr, ETeleportType::TeleportPhysics);
			if (BoxVehicle[Box] == 0) { Solid.SetCollisionEnabled(ECollisionEnabled::QueryOnly); }
			BoxVehicle[Box++] = One.Id;
		}
	}
	for (; Box < Boxes.Num(); ++Box)
	{
		if (BoxVehicle[Box] != 0) { Boxes[Box]->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		BoxVehicle[Box] = 0;
	}
	for (int32 Kind = 0; Kind < Shown.Num(); ++Kind)
	{
		UInstancedStaticMeshComponent& Many = *Shown[Kind];
		const int32 Have = Many.GetInstanceCount(), Need = Where[Kind].Num();
		if (Have > Need)
		{
			TArray<int32> Extra;
			for (int32 i = Need; i < Have; ++i) { Extra.Add(i); }
			Many.RemoveInstances(Extra);
		}
		else if (Have < Need) { Many.AddInstances(TArray<FTransform>(Where[Kind].GetData() + Have, Need - Have), false, true); }
		if (Need) { Many.BatchUpdateInstancesTransforms(0, Where[Kind], Were[Kind], true, false, false); }
	}
	Before = MoveTemp(Now);
}

FVector ACabTraffic::VelocityOf(const UPrimitiveComponent* Part) const
{
	const int32 Box = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& One) { return One == Part; });
	const FCabTrafficVehicle* One = Box != INDEX_NONE && Vehicles ? Vehicles->Find(BoxVehicle[Box]) : nullptr;
	return One ? One->Velocity() : FVector::ZeroVector;
}

void ACabTraffic::WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, bool bCrash)
{
	const int32 Box = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& One) { return One == Part; });
	if (Box != INDEX_NONE && Vehicles && bCrash) { Vehicles->Hit(BoxVehicle[Box], Push); }
}

// ---- Giants

ACabGiants::ACabGiants() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool ACabGiants::Start(FString& OutProblem)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TOptional<double> Kmh = Content->Tuning(TEXT("giants.speed_kmh")), Bend = Content->Tuning(TEXT("giants.turn_radius_m"));
	if (!Kmh || !Bend)
	{
		OutProblem = TEXT("giants.speed_kmh or giants.turn_radius_m is missing.");
		return false;
	}
	SpeedMs = *Kmh / 3.6;
	BendM = *Bend;
	for (const FCabItem* Item : Content->All(TEXT("map/freight_ways/ways")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Bends = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Order = nullptr;
		const TSharedPtr<FJsonObject>* Many = nullptr;
		double Count = 0;
		if (!Item->Fields->TryGetArrayField(TEXT("bends"), Bends) || !Item->Fields->TryGetArrayField(TEXT("order"), Order) || Order->IsEmpty()
			|| !Item->Fields->TryGetObjectField(TEXT("ships"), Many) || !(*Many)->TryGetNumberField(TEXT("desktop"), Count)) { continue; }
		const double Z = Item->Number(TEXT("floor")).Get(0) * CabUnits::FloorM;
		FCabPath Way;
		for (const TSharedPtr<FJsonValue>& One : *Bends) { Way.Add(FVector(One->AsObject()->GetNumberField(TEXT("x")), One->AsObject()->GetNumberField(TEXT("y")), Z)); }
		if (Way.Places.Num() < 3) { continue; }
		Way.Add(FVector(Way.Places[0]));
		const int32 Index = Ways.Add(Way);
		for (int32 i = 0; i < FMath::RoundToInt(Count); ++i)
		{
			const FString Id = (*Order)[i % Order->Num()]->AsString();
			UStaticMesh* Mesh = ModelOf(Id);
			if (!Mesh)
			{
				UE_LOG(LogCabTraffic, Warning, TEXT("The model of the giant %s was not found, so it does not fly"), *Id);
				continue;
			}
			UStaticMeshComponent* Hull = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("%s_%d"), *Item->Id, i));
			Hull->SetStaticMesh(Mesh);
			Hull->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
			Hull->SetCanEverAffectNavigation(false);
			Hull->SetupAttachment(RootComponent);
			Hull->RegisterComponent();
			Hulls.Add(Hull);
			FShip Ship;
			Ship.Way = Index;
			Ship.StartM = Way.LengthM() * i / Count;
			Ship.Middle = Mesh->GetBoundingBox().GetCenter();
			Ship.SizeM = Mesh->GetBoundingBox().GetSize() / CabUnits::CmPerM;
			Ships.Add(Ship);
		}
	}
	Fly(0);
	return true;
}

void ACabGiants::Fly(double ClockS)
{
	for (int32 i = 0; i < Ships.Num(); ++i)
	{
		FShip& Ship = Ships[i];
		const FCabPath& Way = Ways[Ship.Way];
		auto At = [&](double M) { const double L = Way.LengthM(); return Way.At(FMath::Fmod(FMath::Fmod(M, L) + L, L)); };
		const double Now = Ship.StartM + ClockS * SpeedMs;
		// Rounded bends: the middle of a piece of the way as long as the turn is wide
		const FVector Behind = At(Now - BendM), Ahead = At(Now + BendM);
		Ship.Place = (Behind + At(Now) * 2 + Ahead) / 4;
		const FVector To = (Ahead - Behind).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		Ship.Velocity = To * SpeedMs;
		const FQuat Turn = Facing(To);
		Hulls[i]->SetWorldLocationAndRotation(CabUnits::ToUnreal(Ship.Place) - Turn.RotateVector(Ship.Middle), Turn, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

FVector ACabGiants::VelocityOf(const UPrimitiveComponent* Part) const
{
	const int32 Ship = Hulls.IndexOfByPredicate([Part](const TObjectPtr<UStaticMeshComponent>& One) { return One == Part; });
	return Ship != INDEX_NONE ? Ships[Ship].Velocity : FVector::ZeroVector;
}

// ---- Lane markers

ACabLaneMarkers::ACabLaneMarkers() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

int32 ACabLaneMarkers::Count() const
{
	int32 All = 0;
	for (const TObjectPtr<UInstancedStaticMeshComponent>& One : Lights) { All += One->GetInstanceCount(); }
	return All;
}

void ACabLaneMarkers::Build(const FCabRouteNetwork& Network)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double EdgeM = Content->Tuning(TEXT("lane_markers.edge_every_m")).Get(0), ArrowM = Content->Tuning(TEXT("lane_markers.arrow_every_m")).Get(0);
	constexpr double RampM = 8; // Between the lights of a ramp
	const double FadeM = Content->Tuning(TEXT("lane_markers.fade_in_m")).Get(0);
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (EdgeM <= 0 || ArrowM <= 0 || FadeM <= 0 || !Paint)
	{
		UE_LOG(LogCabTraffic, Error, TEXT("There are no lane markers: a number of lane_markers or the material M_Vehicle is missing"));
		return;
	}
	// What the lights of each layer are like. The Shade's are mostly dead, and the Sump has no lanes
	struct FLook { const TCHAR* Layer; FLinearColor Colour; float Power; double Working; };
	static const FLook Looks[] = {
		{ TEXT("halo"), FLinearColor(1.f, 0.93f, 0.75f), 1.2f, 1 },
		{ TEXT("glassline"), FLinearColor(0.25f, 0.85f, 1.f), 2.5f, 1 },
		{ TEXT("middles"), FLinearColor(1.f, 0.55f, 0.1f), 3.f, 0.9 },
		{ TEXT("shade"), FLinearColor(0.3f, 1.f, 0.45f), 1.5f, 0.3 },
		// The ways between two levels look the same everywhere, and all their lights work
		{ TEXT("climb"), FLinearColor(0.75f, 0.35f, 1.f), 3.f, 1 } };
	FRandomStream Random(2165);
	for (const FLook& Look : Looks)
	{
		TArray<FTransform> Bars;
		auto Bar = [&](const FVector& Middle, const FVector& Way, const FVector& SizeM) { Bars.Add(FTransform(Facing(Way), CabUnits::ToUnreal(Middle), SizeM)); };
		const bool bClimbs = FCString::Strcmp(Look.Layer, TEXT("climb")) == 0;
		for (int32 i = 0; i < Network.Lines().Num(); ++i)
		{
			const FCabRouteLine& Line = Network.Lines()[i];
			if (!Line.bOfficial || (Line.Kind == TEXT("ramp") ? !bClimbs : Line.Layer != Look.Layer)) { continue; }
			const double Length = Line.Path.LengthM();
			for (double Along = EdgeM; Along < Length - EdgeM / 2; Along += bClimbs ? RampM : EdgeM) // Closer together where it winds
			{
				FVector Way;
				const FVector Middle = Line.Path.At(Along, &Way);
				const FVector Right = CabLane::Right(Way);
				for (const double Side : { -0.5, 0.5 })
				{
					if (Random.FRand() < Look.Working) { Bar(Middle + Right * Line.WidthM * Side - FVector(0, 0, Line.HeightM / 2), Way, FVector(3, 0.12, 0.12)); }
				}
				// What keeps the two ways apart
				if (!Line.bOneWay && Random.FRand() < Look.Working) { Bar(Middle - FVector(0, 0, Line.HeightM / 2), Way, FVector(1.2, 0.08, 0.08)); }
			}
			for (double Along = ArrowM; Along < Length - ArrowM / 2; Along += ArrowM)
			{
				for (int32 Back = 0; Back < (Line.bOneWay ? 1 : 2); ++Back)
				{
					FVector Way;
					FVector Middle = Line.Path.At(Along, &Way);
					if (Back) { Way = -Way; }
					const FVector Right = CabLane::Right(Way);
					Middle += Right * CabLane::AsideM(Line) - FVector(0, 0, Line.HeightM / 2);
					if (Random.FRand() >= Look.Working) { continue; }
					// A chevron lying flat below the lane, its tip where the traffic goes
					for (const double Side : { -1.0, 1.0 }) { Bar(Middle + Right * Side * 0.7, (Way - Right * Side).GetSafeNormal(), FVector(2.2, 0.18, 0.1)); }
				}
			}
		}
		// The ramps where roads meet, with a light on each side
		for (int32 p = 0; p < Network.Points().Num(); ++p)
		{
			const TArray<int32>& Meet = Network.Points()[p].Lines;
			for (const int32 a : Meet)
			{
				for (const int32 b : Meet)
				{
					const FCabRouteLine& A = Network.Lines()[a];
					const FCabRouteLine& B = Network.Lines()[b];
					if (a >= b || !A.bOfficial || !B.bOfficial || (A.Kind == TEXT("ramp") || B.Kind == TEXT("ramp") ? !bClimbs : A.Layer != Look.Layer)) { continue; }
					const FCabRamp& Ramp = Network.Ramp({ a, A.To == p }, { b, B.From == p });
					if (!Ramp.IsSet() || Ramp.LengthM() < RampM * 2) { continue; }
					const int32 Pieces = FMath::RoundToInt(Ramp.LengthM() / RampM);
					for (int32 i = 0; i <= Pieces; ++i)
					{
						FVector Way;
						const FVector Middle = Ramp.At(double(i) / Pieces, &Way);
						for (const double Side : { -0.5, 0.5 })
						{
							if (Random.FRand() < Look.Working) { Bar(Middle + CabLane::Right(Way) * A.WidthM * Side - FVector(0, 0, A.HeightM / 2), Way, FVector(4, 0.16, 0.12)); }
						}
					}
				}
			}
		}
		if (Bars.IsEmpty()) { continue; }
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Lane_%s"), Look.Layer));
		NoTouch(*Many);
		Many->SetStaticMesh(Cube());
		Many->SetCastShadow(false);
		Many->SetCullDistances(FadeM * 0.8 * CabUnits::CmPerM, FadeM * CabUnits::CmPerM);
		UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
		Lamp->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Lamp->SetVectorParameterValue(TEXT("Glow"), Look.Colour);
		Lamp->SetScalarParameterValue(TEXT("GlowPower"), Look.Power);
		Many->SetMaterial(0, Lamp);
		Many->SetupAttachment(RootComponent);
		Many->RegisterComponent();
		Many->AddInstances(Bars, false, true);
		Lights.Add(Many);
	}
}
