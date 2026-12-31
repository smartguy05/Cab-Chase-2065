#include "CabDrones.h"

#include "CabContent.h"
#include "CabDamageModel.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabDrones, Log, All);

namespace { const TCHAR* const DepotName = TEXT("apiary"); }

bool FCabDroneNumbers::Read(const FCabContent& Content, FCabDroneNumbers& Out, FString& OutProblem)
{
	TArray<FString> Missing;
	auto N = [&](const TCHAR* Path)
	{
		const TOptional<double> Found = Content.Tuning(FString(TEXT("giants.")) + Path);
		if (!Found || *Found < 0) { Missing.Add(Path); }
		return Found.Get(0);
	};
	FCabDroneNumbers T;
	T.Each = FMath::RoundToInt32(N(TEXT("drones_each")));
	T.Ms = N(TEXT("drones.kmh")) / 3.6;
	T.PushMs2 = N(TEXT("drones.push_ms2"));
	T.ReachM = N(TEXT("drones.reach_m"));
	T.LeastM = N(TEXT("drones.least_m"));
	T.WaitFromS = N(TEXT("drones.wait_from_s"));
	T.WaitToS = N(TEXT("drones.wait_to_s"));
	T.WindowS = N(TEXT("drones.window_s"));
	T.OffWallM = N(TEXT("drones.off_wall_m"));
	T.DodgeM = N(TEXT("drones.dodge_m"));
	T.DodgeMs = N(TEXT("drones.dodge_ms"));
	T.HitM = N(TEXT("drones.hit_m"));
	T.Scratch = N(TEXT("drones.scratch"));
	T.NearM = N(TEXT("drones.near_m"));
	T.DownS = N(TEXT("drones.down_s"));
	if (!Missing.IsEmpty()) { OutProblem = TEXT("tuning.json, giants, is missing: ") + FString::Join(Missing, TEXT(", ")); return false; }
	Out = T;
	return true;
}

FCabDroneSwarm::FCabDroneSwarm(const FCabDroneNumbers& InNumbers, int32 Seed) : Numbers(InNumbers), Dice(Seed)
{
	for (int32 i = 0; i < Numbers.Each; ++i)
	{
		FDrone One;
		One.Side = i % 2 ? 1 : -1;
		One.Along = Numbers.Each > 1 ? (i / 2) / FMath::Max(1.0, (Numbers.Each - 1) / 2) * 0.6 - 0.3 : 0;
		One.LeftS = Dice.FRandRange(0.f, Numbers.WaitToS); // Not all at once
		All.Add(One);
	}
}

FVector FCabDroneSwarm::Bay(const FShip& Ship, const FDrone& One)
{
	const FVector Left(-Ship.Way.Y, Ship.Way.X, 0);
	return Ship.Place + Ship.Way * One.Along * Ship.SizeM.X + Left * One.Side * (Ship.SizeM.Y / 2 + 1);
}

void FCabDroneSwarm::Fly(const FShip& Ship, const TArray<FVector>& Cabs, double Seconds, TFunctionRef<bool(const FVector&, const FVector&, FVector&)> Look)
{
	bool bLooked = false; // One look in each frame is enough
	for (FDrone& One : All)
	{
		One.LeftS -= Seconds;
		if (One.Does == EDoes::Down)
		{
			One.Velocity.Z -= 10 * Seconds;
			One.Place += One.Velocity * Seconds;
			if (One.LeftS <= 0) { One.Does = EDoes::Aboard; One.LeftS = Dice.FRandRange(Numbers.WaitFromS, Numbers.WaitToS); }
			continue;
		}
		if (One.Does == EDoes::Aboard)
		{
			One.Place = Bay(Ship, One);
			One.Velocity = Ship.Velocity;
			if (One.LeftS > 0 || bLooked) { continue; }
			bLooked = true;
			// Out to its own side, a little ahead, because the ship goes on
			const FVector Left(-Ship.Way.Y, Ship.Way.X, 0);
			const FVector Out = (Left * One.Side + Ship.Way * Dice.FRandRange(-0.2f, 1.f) + FVector(0, 0, Dice.FRandRange(-0.6f, 0.4f))).GetSafeNormal();
			FVector Wall;
			if (!Look(One.Place, One.Place + Out * Numbers.ReachM, Wall) || FVector::Dist(Wall, One.Place) < Numbers.LeastM) { One.LeftS = 0.5; continue; }
			One.Wall = Wall;
			One.To = Wall - Out * Numbers.OffWallM;
			One.Does = EDoes::Out;
		}
		else if (One.Does == EDoes::AtWindow && One.LeftS <= 0) { One.Does = EDoes::Back; }
		if (One.Does == EDoes::Back) { One.To = Bay(Ship, One); }

		const FVector Off = One.To - One.Place;
		const double Far = Off.Size();
		const FVector Carried = One.Does == EDoes::Back ? Ship.Velocity : FVector::ZeroVector;
		// As fast as lets it stop there
		FVector Want = Carried + Off.GetSafeNormal() * FMath::Min(Numbers.Ms, FMath::Sqrt(Numbers.PushMs2 * Far));
		for (const FVector& Cab : Cabs)
		{
			const FVector Away = One.Place - Cab;
			const double Gap = Away.Size();
			if (Gap < Numbers.DodgeM) { Want += Away.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector) * Numbers.DodgeMs * (1 - Gap / Numbers.DodgeM); }
		}
		One.Velocity += (Want - One.Velocity).GetClampedToMaxSize(Numbers.PushMs2 * 1.5 * Seconds);
		One.Place += One.Velocity * Seconds;
		if (One.Does == EDoes::Out && Far < 0.7) { One.Does = EDoes::AtWindow; One.LeftS = Numbers.WindowS; }
		else if (One.Does == EDoes::Back && Far < 1.5) { One.Does = EDoes::Aboard; One.LeftS = Dice.FRandRange(Numbers.WaitFromS, Numbers.WaitToS); }
	}
}

int32 FCabDroneSwarm::Hit(const FVector& Cab, const FVector& Velocity, double RadiusM)
{
	int32 Many = 0;
	for (FDrone& One : All)
	{
		if (One.Does == EDoes::Down || One.Does == EDoes::Aboard || FVector::DistSquared(One.Place, Cab) > RadiusM * RadiusM) { continue; }
		One.Does = EDoes::Down;
		One.LeftS = Numbers.DownS;
		One.Velocity = Velocity * 0.7 + (One.Place - Cab).GetSafeNormal() * 5;
		++Many;
	}
	return Many;
}

ACabDrones::ACabDrones() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool ACabDrones::Start(const ACabGiants& Ships, FString& OutProblem)
{
	if (!FCabDroneNumbers::Read(*FCabContent::Current(), Numbers, OutProblem)) { return false; }
	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/Traffic/skiff/SM_skiff.SM_skiff"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Mesh) { OutProblem = TEXT("the model skiff was not found"); return false; }
	Middle = Mesh->GetBoundingBox().GetCenter();
	Shown = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Drones"));
	CabMoves(*Shown);
	Shown->SetStaticMesh(Mesh);
	Shown->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shown->SetCanEverAffectNavigation(false);
	Shown->SetCastShadow(false);
	Shown->SetupAttachment(RootComponent);
	Shown->RegisterComponent();
	TArray<FTransform> Places;
	for (int32 i = 0; i < Ships.Count(); ++i)
	{
		if (!Ships.IdOf(i).Equals(DepotName)) { continue; }
		Depots.Add(i);
		Swarms.Emplace(Numbers, 100 + i);
		bShown.Add(true);
		for (int32 k = 0; k < Numbers.Each; ++k) { Places.Add(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector)); }
	}
	Shown->AddInstances(Places, false, true);
	UE_LOG(LogCabDrones, Display, TEXT("%d depots with %d drones each"), Depots.Num(), Numbers.Each);
	return true;
}

int32 ACabDrones::Count() const
{
	int32 Many = 0;
	for (int32 i = 0; i < Swarms.Num(); ++i)
	{
		if (!bShown[i]) { continue; }
		for (const FCabDroneSwarm::FDrone& One : Swarms[i].Drones()) { Many += One.Does != FCabDroneSwarm::EDoes::Aboard; }
	}
	return Many;
}

void ACabDrones::Fly(const ACabGiants& Ships, double Seconds)
{
	if (!Shown || Seconds <= 0) { return; }
	TArray<ACabPawn*> Cabs;
	TArray<FVector> Places;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It)
	{
		if (!It->Flight()) { continue; }
		Cabs.Add(*It);
		Places.Add(It->Flight()->State.Place);
	}
	auto Look = [this](const FVector& From, const FVector& To, FVector& OutWall)
	{
		FHitResult Wall;
		if (!GetWorld()->LineTraceSingleByObjectType(Wall, CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FCollisionObjectQueryParams(ECC_WorldStatic)) || FMath::Abs(Wall.Normal.Z) > 0.3) { return false; }
		OutWall = CabUnits::FromUnreal(Wall.Location);
		return true;
	};
	for (int32 i = 0; i < Swarms.Num(); ++i)
	{
		FCabDroneSwarm::FShip Ship;
		Ship.Place = Ships.PlaceOf(Depots[i]);
		const bool bNear = Places.ContainsByPredicate([&](const FVector& One) { return FVector::DistSquared(One, Ship.Place) < Numbers.NearM * Numbers.NearM; });
		if (!bNear && !bShown[i]) { continue; }
		TArray<FTransform> Now;
		if (bNear)
		{
			Ship.Velocity = Ships.SpeedOf(Depots[i]);
			Ship.Way = Ships.WayOf(Depots[i]);
			Ship.SizeM = Ships.SizeOf(Depots[i]);
			Swarms[i].Fly(Ship, Places, Seconds, Look);
			for (int32 k = 0; k < Cabs.Num(); ++k)
			{
				if (!Cabs[k]->Damage() || Cabs[k]->Damage()->IsWrecked()) { continue; }
				const FCabFlightState& State = Cabs[k]->Flight()->State;
				if (const int32 Many = Swarms[i].Hit(State.Place, State.Velocity(), Numbers.HitM))
				{
					// Never the end of a cab
					Cabs[k]->Damage()->Take(FMath::Min(Numbers.Scratch * Many, FMath::Max(0.0, Cabs[k]->Damage()->Health() - 1)), ECabArea::Front);
					CabHorn::Thud(this, Cabs[k]->GetActorLocation(), 0.15);
					Cabs[k]->Rumble().Tap("scrape");
				}
			}
		}
		bShown[i] = bNear;
		for (const FCabDroneSwarm::FDrone& One : Swarms[i].Drones())
		{
			if (!bNear || One.Does == FCabDroneSwarm::EDoes::Aboard) { Now.Add(FTransform(FQuat::Identity, CabUnits::ToUnreal(Ship.Place), FVector::ZeroVector)); continue; }
			// It faces the window while it is there, and leans the way it goes
			FVector Way = One.Does == FCabDroneSwarm::EDoes::AtWindow ? One.Wall - One.Place : One.Velocity;
			const double Lean = FMath::Min(20.0, One.Velocity.Size2D());
			Way.Z = 0;
			FQuat Turn = FRotationMatrix::MakeFromXZ(FVector(Way.X, -Way.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector), FVector::UpVector).ToQuat();
			Turn *= FRotator(One.Does == FCabDroneSwarm::EDoes::Down ? One.LeftS * 500 : -Lean, 0, 0).Quaternion();
			Now.Add(FTransform(Turn, CabUnits::ToUnreal(One.Place) - Turn.RotateVector(Middle)));
		}
		Shown->BatchUpdateInstancesTransforms(i * Numbers.Each, Now, true, true, true);
	}
}
