#include "CabGreyDistrict.h"

#include "CabContent.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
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
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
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
	// Boxes at least this long belong to the outline of the city, which can always be seen
	constexpr double OutlineM = 40;
	// Rows of windows, which only stand in for the details that real buildings will have
	constexpr double WindowEveryM = 7, WindowHalfM = 0.6, WindowOutM = 0.12, WindowFromHalfM = 4;
	constexpr int32 LitEvery = 5;
	constexpr double ThinkEveryS = 0.1, SayEveryS = 5;

	// The greys of tools/grey_district/model.py, so both look alike
	float Grey(FName Kind)
	{
		static const TMap<FName, float> Greys = { { "tower", .42f }, { "wall", .29f }, { "cover", .24f }, { "ledge", .68f }, { "landmark", .84f }, { "pinch", .19f }, { "ground", .12f } };
		const float* Found = Greys.Find(Kind);
		return Found ? *Found : .42f;
	}

	// Short pieces of a tower too, or what is above them would seem to float
	bool IsOutline(const FCabGreyBlock& Block) { return Block.Kind == "tower" || Block.Half.GetMax() * 2 >= OutlineM; }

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
	Think(DeltaSeconds);
	Work(Loads.BudgetMs);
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

void ACabGreyTowers::PlanLoading(const TArray<FCabGreyBlock>& All)
{
	FString Problem;
	if (!FCabLoadNumbers::Read(*FCabContent::Current(), Loads, Problem))
	{
		UE_LOG(LogCabGrey, Error, TEXT("The city cannot be loaded in parts: %s"), *Problem);
		return;
	}
	Loader = MakeUnique<FCabBlockLoader>(Loads);
	struct FFound { FBox Around = FBox(ForceInit); TMap<FName, TArray<FTransform>> Boxes; };
	TMap<FIntVector, FFound> Simple, Full;
	auto BlockOf = [](const FVector& Place, const FVector& Size) { return FIntVector(FMath::FloorToInt(Place.X / Size.X), FMath::FloorToInt(Place.Y / Size.Y), FMath::FloorToInt(Place.Z / Size.Z)); };
	for (const FCabGreyBlock& One : All)
	{
		if (!IsOutline(One))
		{
			FFound& In = Simple.FindOrAdd(BlockOf(One.Centre, Loads.BlockM * 2));
			In.Around += FBox(One.Centre - FVector(One.Half.Size()), One.Centre + FVector(One.Half.Size()));
			In.Boxes.FindOrAdd(One.Kind).Add(Place(One));
		}
		if (One.Kind != "tower" || FMath::Min(One.Half.X, One.Half.Y) < WindowFromHalfM) { continue; }
		const double Low = One.Centre.Z - One.Half.Z, High = One.Centre.Z + One.Half.Z;
		for (int32 Row = FMath::CeilToInt((Low + WindowEveryM / 2) / WindowEveryM); Row * WindowEveryM < High - WindowEveryM / 2; ++Row)
		{
			FCabGreyBlock Windows = One;
			Windows.Centre.Z = Row * WindowEveryM;
			Windows.Half = FVector(One.Half.X + WindowOutM, One.Half.Y + WindowOutM, WindowHalfM);
			FFound& In = Full.FindOrAdd(BlockOf(Windows.Centre, Loads.BlockM));
			const FVector Reach(FVector2D(One.Half.X, One.Half.Y).Size(), FVector2D(One.Half.X, One.Half.Y).Size(), WindowHalfM);
			In.Around += FBox(Windows.Centre - Reach, Windows.Centre + Reach);
			// Which rows are lit never changes
			const bool bLit = GetTypeHash(FIntVector(FMath::RoundToInt(One.Centre.X), FMath::RoundToInt(One.Centre.Y), Row)) % LitEvery == 0;
			In.Boxes.FindOrAdd(bLit ? "lit" : "glass").Add(Place(Windows));
		}
	}
	for (const TMap<FIntVector, FFound>* Each : { &Simple, &Full })
	{
		for (const TPair<FIntVector, FFound>& One : *Each)
		{
			Loader->Add(One.Value.Around, Each == &Full ? Loads.FullM : Loads.SimpleM);
			TArray<FPiece>& Pieces = Parts.AddDefaulted_GetRef();
			for (const TPair<FName, TArray<FTransform>>& Boxes : One.Value.Boxes) { Pieces.Add({ Boxes.Key, Boxes.Value }); }
		}
	}
	if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
	{
		for (const bool bLit : { false, true })
		{
			UMaterialInstanceDynamic* Glass = UMaterialInstanceDynamic::Create(Paint, this);
			Glass->SetVectorParameterValue(TEXT("Colour"), bLit ? FLinearColor(0.25f, 0.18f, 0.1f) : FLinearColor(0.03f, 0.045f, 0.07f));
			Glass->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.7f, 0.35f));
			// Much weaker than lane lights, which nobody should have to look for
			Glass->SetScalarParameterValue(TEXT("GlowPower"), bLit ? 0.12f : 0.f);
			Paints.Add(bLit ? "lit" : "glass", Glass);
		}
	}
}

void ACabGreyTowers::Think(double Seconds, const FVector* Only)
{
	ThinkInS -= Seconds;
	SaidS += Seconds;
	if (!Loader || ThinkInS > 0) { return; }
	const double Since = ThinkEveryS - ThinkInS;
	ThinkInS = ThinkEveryS;
	TArray<FCabLoadSource> Players;
	if (Only) { Players.Add({ *Only, FVector::ZeroVector }); }
	else
	{
		for (FConstPlayerControllerIterator One = GetWorld()->GetPlayerControllerIterator(); One; ++One)
		{
			const APawn* Pawn = One->IsValid() ? (*One)->GetPawn() : nullptr;
			if (!Pawn) { continue; }
			const FVector Place = CabUnits::FromUnreal(Pawn->GetActorLocation());
			const FVector* Was = WereAt.Find(Pawn);
			// Whoever was put somewhere else did not fly there
			FVector Velocity = Was ? (Place - *Was) / Since : FVector::ZeroVector;
			if (Velocity.Size() > 200) { Velocity = FVector::ZeroVector; }
			WereAt.Add(Pawn, Place);
			Players.Add({ Place, Velocity });
		}
	}
	if (Players.IsEmpty()) { return; }
	Loader->Think(Players);
	if (Loader->Late() > 0) { UE_LOG(LogCabGrey, Log, TEXT("%d parts of the city are late, %d wait"), Loader->Late(), Loader->Waiting()); }
	if (SaidS >= SayEveryS)
	{
		if (LoadedSince + GoneSince > 0) { UE_LOG(LogCabGrey, Log, TEXT("%d parts came and %d went, at most %.1f ms in a frame. %d are there"), LoadedSince, GoneSince, WorstMs, Loader->LoadedCount()); }
		SaidS = WorstMs = 0;
		LoadedSince = GoneSince = 0;
	}
}

void ACabGreyTowers::Work(double MostMs)
{
	if (!Loader || !Loader->Waiting()) { return; }
	const double From = FPlatformTime::Seconds();
	double Ms = 0;
	while (Ms < MostMs)
	{
		const TOptional<FCabBlockLoader::FJob> Job = Loader->Next();
		if (!Job) { break; }
		Do(*Job);
		++(Job->bLoad ? LoadedSince : GoneSince);
		Ms = (FPlatformTime::Seconds() - From) * 1000;
	}
	WorstMs = FMath::Max(WorstMs, Ms);
}

void ACabGreyTowers::Do(const FCabBlockLoader::FJob& Job)
{
	TArray<UInstancedStaticMeshComponent*>& Mine = Shown.FindOrAdd(Job.Part);
	if (!Job.bLoad)
	{
		for (UInstancedStaticMeshComponent* One : Mine)
		{
			One->ClearInstances();
			Spare.FindOrAdd(One->ComponentTags[0]).Add(One);
		}
		Shown.Remove(Job.Part);
		return;
	}
	for (const FPiece& One : Parts[Job.Part])
	{
		TArray<UInstancedStaticMeshComponent*>& Free = Spare.FindOrAdd(One.Kind);
		UInstancedStaticMeshComponent* Boxes = Free.Num() ? Free.Pop(EAllowShrinking::No) : nullptr;
		if (!Boxes)
		{
			Boxes = NewObject<UInstancedStaticMeshComponent>(this);
			Boxes->ComponentTags.Add(One.Kind);
			Boxes->SetMobility(EComponentMobility::Static);
			Boxes->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
			Boxes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			const bool bWindows = One.Kind == "lit" || One.Kind == "glass";
			Boxes->SetCastShadow(!bWindows);
			Boxes->SetAffectDistanceFieldLighting(!bWindows);
			if (const TObjectPtr<UMaterialInterface>* Paint = Paints.Find(One.Kind)) { Boxes->SetMaterial(0, *Paint); }
			Boxes->SetupAttachment(RootComponent);
			Boxes->RegisterComponent();
			Made.Add(Boxes);
		}
		Boxes->AddInstances(One.Boxes, false, true);
		Mine.Add(Boxes);
	}
}

// docs/world/city.md, Day, night and weather: it thickens all the way down, and gets darker. Height decides, so each player sees their own.
static void BuildSmog(UWorld& World, const FActorSpawnParameters& Mine)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto SeeM = [&](const TCHAR* Place) { return Content->Tuning(FString(TEXT("view_distance_m.")) + Place).Get(0); };
	auto TopM = [&](const TCHAR* Layer)
	{
		for (const FCabItem* One : Content->All(TEXT("map/districts/layers")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
			if (One->Id == Layer && One->Fields && One->Fields->TryGetArrayField(TEXT("floors"), Floors) && Floors->Num() == 2) { return (*Floors)[1]->AsNumber() * CabUnits::FloorM; }
		}
		return 0.0;
	};
	const double SumpTop = TopM(TEXT("sump")), ShadeTop = TopM(TEXT("shade")), MiddlesTop = TopM(TEXT("middles")), CityTop = TopM(TEXT("halo"));
	const double AtGround = SeeM(TEXT("sump")), AtSump = SeeM(TEXT("shade_bottom")), AtMiddles = SeeM(TEXT("glassline_bottom"));
	if (SumpTop <= 0 || ShadeTop <= SumpTop || MiddlesTop <= ShadeTop || CityTop <= MiddlesTop || AtGround <= 0 || AtSump <= AtGround || AtMiddles <= AtSump)
	{
		UE_LOG(LogCabGrey, Error, TEXT("There is no smog: a number of view_distance_m or a layer of the map is missing"));
		return;
	}
	// The engine lets 2^-(density / 1000 x ln 2 x cm) of the light through. At the distance somebody can see, a twentieth is left.
	auto DensityFor = [](double M) { return FMath::Log2(20.0) / FMath::Loge(2.0) * 1000 / (M * CabUnits::CmPerM); };
	auto Falloff = [](double Times, double OverM) { return FMath::Log2(Times) * 1000 / (OverM * CabUnits::CmPerM); };
	const double Thins = Falloff(AtMiddles / AtSump, MiddlesTop - SumpTop); // From the bottom of the Glassline to the bottom of the Shade
	const double SumpThins = Falloff(8, SumpTop); // The Sump's own smog lies on the ground, and is almost gone at its top
	// How thick it is somewhere else, so many metres higher
	auto Higher = [](double Density, double Thin, double ByM) { return Density * FMath::Pow(2.0, -Thin / 1000 * ByM * CabUnits::CmPerM); };
	const double Ground = Higher(DensityFor(AtMiddles), Thins, -MiddlesTop);
	// Both are set at the top of the city. The engine takes a camera more than 655 m above either as if it were no higher than that
	if (AExponentialHeightFog* Haze = World.SpawnActor<AExponentialHeightFog>(CabUnits::ToUnreal(FVector(0, 0, CityTop)), FRotator::ZeroRotator, Mine))
	{
		UExponentialHeightFogComponent& Fog = *Haze->GetComponent();
		Fog.SetFogDensity(Higher(DensityFor(AtMiddles), Thins, CityTop - MiddlesTop));
		Fog.SetFogHeightFalloff(Thins);
		FExponentialHeightFogData Low;
		Low.FogDensity = Higher(FMath::Max(0.0, DensityFor(AtGround) - Ground), SumpThins, CityTop);
		Low.FogHeightFalloff = SumpThins;
		Low.FogHeightOffset = 0;
		Fog.SetSecondFogData(Low);
		Fog.SetStartDistance(1500.f); // Never on the cab itself
		Fog.SetFogMaxOpacity(1.f);
		Fog.SetSkyAtmosphereAmbientContributionColorScale(FLinearColor(0.85f, 0.66f, 0.45f)); // Dirt, not sky
	}
	// Darker and browner on the way down
	struct FGloom { double TopM, FadeM; float Exposure; FLinearColor Tint; };
	for (const FGloom& One : { FGloom{ ShadeTop, 400, -0.7f, FLinearColor(0.88f, 0.92f, 0.86f) }, FGloom{ SumpTop, 200, -1.f, FLinearColor(1.f, 0.78f, 0.5f) } })
	{
		AActor* Gloom = World.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Mine);
		if (!Gloom) { continue; }
		constexpr double WideM = 6000, BelowM = 1000;
		// The blend lies outside the box, so the box begins that much lower
		const double Top = One.TopM - One.FadeM;
		UBoxComponent* Room = NewObject<UBoxComponent>(Gloom);
		Room->SetMobility(EComponentMobility::Movable);
		Room->SetBoxExtent(FVector(WideM, WideM, (Top + BelowM) / 2) * CabUnits::CmPerM);
		// The engine measures how far a camera is from its body, so it has one, which stops nothing
		Room->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Room->SetCollisionResponseToAllChannels(ECR_Ignore);
		Room->SetGenerateOverlapEvents(false);
		Gloom->SetRootComponent(Room);
		Room->RegisterComponent();
		Gloom->SetActorLocation(CabUnits::ToUnreal(FVector(0, 0, (Top - BelowM) / 2)));
		UPostProcessComponent* Look = NewObject<UPostProcessComponent>(Gloom);
		Look->bUnbound = false;
		Look->BlendRadius = One.FadeM * CabUnits::CmPerM;
		Look->Priority = One.TopM < ShadeTop ? 2 : 1;
		Look->Settings.bOverride_AutoExposureBias = true;
		Look->Settings.AutoExposureBias = One.Exposure;
		Look->Settings.bOverride_SceneColorTint = true;
		Look->Settings.SceneColorTint = One.Tint;
		Look->SetupAttachment(Room);
		Look->RegisterComponent();
	}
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
	PlanLoading(All);
	for (const FCabGreyBlock& Block : All)
	{
		// Small boxes are only felt here. They are seen when they are loaded
		const bool bSmall = Loader && !IsOutline(Block);
		const FName Kind = bSmall ? FName(TEXT("felt")) : Block.Kind;
		TObjectPtr<UInstancedStaticMeshComponent>& Boxes = ByKind.FindOrAdd(Kind);
		if (!Boxes)
		{
			Boxes = NewObject<UInstancedStaticMeshComponent>(this, *(TEXT("Grey_") + Kind.ToString()));
			Boxes->SetMobility(EComponentMobility::Static);
			Boxes->SetStaticMesh(Cube);
			Boxes->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			if (Plain)
			{
				UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Plain, this);
				const float Shade = Grey(Block.Kind);
				Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(Shade, Shade, Shade));
				Boxes->SetMaterial(0, Paint);
				if (!bSmall) { Paints.Add(Kind, Paint); }
			}
			if (bSmall) { Boxes->SetVisibility(false); }
			Boxes->SetupAttachment(RootComponent);
			Boxes->RegisterComponent();
		}
		Places.FindOrAdd(Kind).Add(Place(Block));
	}

	for (const TPair<FName, TArray<FTransform>>& One : Places) { ByKind[One.Key]->AddInstances(One.Value, false, true); }
	// All that can be seen from the start, before anybody plays
	if (Loader)
	{
		for (const FCabGreyBlock& Block : All)
		{
			if (!Plain || Paints.Contains(Block.Kind)) { continue; }
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Plain, this);
			const float Shade = Grey(Block.Kind);
			Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(Shade, Shade, Shade));
			Paints.Add(Block.Kind, Paint);
		}
		Think(ThinkEveryS, &District.Start);
		Work(1e9);
		UE_LOG(LogCabGrey, Display, TEXT("The city is in %d parts, %d of them loaded"), Loader->Count(), Loader->LoadedCount());
	}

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
	BuildSmog(*World, Mine);
	UE_LOG(LogCabGrey, Display, TEXT("Built %d grey blocks"), Count());
}
