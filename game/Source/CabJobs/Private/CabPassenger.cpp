#include "CabPassenger.h"

#include "CabContent.h"
#include "CabLedges.h"
#include "CabMouths.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	constexpr double WalkMs = 1.5, BesideM = 0.75;
	constexpr double GetsUp = 0.1; // This much of the stop they wait until the cab hangs still
	constexpr double ReachM = 5.5;
	constexpr double DoorBelowM = 0.6; // From the middle of the cab to its floor
}

ACabPassenger::ACabPassenger()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMeshComponent* One = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Body_%d"), i));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCanEverAffectNavigation(false);
		One->SetupAttachment(RootComponent);
		Bodies.Add(One);
	}
	SetActorHiddenInGame(true);
}

void ACabPassenger::Dress(const FCabItem* Fare)
{
	const FString Who = Fare ? Fare->Id : FString();
	if (Who == Dressed && Bodies[0]->GetStaticMesh()) { return; }
	Dressed = Who;
	TArray<FString> Figures;
	if (const TSharedPtr<FJsonValue> List = FCabContent::Current()->Value(TEXT("fares"), TEXT("stand_ins.") + Who); List && List->Type == EJson::Array)
	{
		for (const TSharedPtr<FJsonValue>& One : List->AsArray()) { Figures.Add(One->AsString()); }
	}
	if (Figures.IsEmpty()) { Figures.Add(TEXT("hail")); }
	for (int32 i = 0; i < Bodies.Num(); ++i)
	{
		const FString Name = Figures.IsValidIndex(i) ? TEXT("person_") + Figures[i] : FString();
		Bodies[i]->SetStaticMesh(Name.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name)));
		Bodies[i]->SetRelativeLocation(FVector(i * 85, i * 25, 0));
	}
}

void ACabPassenger::Wave(bool bOn)
{
	if (!Lamp)
	{
		if (!bOn) { return; }
		UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
		Lamp = NewObject<UInstancedStaticMeshComponent>(this);
		Lamp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		UMaterialInstanceDynamic* Light = UMaterialInstanceDynamic::Create(Paint, this);
		Light->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Light->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.3f, 0.01f));
		Light->SetScalarParameterValue(TEXT("GlowPower"), 3.5);
		Lamp->SetMaterial(0, Light);
		Lamp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Lamp->SetOnlyOwnerSee(true);
		Lamp->SetCastShadow(false);
		Lamp->SetupAttachment(RootComponent);
		Lamp->SetUsingAbsoluteLocation(true);
		Lamp->SetUsingAbsoluteRotation(true);
		Lamp->SetUsingAbsoluteScale(true);
		Lamp->RegisterComponent();
		// An arrow that points down at them. It turns to the player, so it is flat
		for (const double Side : { -1.0, 1.0 }) { Lamp->AddInstance(FTransform(FRotator(0, 0, Side * 45), FVector(0, Side * 26, 26), FVector(0.03, 0.2, 0.85))); }
	}
	Lamp->SetVisibility(bOn);
}

// M_Person moves the legs
void ACabPassenger::Step(bool bOn)
{
	if (bOn == bSteps) { return; }
	bSteps = bOn;
	for (UStaticMeshComponent* One : Bodies) { One->SetCustomPrimitiveDataFloat(0, bOn ? 1.f : 0.f); }
}

void ACabPassenger::Hide()
{
	Step(false);
	bShown = false;
	WalkedM = -1;
	Wave(false);
	SetActorHiddenInGame(true);
}

void ACabPassenger::Stand(const FVector& Foot, const FVector& Looks)
{
	bShown = true;
	SetActorHiddenInGame(false);
	// A model looks at its own -Y, which comes in as Unreal's +Y
	const double Yaw = FMath::RadiansToDegrees(FMath::Atan2(Looks.Y, Looks.X));
	SetActorLocationAndRotation(CabUnits::ToUnreal(Foot), FRotator(0, -Yaw - 90, 0));
}

bool ACabPassenger::Find(const FString& PlaceId, const FVector& Place)
{
	Way.Reset();
	if (const FCabLedge* Pier = CabLedges::OfStop(PlaceId))
	{
		for (const FVector& Step : Pier->Way) { Way.Add(Pier->At(Step.X, Step.Y, Step.Z)); }
		if (Way.Num()) { return true; }
		// Beside the call post, round it to the stairs, and up to the walkway
		Way = { Pier->At(-2.7, BesideM, 0.03), Pier->At(-1.4, 1.5, 0.03), Pier->At(0, 1.9, 0.03), Pier->At(0, 4, 1.29), Pier->At(0, 4 + Pier->WalkM, 1.29) };
		return true;
	}
	for (const FCabPlatform& One : CabLedges::Platforms())
	{
		const FVector To = Place - One.Edge.Place;
		const double Left = FVector::DotProduct(To, FVector(-One.Edge.Out.Y, One.Edge.Out.X, 0)), Before = FVector::DotProduct(To, One.Edge.Out);
		if (FMath::Abs(To.Z) > 4 || FMath::Abs(Left) > 60 || Before < 0 || Before > 8) { continue; }
		// Away over the walkway to the building, or to the train if this side has none
		Way = { One.Edge.At(Left, BesideM, 0.03), One.Edge.At(Left, 1.9, 0.03) };
		if (One.Edge.WalkM > 0) { Way.Append({ One.Edge.At(One.WalkLeft, 1.9, 0.03), One.Edge.At(One.WalkLeft, 0.8 - One.Edge.WalkM, 0.03) }); }
		else { Way.Add(One.Edge.At(Left, 6.4, 0.03)); }
		return true;
	}
	for (const FCabLedge& One : CabLedges::All())
	{
		if (FVector::DistSquared(One.Place, Place) > 5 * 5) { continue; }
		// Along the deck to the lit door
		Way = { One.At(-2.7, BesideM, 0.03), One.At(-1.4, 1.5, 0.03), One.At(0, 1.9, 0.03), One.At(0, 3.9, 0.03) };
		return true;
	}
	const TArray<double> Room = FCabContent::Current()->TuningList(TEXT("traffic.garages.room_m"));
	const FCabMouth* Garage = Room.Num() == 3 ? CabMouths::Within(Place, FVector(Room[0], Room[1], Room[2])) : nullptr;
	if (!Garage) { return false; }
	const FVector Side(-Garage->Out.Y, Garage->Out.X, 0), Floor = Garage->Place - FVector(0, 0, Room[1] / 2 - 0.08);
	const double In = -FVector::DotProduct(Place - Garage->Place, Garage->Out);
	Way = { Floor - Garage->Out * In + Side * 3.4, Floor - Garage->Out * (In + 5) + Side * (Room[0] / 2 - 1), Floor - Garage->Out * (Room[2] - 1) + Side * (Room[0] / 2 - 1) };
	return true;
}

bool ACabPassenger::WaitAt(const FString& PlaceId, const FVector& Place)
{
	// There are thousands of places to look through
	if ((!bShown || WalkedM >= 0 || WaitsFor != Place) && !Find(PlaceId, Place)) { Hide(); return false; }
	WaitsFor = Place;
	SetActorScale3D(FVector::OneVector);
	WalkedM = -1;
	Step(false);
	const FVector To = Place - Way[0];
	Stand(Way[0], FVector(To.X, To.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector));
	return true;
}

void ACabPassenger::Board(double Share, const FVector& Cab)
{
	if (!bShown || Way.IsEmpty()) { return; }
	const double In = FMath::SmoothStep(0.0, 1.0, FMath::Clamp((Share - GetsUp) / (1 - GetsUp), 0.0, 1.0));
	const FVector To = Cab - FVector(0, 0, DoorBelowM) - Way[0];
	// Nobody jumps that far. They get in at the edge while the cab is still being drawn up
	const FVector Door = Way[0] + To.GetClampedToMaxSize(ReachM);
	Stand(FMath::Lerp(Way[0], Door, In), FVector(To.X, To.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector));
	Step(In > 0.02 && In < 0.98);
	SetActorScale3D(FVector(1 - 0.35 * In)); // Bends to get in
}

void ACabPassenger::Leave(const FString& PlaceId, const FVector& Place, const FVector& Cab)
{
	if (!Find(PlaceId, Place)) { Hide(); return; }
	SetActorScale3D(FVector::OneVector);
	Way.Insert(Cab - FVector(0, 0, DoorBelowM), 0);
	WalkedM = 0;
	Step(true);
	Stand(Way[0], (Way[1] - Way[0]).GetSafeNormal2D());
}

void ACabPassenger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Lamp && Lamp->IsVisible() && GetOwner())
	{
		const FVector Eye = GetOwner()->GetActorLocation(), At = GetActorLocation();
		const double Large = FMath::Clamp(FVector::Dist(Eye, At) / CabUnits::CmPerM / 15, 0.8, 14.0);
		const double Bob = 12 * FMath::Sin(GetWorld()->GetTimeSeconds() * 5);
		Lamp->SetWorldTransform(FTransform(FRotator(0, (Eye - At).Rotation().Yaw, 0), At + FVector(0, 0, 300 + Bob * Large), FVector(Large)));
	}
	if (WalkedM < 0) { return; }
	WalkedM += WalkMs * DeltaSeconds;
	double Left = WalkedM;
	for (int32 i = 1; i < Way.Num(); ++i)
	{
		const double Long = FVector::Dist(Way[i - 1], Way[i]);
		if (Left > Long) { Left -= Long; continue; }
		Stand(FMath::Lerp(Way[i - 1], Way[i], Left / FMath::Max(0.01, Long)), (Way[i] - Way[i - 1]).GetSafeNormal2D());
		return;
	}
	Hide();
}
