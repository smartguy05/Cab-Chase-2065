#include "CabLedgeActor.h"

#include "CabContent.h"
#include "CabLedges.h"
#include "CabRouteNetwork.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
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
	const double Wide = Deck[0], Deep = Deck[1], FarM = Content->Tuning(TEXT("dropoffs.far_m")).Get(0), PeopleFarM = Content->Tuning(TEXT("dropoffs.people_far_m")).Get(0), CabinM = Content->Tuning(TEXT("dropoffs.float.cabin_m")).Get(0);
	enum { Solid, Metal, Warm, Cool, Kinds };
	TArray<FTransform> Boxes[Kinds];
	TMap<FString, TArray<FTransform>> Models;
	FRandomStream Random(2165), Walking(65);
	const double WalkShare = Content->Tuning(TEXT("strollers.for_each_waiting")).Get(0);
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/DefaultTextMaterialOpaque.DefaultTextMaterialOpaque"));
	const double StationFarM = Content->Tuning(TEXT("trains.stations.far_m")).Get(0);
	// Yaw is the way that it can be read from
	auto Write = [&](const FString& Words, const FVector& Place, double Yaw, double HighM, const FColor& Colour)
	{
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
		Text->SetupAttachment(RootComponent);
		Text->SetText(FText::FromString(Words));
		Text->SetTextMaterial(Letters);
		Text->SetWorldSize(HighM * CabUnits::CmPerM);
		Text->SetTextRenderColor(Colour);
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetCastShadow(false);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetCullDistance(StationFarM / 2 * CabUnits::CmPerM);
		Text->SetWorldLocationAndRotation(CabUnits::ToUnreal(Place), FRotator(0, -Yaw, 0)); // Letters look the way of their own X
		Text->RegisterComponent();
	};
	const FColor Amber(255, 190, 90);
	const double LobbyShare = Content->Tuning(TEXT("dropoffs.lobbies.share")).Get(0), LobbyWithinM = Content->Tuning(TEXT("dropoffs.lobbies.within_m")).Get(0);
	int32 Lobbies = 0;
	for (const FCabLedge& One : CabLedges::All())
	{
		if (One.Way.Num()) { continue; } // It has its own model, from Grey/scenes.json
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
			if (One.bFloats)
			{
				// A cabin with a lit door, on engines that hold it up
				const double Half = CabinM / 2;
				Box(Solid, 0, End + Half, Sill + 1.4, FVector(CabinM, CabinM, 3.6));
				Box(Metal, 0, End + Half, Sill + 1.45, FVector(CabinM, CabinM, 3.3));
				Box(Metal, 0, End + Half, Sill + 3.25, FVector(CabinM + 0.8, CabinM + 0.8, 0.3));
				Box(Warm, 0, End - 0.02, Sill + 1.3, FVector(0.06, 1.9, 2.4));
				for (const double Side : { -1.0, 1.0 })
				{
					Box(Warm, Side * (Half + 0.01), End + Half, Sill + 1.9, FVector(CabinM * 0.7, 0.06, 0.9));
					for (const double At : { Deep / 2, End + Half })
					{
						Box(Metal, Side * (Half - 0.4), At, Sill - 0.85, FVector(1.7, 1.3, 1.1));
						Box(Cool, Side * (Half - 0.4), At, Sill - 1.45, FVector(1.4, 1.0, 0.14));
					}
				}
			}
		}
		else
		{
			// The way into the building, with the light on behind it
			Box(Metal, Door, Deep - 0.03, Sill + 1.4, FVector(0.14, 2.3, 2.8));
			if (Works()) { Box(Warm, Door, Deep - 0.12, Sill + 1.3, FVector(0.04, 1.9, 2.4)); }
			// Some doors lead to a lift that goes to the trains
			const FCabPlatform* Near = nullptr;
			double Away = LobbyWithinM;
			for (const FCabPlatform& Its : CabLedges::Platforms())
			{
				const double D = FVector::Dist(Its.Edge.Place, One.Place);
				if (D < Away) { Away = D; Near = &Its; }
			}
			if (Near && Random.FRand() < LobbyShare && Works())
			{
				if (Lobbies++ % 100 == 0) { UE_LOG(LogCabLedgeActor, Display, TEXT("A lift to the trains: place %.0f %.0f %.0f %.0f"), One.At(0, -14, 3).X, One.At(0, -14, 3).Y, One.At(0, -14, 3).Z, FMath::Fmod(One.Yaw + 180, 360.0)); }
				Box(Metal, 0, Deep - 0.25, Sill + 4.1, FVector(0.3, 8.4, 1.5));
				Box(Warm, 0, Deep - 0.25, Sill + 3.3, FVector(0.34, 8.4, 0.08));
				const TMap<FString, FString> Values = { { TEXT("place"), Near->Name }, { TEXT("metres"), FString::FromInt(FMath::RoundToInt32(Away / 50) * 50) } };
				Write(Content->Text(TEXT("sign.trains")).Get(FString()), One.At(0, Deep - 0.45, Sill + 4.42), One.Yaw, 0.6, FColor::White);
				Write(Content->Fill(Content->Text(TEXT("sign.trains_to")).Get(FString()), Values), One.At(0, Deep - 0.45, Sill + 3.8), One.Yaw, 0.5, Amber);
			}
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
		// Piers are left to the player's own passengers
		if (!bPier && One.Stop.IsEmpty() && Walking.FRand() < WalkShare * Usual)
		{
			FWalk& Walk = Walks.AddDefaulted_GetRef();
			Walk.Yaw = One.Yaw + Walking.FRandRange(-40.f, 40.f);
			Spots.RemoveAt(0);
			if (bStairs)
			{
				Spots.RemoveAt(0);
				Walk.Way = { One.At(0.6, 4.6, StairsM + 0.03), One.At(0.9, 3.75, StairsM + 0.03), One.At(1.8, 3.5, StairsM + 0.03), One.At(1.8, 1.2, 0.03), One.At(3.5, 1.0, 0.03) };
			}
			else { Walk.Way = { One.At(2.5, 4.6, 0.03), One.At(2.5, 2.5, 0.03), One.At(3.7, 2.2, 0.03), One.At(3.8, 1.2, 0.03) }; } // Between the bench and the plants
			if (Walks.Num() % 150 == 1) { UE_LOG(LogCabLedgeActor, Display, TEXT("Somebody comes and goes: place %.0f %.0f %.0f %.0f"), One.At(0, -14, 3).X, One.At(0, -14, 3).Y, One.At(0, -14, 3).Z, FMath::Fmod(One.Yaw + 180, 360.0)); }
		}
		for (; Many > 0 && Spots.Num(); --Many)
		{
			const int32 Spot = Random.RandRange(0, Spots.Num() - 1);
			Person(Standing[Random.RandRange(0, UE_ARRAY_COUNT(Standing) - 1)], Spots[Spot] + Random.FRandRange(-0.25f, 0.25f), Random.FRandRange(0.8f, bStairs ? 1.3f : 2.0f), Random.FRandRange(-70.f, 70.f));
			Spots.RemoveAt(Spot);
		}
	}
	// ---- Stations: a long deck on each side of the tracks, roofs, names, people, a way into the building and a bridge from one side to the other
	const double Modules = Content->Tuning(TEXT("trains.stations.modules")).Get(0), EdgeM = Content->Tuning(TEXT("trains.stations.edge_m")).Get(0), TracksM = Content->Tuning(TEXT("trains.tracks_m")).Get(0);
	const TArray<double> Module = Content->TuningList(TEXT("trains.stations.module_m"));
	for (int32 Index = 0; Index < CabLedges::Platforms().Num(); ++Index)
	{
		const FCabPlatform& One = CabLedges::Platforms()[Index];
		const double Same = Index % 2 ? -1 : 1; // The left of one side is the right of the other
		if (Module.Num() != 2) { break; }
		const FCabLedge& Edge = One.Edge;
		const double Long = Modules * Module[0], DeepM = Module[1], ToTracksM = EdgeM + TracksM / 2;
		const FQuat Turn = Along(Edge.Out);
		auto Box = [&](int32 Kind, double Left, double Back, double Up, const FVector& Its) { Boxes[Kind].Add(FTransform(Turn, CabUnits::ToUnreal(Edge.At(Left, Back, Up)), Its)); };
		Box(Solid, 0, DeepM / 2, -0.45, FVector(DeepM, Long, 1.0));
		for (int32 i = 0; i < Modules; ++i)
		{
			const double Left = (i - (Modules - 1) / 2) * Module[0];
			Models.FindOrAdd(TEXT("stop_tram_platform")).Add(FTransform(Looking(Edge.Yaw), CabUnits::ToUnreal(Edge.At(Left, 0, 0))));
			if (i % 2 == 0 || i == Modules - 1) { Models.FindOrAdd(TEXT("stop_shelter")).Add(FTransform(Looking(Edge.Yaw), CabUnits::ToUnreal(Edge.At(Left, 3.52, 0)))); }
		}
		// The name, to the cabs outside and to the trains
		for (const double Left : { -Long / 4, Long / 4 })
		{
			Box(Metal, Left, 3.5, 5.2, FVector(0.3, 13, 2));
			Box(Warm, Left, 3.5, 4.12, FVector(0.36, 13, 0.1));
			for (const double Post : { -5.0, 5.0 }) { Box(Metal, Left + Post, 3.5, 4.1, FVector(0.16, 0.16, 1.4)); }
			for (const double Side : { 1.0, -1.0 })
			{
				for (int32 Row = 0; Row < 2; ++Row)
				{
					Write(Row ? One.Line : One.Name, Edge.At(Left, 3.5 - Side * 0.2, Row ? 4.62 : 5.5), Edge.Yaw + (Side > 0 ? 0 : 180), Row ? 0.55 : 1.15, Row ? Amber : FColor::White);
				}
			}
		}
		if (Edge.WalkM > 0)
		{
			Box(Solid, One.WalkLeft, -Edge.WalkM / 2, 0.35, FVector(Edge.WalkM, WalkWideM, 1.5));
			Box(Metal, One.WalkLeft, -Edge.WalkM / 2, -0.18, FVector(Edge.WalkM, WalkWideM, 0.32));
			for (const double Side : { -1.0, 1.0 })
			{
				const double Left = One.WalkLeft + Side * (WalkWideM / 2 - 0.05);
				Box(Metal, Left, -Edge.WalkM / 2, RailM, FVector(Edge.WalkM, 0.08, 0.08));
				Box(Metal, Left, -Edge.WalkM / 2, RailM / 2, FVector(Edge.WalkM, 0.04, 0.04));
				for (double At = 0.2; At < Edge.WalkM; At += 3) { Box(Metal, Left, -At, RailM / 2, FVector(0.08, 0.08, RailM)); }
				for (double At = 1.5; At + 2 < Edge.WalkM; At += 6) { Box(Warm, One.WalkLeft + Side * (WalkWideM / 2 + 0.02), -At - 1, -0.18, FVector(2, 0.06, 0.12)); }
			}
			Box(Metal, One.WalkLeft, 0.6 - Edge.WalkM, 1.4, FVector(0.14, 2.3, 2.8));
			Box(Warm, One.WalkLeft, 0.7 - Edge.WalkM, 1.3, FVector(0.04, 1.9, 2.4));
		}
		// The lift to the bridge, and the bridge as far as the middle of the tracks. The other side has the rest
		const double Lift = Same * (Long / 2 - 3), High = 7.6;
		Box(Solid, Lift, DeepM / 2, High / 2, FVector(3, 3, High));
		for (const double A : { -1.4, 1.4 }) { for (const double B : { -1.4, 1.4 }) { Box(Metal, Lift + A, DeepM / 2 + B, High / 2 + 1.2, FVector(0.25, 0.25, High + 2.4)); } }
		Box(Warm, Lift, DeepM / 2, 1.4, FVector(2.2, 2.2, 2.4));
		Box(Metal, Lift, DeepM / 2, High + 2.5, FVector(3.3, 3.3, 0.2));
		const double Half = ToTracksM - DeepM / 2;
		Box(Solid, Lift, DeepM / 2 + Half / 2, High + 0.4, FVector(Half, WalkWideM, 1.5));
		Box(Metal, Lift, DeepM / 2 + Half / 2, High - 0.15, FVector(Half, WalkWideM, 0.3));
		for (const double Side : { -1.0, 1.0 })
		{
			Box(Metal, Lift + Side * WalkWideM / 2, DeepM / 2 + Half / 2, High + RailM, FVector(Half, 0.08, 0.08));
			Box(Metal, Lift + Side * WalkWideM / 2, DeepM / 2 + Half / 2, High + RailM / 2, FVector(Half, 0.05, 0.6));
			Box(Warm, Lift + Side * (WalkWideM / 2 + 0.03), DeepM / 2 + Half / 2, High - 0.15, FVector(Half, 0.06, 0.12));
		}
		// Beams that hold both sides together, over the trains
		for (const double Left : { Same * (0.5 - Long / 2), 0.0 })
		{
			Box(Metal, Left, DeepM - 0.6, 3.6, FVector(0.4, 0.4, 7.2));
			Box(Metal, Left, DeepM - 0.6 + (ToTracksM - DeepM + 0.6) / 2, 7.1, FVector(ToTracksM - DeepM + 0.6, 0.5, 0.5));
		}
		for (int32 Many = FMath::RoundToInt32(Content->Tuning(TEXT("trains.stations.people")).Get(0) * Random.FRandRange(0.7f, 1.3f)); Many > 0; --Many)
		{
			// Most look for the train
			const double Turned = (Random.FRand() < 0.7 ? 180 : 0) + Random.FRandRange(-50.f, 50.f);
			Models.FindOrAdd(FString(TEXT("person_")) + Standing[Random.RandRange(0, UE_ARRAY_COUNT(Standing) - 1)]).Add(FTransform(Looking(Edge.Yaw + Turned), CabUnits::ToUnreal(Edge.At(Random.FRandRange(-0.45f, 0.4f) * Long, Random.FRand() < 0.6 ? Random.FRandRange(5.5f, 6.1f) : Random.FRandRange(0.9f, 1.5f), 0.03))));
		}
	}
	const FLinearColor Colours[Kinds] = { FLinearColor::Black, FLinearColor(0.03f, 0.05f, 0.05f), FLinearColor(1.f, 0.72f, 0.4f), FLinearColor(0.1f, 0.85f, 0.8f) };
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
		Look->SetVectorParameterValue(TEXT("Colour"), i >= Warm ? FLinearColor::Black : Colours[i]);
		Look->SetVectorParameterValue(TEXT("Glow"), i >= Warm ? Colours[i] : FLinearColor::Black);
		Look->SetScalarParameterValue(TEXT("GlowPower"), i == Warm ? 0.6 : i == Cool ? 3 : 0);
		Many->SetMaterial(0, Look);
	}
	int32 People = 0;
	for (const TPair<FString, TArray<FTransform>>& One : Models)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabLedgeActor, Error, TEXT("The model %s is missing"), *One.Key); continue; }
		const bool bPerson = One.Key.StartsWith(TEXT("person_"));
		People += bPerson ? One.Value.Num() : 0;
		UInstancedStaticMeshComponent* All = Show(One.Key, Mesh, One.Value, bPerson ? PeopleFarM : FarM, false);
		// Nobody sees from far away that somebody shifts their weight
		if (bPerson) { All->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(PeopleFarM * 0.4 * CabUnits::CmPerM)); }
	}
	UE_LOG(LogCabLedgeActor, Display, TEXT("%d drop-off places and %d stations with %d people, and %d lifts to the trains"), CabLedges::All().Num(), CabLedges::Platforms().Num() / 2, People, Lobbies);
}
