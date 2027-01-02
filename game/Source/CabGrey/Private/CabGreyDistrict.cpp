#include "CabGreyDistrict.h"

#include "CabContent.h"
#include "CabSofter.h"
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
#include "Engine/Texture2D.h"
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
	constexpr int32 WallFloats = 4;
	constexpr int32 BoardFloats = 5; // The last is its number, for the table that says since when the police use it
	constexpr int32 TableWide = 64; // As in M_Board
	constexpr int32 MostMaking = 6; // Parts of the city that are worked out at the same time
	constexpr double ThinkEveryS = 0.1, SayEveryS = 5;

	// The greys of tools/grey_district/model.py, so both look alike
	float Grey(FName Kind)
	{
		static const TMap<FName, float> Greys = { { "tower", .42f }, { "wall", .29f }, { "cover", .24f }, { "ledge", .68f }, { "landmark", .84f }, { "pinch", .19f }, { "ground", .12f } };
		const float* Found = Greys.Find(Kind);
		return Found ? *Found : .42f;
	}

	// Short pieces of a tower too, or what is above them would seem to float
	bool IsOutline(const FCabGreyBlock& Block) { return Block.Kind == "tower" || Block.Kind == "park" || Block.Half.GetMax() * 2 >= OutlineM; }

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
		Flickering[i]->SetScalarParameterValue(TEXT("GlowPower"), FlickerPower[i] * (Bad > 0.15 && !CabSofter::Lights() ? FMath::GetMappedRangeValueClamped(FVector2D(-0.4, 0.4), FVector2D(0.25, 1.0), Quick) : 1.0));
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
	struct FFound { FBox Around = FBox(ForceInit); TMap<FName, FPiece> Pieces; };
	TMap<FIntVector, FFound> Simple;
	TSet<FIntVector> Full;
	auto BlockOf = [](const FVector& Place, const FVector& Size) { return FIntVector(FMath::FloorToInt(Place.X / Size.X), FMath::FloorToInt(Place.Y / Size.Y), FMath::FloorToInt(Place.Z / Size.Z)); };
	for (const FCabGreyBlock& One : All)
	{
		if (!IsOutline(One))
		{
			FFound& In = Simple.FindOrAdd(BlockOf(One.Centre, Loads.BlockM * 4));
			In.Around += FBox(One.Centre - FVector(One.Half.Size()), One.Centre + FVector(One.Half.Size()));
			FPiece& Piece = In.Pieces.FindOrAdd(One.Kind);
			Piece.Kind = One.Kind;
			Piece.Boxes.Add(Place(One));
			Piece.Data.Append(FCabCityLook::WallData(One));
		}
		if (One.Kind != "tower") { continue; }
		const double Turn = FMath::DegreesToRadians(One.Yaw), C = FMath::Abs(FMath::Cos(Turn)), S = FMath::Abs(FMath::Sin(Turn));
		const FVector Reach(One.Half.X * C + One.Half.Y * S, One.Half.X * S + One.Half.Y * C, One.Half.Z);
		const FIntVector From = BlockOf(One.Centre - Reach, Loads.BlockM), To = BlockOf(One.Centre + Reach, Loads.BlockM);
		for (int32 X = From.X; X <= To.X; ++X) { for (int32 Y = From.Y; Y <= To.Y; ++Y) { for (int32 Z = From.Z; Z <= To.Z; ++Z) { Full.Add(FIntVector(X, Y, Z)); } } }
	}
	for (const TPair<FIntVector, FFound>& One : Simple)
	{
		Loader->Add(One.Value.Around, Loads.SimpleM);
		TArray<FPiece>& Pieces = Parts.AddDefaulted_GetRef();
		for (const TPair<FName, FPiece>& Piece : One.Value.Pieces) { Pieces.Add(Piece.Value); }
	}
	FCabCityLookNumbers Looks;
	if (!FCabCityLookNumbers::Read(*FCabContent::Current(), Looks, Problem))
	{
		UE_LOG(LogCabGrey, Error, TEXT("The walls stay bare: %s"), *Problem);
		return;
	}
	Look = MakeShared<const FCabCityLook>(Looks, All);
	for (const FIntVector& One : Full)
	{
		const FBox Around(FVector(One) * Loads.BlockM, FVector(One + FIntVector(1)) * Loads.BlockM);
		Details.Add(Loader->Add(Around, Loads.FullM), Around);
	}
	HangBoards();
	GrowGreenery();
}

void ACabGreyTowers::SetWanted(int32 Board, bool bOn)
{
	if (!WantedTable || !BoardAt.IsValidIndex(Board)) { return; }
	const float Now = FMath::Max(0.01f, float(GetWorld()->GetTimeSeconds()));
	// The paint reads it from a table. A change of the billboards themselves makes Unreal do the light of the whole city anew, 150 ms each time
	FUpdateTextureRegion2D* Where = new FUpdateTextureRegion2D(Board % TableWide, Board / TableWide, 0, 0, 1, 1);
	float* What = new float(bOn ? Now : -Now);
	WantedTable->UpdateTextureRegions(0, 1, Where, sizeof(float), sizeof(float), reinterpret_cast<uint8*>(What), [](uint8* Data, const FUpdateTextureRegion2D* Region)
	{
		delete reinterpret_cast<float*>(Data);
		delete Region;
	});
}

void ACabGreyTowers::SetWantedPicture(UTexture* Paint, UTexture* Way, const FVector& Light)
{
	TSet<FName> Kinds;
	for (const TPair<FName, int32>& One : BoardAt) { Kinds.Add(One.Key); }
	for (const FName Kind : Kinds)
	{
		UInstancedStaticMeshComponent* Sheets = Boards.FindRef(Kind);
		UMaterialInstanceDynamic* Its = Sheets ? Cast<UMaterialInstanceDynamic>(Sheets->GetMaterial(0)) : nullptr;
		if (Sheets && !Its) { Its = Sheets->CreateDynamicMaterialInstance(0); }
		if (!Its) { continue; }
		Its->SetTextureParameterValue(TEXT("CabPaint"), Paint);
		Its->SetTextureParameterValue(TEXT("CabWay"), Way);
		Its->SetVectorParameterValue(TEXT("CabLight"), FLinearColor(Light));
	}
}

// Every billboard is always there, because they can be seen from far away.
void ACabGreyTowers::HangBoards()
{
	UStaticMesh* Sheet = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	FCabCityLookNumbers Looks;
	FString Problem;
	if (!Sheet || !Cube || !FCabCityLookNumbers::Read(*FCabContent::Current(), Looks, Problem)) { return; }
	TMap<FName, FPiece> All;
	All.Add(NAME_None);
	for (const FCabBillboard& One : Look->Billboards())
	{
		const FTransform Front(FRotator(0, -One.Yaw, 0), CabUnits::ToUnreal(One.Place));
		// The sheet lies flat, with the top of its picture towards minus Y
		FPiece& Piece = All.FindOrAdd(Looks.Adverts[One.Advert].Id);
		BoardAt.Add({ Looks.Adverts[One.Advert].Id, Piece.Boxes.Num() });
		Piece.Boxes.Add(FTransform(FRotationMatrix::MakeFromXZ(FVector(0, -1, 0), FVector(1, 0, 0)).ToQuat(), FVector::ZeroVector, FVector(One.WideM, One.HighM, 1)) * Front);
		Piece.Data.Append({ float(One.State), One.Seed, float(One.WideM), float(One.HighM), float(BoardAt.Num() - 1) });
		// Its case reaches back to the wall
		constexpr double DeepM = 1.05, RimM = 0.35;
		All[NAME_None].Boxes.Add(FTransform(FQuat::Identity, FVector(-DeepM / 2 - 0.04, 0, 0) * CabUnits::CmPerM, FVector(DeepM, One.WideM + RimM * 2, One.HighM + RimM * 2)) * Front);
	}
	WantedTable = UTexture2D::CreateTransient(TableWide, FMath::Max(1, FMath::DivideAndRoundUp(BoardAt.Num(), TableWide)), PF_R32_FLOAT);
	WantedTable->SRGB = false;
	WantedTable->Filter = TF_Nearest;
	FTexture2DMipMap& Level = WantedTable->GetPlatformData()->Mips[0];
	FMemory::Memzero(Level.BulkData.Lock(LOCK_READ_WRITE), Level.BulkData.GetBulkDataSize());
	Level.BulkData.Unlock();
	WantedTable->UpdateResource();
	for (const TPair<FName, FPiece>& One : All)
	{
		const bool bCase = One.Key.IsNone();
		UMaterialInterface* Paint = nullptr;
		if (bCase)
		{
			if (UMaterialInterface* Metal = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_CityPiece.M_CityPiece")))
			{
				UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Metal, this);
				Dark->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.035f, 0.04f, 0.045f));
				Paint = Dark;
			}
		}
		else { Paint = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/City/Boards/MI_%s.MI_%s"), *One.Key.ToString(), *One.Key.ToString())); }
		if (!Paint) { UE_LOG(LogCabGrey, Error, TEXT("There is no picture for the billboard %s"), *One.Key.ToString()); continue; }
		UInstancedStaticMeshComponent* Sheets = NewObject<UInstancedStaticMeshComponent>(this);
		Sheets->SetMobility(EComponentMobility::Static);
		// The wanted pictures need a paint that can change. Changed only when the chase begins, all of the city would wait for it
		if (!bCase)
		{
			UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Paint, this);
			Own->SetTextureParameterValue(TEXT("WantedTable"), WantedTable);
			Paint = Own;
		}
		Sheets->SetStaticMesh(bCase ? Cube : Sheet);
		Sheets->SetMaterial(0, Paint);
		Sheets->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sheets->SetCastShadow(false);
		Sheets->SetNumCustomDataFloats(bCase ? 0 : BoardFloats);
		Sheets->SetupAttachment(RootComponent);
		Sheets->RegisterComponent();
		Sheets->AddInstances(One.Value.Boxes, false, true);
		if (!bCase) { Sheets->SetCustomData(0, One.Value.Boxes.Num() - 1, One.Value.Data); }
		Boards.Add(One.Key, Sheets);
	}
	UE_LOG(LogCabGrey, Display, TEXT("%d billboards"), Look->Billboards().Num());

	// The murals to collect are paint on the wall itself
	UMaterialInterface* Mural = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Mural.M_Mural"));
	if (!Mural) { UE_LOG(LogCabGrey, Error, TEXT("There is no paint for the murals")); return; }
	UInstancedStaticMeshComponent* Walls = NewObject<UInstancedStaticMeshComponent>(this);
	Walls->SetMobility(EComponentMobility::Static);
	Walls->SetStaticMesh(Sheet);
	Walls->SetMaterial(0, Mural);
	Walls->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Walls->SetCastShadow(false);
	Walls->SetNumCustomDataFloats(1);
	Walls->SetupAttachment(RootComponent);
	Walls->RegisterComponent();
	for (const FCabCityLookNumbers::FMural& One : Looks.Murals)
	{
		const FTransform Front(FRotator(0, -One.Yaw, 0), CabUnits::ToUnreal(One.Place));
		const int32 Its = Walls->AddInstance(FTransform(FRotationMatrix::MakeFromXZ(FVector(0, -1, 0), FVector(1, 0, 0)).ToQuat(), FVector::ZeroVector, FVector(Looks.MuralM, Looks.MuralM, 1)) * Front, true);
		Walls->SetCustomDataValue(Its, 0, One.Picture);
	}
	Boards.Add("murals", Walls);
}

// Always there as well: a park is something to steer by from far away
void ACabGreyTowers::GrowGreenery()
{
	int32 Count = 0;
	for (const TPair<FName, TArray<FTransform>>& One : Look->Greenery())
	{
		const bool bLawn = One.Key == "lawn";
		const FString Name = One.Key.ToString();
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, bLawn ? TEXT("/Engine/BasicShapes/Cube.Cube") : *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabGrey, Error, TEXT("There is no plant called %s"), *Name); continue; }
		UInstancedStaticMeshComponent* Its = NewObject<UInstancedStaticMeshComponent>(this);
		Its->SetMobility(EComponentMobility::Static);
		Its->SetStaticMesh(Mesh);
		Its->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Its->SetAffectDistanceFieldLighting(false);
		if (bLawn)
		{
			Its->SetNumCustomDataFloats(WallFloats);
			Its->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Park.M_Park")));
		}
		Its->SetupAttachment(RootComponent);
		Its->RegisterComponent();
		Its->AddInstances(One.Value, false, true);
		if (bLawn)
		{
			TArray<float> Data;
			for (const FTransform& Box : One.Value) { Data.Append({ float(Box.GetScale3D().X), float(Box.GetScale3D().Y), 0.f, 0.f }); }
			Its->SetCustomData(0, One.Value.Num() - 1, Data, true);
		}
		Boards.Add(One.Key, Its);
		Count += One.Value.Num();
	}
	// The crowns of trees. Nobody sees through them, and everybody flies through them
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double Wide = Content->Tuning(TEXT("greenery.cover.crown_wide")).Get(0), From = Content->Tuning(TEXT("greenery.cover.crown_from")).Get(0);
	TArray<FTransform> Crowns;
	for (const TPair<FName, TObjectPtr<UInstancedStaticMeshComponent>>& One : Boards)
	{
		if (!Look->Tuned().Layers.ContainsByPredicate([&](const FCabLayerLook& Layer) { return Layer.Trees.ContainsByPredicate([&](const TPair<FName, double>& Tree) { return Tree.Key == One.Key; }); })) { continue; }
		const FBox Tree = One.Value->GetStaticMesh()->GetBoundingBox();
		const FVector Size = Tree.GetSize(), Crown(Size.X * Wide, Size.Y * Wide, Size.Z * (1 - From));
		const FVector Middle(Tree.GetCenter().X, Tree.GetCenter().Y, Tree.Max.Z - Crown.Z / 2);
		for (int32 i = 0; i < One.Value->GetInstanceCount(); ++i)
		{
			FTransform At;
			One.Value->GetInstanceTransform(i, At, true);
			Crowns.Add(FTransform(FQuat::Identity, Middle, Crown / CabUnits::CmPerM) * At);
		}
	}
	UInstancedStaticMeshComponent* Cover = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Crowns"));
	Cover->ComponentTags.Add(CabGreyTags::Crown);
	Cover->SetMobility(EComponentMobility::Static);
	Cover->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Cover->SetVisibility(false);
	Cover->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Cover->SetCollisionObjectType(ECC_Destructible); // Not a building for whoever looks for a way
	Cover->SetCollisionResponseToAllChannels(ECR_Ignore);
	Cover->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Cover->SetCanEverAffectNavigation(false);
	Cover->SetupAttachment(RootComponent);
	Cover->RegisterComponent();
	Cover->AddInstances(Crowns, false, true);
	Boards.Add(CabGreyTags::Crown, Cover);
	UE_LOG(LogCabGrey, Display, TEXT("%d plants, benches and lamps in parks and on roofs"), Count);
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
	if (!Loader) { return; }
	const double From = FPlatformTime::Seconds();
	const bool bAtOnce = MostMs > 1000;
	auto Ms = [&] { return (FPlatformTime::Seconds() - From) * 1000; };
	double Spent = 0;
	do
	{
		// What another thread has worked out goes up, one kind of piece at a time
		if (Ready.Num())
		{
			const TPair<int32, FPiece> One = Ready.Pop(EAllowShrinking::No);
			if (UInstancedStaticMeshComponent* Its = Show(One.Key, One.Value)) { Shown.FindOrAdd(One.Key).Add(Its); }
			continue;
		}
		const int32 Done = Making.IndexOfByPredicate([&](const FMaking& One) { return bAtOnce || One.Task.IsCompleted(); });
		if (Done != INDEX_NONE)
		{
			FMaking One = Making[Done];
			Making.RemoveAt(Done);
			One.Task.Wait();
			if (One.Part != INDEX_NONE) { for (TPair<FName, TArray<FTransform>>& Piece : One.Task.GetResult()) { Ready.Emplace(One.Part, FPiece{ Piece.Key, MoveTemp(Piece.Value), {} }); } }
			continue;
		}
		if (Making.Num() >= MostMaking) { break; }
		const TOptional<FCabBlockLoader::FJob> Job = Loader->Next();
		if (!Job) { break; }
		Do(*Job);
		++(Job->bLoad ? LoadedSince : GoneSince);
	}
	while ((Spent = Ms()) < MostMs);
	WorstMs = FMath::Max(WorstMs, Ms());
}

UInstancedStaticMeshComponent* ACabGreyTowers::Show(int32 Part, const FPiece& Piece)
{
	const bool bWall = Piece.Data.Num() > 0;
	TArray<UInstancedStaticMeshComponent*>& Free = Spare.FindOrAdd(Piece.Kind);
	UInstancedStaticMeshComponent* Boxes = Free.Num() ? Free.Pop(EAllowShrinking::No) : nullptr;
	if (!Boxes)
	{
		TObjectPtr<UStaticMesh>& Mesh = Meshes.FindOrAdd(Piece.Kind);
		if (!Mesh)
		{
			const FString Name = Piece.Kind.ToString();
			// Wrecks are the vehicles that still fly higher up
			if (bWall) { Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")); }
			else { for (const TCHAR* In : { TEXT("City/Pieces"), TEXT("Vehicles/Traffic") }) { if (!Mesh) { Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/%s/%s/SM_%s.SM_%s"), In, *Name, *Name, *Name), nullptr, LOAD_Quiet | LOAD_NoWarn); } } }
			if (!Mesh)
			{
				if (!Missed.Contains(Piece.Kind)) { UE_LOG(LogCabGrey, Error, TEXT("There is no piece of the city called %s"), *Name); }
				Missed.Add(Piece.Kind);
				return nullptr;
			}
		}
		Boxes = NewObject<UInstancedStaticMeshComponent>(this);
		Boxes->ComponentTags.Add(Piece.Kind);
		Boxes->SetMobility(EComponentMobility::Static);
		Boxes->SetStaticMesh(Mesh);
		Boxes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (bWall)
		{
			Boxes->SetNumCustomDataFloats(WallFloats);
			if (const TObjectPtr<UMaterialInterface>* Paint = Paints.Find(Piece.Kind)) { Boxes->SetMaterial(0, *Paint); }
		}
		else
		{
			Boxes->SetAffectDistanceFieldLighting(false);
			// Small parts on a white wall under a high sun would draw long dark smears down it
			const TSharedPtr<FJsonValue> Flat = FCabContent::Current()->Value(TEXT("tuning"), TEXT("city_look.no_shadow"));
			const TArray<TSharedPtr<FJsonValue>>* Names = nullptr;
			if (Flat && Flat->TryGetArray(Names) && Names->ContainsByPredicate([&](const TSharedPtr<FJsonValue>& One) { return FName(One->AsString()) == Piece.Kind; })) { Boxes->SetCastShadow(false); }
		}
		Boxes->SetupAttachment(RootComponent);
		Boxes->RegisterComponent();
		Made.Add(Boxes);
	}
	Boxes->AddInstances(Piece.Boxes, false, true);
	if (bWall) { Boxes->SetCustomData(0, Piece.Boxes.Num() - 1, Piece.Data, true); }
	return Boxes;
}

void ACabGreyTowers::Do(const FCabBlockLoader::FJob& Job)
{
	if (!Job.bLoad)
	{
		for (FMaking& One : Making) { if (One.Part == Job.Part) { One.Part = INDEX_NONE; } }
		Ready.RemoveAll([&](const TPair<int32, FPiece>& One) { return One.Key == Job.Part; });
		for (UInstancedStaticMeshComponent* One : Shown.FindOrAdd(Job.Part))
		{
			One->ClearInstances();
			Spare.FindOrAdd(One->ComponentTags[0]).Add(One);
		}
		Shown.Remove(Job.Part);
		return;
	}
	if (const FBox* Around = Details.Find(Job.Part))
	{
		Making.Add({ Job.Part, UE::Tasks::Launch(TEXT("CabCityLook"), [Its = Look, Box = *Around] { return Its->PiecesIn(Box); }) });
		return;
	}
	for (const FPiece& One : Parts[Job.Part]) { if (UInstancedStaticMeshComponent* Its = Show(Job.Part, One)) { Shown.FindOrAdd(Job.Part).Add(Its); } }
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
		if (One.TopM < ShadeTop)
		{
			// So little daylight gets here that the ground would be black. This is the glow of the whole city above, in the smog
			Look->Settings.bOverride_LumenSkylightLeaking = true;
			Look->Settings.LumenSkylightLeaking = 0.2f;
		}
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
	FCabCityLook::PaintAlike(All);
	// Where two boxes share a wall both would be drawn, and it flickers. Each is a little thicker than the next, by up to 6 cm
	for (int32 i = 0; i < All.Num(); ++i) { if (All[i].Kind != "ground") { All[i].Half += FVector(0.06 * FMath::Frac(i * 0.6180339887)); } }
	TMap<FName, TArray<FTransform>> Places;
	TMap<FName, TArray<float>> Data;
	UMaterialInterface* WallLook = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Wall.M_Wall"));
	UMaterialInterface* GroundLook = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Ground.M_Ground"));
	if (!WallLook || !GroundLook) { UE_LOG(LogCabGrey, Error, TEXT("The walls or the ground have no material. Run game/tools/import_city.sh")); }
	// Landmarks without a model stay plain, so that nobody takes them for finished
	auto PaintFor = [&](FName Kind) -> UMaterialInterface*
	{
		if (Kind == "ground" && GroundLook) { return GroundLook; }
		if (Kind == "park") { if (UMaterialInterface* Park = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Park.M_Park"))) { return Park; } }
		if (Kind != "landmark" && WallLook) { return WallLook; }
		if (!Plain) { return nullptr; }
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Plain, this);
		const float Shade = Grey(Kind);
		Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(Shade, Shade, Shade));
		return Paint;
	};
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
			if (!Paints.Contains(Block.Kind)) { Paints.Add(Block.Kind, PaintFor(Block.Kind)); }
			Boxes->SetMaterial(0, Paints[Block.Kind]);
			Boxes->SetNumCustomDataFloats(WallFloats);
			if (bSmall) { Boxes->SetVisibility(false); }
			Boxes->SetupAttachment(RootComponent);
			Boxes->RegisterComponent();
		}
		Places.FindOrAdd(Kind).Add(Place(Block));
		Data.FindOrAdd(Kind).Append(FCabCityLook::WallData(Block));
	}

	for (const TPair<FName, TArray<FTransform>>& One : Places) 
	{
		ByKind[One.Key]->AddInstances(One.Value, false, true);
		ByKind[One.Key]->SetCustomData(0, One.Value.Num() - 1, Data[One.Key], true);
	}
	// All that can be seen from the start, before anybody plays
	if (Loader)
	{
		for (const FCabGreyBlock& Block : All) { if (!Paints.Contains(Block.Kind)) { Paints.Add(Block.Kind, PaintFor(Block.Kind)); } }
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
		Light->MarkRenderStateDirty(); // Or it never takes its picture, and without bounced light every shadow is black
		Light->SetIntensity(1.5f);
		Light->RecaptureSky();
	}
	if (APostProcessVolume* Air = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Mine))
	{
		// Almost no daylight finds its way down between the towers. A little comes in anyway, or nobody could fly there
		Air->bUnbound = true;
		Air->Settings.bOverride_LumenSkylightLeaking = true;
		Air->Settings.LumenSkylightLeaking = 0.06f;
	}
	BuildSmog(*World, Mine);
	UE_LOG(LogCabGrey, Display, TEXT("Built %d grey blocks"), Count());
}
		// One eye for dark streets and for sunlight on the cab: what is much brighter than the rest keeps its colour instead of turning white
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		Air->Settings.bOverride_LocalExposureHighlightContrastScale = Air->Settings.bOverride_LocalExposureShadowContrastScale = true;
		Air->Settings.LocalExposureHighlightContrastScale = Content->Tuning(TEXT("picture.highlights")).Get(1);
		Air->Settings.LocalExposureShadowContrastScale = Content->Tuning(TEXT("picture.shadows")).Get(1);
