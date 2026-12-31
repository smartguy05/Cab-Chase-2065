#include "CabBooths.h"

#include "CabContent.h"
#include "CabLedges.h"
#include "CabMoving.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabBooths, Log, All);

namespace
{
	// As the models are, in tools/middles/alleys/README.md. Metres back from the front edge of the floor
	constexpr double DoorM = 2.42, SprayFromM = 1.84, SprayToM = 10.94, SignUpM = 7.68, SignOutM = 0.863, WallM = 5.45, CeilingM = 6.36, BackM = 11, MiddleM = 5.54;
	const FLinearColor Usual(0.75f, 1.f, 0.95f);
	const FLinearColor Paints[] = { FLinearColor(1.f, 0.25f, 0.7f), FLinearColor(0.3f, 0.55f, 1.f), FLinearColor(0.1f, 0.9f, 0.55f), FLinearColor(1.f, 0.55f, 0.1f) };

	FRotator Looking(double Yaw) { return FRotator(0, -Yaw - 90, 0); }
	UStaticMesh* Piece(const FString& Name)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabBooths, Error, TEXT("The model %s is missing"), *Name); }
		return Mesh;
	}
}

ACabBooths::ACabBooths() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

FVector ACabBooths::WayIn(const FCabLedge& Booth) { return Booth.At(0, -6, 4); }

void ACabBooths::Build()
{
	const double FarM = FCabContent::Current()->Tuning(TEXT("booths.far_m")).Get(0);
	UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UInstancedStaticMeshComponent* Walls = NewObject<UInstancedStaticMeshComponent>(this);
	// Only to bump into, and so that the police do not see through them
	Walls->SetStaticMesh(Cube);
	Walls->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Walls->SetVisibility(false);
	Walls->SetCanEverAffectNavigation(false);
	Walls->SetupAttachment(RootComponent);
	Walls->RegisterComponent();
	auto Add = [&](UStaticMesh* Mesh, const FVector& Place, double Yaw, bool bMoves)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetStaticMesh(Mesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCullDistance(FarM * CabUnits::CmPerM);
		if (bMoves) { CabMoves(*Part); }
		Part->SetupAttachment(RootComponent);
		Part->SetWorldLocationAndRotation(CabUnits::ToUnreal(Place), Looking(Yaw));
		Part->RegisterComponent();
		return Part;
	};
	UStaticMesh* const Body = Piece(TEXT("booth"));
	UStaticMesh* const Spray[] = { Piece(TEXT("booth_spray_left")), Piece(TEXT("booth_spray_right")) };
	for (const FCabLedge& One : CabLedges::Booths())
	{
		const FQuat Turn = FRotationMatrix::MakeFromXZ(FVector(One.Out.X, -One.Out.Y, 0), FVector::UpVector).ToQuat();
		// Its is how deep, how wide and how high
		auto Wall = [&](double Left, double Back, double Up, const FVector& Its) { Walls->AddInstance(FTransform(Turn, CabUnits::ToUnreal(One.At(Left, Back, Up)), Its), true); };
		const double Deep = DoorM + 13.1, Side = (WallM + 7.8) / 2, Thick = 7.8 - WallM;
		Wall(0, Deep / 2, -0.38, FVector(Deep, 15.6, 0.84));
		Wall(0, DoorM + 6.5, (CeilingM + 8.8) / 2, FVector(13.1, 15.6, 8.8 - CeilingM));
		Wall(0, DoorM + (BackM + 13.1) / 2, 4.4, FVector(13.1 - BackM, 15.6, 8.8));
		for (const double S : { -1.0, 1.0 }) { Wall(S * Side, DoorM + 6.5, 4.4, FVector(13.1, Thick, 8.8)); }
		Add(Body, One.At(0, DoorM, 0), One.Yaw, false);
		Add(Piece(One.Stop.Replace(TEXT("respray_booth"), TEXT("booth_sign"))), One.At(0, DoorM - SignOutM, SignUpM), One.Yaw, false);
		for (UStaticMesh* Mesh : Spray) { Sprayers.Add(Add(Mesh, One.At(0, DoorM + SprayToM, 0), One.Yaw, true)); }
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(RootComponent);
		Light->SetWorldLocation(CabUnits::ToUnreal(One.At(0, DoorM + MiddleM, CeilingM - 0.8)));
		Light->SetAttenuationRadius(14 * CabUnits::CmPerM);
		Light->SetIntensityUnits(ELightUnits::Lumens);
		Light->SetIntensity(FCabContent::Current()->Tuning(TEXT("booths.light_lumens")).Get(0));
		Light->SetSourceRadius(60);
		Light->SetCastShadows(false);
		Light->SetLightColor(Usual);
		Light->MaxDrawDistance = FarM / 2 * CabUnits::CmPerM;
		Light->MaxDistanceFadeRange = 30 * CabUnits::CmPerM;
		Light->RegisterComponent();
		Lights.Add(Light);
	}
	UE_LOG(LogCabBooths, Display, TEXT("%d respray booths"), Lights.Num());
}

int32 ACabBooths::Within(const FVector& Cab) const
{
	return CabLedges::Booths().IndexOfByPredicate([&](const FCabLedge& One)
	{
		const FVector To = Cab - One.Place;
		const double Back = -(To | One.Out), Left = To | FVector(-One.Out.Y, One.Out.X, 0);
		return Back > DoorM + 1 && Back < DoorM + BackM && FMath::Abs(Left) < WallM && To.Z > -0.5 && To.Z < CeilingM;
	});
}

void ACabBooths::Show(int32 Index, double Share)
{
	if (!Lights.IsValidIndex(Index)) { return; }
	const FCabLedge& One = CabLedges::Booths()[Index];
	const bool bWorks = Share > 0 && Share < 1;
	// From the back to the door and back again
	const double At = FMath::Lerp(SprayToM, SprayFromM, bWorks ? FMath::Sin(Share * PI) : 0);
	for (int32 i = 0; i < 2; ++i) { Sprayers[Index * 2 + i]->SetWorldLocation(CabUnits::ToUnreal(One.At(0, DoorM + At, 0))); }
	Lights[Index]->SetLightColor(bWorks ? Paints[FMath::Min(FMath::FloorToInt32(Share * UE_ARRAY_COUNT(Paints)), (int32)UE_ARRAY_COUNT(Paints) - 1)] : Usual);
}
