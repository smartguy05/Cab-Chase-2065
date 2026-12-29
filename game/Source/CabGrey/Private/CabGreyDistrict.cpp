#include "CabGreyDistrict.h"

#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CabGrey)

DEFINE_LOG_CATEGORY_STATIC(LogCabGrey, Log, All);

namespace
{
	const TCHAR* const DistrictFile = TEXT("noodle_heights.json");
	// Side by side at the start, in metres. Wider than any cab
	constexpr double StartApartM = 8;

	// The greys of tools/grey_district/model.py, so both look alike
	float Grey(FName Kind)
	{
		static const TMap<FName, float> Greys = { { "tower", .42f }, { "wall", .29f }, { "cover", .24f }, { "ledge", .68f }, { "landmark", .84f }, { "pinch", .19f }, { "ground", .12f } };
		const float* Found = Greys.Find(Kind);
		return Found ? *Found : .42f;
	}

	bool Vector(const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, FVector& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Object->TryGetArrayField(Field, List) || List->Num() != 3) { return false; }
		for (int32 i = 0; i < 3; ++i)
		{
			double Number = 0;
			if (!(*List)[i]->TryGetNumber(Number) || !FMath::IsFinite(Number)) { return false; }
			Out[i] = Number;
		}
		return true;
	}
}

bool FCabGreyDistrict::Read(const FString& Json, FCabGreyDistrict& Out, FString& OutProblem)
{
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root)
	{
		OutProblem = TEXT("The grey district is not JSON.");
		return false;
	}
	FCabGreyDistrict Made;
	const TSharedPtr<FJsonObject>* About = nullptr;
	const TSharedPtr<FJsonObject>* Start = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Blocks = nullptr;
	if (!Root->TryGetObjectField(TEXT("district"), About) || !(*About)->TryGetStringField(TEXT("id"), Made.Id)
		|| !Root->TryGetObjectField(TEXT("start"), Start) || !Vector(*Start, TEXT("position"), Made.Start) || !(*Start)->TryGetNumberField(TEXT("heading"), Made.StartHeading)
		|| !Root->TryGetArrayField(TEXT("blocks"), Blocks))
	{
		OutProblem = TEXT("The grey district needs district.id, start.position, start.heading and blocks, as tools/grey_district makes them.");
		return false;
	}
	for (int32 i = 0; i < Blocks->Num(); ++i)
	{
		const TSharedPtr<FJsonObject>* One = nullptr;
		FCabGreyBlock Block;
		FString Kind;
		if (!(*Blocks)[i]->TryGetObject(One) || !Vector(*One, TEXT("centre"), Block.Centre) || !Vector(*One, TEXT("half"), Block.Half)
			|| !(*One)->TryGetNumberField(TEXT("yaw"), Block.Yaw) || !(*One)->TryGetStringField(TEXT("kind"), Kind) || Block.Half.GetMin() <= 0)
		{
			OutProblem = FString::Printf(TEXT("Block %d of the grey district needs a centre, half sizes over 0, a yaw and a kind."), i);
			return false;
		}
		Block.Kind = FName(*Kind);
		Made.Blocks.Add(Block);
	}
	// Real models are few, and a district may have none
	const TArray<TSharedPtr<FJsonValue>>* Models = nullptr;
	if (Root->TryGetArrayField(TEXT("models"), Models))
	{
		for (const TSharedPtr<FJsonValue>& Each : *Models)
		{
			const TSharedPtr<FJsonObject>* One = nullptr;
			FCabGreyModel Model;
			FString Id;
			if (!Each->TryGetObject(One) || !(*One)->TryGetStringField(TEXT("id"), Id) || !Vector(*One, TEXT("position"), Model.Place) || !(*One)->TryGetNumberField(TEXT("yaw"), Model.Yaw))
			{
				OutProblem = TEXT("Each model of the grey district needs an id, a position and a yaw.");
				return false;
			}
			Model.Id = FName(*Id);
			const TArray<TSharedPtr<FJsonValue>>* Solids = nullptr;
			if ((*One)->TryGetArrayField(TEXT("solids"), Solids))
			{
				for (const TSharedPtr<FJsonValue>& Part : *Solids)
				{
					const TSharedPtr<FJsonObject>* Box = nullptr;
					FCabGreySolid Solid;
					if (!Part->TryGetObject(Box) || !Vector(*Box, TEXT("low"), Solid.Low) || !Vector(*Box, TEXT("high"), Solid.High) || (Solid.High - Solid.Low).GetMin() <= 0)
					{
						OutProblem = FString::Printf(TEXT("Each solid of %s needs low and high, and high must be more."), *Id);
						return false;
					}
					Model.Solids.Add(Solid);
				}
				Model.bSolid = Solids->Num() > 0;
			}
			Made.Models.Add(Model);
		}
	}
	Out = MoveTemp(Made);
	return true;
}

bool FCabGreyDistrict::ReadCity(const FString& Json, TArray<FCabGreyBlock>& Out, FString& OutProblem)
{
	TSharedPtr<FJsonObject> Root;
	const TArray<TSharedPtr<FJsonValue>>* Kinds = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root || !Root->TryGetArrayField(TEXT("kinds"), Kinds) || !Root->TryGetArrayField(TEXT("blocks"), Rows))
	{
		OutProblem = TEXT("The grey city needs kinds and blocks.");
		return false;
	}
	TArray<FCabGreyBlock> Made;
	Made.Reserve(Rows->Num());
	for (const TSharedPtr<FJsonValue>& Each : *Rows)
	{
		// The middle, the half sizes, the turn and the number of the kind
		const TArray<TSharedPtr<FJsonValue>>* Row = nullptr;
		double N[8] = {};
		bool bGood = Each->TryGetArray(Row) && Row->Num() == 8;
		for (int32 i = 0; bGood && i < 8; ++i) { bGood = (*Row)[i]->TryGetNumber(N[i]) && FMath::IsFinite(N[i]); }
		if (!bGood || FMath::Min3(N[3], N[4], N[5]) <= 0 || !Kinds->IsValidIndex(int32(N[7])))
		{
			OutProblem = FString::Printf(TEXT("Row %d of the grey city needs eight numbers, with sizes over 0 and a kind that exists."), Made.Num());
			return false;
		}
		FCabGreyBlock Block;
		Block.Centre = FVector(N[0], N[1], N[2]);
		Block.Half = FVector(N[3], N[4], N[5]);
		Block.Yaw = N[6];
		Block.Kind = FName(*(*Kinds)[int32(N[7])]->AsString());
		Made.Add(Block);
	}
	Out = MoveTemp(Made);
	return true;
}

FString FCabGreyDistrict::Folder() { return FPaths::ProjectDir() / TEXT("Grey"); }

const FCabGreyDistrict* FCabGreyDistrict::Current()
{
	static TOptional<FCabGreyDistrict> Loaded;
	static bool bTried = false;
	if (!bTried)
	{
		bTried = true;
		const FString Path = Folder() / DistrictFile;
		FString Json, Problem;
		FCabGreyDistrict District;
		if (!FFileHelper::LoadFileToString(Json, *Path)) { UE_LOG(LogCabGrey, Error, TEXT("The grey district was not found: %s"), *Path); }
		else if (!Read(Json, District, Problem)) { UE_LOG(LogCabGrey, Error, TEXT("%s (%s)"), *Problem, *Path); }
		else
		{
			UE_LOG(LogCabGrey, Display, TEXT("The grey district %s is ready: %d blocks"), *District.Id, District.Blocks.Num());
			Loaded = MoveTemp(District);
		}
	}
	return Loaded.GetPtrOrNull();
}

FVector FCabGreyDistrict::StartFor(int32 PlayerIndex) const
{
	// Players stand in a row to the right of the first, across the way they face
	const double Right = FMath::DegreesToRadians(StartHeading - 90);
	return Start + FVector(FMath::Cos(Right), FMath::Sin(Right), 0) * StartApartM * FMath::Max(0, PlayerIndex);
}

ACabGreyTowers::ACabGreyTowers()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
	PrimaryActorTick.bCanEverTick = true;
}

void ACabGreyTowers::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < Flickering.Num(); ++i)
	{
		// Mostly lit, with a stutter now and then. Never off for long, and never a fast strobe
		const double Bad = FMath::PerlinNoise1D(Now * 0.7 + i * 17), Quick = FMath::PerlinNoise1D(Now * 5 + i * 31);
		Flickering[i]->SetScalarParameterValue(TEXT("GlowPower"), FlickerPower[i] * (Bad > 0.15 ? FMath::GetMappedRangeValueClamped(FVector2D(-0.4, 0.4), FVector2D(0.25, 1.0), Quick) : 1.0));
	}
}

FTransform ACabGreyTowers::Place(const FCabGreyBlock& Block)
{
	// Turns towards north are the other way round in Unreal, because its Y points south
	return FTransform(FRotator(0, -Block.Yaw, 0), CabUnits::ToUnreal(Block.Centre), Block.Half * 2);
}

int32 ACabGreyTowers::Count() const
{
	int32 Total = 0;
	for (const TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& One : ByKind) { Total += One.Value->GetInstanceCount(); }
	return Total;
}

void ACabGreyTowers::Build(const FCabGreyDistrict& District)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!Cube)
	{
		UE_LOG(LogCabGrey, Error, TEXT("Unreal's cube was not found, so there are no towers. Is /Engine/BasicShapes cooked?"));
		return;
	}
	// The rest of the city stands round the district
	TArray<FCabGreyBlock> All;
	FString Json, Problem;
	const FString Path = FCabGreyDistrict::Folder() / TEXT("city.json");
	if (!FFileHelper::LoadFileToString(Json, *Path)) { UE_LOG(LogCabGrey, Error, TEXT("The grey city was not found: %s"), *Path); }
	else if (!FCabGreyDistrict::ReadCity(Json, All, Problem)) { UE_LOG(LogCabGrey, Error, TEXT("%s (%s)"), *Problem, *Path); }
	All.Append(District.Blocks);
	TMap<FName, TArray<FTransform>> Places;
	for (const FCabGreyBlock& Block : All)
	{
		TObjectPtr<UInstancedStaticMeshComponent>& Boxes = ByKind.FindOrAdd(Block.Kind);
		if (!Boxes)
		{
			Boxes = NewObject<UInstancedStaticMeshComponent>(this, *(TEXT("Grey_") + Block.Kind.ToString()));
			Boxes->SetMobility(EComponentMobility::Static);
			Boxes->SetStaticMesh(Cube);
			Boxes->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			if (Plain)
			{
				UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Plain, this);
				const float Shade = Grey(Block.Kind);
				Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(Shade, Shade, Shade));
				Boxes->SetMaterial(0, Paint);
			}
			Boxes->SetupAttachment(RootComponent);
			Boxes->RegisterComponent();
		}
		Places.FindOrAdd(Block.Kind).Add(Place(Block));
	}

	for (const TPair<FName, TArray<FTransform>>& One : Places) { ByKind[One.Key]->AddInstances(One.Value, false, true); }

	for (const FCabGreyModel& One : District.Models)
	{
		const FString Name = One.Id.ToString();
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh)
		{
			UE_LOG(LogCabGrey, Error, TEXT("The model of %s was not found"), *Name);
			continue;
		}
		UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(this, *(TEXT("Model_") + Name));
		Model->SetMobility(EComponentMobility::Static);
		Model->SetStaticMesh(Mesh);
		const bool bItself = One.bSolid && One.Solids.IsEmpty();
		Model->SetCollisionProfileName(bItself ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		// Cabs fly between its parts. Whoever looks for a way, such as the GPS, sees a plain box, which is much quicker
		if (bItself) { Model->SetCollisionObjectType(ECC_WorldDynamic); }
		Model->SetRelativeLocationAndRotation(CabUnits::ToUnreal(One.Place), FRotator(0, -One.Yaw, 0));
		Model->SetupAttachment(RootComponent);
		Model->RegisterComponent();
		// Plain walls, so that a door stays open for cabs and for whoever looks for a way
		for (const FCabGreySolid& Solid : One.Solids)
		{
			UBoxComponent* Wall = NewObject<UBoxComponent>(this);
			Wall->SetMobility(EComponentMobility::Static);
			Wall->SetBoxExtent((Solid.High - Solid.Low) / 2 * CabUnits::CmPerM);
			Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetRelativeTransform(FTransform(CabUnits::ToUnreal((Solid.High + Solid.Low) / 2)) * Model->GetRelativeTransform());
			Wall->SetupAttachment(RootComponent);
			Wall->RegisterComponent();
		}
		if (!bItself)
		{
			Standing.Add(Model);
			continue;
		}
		const FBox Around = Mesh->GetBoundingBox();
		UBoxComponent* Whole = NewObject<UBoxComponent>(this, *(TEXT("Whole_") + Name));
		Whole->SetMobility(EComponentMobility::Static);
		Whole->SetBoxExtent(Around.GetExtent());
		Whole->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Whole->SetCollisionObjectType(ECC_WorldStatic);
		Whole->SetCollisionResponseToAllChannels(ECR_Ignore);
		Whole->SetRelativeTransform(FTransform(Around.GetCenter()) * Model->GetRelativeTransform());
		Whole->SetupAttachment(RootComponent);
		Whole->RegisterComponent();
		for (int32 i = 0; i < Model->GetNumMaterials(); ++i)
		{
			UMaterialInterface* Paint = Model->GetMaterial(i);
			if (!Paint || !Paint->GetName().Contains(TEXT("Unsteady"))) { continue; }
			float Power = 1;
			Paint->GetScalarParameterValue(FHashedMaterialParameterInfo(TEXT("GlowPower")), Power);
			Flickering.Add(Model->CreateDynamicMaterialInstance(i, Paint));
			FlickerPower.Add(Power);
		}
		Standing.Add(Model);
	}

	// Light to see them by: a low sun over the shoulder at the start, a sky and a little haze
	UWorld* World = GetWorld();
	if (!World || World->WorldType == EWorldType::Inactive) { return; }
	FActorSpawnParameters Mine;
	Mine.Owner = this;
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-40, -District.StartHeading + 30, 0), Mine))
	{
		Sun->SetMobility(EComponentMobility::Movable);
		if (UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
		{
			Light->SetAtmosphereSunLight(true);
			Light->SetIntensity(8.f);
		}
	}
	if (AActor* Sky = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Mine))
	{
		USkyAtmosphereComponent* Air = NewObject<USkyAtmosphereComponent>(Sky);
		Sky->SetRootComponent(Air);
		Air->RegisterComponent();
	}
	if (ASkyLight* Fill = World->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator, Mine))
	{
		USkyLightComponent* Light = Fill->GetLightComponent();
		Light->SetMobility(EComponentMobility::Movable);
		Light->bRealTimeCapture = true;
		Light->SetIntensity(1.5f);
		Light->RecaptureSky();
	}
	if (APostProcessVolume* Look = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Mine))
	{
		// Almost no daylight finds its way down between the towers. A little comes in anyway, or nobody could fly there
		Look->bUnbound = true;
		Look->Settings.bOverride_LumenSkylightLeaking = true;
		Look->Settings.LumenSkylightLeaking = 0.06f;
	}
	if (AExponentialHeightFog* Haze = World->SpawnActor<AExponentialHeightFog>(CabUnits::ToUnreal(District.Start - FVector(0, 0, 300)), FRotator::ZeroRotator, Mine))
	{
		Haze->GetComponent()->SetFogDensity(0.02f);
		Haze->GetComponent()->SetFogHeightFalloff(0.002f);
		Haze->GetComponent()->SetStartDistance(8000.f); // High up it would lie on the cab itself
	}
	UE_LOG(LogCabGrey, Display, TEXT("Built %d grey blocks"), Count());
}
