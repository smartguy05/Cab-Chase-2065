#include "CabSigns.h"

#include "CabContent.h"
#include "CabLaneAssist.h"
#include "CabRoadSign.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabSigns, Log, All);

ACabSigns::ACabSigns() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

void ACabSigns::Build(const FCabRouteNetwork& Network)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("lane_markers.junction_sign.")) + Name).Get(0); };
	const double BeforeM = Content->Tuning(TEXT("lane_markers.junction_sign_before_m")).Get(0), WideM = G(TEXT("wide_m")), RowM = G(TEXT("row_m")), LettersM = G(TEXT("letters_m")), OverM = G(TEXT("over_m")), FarM = G(TEXT("far_m"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	UMaterialInterface* Dim = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Plate.M_Plate"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (WideM <= 0 || RowM <= 0 || FarM <= 0 || !Paint || !Letters || !Cube) { UE_LOG(LogCabSigns, Error, TEXT("There are no signs before junctions: a number of lane_markers.junction_sign or a material is missing")); return; }
	enum { Plate, Frame, Light, Brush, Kinds };
	TArray<FTransform> Boxes[Kinds];
	FRandomStream Random(2165);
	int32 Boards = 0, Texts = 0, Lies = 0, Dead = 0, Moved = 0;
	// Those that would stand in a building. tools/grey_district/signs.py finds another place for them
	FString File;
	TSharedPtr<FJsonObject> Moves;
	if (!FFileHelper::LoadFileToString(File, *(FPaths::ProjectDir() / TEXT("Grey/signs.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(File), Moves) || !Moves)
	{
		UE_LOG(LogCabSigns, Error, TEXT("Grey/signs.json does not read, so some signs stand in walls"));
		Moves = MakeShared<FJsonObject>();
	}
	for (int32 i = 0; i < Network.Lines().Num() * 2; ++i)
	{
		const FCabLaneWay Way{ i / 2, i % 2 == 0 };
		const FCabRouteLine& Line = Network.Lines()[Way.Line];
		const double Long = Line.Path.LengthM();
		if (!Line.IsRoad() || Line.IsColumn() || !Network.IsOpen(Way.Line) || (Line.bOneWay && !Way.bForwards) || Long < BeforeM * 1.5) { continue; }
		FCabRoadSign Sign = FCabRoadSign::Before(Network, Way, G(TEXT("known_within_m")), FMath::RoundToInt32(G(TEXT("most_rows"))));
		const int32 Rows = Sign.Rows.Num();
		if (Rows < 2) { continue; }
		double BackM = BeforeM, LiftM = 0;
		if (const TSharedPtr<FJsonValue> Move = Moves->TryGetField(Line.Id + (Way.bForwards ? TEXT(" with") : TEXT(" against"))))
		{
			const TArray<TSharedPtr<FJsonValue>>* To = nullptr;
			if (!Move->TryGetArray(To) || To->Num() != 2) { continue; } // No room anywhere
			BackM += (*To)[0]->AsNumber();
			LiftM = (*To)[1]->AsNumber();
			++Moved;
		}
		FVector On;
		FVector Middle = CabLane::Spot(Line, Way.bForwards, Long - BackM, &On);
		On = FVector(On.X, On.Y, 0).GetSafeNormal();
		const double HighM = Rows * RowM + 0.6;
		Middle.Z += Line.HeightM / 2 + OverM + HighM / 2 + LiftM;
		const FString Layer = Network.LayerAt(Middle.Z);
		const bool bWorks = Random.FRand() < Content->Tuning(TEXT("lane_markers.working_share.") + Layer).Get(1);
		const bool bCrooked = Random.FRand() < Content->Tuning(TEXT("lane_markers.junction_sign.crooked.") + Layer).Get(0);
		// Somebody painted over the arrows. Only ways that differ can be mixed up
		const bool bLies = bWorks && Random.FRand() < Content->Tuning(TEXT("lane_markers.junction_sign.lies.") + Layer).Get(0) && FMath::Abs(Sign.Rows[0].TurnDeg - Sign.Rows.Last().TurnDeg) > 45;
		const double Lean = bCrooked ? FMath::DegreesToRadians(Random.FRandRange(4.f, 11.f) * (Random.FRand() < 0.5 ? -1 : 1)) : 0;
		const FVector Flat = CabLane::Right(On);
		const FVector Right = Flat * FMath::Cos(Lean) + FVector::UpVector * FMath::Sin(Lean), Up = FVector::UpVector * FMath::Cos(Lean) - Flat * FMath::Sin(Lean);
		auto Turned = [](const FVector& X, const FVector& Z) { return FRotationMatrix::MakeFromXZ(FVector(X.X, -X.Y, X.Z), FVector(Z.X, -Z.Y, Z.Z)).ToQuat(); };
		auto At = [&](double Across, double High, double Nearer) { return CabUnits::ToUnreal(Middle + Right * Across + Up * High - On * Nearer); };
		// Its is how wide and how high
		auto Box = [&](int32 Kind, double Across, double High, const FVector2D& Its, double Nearer, double Deep) { Boxes[Kind].Add(FTransform(Turned(Right, Up), At(Across, High, Nearer), FVector(Its.X, Deep, Its.Y))); };
		auto Stroke = [&](int32 Kind, const FVector2D& A, const FVector2D& B, double Thick)
		{
			const FVector2D Way2 = B - A, Half = (A + B) / 2;
			const FVector Goes = (Right * Way2.X + Up * Way2.Y).GetSafeNormal(), Rises = (Up * Way2.X - Right * Way2.Y).GetSafeNormal();
			Boxes[Kind].Add(FTransform(Turned(Goes, Rises), At(Half.X, Half.Y, 0.12), FVector(Way2.Size() + Thick * 0.7, 0.08, Thick)));
		};
		if (bLies || BackM != BeforeM || LiftM > 0 || Boards % 60 == 0)
		{
			const FVector Eye = Middle - On * 45;
			UE_LOG(LogCabSigns, Display, TEXT("%s sign on %s, %s: place %.0f %.0f %.0f %.0f"), bLies ? TEXT("A lying") : TEXT("A"), *Line.Id, *Layer, Eye.X, Eye.Y, Eye.Z - 4, FMath::RadiansToDegrees(FMath::Atan2(On.Y, On.X)));
		}
		++Boards;
		Lies += bLies;
		Dead += !bWorks;
		Box(Plate, 0, 0, FVector2D(WideM, HighM), 0, 0.06);
		for (const double Edge : { -1.0, 1.0 })
		{
			Box(bWorks ? Light : Frame, 0, Edge * HighM / 2, FVector2D(WideM + 0.2, 0.14), 0, 0.14);
			Box(Frame, Edge * WideM / 2, 0, FVector2D(0.14, HighM), 0, 0.14);
		}
		if (!bWorks) { continue; }
		const double BigM = RowM * 0.36, ThickM = RowM * (bLies ? 0.19 : 0.12);
		for (int32 r = 0; r < Rows; ++r)
		{
			const FCabRoadSign::FRow& Row = Sign.Rows[r];
			const FCabRoadSign::FRow& Shown = bLies ? Sign.Rows[Rows - 1 - r] : Row;
			const double High = (Rows - 1) * RowM / 2 - r * RowM;
			const FVector2D Centre(-WideM / 2 + RowM * 0.65, High);
			const int32 Kind = bLies ? Brush : Light;
			auto Rough = [&] { return bLies ? FVector2D(Random.FRandRange(-0.2f, 0.2f), Random.FRandRange(-0.2f, 0.2f)) : FVector2D::ZeroVector; };
			if (Shown.Climbs)
			{
				// Two roofs, one over the other
				for (const double Lift : { -0.3, 0.3 })
				{
					const FVector2D Tip = Centre + FVector2D(0, (Lift + 0.28 * Shown.Climbs) * BigM * 2) + Rough();
					for (const double Side : { -1.0, 1.0 }) { Stroke(Kind, Tip, Tip + FVector2D(Side * BigM * 0.85, -Shown.Climbs * BigM * 0.6) + Rough(), ThickM); }
				}
			}
			else
			{
				const double Turn = FMath::DegreesToRadians(FMath::Clamp(FMath::GridSnap(Shown.TurnDeg, 45.0), -135.0, 135.0));
				const FVector2D Goes(-FMath::Sin(Turn), FMath::Cos(Turn)), Beside(Goes.Y, -Goes.X);
				const FVector2D Tip = Centre + Goes * BigM + Rough();
				Stroke(Kind, Centre - Goes * BigM + Rough(), Tip, ThickM);
				for (const double Side : { -1.0, 1.0 }) { Stroke(Kind, Tip, Tip - Goes * BigM * 0.75 + Beside * Side * BigM * 0.7 + Rough(), ThickM); }
			}
			FString Words = Row.Place;
			if (Row.Climbs) { Words = Content->Fill(Content->Text(TEXT("sign.floor")).Get(FString()), { { TEXT("floor"), FString::FromInt(Row.Floor) } }); }
			else if (const FCabItem* District = Content->Find(TEXT("map/districts/districts"), Row.District)) { Words = District->Text(TEXT("name")); }
			UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
			Text->SetupAttachment(RootComponent);
			Text->SetText(FText::FromString(Words));
			Text->SetTextMaterial(Letters);
			Text->SetWorldSize(LettersM * CabUnits::CmPerM);
			Text->SetTextRenderColor(Row.Climbs ? FColor(190, 225, 255) : FColor::White);
			Text->SetHorizontalAlignment(EHTA_Left);
			Text->SetVerticalAlignment(EVRTA_TextCenter);
			Text->SetCastShadow(false);
			Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Text->SetCullDistance(FarM * CabUnits::CmPerM);
			// Letters look the way of their own X, back at whoever comes
			Text->SetWorldLocationAndRotation(At(-WideM / 2 + RowM * 1.3, High, 0.12), Turned(-On, Up));
			Text->RegisterComponent();
			// A long name is pressed together, so that it stays on the board
			const double Has = WideM - RowM * 1.3 - 0.4, Needs = Text->GetTextLocalSize().Y / CabUnits::CmPerM;
			if (Needs > Has) { Text->SetXScale(Has / Needs); }
			++Texts;
		}
	}
	const FLinearColor Colours[Kinds] = { FLinearColor(0.01f, 0.016f, 0.022f), FLinearColor(0.03f, 0.04f, 0.045f), FLinearColor(0.45f, 0.85f, 1.f), FLinearColor(1.f, 0.16f, 0.03f) };
	for (int32 i = 0; i < Kinds; ++i)
	{
		UInstancedStaticMeshComponent* Many = NewObject<UInstancedStaticMeshComponent>(this, *FString::Printf(TEXT("Signs_%d"), i));
		Many->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Many->SetCanEverAffectNavigation(false);
		Many->SetStaticMesh(Cube);
		Many->SetCastShadow(false);
		Many->SetCullDistances(FarM * 0.9 * CabUnits::CmPerM, FarM * CabUnits::CmPerM);
		Many->SetupAttachment(RootComponent);
		if (i == Plate && Dim) { Many->SetMaterial(0, Dim); }
		else
		{
			UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Paint, this);
			Look->SetVectorParameterValue(TEXT("Colour"), i == Light ? FLinearColor::Black : Colours[i]);
			Look->SetVectorParameterValue(TEXT("Glow"), i == Frame || i == Plate ? FLinearColor::Black : Colours[i]);
			Look->SetScalarParameterValue(TEXT("GlowPower"), i == Light ? 2.5f : i == Brush ? 0.3f : 0.f);
			Many->SetMaterial(0, Look);
		}
		Many->RegisterComponent();
		Many->AddInstances(Boxes[i], false, true);
	}
	UE_LOG(LogCabSigns, Display, TEXT("%d signs before junctions with %d names, %d dead and %d that lie. %d were moved out of a wall"), Boards, Texts, Dead, Lies, Moved);
}
