#include "CabTrafficActors.h"

#include "CabCity.h"
#include "CabBlast.h"
#include "CabContent.h"
#include "CabMachine.h"
#include "CabHorn.h"
#include "CabLaneAssist.h"
#include "CabPawn.h"
#include "CabFumes.h"
#include "CabSmog.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CabMoving.h"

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
	if (!FCabTrafficNumbers::Read(*FCabContent::Current(), CabMachine::IsSteamDeck(), Numbers, OutProblem)) { return false; }
	for (FCabTrafficKind& Kind : Numbers.Kinds)
	{
		UStaticMesh* Mesh = ModelOf(Kind.Id);
		FVector Middle = FVector::ZeroVector, Scale = FVector::OneVector;
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *(TEXT("Traffic_") + Kind.Id));
		CabMoves(*Many);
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
		Box->SetGenerateOverlapEvents(false); // Nobody asks
		Box->SetupAttachment(RootComponent);
		Box->RegisterComponent();
		Boxes.Add(Box);
	}
	BoxVehicle.Init(0, Boxes.Num());
	Vehicles = MakeUnique<FCabTrafficModel>(Numbers, FMath::Rand());
	// Traffic vanishes in a garage, so not in one that a player can look into
	Vehicles->Mouths = CabMouths::All().FilterByPredicate([](const FCabMouth& One) { return !One.bOpen; });
	// The piers belong to the stops, so they stay free for the player
	Vehicles->Ledges = CabLedges::All().FilterByPredicate([](const FCabLedge& One) { return One.Stop.IsEmpty(); });
	Vehicles->Sweep = [this](const FVector& From, const FVector& To, const FVector& SizeM, const FVector& Way, FVector& OutNormal)
	{
		// No box stands for a pipe that cabs fly in, so it must be asked
		if (const UCabCity* City = UCabCity::Of(this); City && City->MeetsPipe(From, To, SizeM.Size() / 2)) { OutNormal = -Way; return 0.0; }
		FHitResult Wall;
		if (!GetWorld()->SweepSingleByObjectType(Wall, CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), Facing(Way), ECC_WorldStatic, FCollisionShape::MakeBox(SizeM * CabUnits::CmPerM * 0.45))) { return 1.0; }
		OutNormal = FVector(Wall.Normal.X, -Wall.Normal.Y, Wall.Normal.Z);
		return (double)Wall.Time;
	};
	for (int32 i = 0; i < MostBlasts; ++i)
	{
		UCabBlast* One = NewObject<UCabBlast>(this, *FString::Printf(TEXT("Blast_%d"), i));
		One->SetupAttachment(RootComponent);
		One->RegisterComponent();
		Blasts.Add(One);
	}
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
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTrafficStep); Vehicles->Step(Network, Watchers, FMath::Min(DeltaSeconds, 0.1f), Events); }
	for (const FCabTrafficEvent& One : Events)
	{
		if (One.Kind == FCabTrafficEvent::EKind::NearMiss && Cabs.IsValidIndex(One.Watcher)) { Cabs[One.Watcher]->NearMiss(); }
		if (const FCabTrafficVehicle* Wreck = One.Kind == FCabTrafficEvent::EKind::Wreck ? Vehicles->Find(One.Vehicle) : nullptr)
		{
			UE_LOG(LogCabTraffic, Log, TEXT("A %s was thrown into a building and wrecked"), *Vehicles->Tuned().Kinds[Wreck->Kind].Id);
			if (Blasts.Num()) { Blasts[NextBlast++ % Blasts.Num()]->Start(Wreck->Place, Wreck->Thrown); }
		}
		const FCabTrafficVehicle* Whose = One.Kind == FCabTrafficEvent::EKind::Horn ? Vehicles->Find(One.Vehicle) : nullptr;
		if (Whose) { CabHorn::Blast(this, CabUnits::ToUnreal(Whose->Place), Vehicles->Tuned().Kinds[Whose->Kind].SizeM.X); }
	}
	if ((CountS -= DeltaSeconds) <= 0)
	{
		CountS = 60;
		int32 Local = 0, Waiting = 0;
		for (const FCabTrafficVehicle& One : Vehicles->Vehicles()) { if (One.Driver == ECabDriver::Local) { ++Local; Waiting += One.SpeedMs < 0.5; } }
		UE_LOG(LogCabTraffic, Log, TEXT("%d vehicles in the lanes and %d outside them, %d of those standing"), Vehicles->Vehicles().Num() - Local, Local, Waiting);
	}
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTrafficShow); Show(); }
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTrafficSound); Sound(Watchers); }
	{ QUICK_SCOPE_CYCLE_COUNTER(STAT_CabTrafficStir); Stir(Watchers, DeltaSeconds); }
}

// systems-reference.md, Smog
void ACabTraffic::Stir(const TArray<FCabTrafficWatcher>& Watchers, double Seconds)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("smog.trail.others.")) + Name).Get(0); };
	const double WithinM = G(TEXT("within_m"));
	struct FOne { FVector Place, Velocity; double AwayM = 0, HalfM = 0; };
	TArray<FOne> Near;
	auto Ask = [&](const FVector& Place, const FVector& Velocity, double HalfM)
	{
		double Away = WithinM;
		if (!CabSmog::In(Place)) { return; }
		for (const FCabTrafficWatcher& Player : Watchers) { if (Player.bPlayer) { Away = FMath::Min(Away, FVector::Dist(Player.Place, Place)); } }
		if (Away < WithinM && CabSmog::Trail(Velocity.Size()) >= 0) { Near.Add({ Place, Velocity, Away, HalfM }); }
	};
	for (const FCabTrafficWatcher& One : Watchers) { if (!One.bPlayer) { Ask(One.Place, One.Velocity, One.SizeM.X / 2); } }
	for (const FCabTrafficVehicle& One : Vehicles->Vehicles()) { if (One.AwayM < WithinM) { Ask(One.Place, One.Velocity(), Vehicles->Tuned().Kinds[One.Kind].SizeM.X / 2); } }
	Near.Sort([](const FOne& A, const FOne& B) { return A.AwayM < B.AwayM; });
	Near.SetNum(FMath::Min(Near.Num(), FMath::RoundToInt32(G(TEXT("most")))));
	if (Near.Num() && !Smog)
	{
		Smog = NewObject<UCabFumes>(this);
		Smog->SetupAttachment(RootComponent);
		Smog->RegisterComponent();
	}
	for (const FOne& One : Near) { Smog->Stir(One.Place - One.Velocity.GetSafeNormal() * (One.HalfM + 1), One.Velocity, CabSmog::Trail(One.Velocity.Size()), Seconds * G(TEXT("thick"))); }
}

void ACabTraffic::Sound(const TArray<FCabTrafficWatcher>& Watchers)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double FarM = Content->Tuning(TEXT("sounds.passing_far_m")).Get(0);
	TArray<FCabPassers::FOne> Around;
	for (const FCabTrafficVehicle& One : Vehicles->Vehicles())
	{
		if (One.AwayM > FarM || One.Driver == ECabDriver::Wrecked) { continue; }
		FCabPassers::FOne Its{ One.Id, One.Place, { Vehicles->Tuned().Kinds[One.Kind].SizeM.X, One.Velocity().Size() }, UE_DOUBLE_BIG_NUMBER };
		Its.Ask.Detune = FMath::Fmod(One.Id * 0.618, 2.0) - 1;
		for (const FCabTrafficWatcher& Player : Watchers)
		{
			const double Away = Player.bPlayer ? FVector::Dist(Player.Place, One.Place) : UE_DOUBLE_BIG_NUMBER;
			if (Away >= Its.AwayM) { continue; }
			Its.AwayM = Away;
			Its.Ask.TowardsMs = FVector::DotProduct(One.Velocity() - Player.Velocity, (Player.Place - One.Place).GetSafeNormal());
		}
		Around.Add(Its);
	}
	Heard.Hear(RootComponent, TEXT("Heard"), Around, Content->Tuning(TEXT("sounds.loud.passing")).Get(0), Content->Tuning(TEXT("sounds.passing_near_m")).Get(0), FarM);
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
	// The nearest are solid, if there are more around than can be
	double SolidM = UE_DOUBLE_BIG_NUMBER;
	TArray<double> Near;
	for (const FCabTrafficVehicle& One : All) { if (One.bNear) { Near.Add(One.AwayM); } }
	if (Near.Num() > Boxes.Num() && Boxes.Num())
	{
		Near.Sort();
		SolidM = Near[Boxes.Num() - 1];
	}
	const UStaticMesh* const Plain = Cube(); // Once: looking it up for each vehicle cost more than everything else here
	TArray<bool> Modelled;
	for (int32 Kind = 0; Kind < Shown.Num(); ++Kind)
	{
		Modelled.Add(Shown[Kind]->GetStaticMesh() != Plain);
		Where[Kind].Reserve(Shown[Kind]->GetInstanceCount() + 8);
		Were[Kind].Reserve(Shown[Kind]->GetInstanceCount() + 8);
	}
	for (const FCabTrafficVehicle& One : All)
	{
		FQuat Turn = Facing(One.Nose());
		if (One.Driver == ECabDriver::Wobbling)
		{
			// Less and less, after it has crumpled
			const double Much = FMath::Exp(-One.StateS * 1.5);
			Turn *= FRotator(FMath::Sin(One.StateS * 7) * 6 * Much, FMath::Sin(One.StateS * 5) * 8 * Much, FMath::Sin(One.StateS * 8) * 10 * Much).Quaternion();
		}
		else if (One.Driver == ECabDriver::Wrecked) { Turn *= FRotator(-One.StateS * 35, 0, One.StateS * 60).Quaternion(); }
		const FVector Place = CabUnits::ToUnreal(One.Place);
		const FVector SizeM = Vehicles->Tuned().Kinds[One.Kind].SizeM, Into = Turn.UnrotateVector(FVector(One.Dent.X, -One.Dent.Y, One.Dent.Z));
		const double Deep = Vehicles->CrumpledNow(One);
		const FVector Shape = CabFlight::Crumpled(Into, Deep);
		const FVector Shift = Into * Deep * FVector::DotProduct(Into.GetAbs(), SizeM * CabUnits::CmPerM / 2) - Middles[One.Kind] * Shape;
		const FTransform Here(Turn, Place + Turn.RotateVector(Shift), Modelled[One.Kind] ? Shape : SizeM * Shape);
		const FTransform* Was = Before.Find(One.Id);
		Where[One.Kind].Add(Here);
		Were[One.Kind].Add(Was ? *Was : Here);
		Now.Add(One.Id, Here);
		if (One.bNear && One.AwayM <= SolidM && Boxes.IsValidIndex(Box))
		{
			UBoxComponent& Solid = *Boxes[Box];
			if (BoxVehicle[Box] != One.Id) { Solid.SetBoxExtent(Vehicles->Tuned().Kinds[One.Kind].SizeM * CabUnits::CmPerM / 2, false); }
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

void ACabTraffic::WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, double Share, bool bCrash)
{
	const int32 Box = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& One) { return One == Part; });
	if (Box == INDEX_NONE || !Vehicles) { return; }
	if (const FCabTrafficVehicle* One = bCrash ? Vehicles->Find(BoxVehicle[Box]) : nullptr)
	{
		UE_LOG(LogCabTraffic, Log, TEXT("Hit number %d, kind %d, line %d %s at %.0f m, lane %d, %.1f m aside, %.0f km/h, %s, state %d, horn %.1f s"), One->Id, One->Kind, One->Line, One->bForwards ? TEXT("with") : TEXT("against"), One->AlongM,
			One->Row, One->Aside, One->SpeedMs * 3.6, *One->Place.ToCompactString(), static_cast<int32>(One->Driver), One->HonkedS);
	}
	if (bCrash) { Vehicles->Hit(BoxVehicle[Box], Push, Share); }
	else { Vehicles->Shove(BoxVehicle[Box], Push, Share); }
}

double ACabTraffic::WeightOf(const UPrimitiveComponent* Part) const
{
	const int32 Box = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& One) { return One == Part; });
	const FCabTrafficVehicle* One = Box != INDEX_NONE && Vehicles ? Vehicles->Find(BoxVehicle[Box]) : nullptr;
	return One ? Vehicles->WeightOf(*One) : 0;
}

// ---- Giants

namespace
{
	// Big arrows on the four sides of a shaft, which move the way that it goes
	struct FShaftArrows
	{
		double EveryM = 0, LongM = 0, ThickM = 0, OutsideM = 0, MovesMs = 0;

		FShaftArrows()
		{
			const TSharedRef<const FCabContent> Content = FCabContent::Current();
			auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("lane_markers.column_arrow.")) + Name).Get(0); };
			EveryM = G(TEXT("every_m")), LongM = G(TEXT("long_m")), ThickM = G(TEXT("thick_m")), OutsideM = G(TEXT("outside_m")), MovesMs = G(TEXT("moves_ms"));
		}
		// From is the end where the shaft begins. Up is 1 or -1
		void Add(TArray<FTransform>& Bars, const FVector& From, double Up, double TallM, const FVector& Out, double HalfOut, double HalfBeside) const
		{
			if (EveryM <= 0) { return; }
			const FVector Beside = CabLane::Right(Out), Rise(0, 0, Up);
			for (double At = 0; At + EveryM <= TallM; At += EveryM)
			{
				for (const TPair<FVector, double>& Face : { TPair<FVector, double>(Out, HalfOut), { -Out, HalfOut }, { Beside, HalfBeside }, { -Beside, HalfBeside } })
				{
					const FVector Across = CabLane::Right(Face.Key), Middle = From + Rise * At + Face.Key * (Face.Value + OutsideM);
					for (const double Side : { -1.0, 1.0 }) { Bars.Add(FTransform(Facing((Rise - Across * Side).GetSafeNormal()), CabUnits::ToUnreal(Middle + Across * Side * LongM * 0.32), FVector(LongM, ThickM, ThickM))); }
				}
			}
		}
		// How far they have moved by now, in Unreal's measurements. Each reaches the place of the next, and begins again
		FVector Moved(double Seconds, double Up) const { return FVector(0, 0, EveryM > 0 ? FMath::Fmod(Seconds * MovesMs, EveryM) * Up * CabUnits::CmPerM : 0); }
	};
}

ACabGiants::ACabGiants() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool ACabGiants::Start(FString& OutProblem)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	for (const FCabItem* Item : Content->All(TEXT("map/freight_ways/ways")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Order = nullptr;
		const TSharedPtr<FJsonObject>* Many = nullptr;
		double Count = 0;
		if (!Item->Fields->TryGetArrayField(TEXT("order"), Order) || Order->IsEmpty() || !Item->Fields->TryGetObjectField(TEXT("ships"), Many) || !(*Many)->TryGetNumberField(CabMachine::IsSteamDeck() ? TEXT("steam_deck") : TEXT("desktop"), Count)) { continue; }
		FCabFreightWay Way;
		if (!FCabFreightWay::Read(*Content, *Item, Way, OutProblem)) { return false; }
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
			CabMoves(*Hull);
			Hull->SetStaticMesh(Mesh);
			Hull->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
			Hull->SetCanEverAffectNavigation(false);
			Hull->SetupAttachment(RootComponent);
			Hull->RegisterComponent();
			Hulls.Add(Hull);
			FShip Ship;
			Ship.Id = Id;
			Ship.Way = Index;
			Ship.StartS = Way.PeriodS() * i / Count;
			Ship.Middle = Mesh->GetBoundingBox().GetCenter();
			Ship.SizeM = Mesh->GetBoundingBox().GetSize() / CabUnits::CmPerM;
			Ships.Add(Ship);
		}
	}
	HornBeforeS = Content->Tuning(TEXT("giants.locks.horn_before_s")).Get(0);
	HornHeardM = Content->Tuning(TEXT("giants.locks.horn_m")).Get(0);
	BuildLocks();
	Fly(0);
	return true;
}

void ACabGiants::Fly(double ClockS)
{
	TArray<FVector> Players;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Players.Add(It->GetActorLocation()); }
	constexpr double NearM = 1200;
	auto Near = [&](const FVector& At) { return Players.IsEmpty() || Players.ContainsByPredicate([&](const FVector& One) { return FVector::DistSquared(One, At) < FMath::Square(NearM * CabUnits::CmPerM); }); };
	for (UInstancedStaticMeshComponent* One : Arrows) { One->SetRelativeLocation(FShaftArrows().Moved(ClockS, One->GetName().EndsWith(TEXT("Up")) ? 1 : -1)); }
	for (int32 i = 0; i < Ships.Num(); ++i)
	{
		FShip& Ship = Ships[i];
		FVector To;
		int32 Lock = INDEX_NONE;
		Ship.Place = Ways[Ship.Way].At(Ship.StartS + ClockS, To, Ship.Velocity, Lock);
		Ship.Facing = To;
		// Whoever hangs over or under it in the shaft has a moment to get out
		bool bWarns = false;
		if (Lock != INDEX_NONE)
		{
			FVector Soon, SoonMs;
			int32 SoonLock = INDEX_NONE;
			Ways[Ship.Way].At(Ship.StartS + ClockS + HornBeforeS, Soon, SoonMs, SoonLock);
			bWarns = FMath::Max(FMath::Abs(Ship.Velocity.Z), FMath::Abs(SoonMs.Z)) > 0.01;
		}
		if (bWarns && !Ship.bWarns && ClockS > 0)
		{
			const FVector Here = CabUnits::ToUnreal(Ship.Place);
			if (Players.ContainsByPredicate([&](const FVector& One) { return FVector::Dist(One, Here) < HornHeardM * CabUnits::CmPerM; }))
			{
				UE_LOG(LogCabTraffic, Log, TEXT("The giant %s sounds its horn in a lock"), *Ship.Id);
				CabHorn::Blast(this, Here, Ship.SizeM.X * 2);
			}
		}
		Ship.bWarns = bWarns;
		const FQuat Turn = Facing(To);
		if (UInstancedStaticMeshComponent* Ring = Rings.IsValidIndex(i) ? Rings[i].Get() : nullptr)
		{
			Ring->SetVisibility(Lock != INDEX_NONE);
			if (Lock != INDEX_NONE) { Ring->SetWorldLocationAndRotation(CabUnits::ToUnreal(Ship.Place - FVector(0, 0, Ship.SizeM.Z / 2 + 1)), Turn, false, nullptr, ETeleportType::TeleportPhysics); }
		}
		// Far away nobody sees a small step, and there are many of them
		const FVector At = CabUnits::ToUnreal(Ship.Place);
		if (!Near(At) && (GFrameCounter + i) % 8) { continue; }
		Hulls[i]->SetWorldLocationAndRotation(CabUnits::ToUnreal(Ship.Place) - Turn.RotateVector(Ship.Middle), Turn, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

UInstancedStaticMeshComponent* ACabGiants::Lamps(const TCHAR* Name, const FLinearColor& Colour)
{
	UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, Name);
	CabMoves(*Many);
	NoTouch(*Many);
	Many->SetStaticMesh(Cube());
	Many->SetCastShadow(false);
	if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
	{
		UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
		Lamp->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Lamp->SetVectorParameterValue(TEXT("Glow"), Colour);
		Lamp->SetScalarParameterValue(TEXT("GlowPower"), 4);
		Many->SetMaterial(0, Lamp);
	}
	Many->SetupAttachment(RootComponent);
	Many->RegisterComponent();
	return Many;
}

// A stand-in: a level frame of light every so often up each shaft, and a wide double one where ships come in and go out
void ACabGiants::BuildLocks()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TOptional<double> LongM = Content->Tuning(TEXT("giants.locks.frame_m.long")), WideM = Content->Tuning(TEXT("giants.locks.frame_m.wide"));
	constexpr double FrameEveryM = 100, DoorM = 14;
	const double L = LongM.Get(68) / 2, W = WideM.Get(28) / 2;
	TArray<FTransform> Bars;
	auto Frame = [&](const FVector& Middle, const FVector& Way, double Thick)
	{
		const FVector Right(Way.Y, -Way.X, 0);
		for (const double Side : { -1.0, 1.0 })
		{
			Bars.Add(FTransform(Facing(Way), CabUnits::ToUnreal(Middle + Right * Side * W), FVector(2 * L, Thick, Thick)));
			Bars.Add(FTransform(Facing(Way), CabUnits::ToUnreal(Middle + Way * Side * L), FVector(Thick, 2 * W, Thick)));
		}
	};
	for (const FCabFreightWay& Way : Ways)
	{
		for (const FCabLock& Lock : Way.Locks())
		{
			const FVector Foot(Lock.Place.X, Lock.Place.Y, 0);
			const double Low = FMath::Min(Lock.FromZ, Lock.ToZ), High = FMath::Max(Lock.FromZ, Lock.ToZ);
			for (const double Z : { Low, High }) { for (const double Up : { -DoorM, DoorM }) { Frame(Foot + FVector(0, 0, Z + Up), Lock.Way, 0.9); } }
			for (double Z = Low + FrameEveryM; Z < High - FrameEveryM / 2; Z += FrameEveryM) { Frame(Foot + FVector(0, 0, Z), Lock.Way, 0.35); }
		}
	}
	Arrows.Reset();
	const FShaftArrows Arrow;
	for (const double Up : { 1.0, -1.0 })
	{
		TArray<FTransform> Ones;
		for (const FCabFreightWay& Way : Ways)
		{
			for (const FCabLock& Lock : Way.Locks()) { if ((Lock.ToZ > Lock.FromZ) == (Up > 0)) { Arrow.Add(Ones, FVector(Lock.Place.X, Lock.Place.Y, Lock.FromZ), Up, FMath::Abs(Lock.ToZ - Lock.FromZ), Lock.Way, L, W); } }
		}
		if (Ones.IsEmpty()) { continue; }
		UInstancedStaticMeshComponent* Many = Lamps(Up > 0 ? TEXT("LockArrowsUp") : TEXT("LockArrowsDown"), FLinearColor(1.f, 0.45f, 0.05f));
		Many->AddInstances(Ones, false, true);
		Arrows.Add(Many);
	}
	Rings.SetNum(Ships.Num());
	if (Bars.IsEmpty()) { return; }
	LockLights = Lamps(TEXT("LockLights"), FLinearColor(1.f, 0.45f, 0.05f));
	LockLights->AddInstances(Bars, false, true);
	for (int32 i = 0; i < Ships.Num(); ++i)
	{
		if (Ways[Ships[i].Way].Locks().IsEmpty()) { continue; }
		Rings[i] = Lamps(*FString::Printf(TEXT("LockRing_%d"), i), FLinearColor(0.2f, 1.f, 0.5f));
		TArray<FTransform> Sides;
		for (const double Side : { -1.0, 1.0 })
		{
			Sides.Add(FTransform(FQuat::Identity, FVector(0, Side * (W - 1) * CabUnits::CmPerM, 0), FVector(2 * L - 2, 0.6, 0.6)));
			Sides.Add(FTransform(FQuat::Identity, FVector(Side * (L - 1) * CabUnits::CmPerM, 0, 0), FVector(0.6, 2 * W - 2, 0.6)));
		}
		Rings[i]->AddInstances(Sides, false, false);
	}
}

FVector ACabGiants::VelocityOf(const UPrimitiveComponent* Part) const
{
	const int32 Ship = Hulls.IndexOfByPredicate([Part](const TObjectPtr<UStaticMeshComponent>& One) { return One == Part; });
	return Ship != INDEX_NONE ? Ships[Ship].Velocity : FVector::ZeroVector;
}

// ---- Trains

ACabTrains::ACabTrains() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

int32 ACabTrains::Cars() const
{
	int32 All = 0;
	for (const FTrain& One : Trains) { All += One.Cars; }
	return All;
}

int32 ACabTrains::ModelFor(const FString& Id, const FVector& SizeM)
{
	const FString Name = TEXT("Train_") + Id;
	const int32 Found = Shown.IndexOfByPredicate([&](const TObjectPtr<UInstancedStaticMeshComponent>& One) { return One->GetName() == Name; });
	if (Found != INDEX_NONE) { return Found; }
	UStaticMesh* Mesh = ModelOf(Id);
	if (!Mesh) { UE_LOG(LogCabTraffic, Warning, TEXT("The model of the train car %s was not found, so it is a box"), *Id); }
	UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *Name);
	CabMoves(*Many);
	NoTouch(*Many);
	Many->SetStaticMesh(Mesh ? Mesh : Cube());
	Many->SetHasPerInstancePrevTransforms(true);
	Many->SetupAttachment(RootComponent);
	Many->RegisterComponent();
	Middles.Add(Mesh ? Mesh->GetBoundingBox().GetCenter() : FVector::ZeroVector);
	Sizes.Add(Mesh ? Mesh->GetBoundingBox().GetSize() / CabUnits::CmPerM : SizeM);
	return Shown.Add(Many);
}

bool ACabTrains::Start(FString& OutProblem)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	TArray<FString> Missing;
	auto G = [&](const FString& Name)
	{
		const TOptional<double> Found = Content->Tuning(TEXT("trains.") + Name);
		if (!Found || *Found <= 0) { Missing.Add(TEXT("trains.") + Name); }
		return Found.Get(0);
	};
	CarM = G(TEXT("car_m")), TracksM = G(TEXT("tracks_m")), HornS = G(TEXT("horn_s")), HornAgainS = G(TEXT("horn_again_s"));
	const int32 Solid = FMath::RoundToInt32(G(TEXT("solid")));
	for (const FCabItem* Item : Content->All(TEXT("map/train_ways/ways")))
	{
		FCabFreightWay Way;
		if (!FCabFreightWay::Read(*Content, *Item, Way, OutProblem)) { return false; }
		const TSharedPtr<FJsonObject>* Many = nullptr;
		double Count = 0;
		const FString Kind = TEXT("trains.kinds.") + Item->Text(TEXT("kind"));
		const TArray<double> Size = Content->TuningList(Kind + TEXT(".size_m"));
		const int32 Cars = FMath::RoundToInt32(Item->Number(TEXT("cars")).Get(0));
		if (Size.Num() != 3 || Cars < 2 || !Item->Fields->TryGetObjectField(TEXT("trains"), Many) || !(*Many)->TryGetNumberField(CabMachine::IsSteamDeck() ? TEXT("steam_deck") : TEXT("desktop"), Count)) { Missing.Add(Item->Id); continue; }
		int32 Models[3] = {};
		const TCHAR* Parts[] = { TEXT(".front"), TEXT(".middle"), TEXT(".back") };
		for (int32 i = 0; i < 3; ++i)
		{
			const TSharedPtr<FJsonValue> Id = Content->Value(TEXT("tuning"), Kind + Parts[i]);
			if (!Id) { Missing.Add(Kind + Parts[i]); continue; }
			Models[i] = ModelFor(Id->AsString(), FVector(Size[0], Size[1], Size[2]));
		}
		const int32 Index = Ways.Add(Way);
		for (const bool bBack : { false, true })
		{
			for (int32 i = 0; i < FMath::RoundToInt(Count); ++i)
			{
				FTrain One;
				One.Way = Index;
				One.Cars = Cars;
				One.bBack = bBack;
				One.StartS = Way.PeriodS() * (i + (bBack ? 0.5 : 0)) / Count;
				for (int32 k = 0; k < Cars; ++k) { One.Models.Add(Models[k == 0 ? 0 : k == Cars - 1 ? 2 : 1]); }
				Trains.Add(One);
			}
		}
	}
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		Trains.Reset();
		return false;
	}
	TArray<int32> Each;
	Each.SetNumZeroed(Shown.Num());
	for (const FTrain& One : Trains) { for (const int32 Model : One.Models) { ++Each[Model]; } }
	for (int32 i = 0; i < Shown.Num(); ++i)
	{
		TArray<FTransform> None;
		None.Init(FTransform::Identity, Each[i]);
		Shown[i]->AddInstances(None, false, true);
	}
	for (int32 i = 0; i < Solid; ++i)
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("Solid_%d"), i));
		Box->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->SetCanEverAffectNavigation(false);
		Box->SetGenerateOverlapEvents(false); // Nobody asks
		Box->SetupAttachment(RootComponent);
		Box->RegisterComponent();
		Boxes.Add(Box);
	}
	BoxVelocity.Init(FVector::ZeroVector, Boxes.Num());
	Fly(0);
	return true;
}

double ACabTrains::CarsOf(int32 Train, double ClockS, TArray<FCar>& Out) const
{
	Out.Reset();
	const FTrain& One = Trains[Train];
	const FCabFreightWay& Way = Ways[One.Way];
	const double On = One.bBack ? -1 : 1;
	auto At = [&](double AlongM)
	{
		FCar Car;
		Car.Place = Way.Where(AlongM, Car.Facing) + FVector(0, 0, Way.FloorZ());
		Car.Facing *= On;
		Car.Place += CabLane::Right(Car.Facing) * TracksM / 2; // Everybody keeps right
		return Car;
	};
	double Height, Fast, Rise;
	int32 Lock;
	// Its middle is what stops in the middle of a station. The way back is flown as if time ran the other way
	double Along = Way.AlongAt(On * (One.StartS + ClockS), Height, Fast, Rise, Lock) + On * (One.Cars - 1) * CarM / 2;
	Out.Add(At(Along));
	for (int32 k = 1; k < One.Cars; ++k)
	{
		// As far behind the one before it as the coupling is long, also in a bend, where the way is shorter on one side
		double Behind = CarM;
		FCar Car = At(Along - On * Behind);
		for (int32 i = 0; i < 3; ++i)
		{
			Behind += CarM - FVector::Dist(Car.Place, Out.Last().Place);
			Car = At(Along - On * Behind);
		}
		Along -= On * Behind;
		Out.Add(Car);
	}
	return Fast;
}

void ACabTrains::Fly(double ClockS)
{
	struct FNear { double Away; FVector Place, Facing; double Ms; int32 Model; int32 Train; };
	TArray<FNear> Close;
	TArray<FVector> Players;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Players.Add(CabUnits::FromUnreal(It->GetActorLocation())); }
	constexpr double SolidM = 250;
	TArray<TArray<FTransform>> Now;
	Now.SetNum(Shown.Num());
	const UStaticMesh* const Plain = Cube();
	TArray<FCar> Its;
	for (int32 t = 0; t < Trains.Num(); ++t)
	{
		FTrain& One = Trains[t];
		const double Ms = CarsOf(t, ClockS, Its);
		for (int32 k = 0; k < One.Cars; ++k)
		{
			const FVector To = Its[k].Facing, Place = Its[k].Place;
			const int32 Model = One.Models[k];
			const FQuat Turn = Facing(To);
			const bool bBox = Shown[Model]->GetStaticMesh() == Plain;
			Now[Model].Add(FTransform(Turn, CabUnits::ToUnreal(Place) - Turn.RotateVector(Middles[Model]), bBox ? Sizes[Model] : FVector::OneVector));
			for (const FVector& Player : Players)
			{
				const double Away = FVector::Dist(Player, Place);
				if (Away < SolidM) { Close.Add({ Away, Place, To, Ms, Model, t }); }
				// Whoever stands on the track hears it coming
				const FVector From = Player - Place;
				const double Ahead = FVector::DotProduct(From, To);
				if (k == 0 && Ahead > 0 && Ahead < Ms * HornS + Sizes[Model].X && (From - To * Ahead).Size() < Sizes[Model].Y && ClockS - One.HornAt > HornAgainS)
				{
					One.HornAt = ClockS;
					CabHorn::Blast(this, CabUnits::ToUnreal(Place), Sizes[Model].X * 2);
				}
			}
		}
	}
	for (int32 i = 0; i < Shown.Num(); ++i) { Shown[i]->BatchUpdateInstancesTransforms(0, Now[i], true, true, false); }
	Close.Sort([](const FNear& A, const FNear& B) { return A.Away < B.Away; });
	{
		// One sound for each train, at the car that is closest to somebody
		TArray<FCabPassers::FOne> Around;
		for (const FNear& One : Close)
		{
			if (Around.ContainsByPredicate([&](const FCabPassers::FOne& Its) { return Its.Id == One.Train + 1; })) { continue; }
			FCabPassAsk Ask{ 40, One.Ms };
			Ask.bRails = true;
			Around.Add({ One.Train + 1, One.Place, Ask, One.Away });
		}
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		Heard.Hear(RootComponent, TEXT("Heard"), Around, Content->Tuning(TEXT("sounds.loud.trains")).Get(0), Content->Tuning(TEXT("sounds.train_near_m")).Get(0), Content->Tuning(TEXT("sounds.train_far_m")).Get(0));
	}
	for (int32 i = 0; i < Boxes.Num(); ++i)
	{
		const bool bUsed = Close.IsValidIndex(i);
		if (bUsed)
		{
			const FNear& One = Close[i];
			Boxes[i]->SetBoxExtent(Sizes[One.Model] / 2 * CabUnits::CmPerM, false);
			Boxes[i]->SetWorldLocationAndRotation(CabUnits::ToUnreal(One.Place), Facing(One.Facing), false, nullptr, ETeleportType::TeleportPhysics);
			BoxVelocity[i] = One.Facing * One.Ms;
		}
		const ECollisionEnabled::Type Want = bUsed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
		if (Boxes[i]->GetCollisionEnabled() != Want) { Boxes[i]->SetCollisionEnabled(Want); }
	}
}

FVector ACabTrains::VelocityOf(const UPrimitiveComponent* Part) const
{
	const int32 Its = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& One) { return One == Part; });
	return Its != INDEX_NONE ? BoxVelocity[Its] : FVector::ZeroVector;
}

// ---- Lane markers

ACabLaneMarkers::ACabLaneMarkers()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PrimaryActorTick.bCanEverTick = true;
}

void ACabLaneMarkers::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FShaftArrows Arrow;
	const double Now = GetWorld()->GetTimeSeconds();
	if (ArrowsUp) { ArrowsUp->SetRelativeLocation(Arrow.Moved(Now, 1)); }
	if (ArrowsDown) { ArrowsDown->SetRelativeLocation(Arrow.Moved(Now, -1)); }
}

int32 ACabLaneMarkers::Count() const
{
	int32 All = 0;
	for (const TObjectPtr<UInstancedStaticMeshComponent>& One : Lights) { All += One->GetInstanceCount(); }
	return All;
}

int32 ACabLaneMarkers::InStreams() const { return Streams ? Streams->GetInstanceCount() : 0; }

void ACabLaneMarkers::BuildWays(TFunctionRef<void(const FString&, const TArray<FTransform>&, const FLinearColor&, float)> Make)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TArray<double> Bar = Content->TuningList(TEXT("trains.line_light_m")), Largest = Content->TuningList(TEXT("giants.largest_m"));
	const double EveryM = Content->Tuning(TEXT("trains.line_every_m")).Get(0), TracksM = Content->Tuning(TEXT("trains.tracks_m")).Get(0), ShipEveryM = Content->Tuning(TEXT("giants.line_every_m")).Get(0);
	if (Bar.Num() != 3 || Largest.Num() != 3 || EveryM <= 0 || ShipEveryM <= 0) { UE_LOG(LogCabTraffic, Error, TEXT("Freight ways and train lines have no lights: a number is missing")); return; }
	const FVector Size(Bar[0], Bar[1], Bar[2]);
	for (const TCHAR* Kind : { TEXT("map/freight_ways/ways"), TEXT("map/train_ways/ways") })
	{
		const bool bTrains = FCString::Strstr(Kind, TEXT("train")) != nullptr;
		TArray<FTransform> Bars;
		for (const FCabItem* Item : Content->All(Kind))
		{
			FCabFreightWay Way;
			FString Problem;
			if (!FCabFreightWay::Read(*Content, *Item, Way, Problem) || !Way.Locks().IsEmpty()) { continue; }
			const double Under = (bTrains ? 5 : Largest[1]) / 2 + 1, Aside = bTrains ? TracksM / 2 : Largest[0] / 2 + 1;
			const int32 Many = FMath::FloorToInt32(Way.LengthM() / (bTrains ? EveryM : ShipEveryM));
			for (int32 i = 0; i < Many; ++i)
			{
				FVector To, Velocity;
				int32 Lock;
				const FVector Middle = Way.At(Way.PeriodS() * i / Many, To, Velocity, Lock) - FVector(0, 0, Under);
				// Under the middle of each track, or along both edges of a freight way
				for (const double Side : { -1.0, 1.0 }) { Bars.Add(FTransform(Facing(To), CabUnits::ToUnreal(Middle + CabLane::Right(To) * Side * Aside), Size)); }
			}
		}
		Make(bTrains ? TEXT("TrainLines") : TEXT("FreightLines"), Bars, bTrains ? FLinearColor(0.2f, 0.75f, 1.f) : FLinearColor(1.f, 0.32f, 0.02f), 6.f);
	}
}

void ACabLaneMarkers::BuildMouths(const FCabRouteNetwork& Network)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TArray<double> Size = Content->TuningList(TEXT("traffic.garages.mouth_m"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	const TArray<double> Room = Content->TuningList(TEXT("traffic.garages.room_m"));
	if (Size.Num() != 3 || Room.Num() != 3 || !Paint) { UE_LOG(LogCabTraffic, Error, TEXT("Parking garages have no mouths: a number or the material M_Vehicle is missing")); return; }
	const double Wide = Size[0], High = Size[1], Deep = Size[2];
	constexpr double Thick = 0.8, Lamp = 0.18, FarM = 1200;
	enum { Frame, Dark, Wall, White, Way, Sign, Open, Kinds };
	TArray<FTransform> Parts[Kinds];
	FRandomStream Random(77);
	// What stands in the open ones: small cars of that layer
	TMap<int32, TArray<FTransform>> Parked;
	FCabTrafficNumbers Traffic;
	FString Problem;
	if (!FCabTrafficNumbers::Read(*Content, CabMachine::IsSteamDeck(), Traffic, Problem)) { UE_LOG(LogCabTraffic, Error, TEXT("No cars are parked in the garages: %s"), *Problem); }
	int32 Opened = 0;
	for (const FCabMouth& One : CabMouths::All())
	{
		const FVector Side = CabLane::Right(One.Out);
		// Metres out of the wall, to the right as it looks out, and up
		auto Box = [&](int32 Kind, double Out, double Right, double Up, const FVector& Its) { Parts[Kind].Add(FTransform(Facing(One.Out), CabUnits::ToUnreal(One.Place + One.Out * Out + Side * Right + FVector(0, 0, Up)), Its)); };
		if (!One.bOpen) { Box(Dark, 0.12, 0, 0, FVector(0.2, Wide, High)); }
		for (const double To : { -1.0, 1.0 })
		{
			Box(Frame, Deep / 2, To * (Wide + Thick) / 2, 0, FVector(Deep, Thick, High + Thick * 2));
			Box(Frame, Deep / 2, 0, To * (High + Thick) / 2, FVector(Deep, Wide, Thick));
		}
		if (!One.bOpen) { Box(Frame, Deep * 0.4, 0, 0, FVector(Deep * 0.8, 0.5, High)); } // Between in and out
		const double Working = Content->Tuning(TEXT("lane_markers.working_share.") + Network.LayerAt(One.Place.Z)).Get(1);
		auto Works = [&] { return Random.FRand() < Working; };
		if (One.bOpen)
		{
			++Opened;
			const double RoomW = Room[0], RoomH = Room[1], In = Room[2];
			// Plain walls over those of the building, whose windows would show
			for (const double To : { -1.0, 1.0 })
			{
				Box(Wall, -In / 2, To * (RoomW / 2 - 0.06), 0, FVector(In, 0.1, RoomH));
				Box(Wall, -In / 2, 0, To * (RoomH / 2 - 0.06), FVector(In, RoomW, 0.1));
				for (const double At : { 0.2, 0.5, 0.8 }) { if (Works()) { Box(White, -In * At, To * RoomW / 4, RoomH / 2 - 0.2, FVector(3, 0.25, 0.12)); } }
			}
			Box(Wall, -In + 0.06, 0, 0, FVector(0.1, RoomW, RoomH));
			// This one always works, or nobody would find the garage
			Box(Open, Deep + 0.05, 0, High / 2 + Thick / 2, FVector(0.2, Wide, 0.5));
			// Bays along the back wall. The middle stays free to turn round
			for (int32 Bay = -2; Bay <= 1; ++Bay) { Box(White, -In + 3, Bay * 3.6 + 3.6, -RoomH / 2 + 0.03, FVector(5.5, 0.08, 0.04)); }
			const TArray<FCabTrafficKind>& Cars = Traffic.Kinds;
			TArray<int32> Small;
			const FString Layer = Network.LayerAt(One.Place.Z);
			if (const TArray<TPair<int32, double>>* Mix = Traffic.Mix.Find(Layer)) { for (const TPair<int32, double>& Some : *Mix) { if (Cars[Some.Key].SizeM.X < 6 && Cars[Some.Key].SizeM.Y < 3.2 && ModelOf(Cars[Some.Key].Id)) { Small.Add(Some.Key); } } }
			for (const double Bay : { -5.4, 5.4 })
			{
				if (Small.IsEmpty() || Random.FRand() > 0.7) { continue; }
				const int32 Which = Small[Random.RandRange(0, Small.Num() - 1)];
				const FBox Around = ModelOf(Cars[Which].Id)->GetBoundingBox();
				const FQuat Turned = Facing(One.Out);
				const FVector Stands = CabUnits::ToUnreal(One.Place + One.Out * (-In + 0.6 + Cars[Which].SizeM.X / 2) + Side * Bay + FVector(0, 0, -RoomH / 2 + 0.15 + Cars[Which].SizeM.Z / 2));
				Parked.FindOrAdd(Which).Add(FTransform(Turned, Stands - Turned.RotateVector(Around.GetCenter())));
			}
		}
		// Lamps under its roof, a line along the floor of each side: green where they go in, red where they come out
		for (const double To : { -1.0, 1.0 })
		{
			for (const double Out : { 0.5, 2.6 }) { if (Works()) { Box(White, Out, To * Wide / 4, High / 2 - Lamp, FVector(0.3, Wide / 2 - 1.6, Lamp)); } }
		}
		if (Works()) { Box(Way, Deep + 0.05, -Wide / 4, -High / 2 - Thick / 2, FVector(0.2, Wide / 2 - 1, 0.3)); }
		if (Works()) { Box(Sign, Deep + 0.05, Wide / 4, -High / 2 - Thick / 2, FVector(0.2, Wide / 2 - 1, 0.3)); }
		// A letter P above it, read from outside
		if (Works())
		{
			const double Foot = High / 2 + Thick + 0.4, Bar = 0.35, Out = Deep - 0.3;
			Box(White, Out, 0.75, Foot + 1.5, FVector(0.2, Bar, 3));
			Box(White, Out, 0, Foot + 3 - Bar / 2, FVector(0.2, 1.5, Bar));
			Box(White, Out, 0, Foot + 1.4, FVector(0.2, 1.5, Bar));
			Box(White, Out, -0.75, Foot + 2.2, FVector(0.2, Bar, 1.6));
		}
	}
	const FLinearColor Colours[Kinds] = { FLinearColor(0.035f, 0.03f, 0.028f), FLinearColor(0.004f, 0.004f, 0.005f), FLinearColor(0.12f, 0.115f, 0.1f), FLinearColor(1.f, 0.8f, 0.5f), FLinearColor(0.1f, 1.f, 0.3f), FLinearColor(1.f, 0.12f, 0.06f), FLinearColor(0.08f, 0.35f, 1.f) };
	for (int32 i = 0; i < Kinds; ++i)
	{
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Mouths_%d"), i));
		if (i == Frame)
		{
			Many->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Many->SetCanEverAffectNavigation(false);
		}
		else { NoTouch(*Many); }
		Many->SetStaticMesh(Cube());
		Many->SetCastShadow(false);
		Many->SetCullDistances(FarM * 0.8 * CabUnits::CmPerM, FarM * CabUnits::CmPerM);
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Paint, this);
		const bool bGlows = i >= White;
		Look->SetVectorParameterValue(TEXT("Colour"), bGlows ? FLinearColor::Black : Colours[i]);
		Look->SetVectorParameterValue(TEXT("Glow"), bGlows ? Colours[i] : FLinearColor::Black);
		Look->SetScalarParameterValue(TEXT("GlowPower"), bGlows ? 5 : 0);
		Many->SetMaterial(0, Look);
		Many->SetupAttachment(RootComponent);
		Many->RegisterComponent();
		Many->AddInstances(Parts[i], false, true);
	}
	for (const TPair<int32, TArray<FTransform>>& Some : Parked)
	{
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Parked_%s"), *Traffic.Kinds[Some.Key].Id));
		Many->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Many->SetCanEverAffectNavigation(false);
		Many->SetStaticMesh(ModelOf(Traffic.Kinds[Some.Key].Id));
		Many->SetCullDistances(200 * CabUnits::CmPerM, 250 * CabUnits::CmPerM);
		Many->SetupAttachment(RootComponent);
		Many->RegisterComponent();
		Many->AddInstances(Some.Value, false, true);
	}
	UE_LOG(LogCabTraffic, Display, TEXT("%d parking garages have a mouth, and %d are open"), CabMouths::All().Num(), Opened);
}

void ACabLaneMarkers::BuildStreams(const FCabRouteNetwork& Network)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TArray<double> Size = Content->TuningList(TEXT("traffic.streams.light_m"));
	const double NearM = Content->Tuning(TEXT("traffic.simple_m")).Get(0), Glow = Content->Tuning(TEXT("traffic.streams.glow")).Get(0);
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Stream.M_Stream"));
	if (Size.Num() != 3 || NearM <= 0 || !Paint)
	{
		UE_LOG(LogCabTraffic, Error, TEXT("There are no streams of lights far away: a number of traffic.streams or the material M_Stream is missing"));
		return;
	}
	TArray<FTransform> Bars;
	TArray<float> Each; // Where it begins, how fast it goes and how long its piece of the lane is
	FRandomStream Random(1899);
	for (const FCabRouteLine& Line : Network.Lines())
	{
		const double EveryM = Content->Tuning(FString(TEXT("traffic.streams.every_m.")) + Line.Layer).Get(0);
		if (!Line.IsRoad() || EveryM <= 0) { continue; }
		const double Length = Line.Path.LengthM();
		for (int32 Back = 0; Back < (Line.bOneWay ? 1 : 2); ++Back)
		{
			for (int32 i = 1; i < Line.Path.Along.Num(); ++i)
			{
				double From = Line.Path.Along[i - 1], To = Line.Path.Along[i];
				if (Back) { From = Length - Line.Path.Along[i]; To = Length - Line.Path.Along[i - 1]; }
				FVector Way;
				const FVector A = CabLane::Spot(Line, Back == 0, From, &Way), B = CabLane::Spot(Line, Back == 0, To, &Way);
				const double Long = FVector::Dist(A, B);
				// In a lane straight up or down they would stand on end
				if (Long < 1 || FMath::Abs((B - A).Z) > Long * 0.5) { continue; }
				const int32 Many = FMath::RoundToInt(Long / EveryM);
				for (int32 k = 0; k < Many; ++k)
				{
					// The bar is as long as its piece of the lane, so that it is drawn whenever any of that can be seen. The material makes a light of it
					Bars.Add(FTransform(Facing((B - A) / Long), CabUnits::ToUnreal((A + B) / 2 + CabLane::Right(B - A) * Line.RowAside(k % 2)), FVector(Long, Size[1], Size[2])));
					Each.Append({ float((k + Random.FRandRange(0.1f, 0.9f)) / Many), float(Line.LimitMs((From + To) / 2)), float(Long) });
				}
			}
		}
	}
	Streams = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Streams"));
	CabMoves(*Streams);
	NoTouch(*Streams);
	Streams->SetStaticMesh(Cube());
	Streams->SetCastShadow(false);
	Streams->SetAffectDynamicIndirectLighting(false);
	UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
	Lamp->SetScalarParameterValue(TEXT("NearM"), NearM);
	Lamp->SetScalarParameterValue(TEXT("LightM"), Size[0]);
	Lamp->SetScalarParameterValue(TEXT("GlowPower"), Glow);
	Streams->SetMaterial(0, Lamp);
	Streams->SetupAttachment(RootComponent);
	Streams->SetNumCustomDataFloats(3);
	Streams->RegisterComponent();
	Streams->AddInstances(Bars, false, true);
	for (int32 i = 0; i < Bars.Num(); ++i) { Streams->SetCustomData(i, MakeArrayView(&Each[i * 3], 3), i + 1 == Bars.Num()); }
}

void ACabLaneMarkers::Build(const FCabRouteNetwork& Network)
{
	BuildStreams(Network);
	BuildMouths(Network);
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double EdgeM = Content->Tuning(TEXT("lane_markers.edge_every_m")).Get(0), ArrowM = Content->Tuning(TEXT("lane_markers.arrow_every_m")).Get(0);
	constexpr double RampM = 8; // Between the lights of a ramp
	constexpr double ColumnM = 40; // and the rings of a column
	constexpr double FrameM = 12.45; // So far from its middle
	const double FadeM = Content->Tuning(TEXT("lane_markers.fade_in_m")).Get(0);
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	const TArray<double> EdgeBar = Content->TuningList(TEXT("lane_markers.edge_light_m")), ArrowBar = Content->TuningList(TEXT("lane_markers.arrow_light_m"));
	if (EdgeM <= 0 || ArrowM <= 0 || FadeM <= 0 || EdgeBar.Num() != 3 || ArrowBar.Num() != 3 || !Paint)
	{
		UE_LOG(LogCabTraffic, Error, TEXT("There are no lane markers: a number of lane_markers or the material M_Vehicle is missing"));
		return;
	}
	const FVector EdgeSize(EdgeBar[0], EdgeBar[1], EdgeBar[2]), ArrowSize(ArrowBar[0], ArrowBar[1], ArrowBar[2]);
	auto Working = [&](const TCHAR* Layer) { return Content->Tuning(FString(TEXT("lane_markers.working_share.")) + Layer).Get(1); };
	// What the lights of each layer are like. Many of the Shade's are dead, and most of those on the old road in the Sump
	struct FLook { const TCHAR* Layer; FLinearColor Colour; float Power; double Working; };
	const FLook Looks[] = {
		{ TEXT("halo"), FLinearColor(1.f, 0.93f, 0.75f), 4.f, Working(TEXT("halo")) },
		{ TEXT("glassline"), FLinearColor(0.25f, 0.85f, 1.f), 6.f, Working(TEXT("glassline")) },
		{ TEXT("middles"), FLinearColor(1.f, 0.55f, 0.1f), 7.f, Working(TEXT("middles")) },
		{ TEXT("shade"), FLinearColor(0.3f, 1.f, 0.45f), 5.f, Working(TEXT("shade")) },
		{ TEXT("sump"), FLinearColor(1.f, 0.42f, 0.12f), 2.5f, Working(TEXT("sump")) },
		// The ways between two levels look the same everywhere, and all their lights work
		{ TEXT("climb"), FLinearColor(0.75f, 0.35f, 1.f), 3.f, 1 },
		{ TEXT("sink"), FLinearColor(1.f, 0.3f, 0.45f), 3.f, 1 } };
	auto LookOf = [&](const FCabRouteLine& Line) { return Line.IsColumn() ? FString(Line.Path.Places.Last().Z > Line.Path.Places[0].Z ? TEXT("climb") : TEXT("sink")) : Line.Layer; };
	auto Make = [&](const FString& Name, const TArray<FTransform>& Bars, const FLinearColor& Colour, float Power) -> UInstancedStaticMeshComponent*
	{
		if (Bars.IsEmpty()) { return nullptr; }
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		CabMoves(*Many);
		NoTouch(*Many);
		Many->SetStaticMesh(Cube());
		Many->SetCastShadow(false);
		Many->SetCullDistances(FadeM * 0.8 * CabUnits::CmPerM, FadeM * CabUnits::CmPerM);
		UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
		Lamp->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Lamp->SetVectorParameterValue(TEXT("Glow"), Colour);
		Lamp->SetScalarParameterValue(TEXT("GlowPower"), Power);
		Many->SetMaterial(0, Lamp);
		Many->SetupAttachment(RootComponent);
		Many->RegisterComponent();
		Many->AddInstances(Bars, false, true);
		Lights.Add(Many);
		return Many;
	};
	BuildWays([&](const FString& Name, const TArray<FTransform>& Bars, const FLinearColor& Colour, float Power) { Make(Name, Bars, Colour, Power); });
	FRandomStream Random(2165);
	const FShaftArrows Arrow;
	TArray<FTransform> Rising, Sinking;
	for (const FLook& Look : Looks)
	{
		TArray<FTransform> Bars;
		auto Bar = [&](const FVector& Middle, const FVector& Way, const FVector& SizeM) { Bars.Add(FTransform(Facing(Way), CabUnits::ToUnreal(Middle), SizeM)); };
		for (int32 i = 0; i < Network.Lines().Num(); ++i)
		{
			const FCabRouteLine& Line = Network.Lines()[i];
			if (!Line.IsRoad() || LookOf(Line) != Look.Layer) { continue; }
			const double Length = Line.Path.LengthM();
			if (Line.IsColumn())
			{
				// Level rings of light, with arrows between them that show which way it goes. Upright bars looked like a fault in the picture
				FVector Out;
				Line.Path.At(0, &Out);
				const FVector Beside = CabLane::Right(Out), Up(0, 0, Line.Path.Places.Last().Z > Line.Path.Places[0].Z ? 1 : -1);
				const double Half = Line.WidthM / 2;
				for (double Along = Line.ColumnFromM; Along <= Line.ColumnToM; Along += ColumnM)
				{
					const FVector Middle = Line.Path.At(Along);
					// On the beams of its frame, tools/grey_district/shafts.py
					for (const double Side : { -FrameM, FrameM })
					{
						Bar(Middle + Beside * Side, Out, FVector(FrameM * 2 - 1, 0.3, 0.35));
						Bar(Middle + Out * Side, Beside, FVector(FrameM * 2 - 1, 0.3, 0.35));
					}
				}
				// What it is, over the way in
				const FVector Foot = Line.Path.At((Line.ColumnFromM + Line.ColumnToM) / 2), In = Out.GetSafeNormal2D();
				UTextRenderComponent* Says = NewObject<UTextRenderComponent>(this);
				if (UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"))) { Says->SetTextMaterial(Letters); }
				Says->SetText(FText::FromString(Content->Fill(Content->Text(Up.Z > 0 ? TEXT("shaft.up") : TEXT("shaft.down")).Get(FString()), { { TEXT("floor"), FString::FromInt(FMath::RoundToInt32(Line.Path.Places.Last().Z / CabUnits::FloorM)) } }).ToUpper()));
				Says->SetWorldSize(200);
				Says->SetHorizontalAlignment(EHTA_Center);
				Says->SetVerticalAlignment(EVRTA_TextCenter);
				Says->SetTextRenderColor((Up.Z > 0 ? FLinearColor(0.75f, 0.45f, 1.f) : FLinearColor(1.f, 0.35f, 0.4f)).ToFColor(true));
				Says->SetWorldLocationAndRotation(CabUnits::ToUnreal(FVector(Foot.X, Foot.Y, Line.Path.Places[0].Z + 13.2) - In * 13.4), Facing(-In));
				Says->SetupAttachment(RootComponent);
				Says->SetCullDistance(FadeM * CabUnits::CmPerM);
				Says->RegisterComponent();
				Arrow.Add(Up.Z > 0 ? Rising : Sinking, Line.Path.At(Line.ColumnFromM), Up.Z, Line.ColumnToM - Line.ColumnFromM, Out, Half, Half);
			}
			for (double Along = EdgeM; Along < Length - EdgeM / 2; Along += EdgeM)
			{
				if (Line.IsColumn() && Along > Line.ColumnFromM && Along < Line.ColumnToM) { continue; }
				// Each way has its own outer edge. What keeps them apart is drawn for each once their heights differ
				double Other = UE_DOUBLE_BIG_NUMBER;
				for (int32 Back = 0; Back < (Line.bOneWay ? 1 : 2); ++Back)
				{
					FVector Way;
					const FVector Middle = CabLane::Spot(Line, Back == 0, Back ? Length - Along : Along, &Way) - FVector(0, 0, Line.HeightM / 2), Right = CabLane::Right(Way);
					const double Half = Line.bOneWay ? Line.WidthM / 2 : Line.WidthM / 4;
					// The outer edge, and between two lanes a shorter light
					if (Random.FRand() < Look.Working) { Bar(Middle + Right * (Half + Line.RowAside(1)), Way, EdgeSize); }
					if (Line.Rows > 1 && Random.FRand() < Look.Working) { Bar(Middle + Right * (Half + Line.RowM / 2 - Half / 2 + 0.4), Way, FVector(EdgeSize.X * 0.4, EdgeSize.Y * 0.7, EdgeSize.Z)); }
					if (Line.bOneWay && Random.FRand() < Look.Working) { Bar(Middle - Right * Half, Way, EdgeSize); }
					if (!Line.bOneWay && FMath::Abs(Middle.Z - Other) > 0.5 && Random.FRand() < Look.Working) { Bar(Middle - Right * Half, Way, EdgeSize * 0.5); }
					Other = Middle.Z;
				}
			}
			for (double Along = ArrowM; Along < Length - ArrowM / 2; Along += ArrowM)
			{
				if (Line.IsColumn() && Along > Line.ColumnFromM && Along < Line.ColumnToM) { continue; }
				for (int32 Back = 0; Back < (Line.bOneWay ? 1 : 2); ++Back)
				{
					FVector Way;
					const FVector Middle = CabLane::Spot(Line, Back == 0, Back ? Length - Along : Along, &Way) - FVector(0, 0, Line.HeightM / 2), Right = CabLane::Right(Way);
					if (Random.FRand() >= Look.Working) { continue; }
					// A chevron lying flat below the lane, its tip where the traffic goes
					for (int32 Row = 0; Row < Line.Rows; ++Row) { for (const double Side : { -1.0, 1.0 }) { Bar(Middle + Right * (Line.RowAside(Row) + Side * ArrowSize.X * 0.32), (Way - Right * Side).GetSafeNormal(), ArrowSize); } }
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
					if (a == b || !A.IsRoad() || !B.IsRoad() || LookOf(B.IsColumn() ? B : A) != Look.Layer || (A.bOneWay && A.To != p) || (B.bOneWay && B.From != p)) { continue; }
					const FCabRamp& Ramp = Network.Ramp({ a, A.To == p }, { b, B.From == p });
					// A turn that is closed to traffic has no lights
					if (!Ramp.IsSet() || Ramp.LengthM() < RampM * 2 || Network.IsHard({ a, A.To == p }, { b, B.From == p })) { continue; }
					const int32 Pieces = FMath::RoundToInt(Ramp.LengthM() / RampM);
					for (int32 i = 0; i <= Pieces; ++i)
					{
						FVector Way;
						const FVector Middle = Ramp.At(double(i) / Pieces, &Way);
						for (const double Side : { -0.5, 0.5 })
						{
							// Along the side of the road that this turn is for
							if (Random.FRand() < Look.Working) { Bar(Middle + CabLane::Right(Way) * (CabLane::AsideM(A) + A.WidthM / 2 * Side + (Side > 0 && B.Rows > 1 ? A.RowAside(1) : 0)) - FVector(0, 0, A.HeightM / 2), Way, FVector(4, 0.3, 0.2)); }
						}
					}
				}
			}
		}
		Make(FString(TEXT("Lane_")) + Look.Layer, Bars, Look.Colour, Look.Power);
	}
	ArrowsUp = Make(TEXT("ColumnArrowsUp"), Rising, FLinearColor(0.3f, 0.03f, 1.f), 4);
	ArrowsDown = Make(TEXT("ColumnArrowsDown"), Sinking, FLinearColor(1.f, 0.02f, 0.05f), 3);
}
