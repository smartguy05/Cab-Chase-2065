#include "CabGates.h"

#include "CabContent.h"
#include "CabLaneAssist.h"
#include "CabRoadSign.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabGates, Log, All);

namespace
{
	// As tools/middles/routes/make.py makes the frame: the opening, and the disc
	constexpr double ModelWideM = 12, ModelHighM = 8, ModelMiddleM = 0, DiscM = 2.6;
	const int32 Limits[] = { 80, 110, 140 };
	// As the lane lights of each layer
	const TPair<const TCHAR*, FLinearColor> Looks[] = {
		{ TEXT("halo"), FLinearColor(1.f, 0.93f, 0.75f) }, { TEXT("glassline"), FLinearColor(0.25f, 0.85f, 1.f) }, { TEXT("middles"), FLinearColor(1.f, 0.55f, 0.1f) },
		{ TEXT("shade"), FLinearColor(0.3f, 1.f, 0.45f) }, { TEXT("sump"), FLinearColor(1.f, 0.42f, 0.12f) } };
}

ACabGates::ACabGates() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

void ACabGates::Build(const FCabRouteNetwork& Network)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("lane_markers.gate.")) + Name).Get(0); };
	auto Piece = [](const FString& Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name)); };
	const double AfterM = G(TEXT("after_m")), ShortestM = G(TEXT("shortest_m")), LettersM = G(TEXT("letters_m")), BoardM = G(TEXT("board_m")), FarM = G(TEXT("far_m")), KnownM = Content->Tuning(TEXT("lane_markers.junction_sign.known_within_m")).Get(0);
	UStaticMesh* Frame = Piece(TEXT("lane_frame"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	UMaterialInterface* Dim = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Plate.M_Plate"));
	if (AfterM <= 0 || ShortestM <= 0 || LettersM <= 0 || BoardM <= 0 || FarM <= 0 || !Frame || !Cube || !Paint || !Letters || !Dim) { UE_LOG(LogCabGates, Error, TEXT("There are no lane gates: a number of lane_markers.gate, a model or a material is missing")); return; }
	TArray<FTransform> Frames, Plates, Discs[UE_ARRAY_COUNT(Limits)], Lit[UE_ARRAY_COUNT(Looks)];
	FRandomStream Random(410);
	for (int32 i = 0; i < Network.Lines().Num() * 2; ++i)
	{
		const FCabLaneWay Way{ i / 2, i % 2 == 0 };
		const FCabRouteLine& Line = Network.Lines()[Way.Line];
		if (!Line.IsRoad() || Line.IsColumn() || !Network.IsOpen(Way.Line) || (Line.bOneWay && !Way.bForwards) || Line.Path.LengthM() < ShortestM) { continue; }
		FVector On;
		FVector Middle = CabLane::Spot(Line, Way.bForwards, AfterM, &On);
		On = FVector(On.X, On.Y, 0).GetSafeNormal();
		const FVector Right = CabLane::Right(On);
		// Round both lanes that go this way
		const double Half = Line.bOneWay ? Line.WidthM / 2 : Line.WidthM / 4, Outside = Half + Line.RowAside(1), WideM = Half + Outside + 1, HighM = Line.HeightM + 1;
		Middle += Right * (Outside - Half) / 2;
		const FQuat Turn = FRotationMatrix::MakeFromXZ(FVector(Right.X, -Right.Y, 0), FVector::UpVector).ToQuat(), Back = FRotationMatrix::MakeFromXZ(FVector(-On.X, On.Y, 0), FVector::UpVector).ToQuat();
		// A model looks at its own -Y, which comes in as Unreal's +Y: at whoever comes
		const FQuat Looks180 = FRotationMatrix::MakeFromYZ(FVector(-On.X, On.Y, 0), FVector::UpVector).ToQuat();
		auto At = [&](double Across, double Up, double Nearer) { return CabUnits::ToUnreal(Middle + Right * Across + FVector(0, 0, Up) - On * Nearer); };
		const FString Layer = Network.LayerAt(Middle.Z);
		const double Working = Content->Tuning(TEXT("lane_markers.working_share.") + Layer).Get(1);
		Frames.Add(FTransform(Looks180, At(0, ModelMiddleM, 0), FVector(WideM / ModelWideM, 1, HighM / ModelHighM)));
		if (Frames.Num() % 60 == 1)
		{
			const FVector Eye = Middle - On * 45;
			UE_LOG(LogCabGates, Display, TEXT("A gate on %s, %s: place %.0f %.0f %.0f %.0f"), *Line.Id, *Layer, Eye.X, Eye.Y, Eye.Z, FMath::RadiansToDegrees(FMath::Atan2(On.Y, On.X)));
		}
		// The colour of its layer inside the frame, as far as it still works
		int32 Look = 0;
		for (int32 k = 0; k < UE_ARRAY_COUNT(Looks); ++k) { if (Layer == Looks[k].Key) { Look = k; } }
		for (const double Side : { -1.0, 1.0 })
		{
			if (Random.FRand() < Working) { Lit[Look].Add(FTransform(Turn, At(Side * (WideM / 2 - 0.12), 0, 0.3), FVector(0.16, 0.16, HighM - 0.6))); }
			if (Random.FRand() < Working) { Lit[Look].Add(FTransform(Turn, At(0, Side * (HighM / 2 - 0.12), 0.3), FVector(WideM - 0.6, 0.16, 0.16))); }
		}
		// Over it: where it leads, and how fast
		const double Up = HighM / 2 + 1.2 + BoardM / 2, BoardWideM = FMath::Max(9.0, WideM - DiscM - 0.4);
		for (int32 k = 0; k < UE_ARRAY_COUNT(Limits); ++k) { if (FMath::RoundToInt32(Line.SpeedMs * 3.6) == Limits[k]) { Discs[k].Add(FTransform(Looks180, At(BoardWideM / 2 + 0.2, Up, 0.1))); } }
		const double Aside = -DiscM / 2;
		Plates.Add(FTransform(Turn, At(Aside, Up, 0), FVector(BoardWideM, 0.08, BoardM)));
		if (Random.FRand() >= Working) { continue; }
		for (const double Side : { -1.0, 1.0 }) { Lit[Look].Add(FTransform(Turn, At(Aside, Up + Side * BoardM / 2, 0), FVector(BoardWideM, 0.12, 0.1))); }
		const int32 Last = Way.bForwards ? Line.To : Line.From;
		const FString Here = Network.Points()[Way.bForwards ? Line.From : Line.To].District;
		FString Words = Network.Points()[Last].Name;
		if (int32 Comma = 0; Words.FindChar(',', Comma)) { Words.LeftInline(Comma); }
		// A junction with only a number tells nobody anything, so then it is the next district, however far
		const double WithinM = Words.StartsWith(TEXT("Junction")) ? 1e5 : KnownM;
		if (const FCabItem* District = Content->Find(TEXT("map/districts/districts"), FCabRoadSign::Leads(Network, Way, WithinM, Here))) { Words = District->Text(TEXT("name")); }
		// Some levels have no district at all
		else if (Words.StartsWith(TEXT("Junction"))) { Words = Content->Fill(Content->Text(TEXT("sign.floor")).Get(FString()), { { TEXT("floor"), FString::FromInt(FMath::RoundToInt32(Network.Points()[Last].Place.Z / CabUnits::FloorM)) } }); }
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
		Text->SetupAttachment(RootComponent);
		Text->SetText(FText::FromString(Words));
		Text->SetTextMaterial(Letters);
		Text->SetWorldSize(LettersM * CabUnits::CmPerM);
		Text->SetTextRenderColor(FColor::White);
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetCastShadow(false);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetCullDistance(FarM * CabUnits::CmPerM);
		Text->SetWorldLocationAndRotation(At(Aside, Up, 0.14), Back);
		Text->RegisterComponent();
		const double Needs = Text->GetTextLocalSize().Y / CabUnits::CmPerM;
		if (Needs > BoardWideM - 0.6) { Text->SetXScale((BoardWideM - 0.6) / Needs); }
	}
	auto Many = [&](const FString& Name, UStaticMesh* Mesh, const TArray<FTransform>& Where, UMaterialInterface* Look)
	{
		if (Where.IsEmpty() || !Mesh) { return; }
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		All->SetStaticMesh(Mesh);
		All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		All->SetCanEverAffectNavigation(false);
		All->SetCastShadow(false);
		All->SetCullDistances(FarM * 0.9 * CabUnits::CmPerM, FarM * CabUnits::CmPerM);
		if (Look) { All->SetMaterial(0, Look); }
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(Where, false, true);
	};
	Many(TEXT("Frames"), Frame, Frames, nullptr);
	Many(TEXT("Plates"), Cube, Plates, Dim);
	for (int32 k = 0; k < UE_ARRAY_COUNT(Limits); ++k) { Many(FString::Printf(TEXT("Limit_%d"), Limits[k]), Piece(FString::Printf(TEXT("limit_%d"), Limits[k])), Discs[k], nullptr); }
	for (int32 k = 0; k < UE_ARRAY_COUNT(Looks); ++k)
	{
		UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
		Lamp->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Lamp->SetVectorParameterValue(TEXT("Glow"), Looks[k].Value);
		Lamp->SetScalarParameterValue(TEXT("GlowPower"), 3.f);
		Many(FString(TEXT("Lamps_")) + Looks[k].Key, Cube, Lit[k], Lamp);
	}
	UE_LOG(LogCabGates, Display, TEXT("%d lane gates"), Frames.Num());
}
