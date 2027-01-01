#include "CabRooms.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabMoving.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabRooms, Log, All);

namespace
{
	// From a place in the model to one in the game, in centimetres
	FVector InRoom(double X, double Y, double Z) { return FVector(X, -Y, Z) * CabUnits::CmPerM; }
}

ACabRooms::ACabRooms()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

double ACabRooms::Look(double Face, const FVector2D& From, const FVector2D& Cab, double WithinM, double MostDeg)
{
	const FVector2D To = Cab - From;
	if (To.Size() > WithinM || To.Size() < 0.1) { return Face; }
	const double Want = FMath::RadiansToDegrees(FMath::Atan2(-To.X, To.Y));
	return Face + FMath::Clamp(FRotator::NormalizeAxis(Want - Face), -MostDeg, MostDeg);
}

double ACabRooms::Aside(double FarM, double WithinM) { return FMath::SmoothStep(0.0, 1.0, FMath::Clamp(2 * (1 - FarM / FMath::Max(0.1, WithinM)), 0.0, 1.0)); }

void ACabRooms::Build(const FJsonObject& All)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("rooms.")) + Name).Get(0); };
	LookM = P(TEXT("look_m")), MostDeg = P(TEXT("look_most_deg")), TurnDeg = P(TEXT("turn_deg_s")), StepM = P(TEXT("step_m")), StepWithinM = P(TEXT("step_within_m")), StepsPerS = P(TEXT("steps_per_s"));
	DanceDeg = P(TEXT("dance_deg_s")), DanceM = P(TEXT("dance_apart_m")) / 2, StirM = P(TEXT("stir_m"));
	const double PeopleFarM = P(TEXT("people_far_m")), Candelas = P(TEXT("light_times")), LightFarM = P(TEXT("light_far_m")), LettersM = P(TEXT("letters_m"));
	UMaterialInterface* Dim = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Plate.M_Plate"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	TMap<FString, TArray<FTransform>> Who;
	TArray<FString> Names;
	TArray<FTransform> Solid;
	for (const TSharedPtr<FJsonValue>& One : All.GetArrayField(TEXT("rooms")))
	{
		const FJsonObject& Its = *One->AsObject();
		// A hidden garage says so in the name of its model
		const FString Name = Its.GetStringField(TEXT("model")), Model = Name.StartsWith(TEXT("den_")) ? Name : TEXT("room_") + Name;
		auto Row = [](const TSharedPtr<FJsonValue>& Value) { TArray<double> Out; for (const TSharedPtr<FJsonValue>& V : Value->AsArray()) { Out.Add(V->AsNumber()); } return Out; };
		const TArray<double> At = Row(Its.TryGetField(TEXT("at"))), Size = Row(Its.TryGetField(TEXT("size")));
		// The market has only people here. Its stalls stand with the fronts of the streets
		UStaticMesh* Mesh = Name.IsEmpty() ? nullptr : LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Model, *Model, *Model));
		if ((!Mesh && !Name.IsEmpty()) || At.Num() != 5 || Size.Num() != 5) { UE_LOG(LogCabRooms, Error, TEXT("The room %s has no model or no place"), *Name); continue; }
		FRoom& Room = Rooms.AddDefaulted_GetRef();
		Room.At = CabFacing(FVector(At[0], At[1], At[2]), At[3], At[4]);
		Room.Middle = Room.At.TransformPosition(InRoom(0, Size[1] / 2, Size[3]));
		Room.FarM = Size[1] / 2;
		// On a leaning floor they still stand up, or nearly
		Room.Upright = FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(FVector::UpVector, Room.At.InverseTransformVectorNoScale(FVector::UpVector)), 0.85);
		if (Mesh)
		{
			UStaticMeshComponent* Walls = NewObject<UStaticMeshComponent>(this);
			Walls->SetStaticMesh(Mesh);
			Walls->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			Walls->SetupAttachment(RootComponent);
			Walls->SetWorldTransform(Room.At);
			Walls->RegisterComponent();
		}
		for (const TSharedPtr<FJsonValue>& Value : Its.GetArrayField(TEXT("solid")))
		{
			const TArray<double> B = Row(Value);
			Solid.Add(FTransform(FQuat::Identity, InRoom(B[0], B[1], B[2]), FVector(B[3], B[4], B[5])) * Room.At);
		}
		for (const TSharedPtr<FJsonValue>& Value : Its.GetArrayField(TEXT("lights")))
		{
			const TArray<double> L = Row(Value);
			UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
			Light->SetupAttachment(RootComponent);
			Light->SetWorldLocation(Room.At.TransformPosition(InRoom(L[0], L[1], L[2])));
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetIntensity(L[6] * Candelas);
			Light->SetLightColor(FLinearColor(L[3], L[4], L[5]));
			Light->SetAttenuationRadius(FMath::Max(Size[0], Size[2]) * 1.6 * CabUnits::CmPerM);
			Light->SetSourceRadius(40);
			Light->SetCastShadows(false); // The walls of its house are close, and nobody sees what it does outside
			Light->MaxDrawDistance = LightFarM * CabUnits::CmPerM;
			Light->MaxDistanceFadeRange = Light->MaxDrawDistance * 0.2;
			Light->RegisterComponent();
		}
		if (bool bSign = false; Letters && Its.TryGetBoolField(TEXT("sign"), bSign) && bSign)
		{
			const bool bOneWay = Its.HasField(TEXT("faction")); // A hidden garage has nothing behind it
			for (const bool bFar : { false, true })
			{
				if (bFar && bOneWay) { continue; }
				UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
				Text->SetupAttachment(RootComponent);
				Text->SetText(FText::FromString(Its.GetStringField(TEXT("name")).ToUpper()));
				Text->SetTextMaterial(Letters);
				Text->SetHorizontalAlignment(EHTA_Center);
				Text->SetVerticalAlignment(EVRTA_TextCenter);
				Text->SetWorldSize(LettersM * CabUnits::CmPerM);
				Text->SetTextRenderColor(FColor(255, 196, 96));
				Text->SetCullDistance(320 * CabUnits::CmPerM);
				Text->RegisterComponent();
				// Above the opening, and no wider than the front
				const double Wide = Text->GetTextLocalSize().Y / CabUnits::CmPerM, Fits = FMath::Min(1.0, (Size[0] - 1) / FMath::Max(0.1, Wide));
				Text->SetWorldTransform(FTransform(FRotator(0, bFar ? -90 : 90, 0), InRoom(0, bFar ? Size[1] + 0.2 : -0.2, Its.GetNumberField(TEXT("sign_z"))), FVector(Fits)) * Room.At);
				// A dark board behind it, or nobody can read it in front of a white house
				if (!Cube || !Dim) { continue; }
				UStaticMeshComponent* Board = NewObject<UStaticMeshComponent>(this);
				Board->SetStaticMesh(Cube);
				Board->SetMaterial(0, Dim);
				Board->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
				Board->SetupAttachment(RootComponent);
				Board->SetCullDistance(320 * CabUnits::CmPerM);
				Board->RegisterComponent();
				Board->SetWorldTransform(FTransform(FRotator::ZeroRotator, InRoom(0, bFar ? Size[1] + 0.1 : -0.1, Its.GetNumberField(TEXT("sign_z"))), FVector(Wide * Fits + 0.5, 0.1, LettersM * Fits + 0.25)) * Room.At);
			}
		}
		for (const TSharedPtr<FJsonValue>& Value : Its.GetArrayField(TEXT("people")))
		{
			const TArray<TSharedPtr<FJsonValue>>& V = Value->AsArray();
			const FString Does = V[5]->AsString(), Kind = V[0]->AsString();
			for (int32 i = 0; i < (Does == TEXT("dances") ? 2 : 1); ++i)
			{
				FPerson Person;
				Person.Kind = Names.AddUnique(Kind);
				Person.At = FVector2D(V[1]->AsNumber(), V[2]->AsNumber());
				Person.Up = V[3]->AsNumber();
				Person.Face = Person.Now = V[4]->AsNumber();
				Person.Does = Does == TEXT("dances") ? EDoes::Dances : Does == TEXT("steps") ? EDoes::Steps : EDoes::Looks;
				Person.bPartner = i == 1;
				TArray<FTransform>& Same = Who.FindOrAdd(Kind);
				Person.Index = Same.Add(Stand(Room, Person));
				Room.People.Add(Person);
			}
		}
	}
	for (const FString& Name : Names)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabRooms, Error, TEXT("The model of %s was not found"), *Name); }
		UInstancedStaticMeshComponent* Same = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		Same->SetStaticMesh(Mesh);
		Same->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Same->SetCanEverAffectNavigation(false);
		CabMoves(*Same);
		Same->SetCullDistances(PeopleFarM * 0.85 * CabUnits::CmPerM, PeopleFarM * CabUnits::CmPerM);
		Same->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(PeopleFarM * 0.4 * CabUnits::CmPerM));
		Same->SetupAttachment(RootComponent);
		Same->RegisterComponent();
		Same->AddInstances(Who[Name], false, true);
		Kinds.Add(Same);
	}
	if (Cube && Solid.Num())
	{
		UInstancedStaticMeshComponent* Firm = NewObject<UInstancedStaticMeshComponent>(this, TEXT("Solid"));
		Firm->SetStaticMesh(Cube);
		Firm->SetVisibility(false);
		Firm->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Firm->SetCanEverAffectNavigation(false);
		Firm->SetupAttachment(RootComponent);
		Firm->RegisterComponent();
		Firm->AddInstances(Solid, false, true);
	}
	UE_LOG(LogCabRooms, Display, TEXT("%d rooms with people in them"), Rooms.Num());
}

FTransform ACabRooms::Stand(const FRoom& Room, const FPerson& Person) const
{
	FVector2D At = Person.At;
	// Aside is towards the nearer wall
	At.X += (At.X < 0 ? -1 : 1) * Person.By * StepM;
	double Face = Person.Now;
	if (Person.Does == EDoes::Dances)
	{
		// Two who look at each other and go round
		Face = Person.Face + ClockS * DanceDeg + (Person.bPartner ? 180 : 0);
		const double F = FMath::DegreesToRadians(Face);
		At -= FVector2D(-FMath::Sin(F), FMath::Cos(F)) * DanceM;
	}
	return FTransform(Room.Upright * FRotator(0, 180 - Face, 0).Quaternion(), InRoom(At.X, At.Y, Person.Up)) * Room.At;
}

void ACabRooms::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ClockS += DeltaSeconds;
	TArray<FVector, TInlineAllocator<4>> Cabs;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (const APawn* Cab = It->IsValid() ? (*It)->GetPawn() : nullptr) { Cabs.Add(Cab->GetActorLocation()); }
	}
	TBitArray<> Changed(false, Kinds.Num());
	for (FRoom& Room : Rooms)
	{
		TArray<FVector, TInlineAllocator<4>> Near;
		for (const FVector& Cab : Cabs)
		{
			if (FVector::Dist(Cab, Room.Middle) < (Room.FarM + StirM) * CabUnits::CmPerM) { const FVector In = Room.At.InverseTransformPosition(Cab) / CabUnits::CmPerM; Near.Add(FVector(In.X, -In.Y, In.Z)); }
		}
		if (Near.IsEmpty()) { continue; }
		for (FPerson& Person : Room.People)
		{
			FVector2D Cab = FVector2D(Near[0]);
			for (const FVector& One : Near) { if (FVector2D::Distance(FVector2D(One), Person.At) < FVector2D::Distance(Cab, Person.At)) { Cab = FVector2D(One); } }
			const double By = Person.Does == EDoes::Looks ? 0 : FMath::FInterpConstantTo(Person.By, Aside(FVector2D::Distance(Cab, Person.At), StepWithinM), DeltaSeconds, StepsPerS);
			double Now = Person.Now;
			if (Person.Does != EDoes::Dances)
			{
				const double Want = Look(Person.Face, Person.At, Cab, LookM, MostDeg);
				Now += FMath::Clamp(Want - Now, -TurnDeg * DeltaSeconds, TurnDeg * DeltaSeconds);
			}
			if (Person.Does != EDoes::Dances && FMath::IsNearlyEqual(Now, Person.Now, 0.01) && FMath::IsNearlyEqual(By, Person.By, 0.001)) { continue; }
			Person.Now = Now, Person.By = By;
			Kinds[Person.Kind]->UpdateInstanceTransform(Person.Index, Stand(Room, Person), true, false, false);
			Changed[Person.Kind] = true;
		}
	}
	for (TConstSetBitIterator<> It(Changed); It; ++It) { Kinds[It.GetIndex()]->MarkRenderStateDirty(); }
}
