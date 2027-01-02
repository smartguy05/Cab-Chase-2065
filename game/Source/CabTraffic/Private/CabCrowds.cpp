#include "CabCrowds.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabCrowds, Log, All);

ACabCrowds::ACabCrowds()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

FVector2D ACabCrowds::Wants(const FVector2D& Home, const FVector2D& Half, bool bScattered, const FVector2D* Cab, double RoomM)
{
	FVector2D To = Home;
	if (bScattered)
	{
		// Straight outwards, to somewhere near the edge. Those at the edge stay
		const double Out = FMath::Max3(FMath::Abs(Home.X) / Half.X, FMath::Abs(Home.Y) / Half.Y, 0.01);
		To = Home / Out * FMath::Lerp(0.82, 0.97, Out);
	}
	if (Cab)
	{
		const FVector2D Off = To - *Cab;
		const double Far = Off.Size();
		if (Far < RoomM) { To = *Cab + (Far > 0.05 ? Off / Far : FVector2D(1, 0)) * RoomM; }
	}
	return FVector2D(FMath::Clamp(To.X, -Half.X, Half.X), FMath::Clamp(To.Y, -Half.Y, Half.Y));
}

void ACabCrowds::Build(const FJsonObject& All)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("crowds.")) + Name).Get(0); };
	RoomM = P(TEXT("room_m")), LowM = P(TEXT("low_m")), WalkMs = P(TEXT("walk_ms")), RunMs = P(TEXT("run_ms")), StirM = P(TEXT("stir_m"));
	DanceDeg = Content->Tuning(TEXT("rooms.dance_deg_s")).Get(0), DanceM = Content->Tuning(TEXT("rooms.dance_apart_m")).Get(0) / 2;
	// The same numbers as for the police, so that a crowd that has run off hides nobody
	NearM = Content->Tuning(TEXT("escape.crowd.within_m")).Get(0), FastMs = Content->Tuning(TEXT("escape.crowd.arrive_below_kmh")).Get(0) / 3.6, ScatterS = Content->Tuning(TEXT("escape.crowd.scatters_for_s")).Get(0);
	const double FarM = P(TEXT("seen_m")), ApartM = P(TEXT("apart_m"));
	const int32 Most = FMath::RoundToInt32(P(TEXT("people")));
	if (Most <= 0 || FarM <= 0 || WalkMs <= 0 || RunMs <= 0) { UE_LOG(LogCabCrowds, Error, TEXT("There are no crowds: a number of crowds is missing")); return; }
	const TMap<FString, TArray<FString>> Who = {
		{ TEXT("pumps"), { TEXT("person_fitter"), TEXT("person_fitter"), TEXT("person_courier"), TEXT("person_office") } },
		{ TEXT("choir"), { TEXT("person_club"), TEXT("person_student"), TEXT("person_tourist"), TEXT("person_hail") } },
		{ TEXT("queue"), { TEXT("person_club"), TEXT("person_tourist"), TEXT("person_shopper"), TEXT("person_office"), TEXT("person_rain") } },
		{ TEXT("dance"), { TEXT("person_club"), TEXT("person_office"), TEXT("person_student"), TEXT("person_shopper") } } };
	TMap<FString, TArray<FTransform>> Same;
	TArray<FString> Names;
	TArray<FTransform> Walls, Lamps;
	FRandomStream Random(2100);
	HeardNearM = Content->Tuning(TEXT("sounds.crowd_near_m")).Get(0), HeardFarM = Content->Tuning(TEXT("sounds.crowd_far_m")).Get(0), Loud = Content->Tuning(TEXT("sounds.loud.crowd")).Get(0);
	Talk.Fit(RootComponent, TEXT("Talk"), HeardNearM, FMath::Max(1.0, HeardFarM - HeardNearM));
	for (const TSharedPtr<FJsonValue>& One : All.GetArrayField(TEXT("crowds")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		const FString What = Row[0]->AsString();
		const TArray<FString>* Kind = Who.Find(What);
		if (!Kind) { UE_LOG(LogCabCrowds, Error, TEXT("Nobody knows who is in the crowd %s"), *What); continue; }
		FCrowd& Crowd = Crowds.AddDefaulted_GetRef();
		Crowd.At = CabFacing(FVector(N(1), N(2), N(3)), N(4), 0);
		const FVector2D Half(N(5), N(6));
		Crowd.Half = Half;
		const bool bQueue = What == TEXT("queue"), bDance = What == TEXT("dance");
		// A parapet all round, and a lamp at each corner
		for (int32 k = 0; k < 4; ++k)
		{
			const double Side = k % 2 ? 1 : -1;
			const bool bLong = k < 2;
			Walls.Add(FTransform(FQuat::Identity, FVector(bLong ? 0 : Side * (Half.X + 0.6), bLong ? Side * (Half.Y + 0.6) : 0, 0.5) * CabUnits::CmPerM, bLong ? FVector(Half.X * 2 + 1.4, 0.2, 1) : FVector(0.2, Half.Y * 2 + 1.4, 1)) * Crowd.At);
			Lamps.Add(FTransform(FVector(Side * Half.X, (bLong ? 1 : -1) * Half.Y, 0) * CabUnits::CmPerM) * Crowd.At);
		}
		TArray<FVector2D> Spots;
		if (bQueue)
		{
			// To and fro across the square, one behind the other
			const double Lane = 2.2;
			for (double Y = -Half.Y + 1.2, Way = 1; Y < Half.Y - 1 && Spots.Num() < Most; Y += Lane, Way = -Way)
			{
				for (double X = -Half.X + 1.2; X < Half.X - 1 && Spots.Num() < Most; X += ApartM * 0.95) { Spots.Add(FVector2D(X * Way + Random.FRandRange(-0.12f, 0.12f), Y + Random.FRandRange(-0.18f, 0.18f))); }
			}
		}
		for (int32 Try = 0; !bQueue && Try < Most * 14 && Spots.Num() < Most / (bDance ? 3 : 1); ++Try)
		{
			const FVector2D At(Random.FRandRange(-1.f, 1.f) * (Half.X - 1), Random.FRandRange(-1.f, 1.f) * (Half.Y - 1));
			if (!Spots.ContainsByPredicate([&](const FVector2D& Q) { return FVector2D::Distance(At, Q) < ApartM * (bDance ? 1.9 : 1); })) { Spots.Add(At); }
		}
		for (const FVector2D& Spot : Spots)
		{
			for (int32 i = 0; i < (bDance ? 2 : 1); ++i)
			{
				const FString Its = (*Kind)[Random.RandRange(0, Kind->Num() - 1)];
				FPerson& Person = Crowd.People.AddDefaulted_GetRef();
				Person.Kind = Names.AddUnique(Its);
				Person.Home = Person.At = Spot;
				// A queue looks to the front, fans to the stage, and tired people anywhere
				const double Line = FMath::RoundToDouble((Spot.Y + Half.Y - 1.2) / 2.2);
				Person.Face = Person.Now = bQueue ? (int32(Line) % 2 ? 90 : -90) : What == TEXT("choir") ? Random.FRandRange(-20.f, 20.f) : Random.FRandRange(0.f, 360.f);
				Person.Seed = Random.FRandRange(0.f, 6.f);
				Person.bDances = bDance, Person.bPartner = i == 1;
				Person.Index = Same.FindOrAdd(Its).Add(Stand(Crowd, Person, false));
			}
		}
	}
	auto Firm = [&](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Paint, const TArray<FTransform>& Which)
	{
		UInstancedStaticMeshComponent* Group = NewObject<UInstancedStaticMeshComponent>(this, Name);
		Group->SetStaticMesh(Mesh);
		if (Paint) { Group->SetMaterial(0, Paint); }
		Group->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Group->SetCollisionObjectType(ECC_WorldDynamic);
		Group->SetCanEverAffectNavigation(false);
		Group->SetCullDistances(FarM * 2 * CabUnits::CmPerM, FarM * 2 * CabUnits::CmPerM);
		Group->SetupAttachment(RootComponent);
		Group->RegisterComponent();
		Group->AddInstances(Which, false, true);
	};
	Firm(TEXT("Parapets"), LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Plate.M_Plate")), Walls);
	Firm(TEXT("Lamps"), LoadObject<UStaticMesh>(nullptr, TEXT("/Game/City/Pieces/park_lamp/SM_park_lamp.SM_park_lamp")), nullptr, Lamps);
	int32 Total = 0;
	for (const FString& Name : Names)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabCrowds, Error, TEXT("The model of %s was not found"), *Name); }
		UInstancedStaticMeshComponent* Group = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		Group->SetStaticMesh(Mesh);
		Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Group->SetCanEverAffectNavigation(false);
		CabMoves(*Group);
		Group->SetCullDistances(FarM * 0.85 * CabUnits::CmPerM, FarM * CabUnits::CmPerM);
		Group->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(FarM * 0.4 * CabUnits::CmPerM));
		Group->SetupAttachment(RootComponent);
		Group->RegisterComponent();
		Group->SetNumCustomDataFloats(1); // Whether they walk, for M_Person
		Group->AddInstances(Same[Name], false, true);
		Kinds.Add(Group);
		Total += Same[Name].Num();
	}
	UE_LOG(LogCabCrowds, Display, TEXT("%d people in %d crowds"), Total, Crowds.Num());
}

FTransform ACabCrowds::Stand(const FCrowd& Crowd, const FPerson& Person, bool bWalks) const
{
	FVector2D At = Person.At;
	double Face = Person.Now;
	if (Person.bDances)
	{
		if (!bWalks) { Face = Person.Seed * 60 + ClockS * DanceDeg + (Person.bPartner ? 180 : 0); }
		const double F = FMath::DegreesToRadians(Person.Seed * 60 + ClockS * DanceDeg + (Person.bPartner ? 180 : 0));
		At -= FVector2D(-FMath::Sin(F), FMath::Cos(F)) * DanceM;
	}
	// M_Person moves the legs
	return FTransform(FRotator(0, 180 - Face, 0), FVector(At.X, -At.Y, 0) * CabUnits::CmPerM) * Crowd.At;
}

void ACabCrowds::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ClockS += DeltaSeconds;
	TArray<const ACabPawn*, TInlineAllocator<4>> Cabs;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ACabPawn* Cab = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
		if (Cab && Cab->Flight()) { Cabs.Add(Cab); }
	}
	const FCrowd* Heard = nullptr;
	double HeardM = HeardFarM;
	TBitArray<> Changed(false, Kinds.Num());
	for (FCrowd& Crowd : Crowds)
	{
		TArray<FVector2D, TInlineAllocator<4>> Low;
		bool bNear = false;
		for (const ACabPawn* Cab : Cabs)
		{
			const FVector In = Crowd.At.InverseTransformPosition(Cab->GetActorLocation()) / CabUnits::CmPerM;
			const double Far = In.Size();
			bNear |= Far < StirM;
			if (Far < HeardM) { HeardM = Far; Heard = &Crowd; }
			if (Far < NearM && Cab->Flight()->State.Velocity().Size() > FastMs) { Crowd.ScatteredUntilS = ClockS + ScatterS; }
			if (In.Z < LowM && In.Z > -2) { Low.Add(FVector2D(In.X, -In.Y)); }
		}
		if (!bNear) { continue; }
		const bool bScattered = ClockS < Crowd.ScatteredUntilS;
		for (FPerson& Person : Crowd.People)
		{
			const FVector2D* Cab = nullptr;
			for (const FVector2D& One : Low) { if (!Cab || FVector2D::Distance(One, Person.At) < FVector2D::Distance(*Cab, Person.At)) { Cab = &One; } }
			const FVector2D To = Wants(Person.Home, Crowd.Half, bScattered, Cab, RoomM), Off = To - Person.At;
			const double Far = Off.Size();
			const bool bWalks = Far > 0.05;
			const double Walks = !bWalks ? 0 : bScattered ? 1.5 : 1;
			if (Walks != Person.Walks)
			{
				Person.Walks = Walks;
				Kinds[Person.Kind]->SetCustomDataValue(Person.Index, 0, float(Walks), false);
				Changed[Person.Kind] = true;
			}
			if (!bWalks && !Person.bDances && FMath::IsNearlyEqual(Person.Now, Person.Face, 0.5)) { continue; }
			if (bWalks)
			{
				Person.At += Off / Far * FMath::Min(Far, (bScattered ? RunMs : WalkMs) * DeltaSeconds);
			}
			const double Want = bWalks ? FMath::RadiansToDegrees(FMath::Atan2(-Off.X, Off.Y)) : Person.Face;
			Person.Now += FMath::Clamp(FMath::FindDeltaAngleDegrees(Person.Now, Want), -400.0 * DeltaSeconds, 400.0 * DeltaSeconds);
			Kinds[Person.Kind]->UpdateInstanceTransform(Person.Index, Stand(Crowd, Person, bWalks), true, false, false);
			Changed[Person.Kind] = true;
		}
	}
	for (TConstSetBitIterator<> It(Changed); It; ++It) { Kinds[It.GetIndex()]->MarkRenderStateDirty(); }
	if (!Heard) { Talk.Stop(); return; }
	Talk.MoveTo(Heard->At.GetLocation());
	Talk.Feed(Loud, [&](TArrayView<int16> Out) { Voice.Make(Out, ClockS < Heard->ScatteredUntilS ? 1 : 0); });
}
