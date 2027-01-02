#include "CabStrollers.h"

#include "CabContent.h"
#include "CabLedgeActor.h"
#include "CabLedges.h"
#include "CabMoving.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabStrollers, Log, All);

namespace
{
	const TCHAR* const Walkers[] = { TEXT("office"), TEXT("shopper"), TEXT("student"), TEXT("courier"), TEXT("fitter"), TEXT("rain"), TEXT("tourist"), TEXT("club"), TEXT("stroll") };

	FVector Along(const TArray<FVector>& Way, double M)
	{
		for (int32 i = 1; i < Way.Num(); ++i)
		{
			const double Long = FVector::Dist(Way[i - 1], Way[i]);
			if (M <= Long) { return FMath::Lerp(Way[i - 1], Way[i], Long > 0 ? FMath::Max(0.0, M) / Long : 0); }
			M -= Long;
		}
		return Way.Last();
	}
}

ACabStrollers::ACabStrollers() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

void ACabStrollers::Build(ACabLedges& Ledges)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto N = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("strollers.")) + Name).Get(0); };
	WalkMs = N(TEXT("walk_ms")), SeenM = N(TEXT("seen_m"));
	const TArray<double> Wait = Content->TuningList(TEXT("strollers.wait_s")), Inside = Content->TuningList(TEXT("strollers.inside_s")), Module = Content->TuningList(TEXT("trains.stations.module_m"));
	if (WalkMs <= 0 || SeenM <= 0 || Wait.Num() != 2 || Inside.Num() != 2 || Module.Num() != 2) { UE_LOG(LogCabStrollers, Error, TEXT("Nobody walks about: a number of strollers is missing")); return; }
	FRandomStream Random(65);
	auto Add = [&](TArray<FVector>&& Way, double Yaw, bool bDoor)
	{
		FOne One;
		One.Way = MoveTemp(Way);
		for (int32 i = 1; i < One.Way.Num(); ++i) { One.LongM += FVector::Dist(One.Way[i - 1], One.Way[i]); }
		One.WaitS = Random.FRandRange(float(Wait[0]), float(Wait[1]));
		One.InsideS = bDoor ? Random.FRandRange(float(Inside[0]), float(Inside[1])) : One.WaitS;
		One.StartS = Random.FRandRange(0.f, 1000.f);
		One.Yaw = Yaw;
		One.bDoor = bDoor;
		One.Kind = Random.RandRange(0, UE_ARRAY_COUNT(Walkers) - 1);
		All.Add(MoveTemp(One));
	};
	for (ACabLedges::FWalk& One : Ledges.Walks) { Add(MoveTemp(One.Way), One.Yaw, true); }
	Ledges.Walks.Empty();
	const int32 Doors = All.Num();
	const double Half = Content->Tuning(TEXT("trains.stations.modules")).Get(0) * Module[0] / 2 - N(TEXT("off_ends_m"));
	for (const FCabPlatform& One : CabLedges::Platforms())
	{
		for (int32 i = FMath::RoundToInt32(N(TEXT("each_platform"))); i > 0; --i)
		{
			// The posts of the shelters are 2.3 and 4.7 m from the edge, and people stand up to 1.5 m and from 5.5 m
			const bool bIn = One.Edge.WalkM > 0 && i % 3;
			const double Back = (bIn ? 1.85 : 5.1) + Random.FRandRange(-0.1f, 0.1f), Side = i % 2 ? 1 : -1, To = Side * Half * Random.FRandRange(0.5f, 1.f);
			if (bIn)
			{
				Add({ One.Edge.At(One.WalkLeft, 0.2 - One.Edge.WalkM, 0.03), One.Edge.At(One.WalkLeft, Back, 0.03), One.Edge.At(To, Back, 0.03) }, One.Edge.Yaw + 180, true);
			}
			else { Add({ One.Edge.At(-To, Back, 0.03), One.Edge.At(To, Back, 0.03) }, One.Edge.Yaw + 180, false); }
		}
	}
	for (const TCHAR* Who : Walkers)
	{
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *(FString(TEXT("Stroller_")) + Who));
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/person_%s/SM_person_%s.SM_person_%s"), Who, Who, Who));
		if (!Mesh) { UE_LOG(LogCabStrollers, Error, TEXT("The model of person_%s was not found"), Who); }
		Many->SetStaticMesh(Mesh);
		Many->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Many->SetCanEverAffectNavigation(false);
		Many->SetCastShadow(false);
		CabMoves(*Many);
		Many->SetHasPerInstancePrevTransforms(true);
		Many->SetupAttachment(RootComponent);
		Many->RegisterComponent();
		Many->SetNumCustomDataFloats(1); // Whether they walk, for M_Person
		Shown.Add(Many);
	}
	UE_LOG(LogCabStrollers, Display, TEXT("%d people go in and out of doors, and %d walk on platforms"), Doors, All.Num() - Doors);
}

bool ACabStrollers::At(const FOne& One, double ClockS, FTransform& Out, bool& bWalks) const
{
	const double GoesS = One.LongM / WalkMs, Round = 2 * GoesS + One.WaitS + One.InsideS;
	const double Now = FMath::Fmod(ClockS + One.StartS, Round);
	double M = One.LongM, Yaw = One.Yaw;
	bWalks = true;
	bool bBack = false;
	if (Now < GoesS) { M = Now * WalkMs; }
	else if (Now < GoesS + One.WaitS) { bWalks = false; }
	else if (Now < 2 * GoesS + One.WaitS) { M = One.LongM - (Now - GoesS - One.WaitS) * WalkMs; bBack = true; }
	else if (One.bDoor) { return false; }
	else { M = 0; bWalks = false; }
	const FVector Here = Along(One.Way, M);
	// Round a corner they turn bit by bit, and so they do before and after a wait
	constexpr double ReachM = 0.35;
	const FVector Way = (Along(One.Way, M + ReachM) - Along(One.Way, M - ReachM)) * (bBack ? -1 : 1);
	if (bWalks)
	{
		const double Walks = FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)), Left = One.LongM - M;
		const double Turned = FMath::Clamp(Left / 0.8, 0.0, 1.0); // At the far end
		Yaw = One.Yaw + FMath::FindDeltaAngleDegrees(One.Yaw, Walks) * Turned;
	}
	// A model looks at its own -Y, which comes in as Unreal's +Y
	Out = FTransform(FRotator(0, -Yaw - 90, 0), CabUnits::ToUnreal(Here));
	return true;
}

void ACabStrollers::Walk(double ClockS)
{
	const double Seconds = ClockS - BeforeS;
	if (Seconds <= 0) { return; }
	AskS -= Seconds;
	if (AskS <= 0)
	{
		AskS = 0.4;
		TArray<FVector, TInlineAllocator<4>> Players;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr) { Players.Add(CabUnits::FromUnreal(Pawn->GetActorLocation())); }
		}
		Near.Reset();
		for (int32 i = 0; i < All.Num(); ++i)
		{
			if (Players.ContainsByPredicate([&](const FVector& One) { return FVector::DistSquared(One, All[i].Way[0]) < FMath::Square(SeenM); })) { Near.Add(i); }
		}
	}
	TArray<TArray<FTransform>> Now, Were;
	TArray<TArray<float>> Walks;
	Now.SetNum(Shown.Num()), Were.SetNum(Shown.Num()), Walks.SetNum(Shown.Num());
	for (const int32 i : Near)
	{
		FTransform Is, Was;
		bool bWalks = false, bWalked = false;
		const bool bOut = At(All[i], ClockS, Is, bWalks), bWasOut = At(All[i], BeforeS, Was, bWalked);
		// Whoever is indoors keeps their number, or the legs of everybody after them would jump
		if (!bOut) { Is = FTransform(FQuat::Identity, CabUnits::ToUnreal(All[i].Way[0]), FVector(0.001)); }
		const int32 Kind = All[i].Kind;
		Now[Kind].Add(Is);
		Were[Kind].Add(bOut && bWasOut ? Was : Is);
		Walks[Kind].Add(bWalks);
	}
	for (int32 Kind = 0; Kind < Shown.Num(); ++Kind)
	{
		UInstancedStaticMeshComponent& Many = *Shown[Kind];
		const int32 Have = Many.GetInstanceCount(), Need = Now[Kind].Num();
		if (Have > Need)
		{
			TArray<int32> Extra;
			for (int32 i = Need; i < Have; ++i) { Extra.Add(i); }
			Many.RemoveInstances(Extra);
		}
		else if (Have < Need) { Many.AddInstances(TArray<FTransform>(Now[Kind].GetData() + Have, Need - Have), false, true); }
		for (int32 i = 0; i < Need; ++i) { Many.SetCustomDataValue(i, 0, Walks[Kind][i], false); }
		if (Need) { Many.BatchUpdateInstancesTransforms(0, Now[Kind], Were[Kind], true, false, false); }
	}
	BeforeS = ClockS;
}
