#include "CabDoors.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabObstacle.h"
#include "CabPawn.h"
#include "CabSignals.h"
#include "CabVoices.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabDoors, Log, All);

namespace
{
	UStaticMesh* Model(const FString& Name)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabDoors, Error, TEXT("The model of %s was not found"), *Name); }
		return Mesh;
	}

	// Slot names come with other signs in them than the model has
	FName SlotOf(const UStaticMesh& Mesh, const FString& Called)
	{
		const FString Plain = Called.Replace(TEXT(" "), TEXT("_"));
		for (const FStaticMaterial& One : Mesh.GetStaticMaterials())
		{
			if (One.MaterialSlotName.ToString().Replace(TEXT(" "), TEXT("_")) == Plain) { return One.MaterialSlotName; }
		}
		UE_LOG(LogCabDoors, Error, TEXT("%s has nothing called %s"), *Mesh.GetName(), *Called);
		return NAME_None;
	}
}

ACabDoors::ACabDoors()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabDoors::Build(const FJsonObject& Alleys)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("doors.")) + Name).Get(0); };
	LampPower = P(TEXT("lamp_power")), HeardM = P(TEXT("heard_m"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (!Paint) { return; }
	auto Lamp = [&](const FLinearColor& Colour)
	{
		UMaterialInstanceDynamic* Its = UMaterialInstanceDynamic::Create(Paint, this);
		Its->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Its->SetVectorParameterValue(TEXT("Glow"), Colour);
		Its->SetScalarParameterValue(TEXT("GlowPower"), LampPower);
		Paints.Add(Its);
		return Its;
	};
	auto Part = [&](const FString& Name, USceneComponent* On, bool bSolid) -> UStaticMeshComponent*
	{
		UStaticMesh* Mesh = Model(Name);
		if (!Mesh) { return nullptr; }
		UStaticMeshComponent* Its = NewObject<UStaticMeshComponent>(this);
		Its->SetStaticMesh(Mesh);
		Its->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		if (bSolid) { Its->SetCollisionObjectType(ECC_WorldDynamic); }
		Its->SetupAttachment(On);
		Its->RegisterComponent();
		return Its;
	};
	TMap<FString, int32> Turns;
	for (const TSharedPtr<FJsonValue>& One : Alleys.GetArrayField(TEXT("doors")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		const bool bTram = Row[0]->AsString() == TEXT("tram");
		const FString Name = TEXT("gate_") + (bTram ? FString(TEXT("loading")) : Row[0]->AsString());
		FDoor Door;
		Door.Alley = Row[1]->AsString();
		Door.Press = { N(7), N(8), FMath::Max(0.01, P(TEXT("slides_s"))), P(TEXT("warns_s")) };
		// Two in one alley open and shut together
		Door.StartS = Turns.FindOrAdd(Door.Alley, Turns.Num()) * 2.3;
		Door.bUpright = Row[0]->AsString() == TEXT("deposit") || Row[0]->AsString() == TEXT("strainer");
		USceneComponent* At = NewObject<USceneComponent>(this);
		At->SetupAttachment(RootComponent);
		FTransform Where = CabFacing(FVector(N(2), N(3), N(4)), N(5), 0);
		Where.SetScale3D(FVector(N(6), 1, 1)); // As wide as its alley
		At->SetWorldTransform(Where);
		At->RegisterComponent();
		Door.Lamps = Lamp(CabSignals::Good());
		UStaticMeshComponent* Front = Part(Name, At, true), * Back = Part(Name, At, true);
		if (!Front || !Back) { continue; }
		// The same frame again on the other side, without leaves
		Back->SetRelativeLocationAndRotation(FVector(0, -N(9) * CabUnits::CmPerM, 0), FRotator(0, 180, 0));
		for (UStaticMeshComponent* Frame : { Front, Back }) { Frame->SetMaterialByName(SlotOf(*Frame->GetStaticMesh(), TEXT("Clear")), Door.Lamps); }
		if (UStaticMesh* Tram = bTram ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/Traffic/meridian/SM_meridian.SM_meridian")) : nullptr)
		{
			// It comes out of one house, crosses and goes into the other. A turn later it comes back
			UStaticMeshComponent* Its = NewObject<UStaticMeshComponent>(this);
			CabMoves(*Its);
			Its->SetStaticMesh(Tram);
			Its->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			Its->SetupAttachment(At);
			Its->RegisterComponent();
			Door.Leaves.Add(Its);
			Door.bTram = true;
		}
		for (const TCHAR* Leaf : { TEXT("_left"), TEXT("_right"), TEXT("_up") })
		{
			if (bTram || Door.bUpright != (FString(Leaf) == TEXT("_up"))) { continue; }
			if (UStaticMeshComponent* Its = Part(Name + Leaf, At, false)) { CabMoves(*Its); Door.Leaves.Add(Its); }
		}
		if (Door.Leaves.IsEmpty()) { continue; }
		const FBox Leaf = Door.Leaves[0]->GetStaticMesh()->GetBoundingBox();
		Door.HalfM = (Door.bUpright ? Leaf.GetExtent().X : Leaf.GetSize().X) / CabUnits::CmPerM;
		if (bTram) { Door.HalfM = 4.12 * N(6); Door.SlideM = Door.HalfM + Leaf.GetExtent().X / CabUnits::CmPerM + 0.5; }
		else { Door.SlideM = Door.bUpright ? P(TEXT("drop_m")) : Door.HalfM; }
		Door.Plate = NewObject<UBoxComponent>(this);
		if (bTram)
		{
			// In the middle between the two frames, and as high as the way
			Door.Plate->SetBoxExtent(FVector(Door.HalfM * CabUnits::CmPerM, Leaf.GetExtent().Y, Leaf.GetExtent().Z));
			Door.MiddleCm = FVector(0, -N(9) / 2 * CabUnits::CmPerM, -Leaf.GetCenter().Z);
		}
		else { Door.Plate->SetBoxExtent(FVector(Door.HalfM * CabUnits::CmPerM, 25, Leaf.GetExtent().Z)); }
		Door.Plate->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Door.Plate->SetCollisionObjectType(ECC_WorldDynamic);
		Door.Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Door.Plate->SetupAttachment(At);
		if (bTram) { Door.Plate->SetRelativeLocation(FVector(0, Door.MiddleCm.Y, 0)); }
		Door.Plate->RegisterComponent();
		Doors.Add(Door);
	}
	for (FDoor& One : Doors) { Move(One); }

	// What stands still: all that are the same at once
	TMap<FString, TArray<FTransform>> Still;
	for (const TSharedPtr<FJsonValue>& One : Alleys.GetArrayField(TEXT("models")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		const FString Name = TEXT("alley_") + Row[0]->AsString();
		FTransform Where = CabFacing(FVector(N(1), N(2), N(3)), N(4), N(5));
		const bool bLining = Row[6]->Type == EJson::Number;
		if (bLining) { Where.SetScale3D(FVector(1, N(6), 1)); }
		Still.FindOrAdd(Name).Add(Where);
		const FString Lit = bLining ? FString() : Row[6]->AsString();
		if (Lit.IsEmpty()) { continue; }
		// One lamp for each way out of a fork
		USceneComponent* At = NewObject<USceneComponent>(this);
		At->SetupAttachment(RootComponent);
		At->SetWorldTransform(Where);
		At->RegisterComponent();
		UStaticMeshComponent* Its = Part(Name + TEXT("_lamp"), At, false);
		const FLinearColor Colour = Lit == TEXT("Go") ? CabSignals::Good() : Lit == TEXT("Hold") ? CabSignals::Bad() : Lit == TEXT("Ice blue") ? FLinearColor(0.08f, 0.3f, 1.f) : FLinearColor(1.f, 0.95f, 0.85f);
		if (Its) { Its->SetMaterialByName(SlotOf(*Its->GetStaticMesh(), Row[0]->AsString() == TEXT("fish") ? TEXT("Ice blue") : TEXT("Go")), Lamp(Colour)); }
	}
	// Walls of zigzags. Each is a long model for one leg, and a plain box for whoever scrapes along it
	for (const TSharedPtr<FJsonValue>& One : Alleys.GetArrayField(TEXT("rails")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		UStaticMeshComponent* Its = Part(Row[0]->AsString(), RootComponent, false);
		if (!Its) { continue; }
		Its->SetWorldLocation(CabUnits::ToUnreal(FVector(N(1), N(2), N(3))));
		UBoxComponent* Wall = NewObject<UBoxComponent>(this);
		Wall->SetBoxExtent(FVector(N(10), N(9), N(11)) * CabUnits::CmPerM);
		Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Wall->SetCollisionObjectType(ECC_PhysicsBody); // The GPS goes round what stands for good
		Wall->SetupAttachment(RootComponent);
		Wall->SetWorldTransform(CabFacing(FVector(N(4), N(5), N(6)), N(7), N(8)));
		Wall->RegisterComponent();
	}
	// Three adverts in a row. Two are only light
	for (const TSharedPtr<FJsonValue>& One : Alleys.GetArrayField(TEXT("smiles")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		UStaticMeshComponent* Its = Part(Row[0]->AsString(), RootComponent, Row[0]->AsString() == TEXT("smile_gold"));
		if (!Its) { continue; }
		FTransform Where = CabFacing(FVector(N(1), N(2), N(3)), N(4), 0);
		Where.SetScale3D(FVector(N(5)));
		Its->SetWorldTransform(Where);
	}
	for (const TPair<FString, TArray<FTransform>>& One : Still)
	{
		UStaticMesh* Mesh = Model(One.Key);
		if (!Mesh) { continue; }
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *One.Key);
		All->SetStaticMesh(Mesh);
		// The blocks behind a lining stop a cab, and plain boxes in front of a street's galleries
		const bool bSolid = !One.Key.EndsWith(TEXT("_liner")) && !One.Key.StartsWith(TEXT("alley_street_")) && !One.Key.StartsWith(TEXT("alley_zig_"));
		All->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		if (bSolid) { All->SetCollisionObjectType(ECC_PhysicsBody); }
		All->SetCanEverAffectNavigation(false);
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(One.Value, false, true);
	}
	const TArray<TSharedPtr<FJsonValue>>* Solid = nullptr;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Alleys.TryGetArrayField(TEXT("solid"), Solid) && Cube)
	{
		TArray<FTransform> Boxes;
		for (const TSharedPtr<FJsonValue>& One : *Solid)
		{
			const TArray<TSharedPtr<FJsonValue>>& N = One->AsArray();
			Boxes.Add(FTransform(FRotator(0, -N[6]->AsNumber(), 0), CabUnits::ToUnreal(FVector(N[0]->AsNumber(), N[1]->AsNumber(), N[2]->AsNumber())), FVector(N[3]->AsNumber(), N[4]->AsNumber(), N[5]->AsNumber()) * 2));
		}
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Galleries"));
		All->SetStaticMesh(Cube);
		All->SetVisibility(false);
		All->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		All->SetCollisionObjectType(ECC_PhysicsBody);
		All->SetCanEverAffectNavigation(false);
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(Boxes, false, true);
	}
	UE_LOG(LogCabDoors, Display, TEXT("%d doors in the alleys"), Doors.Num());
}

bool ACabDoors::IsSomebodyIn(const FDoor& Door) const
{
	// A little more than the length of a cab on both sides
	const FVector Room = Door.Plate->GetScaledBoxExtent() + FVector(0, 60, 0);
	TArray<FOverlapResult> In;
	FCollisionObjectQueryParams Kinds(ECC_Pawn);
	Kinds.AddObjectTypesToQuery(ECC_WorldDynamic);
	Kinds.AddObjectTypesToQuery(ECC_Vehicle);
	GetWorld()->OverlapMultiByObjectType(In, Door.Plate->GetComponentLocation(), Door.Plate->GetComponentQuat(), Kinds, FCollisionShape::MakeBox(Room));
	return In.ContainsByPredicate([](const FOverlapResult& One) { return Cast<ACabPawn>(One.GetActor()) || Cast<ICabObstacle>(One.GetActor()); });
}

void ACabDoors::Move(FDoor& Door)
{
	double S = ClockS + Door.StartS;
	if (Door.bTram && !Door.bWas && Door.Press.At(S) > Door.Press.OpenS && IsSomebodyIn(Door))
	{
		// It waits in its shed until the way is free
		Door.StartS -= Door.Press.At(S) - Door.Press.OpenS;
		S = ClockS + Door.StartS;
	}
	const double Shut = Door.Press.Shut(S), ByCm = Door.SlideM * Shut * CabUnits::CmPerM;
	if (Door.bTram)
	{
		const double Gone = FMath::Clamp((Door.Press.At(S) - Door.Press.OpenS) / Door.Press.ShutS, 0.0, 1.0);
		const bool bBack = int64(S / (Door.Press.OpenS + Door.Press.ShutS)) % 2 == 1;
		Door.Leaves[0]->SetRelativeLocation(Door.MiddleCm + FVector((Gone * 2 - 1) * (bBack ? -1 : 1) * Door.SlideM * CabUnits::CmPerM, 0, 0));
		const bool bWarns = Door.Press.Warns(S);
		if (bWarns && !Door.bWarned && IsHeard(Door)) { CabVoices::Bell(this, Door.Plate->GetComponentLocation(), 3); }
		Door.bWarned = bWarns;
	}
	else { for (int32 i = 0; i < Door.Leaves.Num(); ++i) { Door.Leaves[i]->SetRelativeLocation(Door.bUpright ? FVector(0, 0, -ByCm) : FVector(i ? -ByCm : ByCm, 0, 0)); }
	}
	Door.Lamps->SetVectorParameterValue(TEXT("Glow"), Shut > 0 && Door.Press.At(S) > Door.Press.OpenS ? CabSignals::Bad() : Door.Press.Warns(S) ? CabSignals::Fair() : CabSignals::Good());
	// A tram is in the way for as long as it crosses
	const bool bShut = Door.bTram ? Door.Press.At(S) > Door.Press.OpenS : Shut > 0.5;
	// It never shuts on anybody. It lets them through first
	if (bShut == Door.bWas || (bShut && IsSomebodyIn(Door))) { return; }
	Door.bWas = bShut;
	Door.Plate->SetCollisionEnabled(bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (bShut && !Door.bTram && IsHeard(Door)) { CabHorn::Thud(this, Door.Plate->GetComponentLocation(), 0.8); }
}

bool ACabDoors::IsHeard(const FDoor& Door) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (Who && FVector::Dist(Who->GetActorLocation(), Door.Plate->GetComponentLocation()) < HeardM * CabUnits::CmPerM) { return true; }
	}
	return false;
}

void ACabDoors::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ClockS += DeltaSeconds;
	for (FDoor& One : Doors) { Move(One); }
}

int32 ACabDoors::Through(const FString& Alley, const FVector& FromM, const FVector& ToM, int64& OutTurn) const
{
	for (int32 i = 0; i < Doors.Num(); ++i)
	{
		const FDoor& One = Doors[i];
		if (One.Alley != Alley) { continue; }
		const FTransform& At = One.Plate->GetComponentTransform();
		const FVector A = At.InverseTransformPosition(CabUnits::ToUnreal(FromM)), B = At.InverseTransformPosition(CabUnits::ToUnreal(ToM));
		if ((A.Y < 0) == (B.Y < 0)) { continue; }
		const FVector In = FMath::Lerp(A, B, A.Y / (A.Y - B.Y)), Half = One.Plate->GetUnscaledBoxExtent();
		if (FMath::Abs(In.X) > Half.X || FMath::Abs(In.Z) > Half.Z) { continue; }
		OutTurn = int64((ClockS + One.StartS) / (One.Press.OpenS + One.Press.ShutS));
		return i;
	}
	return INDEX_NONE;
}

TOptional<FVector> ACabDoors::MiddleOf(const FString& Alley) const
{
	const FDoor* Its = Doors.FindByPredicate([&](const FDoor& One) { return One.Alley == Alley; });
	return Its ? CabUnits::ToMetres(Its->Plate->GetComponentLocation()) : TOptional<FVector>();
}
