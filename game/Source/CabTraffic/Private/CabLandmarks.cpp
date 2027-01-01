#include "CabLandmarks.h"

#include "CabChute.h"
#include "CabMoving.h"
#include "CabPawn.h"

#include "CabContent.h"
#include "CabGaps.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabLandmarks, Log, All);

ACabLandmarks::ACabLandmarks()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Until there is something that moves
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

double ACabLandmarks::FreeBelow(const FVector& PlaceM, double Ms) const
{
	double Least = UE_DOUBLE_BIG_NUMBER;
	for (const ACabChute* One : Chutes) { Least = FMath::Min(Least, One->FreeBelow(PlaceM, Ms)); }
	return Least;
}

void ACabLandmarks::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const double Was = HeartS;
	if (BeatS > 0) { HeartS = FMath::Fmod(HeartS + DeltaSeconds, BeatS); }
	for (FHeard& One : Sounds)
	{
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			ACabPawn* Who = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
			const double AwayM = Who ? FVector::Dist(Who->GetActorLocation(), One.At) / CabUnits::CmPerM : FarM;
			bNear |= AwayM < FarM;
			// Its beat is felt more than heard
			if (Who && One.Kind == "heart" && HeartS < Was && AwayM < FarM) { Who->Rumble().Tap("heart", 1 - AwayM / FarM); }
		}
		if (!bNear || One.Voice.Share <= 0) { One.Loop.Stop(); continue; }
		if (!One.Loop.Sounds() && One.Kind == "heart") { One.Voice.Begin(HeartS); }
		One.Loop.Feed(One.Loud, [&](TArrayView<int16> Out) { One.Voice.Make(Out, One.Kind); });
	}
	if (!Wheel || !Crosshead || BeatS <= 0) { return; }
	const double Turn = HeartS / BeatS * 360;
	Wheel->SetRelativeRotation(FRotator(-Turn, 0, 0));
	Crosshead->SetRelativeLocation(FVector(0, 0, -StrokeM * FMath::Sin(FMath::DegreesToRadians(Turn)) * CabUnits::CmPerM));
}

TOptional<FVector> ACabLandmarks::MiddleOf(const FString& Model, const TArray<double>& Slot) const
{
	const FTransform* Its = Stands.Find(Model);
	return Its && Slot.Num() == 5 ? CabUnits::ToMetres(Its->TransformPosition(FVector(Slot[0], -Slot[1], Slot[2]) * CabUnits::CmPerM)) : TOptional<FVector>();
}

// Slot is the middle, as the model is made, then how wide along its X, and how high
bool ACabLandmarks::Through(const FString& Model, const FVector& FromM, const FVector& ToM, const TArray<double>& Slot) const
{
	const FTransform* Its = Stands.Find(Model);
	if (!Its || Slot.Num() != 5) { return false; }
	auto Seen = [&](const FVector& M)
	{
		const FVector At = Its->InverseTransformPosition(CabUnits::ToUnreal(M)) / CabUnits::CmPerM;
		return FVector(-At.Y - Slot[1], At.X - Slot[0], At.Z - Slot[2]);
	};
	return CabGaps::ThroughSlot(Seen(FromM), Seen(ToM), Slot[3], Slot[4]);
}

void ACabLandmarks::Build()
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (!Cube || !Paint || !FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/landmarks.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root)
	{
		UE_LOG(LogCabLandmarks, Error, TEXT("There are no landmarks: Grey/landmarks.json or a material is missing"));
		return;
	}
	// The platforms of the trams are made of the same parts
	TArray<TSharedPtr<FJsonObject>> Files = { Root };
	TSharedPtr<FJsonObject> Ends;
	if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/platforms.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Ends) && Ends) { Files.Add(Ends); }
	else { UE_LOG(LogCabLandmarks, Error, TEXT("There are no tram platforms: Grey/platforms.json is missing")); }
	auto Rows = [&](const TCHAR* Name)
	{
		TArray<TSharedPtr<FJsonValue>> Out;
		for (const TSharedPtr<FJsonObject>& One : Files) { Out.Append(One->GetArrayField(Name)); }
		return Out;
	};
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double PeopleFarM = Content->Tuning(TEXT("dropoffs.people_far_m")).Get(0), PiecesFarM = Content->Tuning(TEXT("dropoffs.far_m")).Get(0);
	auto Number = [](const TArray<TSharedPtr<FJsonValue>>& Row, int32 i) { return Row[i]->AsNumber(); };
	auto At = [&](const TArray<TSharedPtr<FJsonValue>>& Row, int32 i) { return CabUnits::ToUnreal(FVector(Number(Row, i), Number(Row, i + 1), Number(Row, i + 2))); };
	auto Many = [&](const FString& Name, UStaticMesh* Mesh, const TArray<FTransform>& Where, double CullM)
	{
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		All->SetStaticMesh(Mesh);
		All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		All->SetCanEverAffectNavigation(false);
		if (CullM > 0) { All->SetCullDistances(CullM * 0.85 * CabUnits::CmPerM, CullM * CabUnits::CmPerM); }
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(Where, false, true);
		return All;
	};
	auto Lit = [&](const FLinearColor& Colour, float Power)
	{
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Paint, this);
		Made->SetVectorParameterValue(TEXT("Colour"), Power > 0 ? FLinearColor::Black : Colour);
		Made->SetVectorParameterValue(TEXT("Glow"), Power > 0 ? Colour : FLinearColor::Black);
		Made->SetScalarParameterValue(TEXT("GlowPower"), Power);
		return Made;
	};

	int32 Models = 0;
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("models")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FString Name = Row[0]->AsString();
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabLandmarks, Error, TEXT("The model of %s was not found"), *Name); continue; }
		UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(this, *Name);
		Model->SetStaticMesh(Mesh);
		// Lanterns give way
		const bool bSolid = Mesh->GetBodySetup() && Mesh->GetBodySetup()->CollisionTraceFlag == CTF_UseComplexAsSimple;
		Model->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		if (bSolid) { Model->SetCollisionObjectType(ECC_WorldDynamic); }
		Model->SetupAttachment(RootComponent);
		Model->SetWorldTransform(FTransform(FRotator(0, -Number(Row, 4), 0), At(Row, 1), FVector(Number(Row, 5))));
		Model->RegisterComponent();
		Stands.Add(Name, Model->GetComponentTransform());
		++Models;
		if (!bSolid) { continue; }
		// Cabs fly between its parts. Whoever looks for a way, such as the GPS, sees a plain box, which is much quicker
		const FBox Around = Mesh->GetBoundingBox();
		UBoxComponent* Whole = NewObject<UBoxComponent>(this, *(TEXT("Whole_") + Name));
		Whole->SetBoxExtent(Around.GetExtent());
		Whole->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Whole->SetCollisionObjectType(ECC_WorldStatic);
		Whole->SetCollisionResponseToAllChannels(ECR_Ignore);
		Whole->SetupAttachment(RootComponent);
		Whole->SetWorldTransform(FTransform(Around.GetCenter()) * Model->GetComponentTransform());
		Whole->RegisterComponent();
	}

	// The chutes, the Big Pipe and the Dead Letter Drain: many pieces that lean, solid, and flown inside
	TMap<FString, TArray<FTransform>> Pipes;
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("pipes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FVector Side(Number(Row, 4), -Number(Row, 5), Number(Row, 6)), Up(Number(Row, 7), -Number(Row, 8), Number(Row, 9));
		Pipes.FindOrAdd(Row[0]->AsString()).Add(FTransform(FRotationMatrix::MakeFromXZ(Side, Up).ToQuat(), At(Row, 1)));
	}
	for (const TPair<FString, TArray<FTransform>>& One : Pipes)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabLandmarks, Error, TEXT("The model of %s was not found"), *One.Key); continue; }
		UInstancedStaticMeshComponent* All = Many(TEXT("Pipe_") + One.Key, Mesh, One.Value, 0);
		if (One.Key == TEXT("duct") || One.Key == TEXT("rim") || One.Key == TEXT("press") || One.Key == TEXT("linen") || One.Key.EndsWith(TEXT("_mail")) || One.Key.EndsWith(TEXT("_wet"))) { continue; } // The walls stand for them, and letters and water give way
		All->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		All->SetCollisionObjectType(ECC_WorldDynamic);
	}
	// Each chute moves by itself. Its rim and its press come in the same order
	const TArray<FTransform>* Rims = Pipes.Find(TEXT("rim")), * Presses = Pipes.Find(TEXT("press"));
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("chutes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const int32 Its = Chutes.Num();
		if (!Rims || !Presses || !Rims->IsValidIndex(Its) || !Presses->IsValidIndex(Its)) { UE_LOG(LogCabLandmarks, Error, TEXT("A chute has no rim or no press")); break; }
		ACabChute* Chute = GetWorld()->SpawnActor<ACabChute>();
		const FVector Low(Number(Row, 1), Number(Row, 2), Number(Row, 3)), Bell(Number(Row, 4), Number(Row, 5), Number(Row, 6));
		Chute->Build((*Rims)[Its], (*Presses)[Its], Low, Bell, FMath::RoundToInt32(Number(Row, 0)), Its);
		Chutes.Add(Chute);
	}
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("walls")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FVector Side(Number(Row, 3), -Number(Row, 4), Number(Row, 5)), Up(Number(Row, 6), -Number(Row, 7), Number(Row, 8));
		UBoxComponent* Wall = NewObject<UBoxComponent>(this);
		Wall->SetBoxExtent(FVector(Number(Row, 9), Number(Row, 10), Number(Row, 11)) * CabUnits::CmPerM);
		Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Wall->SetCollisionObjectType(ECC_WorldDynamic);
		Wall->SetupAttachment(RootComponent);
		Wall->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Side, Up).ToQuat(), At(Row, 0)));
		Wall->RegisterComponent();
	}

	if (const FTransform* Heart = Stands.Find(TEXT("heart")))
	{
		BeatS = Content->Tuning(TEXT("heart.beat_s")).Get(0), StrokeM = Content->Tuning(TEXT("heart.stroke_m")).Get(0);
		USceneComponent* Middle = NewObject<USceneComponent>(this, TEXT("HeartMiddle"));
		Middle->SetupAttachment(RootComponent);
		Middle->SetWorldTransform(*Heart);
		Middle->RegisterComponent();
		auto Part = [&](const TCHAR* Name)
		{
			UStaticMeshComponent* Its = NewObject<UStaticMeshComponent>(this, Name);
			Its->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), Name, Name, Name)));
			Its->SetCollisionEnabled(ECollisionEnabled::NoCollision); // It turns inside the solid frame
			CabMoves(*Its);
			Its->SetupAttachment(Middle);
			Its->RegisterComponent();
			return Its;
		};
		Wheel = Part(TEXT("heart_wheel"));
		Crosshead = Part(TEXT("heart_crosshead"));
		SetActorTickEnabled(true);
	}
	NearM = Content->Tuning(TEXT("sounds.place_near_m")).Get(0), FarM = Content->Tuning(TEXT("sounds.place_far_m")).Get(0);
	for (const TCHAR* Kind : { TEXT("heart"), TEXT("organ"), TEXT("bins") })
	{
		const FTransform* Its = Stands.Find(Kind);
		if (!Its || FarM <= NearM) { continue; }
		USceneComponent* From = NewObject<USceneComponent>(this, *(FString(TEXT("Heard_")) + Kind));
		From->SetupAttachment(RootComponent);
		From->SetWorldLocation(Its->GetLocation());
		From->RegisterComponent();
		FHeard& One = Sounds.AddDefaulted_GetRef();
		One.Kind = Kind;
		One.At = Its->GetLocation();
		One.Loud = Content->Tuning(FString(TEXT("sounds.loud.")) + Kind).Get(0);
		One.Voice.BeatS = FMath::Max(1.0, BeatS);
		One.Loop.Fit(From, *(FString(TEXT("Sound_")) + Kind), NearM, FarM - NearM);
		SetActorTickEnabled(true);
	}

	TMap<FString, TArray<FTransform>> Pieces, Boxes;
	for (const TSharedPtr<FJsonValue>& One : Rows(TEXT("pieces")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FTransform Its(FRotator(0, -Number(Row, 4), 0), At(Row, 1));
		Pieces.FindOrAdd(Row[0]->AsString()).Add(Its);
		// Only to bump into: the counter and what is behind it
		if (Row[0]->AsString().StartsWith(TEXT("stall_"))) { Boxes.FindOrAdd(TEXT("felt")).Add(FTransform(FVector(0, 80, 200)) * Its); Boxes[TEXT("felt")].Last().SetScale3D(FVector(5.2, 4, 4)); }
	}
	for (const TSharedPtr<FJsonValue>& One : Rows(TEXT("boxes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		Boxes.FindOrAdd(Row[0]->AsString()).Add(FTransform(FRotator(0, -Number(Row, 4), 0), At(Row, 1), FVector(Number(Row, 5), Number(Row, 6), Number(Row, 7))));
	}
	for (const TSharedPtr<FJsonValue>& One : Rows(TEXT("ropes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FQuat Turn = FRotator(Number(Row, 4), -Number(Row, 3), 0).Quaternion();
		const double Long = Number(Row, 5);
		Boxes.FindOrAdd(TEXT("rope")).Add(FTransform(Turn, At(Row, 0) + Turn.GetForwardVector() * Long / 2 * CabUnits::CmPerM, FVector(Long, 0.14, 0.14)));
	}
	for (const TPair<FString, TArray<FTransform>>& One : Pieces)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabLandmarks, Error, TEXT("The model %s is missing"), *One.Key); continue; }
		const bool bPerson = One.Key.StartsWith(TEXT("person_"));
		UInstancedStaticMeshComponent* All = Many(One.Key, Mesh, One.Value, bPerson ? PeopleFarM : PiecesFarM);
		if (bPerson) { All->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(PeopleFarM * 0.4 * CabUnits::CmPerM)); }
	}
	for (const TPair<FString, TArray<FTransform>>& One : Boxes)
	{
		UInstancedStaticMeshComponent* All = Many(TEXT("Box_") + One.Key, Cube, One.Value, 0);
		const bool bLight = One.Key == TEXT("light");
		All->SetMaterial(0, bLight ? Lit(FLinearColor(1.f, 0.72f, 0.4f), 1.2f) : Lit(One.Key == TEXT("deck") ? FLinearColor(0.011f, 0.012f, 0.012f) : FLinearColor(0.025f, 0.05f, 0.045f), 0));
		if (One.Key == TEXT("felt")) { All->SetVisibility(false); }
		if (!bLight && One.Key != TEXT("rope")) { All->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName); }
	}
	UE_LOG(LogCabLandmarks, Display, TEXT("%d landmarks with %d ropes"), Models, Root->GetArrayField(TEXT("ropes")).Num());
}
