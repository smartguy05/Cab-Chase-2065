#include "CabHides.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabMoving.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabHides, Log, All);

// A plain block of a model, in metres
struct FPiece { FVector Middle, Size; };

ACabHides::ACabHides()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

FVector ACabHides::Puff(double Age, double RiseM, double FromM, double ToM)
{
	// Thin again at both ends of its life, so that none pops up or goes out
	return FVector(Age * RiseM, FMath::Lerp(FromM, ToM, FMath::Sqrt(Age)), FMath::SmoothStep(0.0, 0.15, Age) * (1 - FMath::SmoothStep(0.35, 1.0, Age)));
}

void ACabHides::Build(const FJsonObject& All)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("hides.")) + Name).Get(0); };
	LivesS = FMath::Max(0.1, P(TEXT("steam_s"))), RiseM = P(TEXT("steam_up_m")), FromM = P(TEXT("steam_from_m")), ToM = P(TEXT("steam_to_m")), Thick = P(TEXT("steam_thick")), SteamFarM = P(TEXT("steam_far_m"));
	const double Candelas = P(TEXT("light")), LightFarM = P(TEXT("light_far_m")), Full = P(TEXT("parked"));
	const int32 Puffs = FMath::RoundToInt32(P(TEXT("steam_puffs")));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Mist = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Puff.M_Puff"));
	if (!Cube || !Ball || !Mist || Puffs <= 0 || RiseM <= 0) { UE_LOG(LogCabHides, Error, TEXT("The hiding places have no shape: a number of hides or a material is missing")); return; }
	FRandomStream Random(1212);
	for (int32 i = 0; i < Puffs; ++i) { Seeds.Add(FVector(double(i) / Puffs, Random.FRandRange(-1.f, 1.f), Random.FRandRange(-1.f, 1.f))); }

	TMap<FString, TArray<FTransform>> Still;
	TArray<FTransform> Solid;
	// The walls of a tower as they are in tools/middles/alleys/hideouts.py: a middle and a size, in metres. y goes inwards
	TArray<FPiece> Walls = { { { 0, 10.5, -0.42 }, { 26, 22, 0.82 } }, { { 0, 10.5, 40.26 }, { 26, 22, 0.76 } }, { { 0, 21.18, 20 }, { 26, 0.61, 40 } }, { { -13, 10.5, 20 }, { 0.9, 21, 40 } }, { { 13, 10.5, 20 }, { 0.9, 21, 40 } },
		{ { -8.63, -0.1, 20 }, { 8.42, 0.7, 40 } }, { { 8.63, -0.1, 20 }, { 8.42, 0.7, 40 } }, { { 0, -0.1, 22.5 }, { 8.84, 0.7, 35 } } };
	for (int32 k = 1; k < 8; ++k) { Walls.Add({ FVector(0, 16, k * 5 - 0.24), FVector(25, 10, 0.47) }); }
	const TMap<FString, TArray<FString>> Parks = {
		{ TEXT("soup"), { TEXT("pip"), TEXT("pip_moss"), TEXT("skiff"), TEXT("hearth"), TEXT("dart") } },
		{ TEXT("shareholder"), { TEXT("vesper"), TEXT("lancet"), TEXT("dart_jade"), TEXT("regent") } },
		{ TEXT("carriage"), { TEXT("regent_claret"), TEXT("diadem"), TEXT("vesper"), TEXT("regent") } } };
	// A rank, as in tools/middles/stops: its deck, the counter with the kettle, the rail behind and the sign
	const TArray<FPiece> Ranks = { { { 0, 6.05, -0.35 }, { 40, 12.2, 0.7 } }, { { 0, 10.85, 0.7 }, { 26.6, 1.3, 1.4 } }, { { 0, 12.1, 0.55 }, { 40, 0.2, 1.1 } }, { { 0, 11, 4.1 }, { 9.4, 0.5, 1.5 } } };
	const double RankFull = P(TEXT("rank_full")), OwnKind = P(TEXT("rank_same"));
	const TArray<FString> Others = { TEXT("pip"), TEXT("dart"), TEXT("hearth"), TEXT("vesper") };
	TMap<FString, TArray<FTransform>> Parked;
	for (const TSharedPtr<FJsonValue>& One : All.GetArrayField(TEXT("models")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FString Name = Row[0]->AsString();
		const FTransform Where = CabFacing(FVector(Row[1]->AsNumber(), Row[2]->AsNumber(), Row[3]->AsNumber()), Row[4]->AsNumber(), 0);
		Still.FindOrAdd(Name).Add(Where);
		// On the model, whose y goes inwards, as the game has it
		auto On = [](const FVector& M) { return FVector(M.X, -M.Y, M.Z) * CabUnits::CmPerM; };
		if (Name == TEXT("grille") || Name == TEXT("burst"))
		{
			UInstancedStaticMeshComponent* Steam = NewObject<UInstancedStaticMeshComponent>(this);
			CabMoves(*Steam);
			Steam->SetStaticMesh(Ball);
			Steam->SetMaterial(0, Mist);
			Steam->SetNumCustomDataFloats(3);
			Steam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Steam->SetCanEverAffectNavigation(false);
			Steam->SetCastShadow(false);
			Steam->SetCullDistances(SteamFarM * 0.85 * CabUnits::CmPerM, SteamFarM * CabUnits::CmPerM);
			Steam->SetupAttachment(RootComponent);
			Steam->RegisterComponent();
			TArray<FTransform> First;
			for (const FVector& Seed : Seeds) { First.Add(FTransform(FQuat::Identity, Where.GetLocation() + FVector(0, 0, Seed.X * RiseM * CabUnits::CmPerM), FVector(FromM))); }
			Steam->AddInstances(First, false, true);
			Vents.Add({ Where.GetLocation(), Steam });
		}
		if (Name == TEXT("rank"))
		{
			for (const FPiece& Wall : Ranks) { Solid.Add(FTransform(FQuat::Identity, On(Wall.Middle), Wall.Size) * Where); }
			// Ten bays. The sixth is always free
			for (int32 j = 0; j < 10; ++j)
			{
				if (j == 5 || Random.FRand() > RankFull) { continue; }
				Parked.FindOrAdd(Random.FRand() < OwnKind ? TEXT("other_hackney") : Others[Random.RandRange(0, Others.Num() - 1)]).Add(FTransform(On(FVector(j * 4 - 18, 4.8, 0))) * Where);
			}
		}
		const TArray<FString>* Cars = Parks.Find(Name);
		if (!Cars) { continue; }
		for (const FPiece& Wall : Walls) { Solid.Add(FTransform(FQuat::Identity, On(Wall.Middle), Wall.Size) * Where); }
		for (int32 k = 0; k < 8; ++k)
		{
			for (int32 j = 0; j < 6; ++j)
			{
				if (Random.FRand() < Full) { Parked.FindOrAdd((*Cars)[Random.RandRange(0, Cars->Num() - 1)]).Add(FTransform(On(FVector((j - 2.5) * 4, 15.44, k * 5))) * Where); }
			}
			if (k % 2) { continue; }
			UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
			Light->SetupAttachment(RootComponent);
			Light->SetWorldLocation(Where.TransformPosition(On(FVector(0, 5.5, k * 5 + 4.4))));
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetIntensity(Candelas);
			Light->SetLightColor(Name == TEXT("soup") ? FLinearColor(1.f, 0.72f, 0.38f) : Name == TEXT("carriage") ? FLinearColor(1.f, 0.9f, 0.72f) : FLinearColor(0.6f, 0.8f, 1.f));
			Light->SetAttenuationRadius(18 * CabUnits::CmPerM);
			Light->SetSourceRadius(40);
			Light->SetCastShadows(false);
			Light->MaxDrawDistance = LightFarM * CabUnits::CmPerM;
			Light->MaxDistanceFadeRange = Light->MaxDrawDistance * 0.2;
			Light->RegisterComponent();
		}
	}
	auto Many = [&](const FString& Name, UStaticMesh* Mesh, const TArray<FTransform>& Which, bool bFirm, double FarM)
	{
		UInstancedStaticMeshComponent* Same = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		Same->SetStaticMesh(Mesh);
		Same->SetCollisionProfileName(bFirm ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		if (bFirm) { Same->SetCollisionObjectType(ECC_WorldDynamic); }
		Same->SetCanEverAffectNavigation(false);
		if (FarM > 0) { Same->SetCullDistances(FarM * 0.85 * CabUnits::CmPerM, FarM * CabUnits::CmPerM); }
		Same->SetupAttachment(RootComponent);
		Same->RegisterComponent();
		Same->AddInstances(Which, false, true);
		return Same;
	};
	for (const TPair<FString, TArray<FTransform>>& One : Still)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/hide_%s/SM_hide_%s.SM_hide_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabHides, Error, TEXT("The model hide_%s was not found"), *One.Key); continue; }
		// The towers and ranks have plain walls of their own below, so that no door is closed by a rough copy
		Many(TEXT("hide_") + One.Key, Mesh, One.Value, !Parks.Contains(One.Key) && One.Key != TEXT("rank"), 0);
	}
	for (TPair<FString, TArray<FTransform>>& One : Parked)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Traffic/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabHides, Error, TEXT("The model of %s was not found"), *One.Key); continue; }
		const FBoxSphereBounds Its = Mesh->GetBounds();
		if (Its.BoxExtent.Y > 185 || Its.BoxExtent.X > 480 || Its.BoxExtent.Z > 200) { UE_LOG(LogCabHides, Error, TEXT("%s is too large to park"), *One.Key); continue; }
		for (FTransform& Where : One.Value)
		{
			// Traffic looks along its own X, and everybody has backed in. It hovers a hand over the deck, as all of them do
			Where.SetRotation(Where.GetRotation() * FRotator(0, 90, 0).Quaternion());
			const FVector Middle = Where.TransformPosition(FVector(0, 0, Its.BoxExtent.Z + 16));
			Solid.Add(FTransform(Where.GetRotation(), Middle, Its.BoxExtent * 2 / CabUnits::CmPerM));
			Where.SetLocation(Middle - Where.TransformVector(Its.Origin));
		}
		Many(TEXT("parked_") + One.Key, Mesh, One.Value, false, LightFarM * 2);
	}
	Many(TEXT("Solid"), Cube, Solid, true, 0)->SetVisibility(false);
	// Banks of smog, thicker than what is round them. They lie still, and who is in one is hidden
	TArray<FTransform> Banks;
	const int32 Clouds = FMath::RoundToInt32(P(TEXT("bank_puffs")));
	const double BankM = P(TEXT("bank_m")), CloudM = P(TEXT("bank_puff_m"));
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("hiding")) != TEXT("smog_bank")) { continue; }
		const FVector At(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		for (int32 i = 0; i < Clouds; ++i)
		{
			// Flat, and denser towards the middle
			const double Turn = i * 2.399963, Out = BankM * FMath::Sqrt((i + 0.5) / Clouds);
			const double Its = CloudM * Random.FRandRange(0.75f, 1.25f);
			Banks.Add(FTransform(FQuat::Identity, CabUnits::ToUnreal(At + FVector(FMath::Cos(Turn) * Out, FMath::Sin(Turn) * Out, Random.FRandRange(-2.5f, 2.5f))), FVector(Its, Its, Its * 0.6)));
		}
	}
	UInstancedStaticMeshComponent* Smog = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Banks"));
	Smog->SetStaticMesh(Ball);
	Smog->SetMaterial(0, Mist);
	Smog->SetNumCustomDataFloats(3);
	Smog->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Smog->SetCanEverAffectNavigation(false);
	Smog->SetCastShadow(false);
	Smog->SetCullDistances(SteamFarM * CabUnits::CmPerM, SteamFarM * CabUnits::CmPerM);
	Smog->SetupAttachment(RootComponent);
	Smog->RegisterComponent();
	Smog->AddInstances(Banks, false, true);
	for (int32 i = 0; i < Banks.Num(); ++i)
	{
		const float About[] = { -1, float(P(TEXT("bank_thick"))), Random.FRandRange(0.f, 90.f) };
		Smog->SetCustomData(i, MakeArrayView(About, 3), true);
	}
	UE_LOG(LogCabHides, Display, TEXT("%d hiding places have their shape, %d of them steam"), All.GetArrayField(TEXT("models")).Num(), Vents.Num());
}

void ACabHides::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ClockS += DeltaSeconds;
	for (const FVent& One : Vents)
	{
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It && !bNear; ++It)
		{
			const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
			bNear = Who && FVector::Dist(Who->GetActorLocation(), One.MouthCm) < SteamFarM * CabUnits::CmPerM;
		}
		if (!bNear) { continue; }
		TArray<FTransform> Now;
		for (int32 i = 0; i < Seeds.Num(); ++i)
		{
			const double Age = FMath::Frac(ClockS / LivesS + Seeds[i].X);
			const FVector Is = Puff(Age, RiseM, FromM, ToM);
			Now.Add(FTransform(FQuat::Identity, One.MouthCm + FVector(Seeds[i].Y * Age * ToM * 0.3, Seeds[i].Z * Age * ToM * 0.3, Is.X) * CabUnits::CmPerM, FVector(Is.Y)));
			const float About[] = { -1, float(Is.Z * Thick), float(i * 7) };
			One.Steam->SetCustomData(i, MakeArrayView(About, 3), false);
		}
		One.Steam->BatchUpdateInstancesTransforms(0, Now, true, true, true);
	}
}
