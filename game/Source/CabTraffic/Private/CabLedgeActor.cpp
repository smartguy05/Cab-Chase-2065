#include "CabLedgeActor.h"

#include "CabContent.h"
#include "CabLedges.h"
#include "CabRouteNetwork.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabLedgeActor, Log, All);

namespace
{
	const TCHAR* const Standing[] = { TEXT("hail"), TEXT("office"), TEXT("shopper"), TEXT("student"), TEXT("courier"), TEXT("fitter"), TEXT("rain"), TEXT("runner"), TEXT("vendor"), TEXT("tourist"), TEXT("club"), TEXT("stroll") };
	const TCHAR* const Seated[] = { TEXT("reader"), TEXT("lunch"), TEXT("listen"), TEXT("rest") };
	// A model looks at its own -Y, which comes in as Unreal's +Y
	FQuat Looking(double Yaw) { return FRotator(0, -Yaw - 90, 0).Quaternion(); }
	FQuat Along(const FVector& Way) { return FRotationMatrix::MakeFromXZ(FVector(Way.X, -Way.Y, Way.Z), FVector::UpVector).ToQuat(); }
}

ACabLedges::ACabLedges() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

void ACabLedges::Build(const FCabRouteNetwork& Network)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TArray<double> Deck = Content->TuningList(TEXT("dropoffs.deck_m"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (Deck.Num() != 2 || !Paint) { UE_LOG(LogCabLedgeActor, Error, TEXT("There are no drop-off places: a number or the material M_Vehicle is missing")); return; }
	constexpr double StairsM = 1.26, WalkWideM = 2.8, RailM = 1.1; // As the models are
	const double Wide = Deck[0], Deep = Deck[1], FarM = Content->Tuning(TEXT("dropoffs.far_m")).Get(0), PeopleFarM = Content->Tuning(TEXT("dropoffs.people_far_m")).Get(0);
	enum { Solid, Metal, Warm, Kinds };
	TArray<FTransform> Boxes[Kinds];
	TMap<FString, TArray<FTransform>> Models;
	FRandomStream Random(2165);
	for (const FCabLedge& One : CabLedges::All())
	{
		const bool bPier = One.WalkM > 0, bStairs = bPier || Random.FRand() < 0.4;
		const FQuat Turn = Along(One.Out);
		const FString Layer = Network.LayerAt(One.Place.Z);
		const double Working = Content->Tuning(TEXT("lane_markers.working_share.") + Layer).Get(1);
		auto Works = [&] { return Random.FRand() < Working; };
		// Its is how far it reaches out, how wide and how high
		auto Box = [&](int32 Kind, double Left, double Back, double Up, const FVector& Its) { Boxes[Kind].Add(FTransform(Turn, CabUnits::ToUnreal(One.At(Left, Back, Up)), Its)); };
		Models.FindOrAdd(bStairs ? TEXT("stop_steps") : TEXT("stop_balcony")).Add(FTransform(Looking(One.Yaw), CabUnits::ToUnreal(One.Place)));
		Box(Solid, 0, Deep / 2, 0.25, FVector(Deep, Wide, 1.7));
		const double Door = bStairs ? 0 : 2.6, Sill = bStairs ? StairsM : 0;
		if (bPier)
		{
			const double Middle = Deep + One.WalkM / 2, End = Deep + One.WalkM;
			Box(Solid, 0, Middle, Sill + 0.35, FVector(One.WalkM, WalkWideM, 1.5));
			Box(Metal, 0, Middle, Sill - 0.18, FVector(One.WalkM, WalkWideM, 0.32));
			for (const double Side : { -1.0, 1.0 })
			{
				Box(Metal, Side * (WalkWideM / 2 - 0.05), Middle, Sill + RailM, FVector(One.WalkM, 0.08, 0.08));
				Box(Metal, Side * (WalkWideM / 2 - 0.05), Middle, Sill + RailM / 2, FVector(One.WalkM, 0.04, 0.04));
				for (double At = Deep + 0.2; At < End; At += 3) { Box(Metal, Side * (WalkWideM / 2 - 0.05), At, Sill + RailM / 2, FVector(0.08, 0.08, RailM)); }
				for (double At = Deep + 1.5; At + 2 < End; At += 6) { if (Works()) { Box(Warm, Side * (WalkWideM / 2 + 0.02), At + 1, Sill - 0.18, FVector(2, 0.06, 0.12)); } }
				Box(Metal, Side * WalkWideM / 2, End - 1, Sill + 1.5, FVector(0.3, 0.3, 3));
			}
			Box(Metal, 0, End - 1, Sill + 3, FVector(0.4, WalkWideM + 0.3, 0.3));
			if (Works()) { Box(Warm, 0, End - 1.25, Sill + 2.8, FVector(0.1, WalkWideM - 0.4, 0.12)); }
		}
		else
		{
			// The way into the building, with the light on behind it
			Box(Metal, Door, Deep - 0.03, Sill + 1.4, FVector(0.14, 2.3, 2.8));
			if (Works()) { Box(Warm, Door, Deep - 0.12, Sill + 1.3, FVector(0.04, 1.9, 2.4)); }
		}
		// ---- Who waits there
		auto Person = [&](const TCHAR* Who, double Left, double Back, double Turned) { Models.FindOrAdd(FString(TEXT("person_")) + Who).Add(FTransform(Looking(One.Yaw + Turned), CabUnits::ToUnreal(One.At(Left, Back, 0.03)))); };
		const double Usual = Content->Tuning(TEXT("dropoffs.people.") + Layer).Get(0);
		int32 Many = FMath::FloorToInt32(Usual * Random.FRandRange(0.f, 2.f) + Random.FRand());
		if (!bStairs && Many > 1 && Random.FRand() < 0.6)
		{
			Person(Seated[Random.RandRange(0, UE_ARRAY_COUNT(Seated) - 1)], Random.FRand() < 0.5 ? -0.5 : 0.5, 3.3, 0);
			--Many;
		}
		// To the right of the call post, one behind another place, so that nobody stands in somebody
		TArray<double> Spots = { 3.0, 1.8, 0.6, -0.6, -1.8 };
		for (; Many > 0 && Spots.Num(); --Many)
		{
			const int32 Spot = Random.RandRange(0, Spots.Num() - 1);
			Person(Standing[Random.RandRange(0, UE_ARRAY_COUNT(Standing) - 1)], Spots[Spot] + Random.FRandRange(-0.25f, 0.25f), Random.FRandRange(0.8f, bStairs ? 1.3f : 2.0f), Random.FRandRange(-70.f, 70.f));
			Spots.RemoveAt(Spot);
		}
	}
	const FLinearColor Colours[Kinds] = { FLinearColor::Black, FLinearColor(0.03f, 0.05f, 0.05f), FLinearColor(1.f, 0.72f, 0.4f) };
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	auto Show = [&](const FString& Name, UStaticMesh* Mesh, const TArray<FTransform>& Where, double SeenM, bool bSolid)
	{
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Ledges_%s"), *Name));
		if (bSolid)
		{
			// Only to bump into. The models are what is seen
			All->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			All->SetVisibility(false);
		}
		else { All->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		All->SetCanEverAffectNavigation(false);
		All->SetStaticMesh(Mesh);
		All->SetCastShadow(false);
		All->SetCullDistances(SeenM * 0.85 * CabUnits::CmPerM, SeenM * CabUnits::CmPerM);
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(Where, false, true);
		return All;
	};
	for (int32 i = 0; i < Kinds; ++i)
	{
		UInstancedStaticMeshComponent* Many = Show(FString::Printf(TEXT("%d"), i), Cube, Boxes[i], FarM, i == Solid);
		if (i == Solid) { continue; }
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Paint, this);
		Look->SetVectorParameterValue(TEXT("Colour"), i == Warm ? FLinearColor::Black : Colours[i]);
		Look->SetVectorParameterValue(TEXT("Glow"), i == Warm ? Colours[i] : FLinearColor::Black);
		Look->SetScalarParameterValue(TEXT("GlowPower"), i == Warm ? 1.1 : 0);
		Many->SetMaterial(0, Look);
	}
	int32 People = 0;
	for (const TPair<FString, TArray<FTransform>>& One : Models)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabLedgeActor, Error, TEXT("The model %s is missing"), *One.Key); continue; }
		const bool bPerson = One.Key.StartsWith(TEXT("person_"));
		People += bPerson ? One.Value.Num() : 0;
		Show(One.Key, Mesh, One.Value, bPerson ? PeopleFarM : FarM, false);
	}
	UE_LOG(LogCabLedgeActor, Display, TEXT("%d drop-off places with %d people"), CabLedges::All().Num(), People);
}
