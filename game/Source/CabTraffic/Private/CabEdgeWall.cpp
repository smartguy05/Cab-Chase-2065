#include "CabEdgeWall.h"

#include "CabContent.h"
#include "CabEdge.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabEdge, Log, All);

namespace
{
	constexpr double WallLongM = 110, PileLongM = 55, ShelfM = 430, FanOutM = -5, CornerM = 13; // As tools/edge/edge.py makes them
	constexpr double GroundM = 2600, GasFarM = 30000;
	constexpr int32 SignsMost = 9;

	FVector SideOut(int32 Side) { return FVector(Side == 0 ? 1 : Side == 2 ? -1 : 0, Side == 1 ? 1 : Side == 3 ? -1 : 0, 0); }
	FVector SideAlong(int32 Side) { const FVector O = SideOut(Side); return FVector(-O.Y, O.X, 0); }
	// Models have +X out of the city
	FQuat EdgeFacing(int32 Side) { return FRotator(0, -90.0 * Side, 0).Quaternion(); }
	FVector EdgeAt(int32 Side, double OutM, double AlongM, double UpM) { return SideOut(Side) * OutM + SideAlong(Side) * AlongM + FVector(0, 0, UpM); }
	UStaticMesh* EdgeBasic(const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name)); }
}

FVector ACabEdgeWall::FLattice::PlaceOf(const FSpot& Spot) const { return EdgeAt(Spot.Side, AtM, Spot.Along * AlongM, (Spot.Up + 0.5) * ApartM); }

TArray<ACabEdgeWall::FSpot> ACabEdgeWall::FLattice::Near(const FVector& Place) const
{
	TArray<FSpot> Made;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		if (FMath::Abs(FVector::DotProduct(Place, SideOut(Side)) - AtM) > SeenM) { continue; }
		const int32 Mid = FMath::RoundToInt32(FVector::DotProduct(Place, SideAlong(Side)) / AlongM), Up = FMath::Max(0, FMath::FloorToInt32(Place.Z / ApartM)), Last = FMath::FloorToInt32(AtM / AlongM);
		for (int32 i = Mid - 1; i <= Mid + 1; ++i)
		{
			const FSpot Spot{ Side, i, Up };
			if (FMath::Abs(i) <= Last && FVector::Dist(PlaceOf(Spot), Place) < SeenM) { Made.Add(Spot); }
		}
	}
	return Made;
}

ACabEdgeWall::ACabEdgeWall()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Ear = CreateDefaultSubobject<USceneComponent>(TEXT("Ear"));
	Ear->SetupAttachment(RootComponent);
}

void ACabEdgeWall::Build()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const CabEdge::FNumbers& Edge = CabEdge::Numbers();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("edge.")) + Name).Get(0); };
	if (Edge.WallM > 1e6) { UE_LOG(LogCabEdge, Error, TEXT("The city has no edge: edge is missing in tuning.json")); return; }
	auto Many = [&](const TCHAR* Name, UStaticMesh* Mesh, UMaterialInterface* Look, const TArray<FTransform>& Where, bool bSolid, bool bMoves)
	{
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this, Name);
		if (!Mesh) { UE_LOG(LogCabEdge, Error, TEXT("There is no model for %s at the edge of the city"), Name); return Part; }
		if (bMoves) { CabMoves(*Part); }
		Part->SetMobility(bMoves ? EComponentMobility::Movable : EComponentMobility::Static);
		Part->SetStaticMesh(Mesh);
		if (Look) { Part->SetMaterial(0, Look); }
		Part->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		Part->SetCanEverAffectNavigation(false);
		if (bMoves) { Part->SetupAttachment(RootComponent); }
		Part->RegisterComponent();
		Part->AddInstances(Where, false, true);
		return Part;
	};
	auto Model = [](const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), Name, Name, Name)); };

	TArray<FTransform> Walls, Corners, Piles[2];
	FRandomStream Dice(19);
	const int32 Lengths = FMath::RoundToInt32(2 * Edge.WallM / WallLongM);
	const TArray<double> FansAt = Content->TuningList(TEXT("edge.fans_at_m"));
	for (int32 Side = 0; Side < 4; ++Side)
	{
		for (int32 i = 0; i < Lengths; ++i)
		{
			const double Mid = (i + 0.5) * WallLongM - Edge.WallM;
			Walls.Add(FTransform(EdgeFacing(Side), CabUnits::ToUnreal(EdgeAt(Side, Edge.WallM, Mid, 0))));
			for (const double Up : FansAt)
			{
				FanAt.Add(FTransform(FRotator(0, -90.0 * Side, Dice.FRandRange(0.f, 360.f)), CabUnits::ToUnreal(EdgeAt(Side, Edge.WallM + FanOutM, Mid, Up))));
				FanPlace.Add(EdgeAt(Side, Edge.WallM, Mid, Up));
			}
			for (const double Foot : { 0.0, ShelfM })
			{
				for (const double Half : { -0.5, 0.5 })
				{
					// Turned round along the wall every other time, so that two of a kind are not seen side by side
					const FVector Size(1, Dice.FRand() < 0.5 ? -1 : 1, Dice.FRandRange(0.8f, 1.15f));
					Piles[Dice.RandRange(0, 1)].Add(FTransform(EdgeFacing(Side), CabUnits::ToUnreal(EdgeAt(Side, Edge.WallM - 1, Mid + Half * PileLongM, Foot)), Size));
				}
			}
		}
		Corners.Add(FTransform(EdgeFacing(Side), CabUnits::ToUnreal(EdgeAt(Side, Edge.WallM + CornerM, Edge.WallM + CornerM, 0))));
	}
	Many(TEXT("Wall"), Model(TEXT("edge_wall")), nullptr, Walls, true, false);
	Many(TEXT("Corners"), Model(TEXT("edge_corner")), nullptr, Corners, true, false);
	Many(TEXT("PilesA"), Model(TEXT("edge_pile_a")), nullptr, Piles[0], true, false);
	Many(TEXT("PilesB"), Model(TEXT("edge_pile_b")), nullptr, Piles[1], true, false);
	Fans = Many(TEXT("Fans"), Model(TEXT("edge_fan")), nullptr, FanAt, false, true);

	// The old ground goes on to the wall. In pieces, because Unreal is slow with anything longer than a kilometre
	TArray<FTransform> Floor;
	const double Strip = Edge.WallM + 5 - GroundM, Whole = 2 * (GroundM + Strip);
	constexpr int32 Pieces = 8;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		for (int32 i = 0; i < Pieces; ++i)
		{
			// Two sides have the corners
			const double Long = (Side % 2 ? 2 * GroundM : Whole) / Pieces;
			Floor.Add(FTransform(EdgeFacing(Side), CabUnits::ToUnreal(EdgeAt(Side, GroundM + Strip / 2, (i + 0.5 - Pieces / 2.0) * Long, -2)), FVector(Strip, Long, 4)));
		}
	}
	Many(TEXT("Floor"), EdgeBasic(TEXT("Cube")), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Ground.M_Ground")), Floor, true, false);

	// The gas outside
	UMaterialInterface* Gas = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Gas.M_Gas"));
	if (!Gas) { UE_LOG(LogCabEdge, Error, TEXT("There is no gas outside. Run game/tools/import_city.sh gas")); }
	const double Near = Edge.WallM + 12, Deep = GasFarM - Near;
	for (int32 Side = 0; Side < 4 && Gas; ++Side)
	{
		UStaticMeshComponent* Sea = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("Gas%d"), Side));
		Sea->SetMobility(EComponentMobility::Static);
		Sea->SetStaticMesh(EdgeBasic(TEXT("Plane")));
		Sea->SetMaterial(0, Gas);
		Sea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sea->SetCastShadow(false);
		Sea->bAffectDistanceFieldLighting = false;
		const double Long = Side % 2 ? 2 * Near : 2 * GasFarM;
		Sea->SetWorldTransform(FTransform(EdgeFacing(Side), CabUnits::ToUnreal(EdgeAt(Side, Near + Deep / 2, 0, Edge.GasM)), FVector(Deep, Long, 1)));
		Sea->RegisterComponent();
	}

	Lattice.AtM = Edge.FullM;
	Lattice.AlongM = FMath::Max(10.0, G(TEXT("sign.along_m")));
	Lattice.ApartM = FMath::Max(10.0, G(TEXT("sign.apart_m")));
	Lattice.SeenM = G(TEXT("sign.seen_m"));
	GrowsS = FMath::Max(0.01, G(TEXT("sign.grows_s")));
	FanDegS = G(TEXT("fan_deg_s"));
	FansWithinM = G(TEXT("fans_turn_within_m"));
	FansHeardM = G(TEXT("fans_heard_m"));
	FansLoud = G(TEXT("fans_loud"));
	AlarmLoud = G(TEXT("alarm_loud"));
	auto Word = [&](const TCHAR* Id) { return Content->Text(Id).Get(FString()).ToUpper(); };
	Turn = Word(TEXT("edge.sign"));
	Ends = Word(TEXT("edge.sign.more"));
	Home = Word(TEXT("edge.home"));
	HomeMore = Word(TEXT("edge.home.more"));
	for (int32 i = 0; i < SignsMost; ++i) { MakeSign(G(TEXT("sign.wide_m")), G(TEXT("sign.tall_m"))); }
	FanLoop.Fit(Ear, TEXT("FansHeard"), FansHeardM * 0.15, FansHeardM);
	AlarmLoop.Fit(RootComponent, TEXT("AlarmHeard"), 100, 100, true);
	UE_LOG(LogCabEdge, Display, TEXT("The city ends %.0f m from its middle: %d lengths of wall, %d fans, %d piles"), Edge.WallM, Walls.Num(), FanAt.Num(), Piles[0].Num() + Piles[1].Num());
}

// A sheet of light in a frame, with two lines of words. It faces whoever comes from the city.
void ACabEdgeWall::MakeSign(double WideM, double TallM)
{
	USceneComponent* Board = NewObject<USceneComponent>(this);
	Board->SetupAttachment(RootComponent);
	Board->RegisterComponent();
	UMaterialInterface* Sheet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_LightSheet.M_LightSheet"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	const FLinearColor Red(1.f, 0.09f, 0.02f);
	auto Bar = [&](double Y, double Z, double Wide, double Tall, double Thick, double Power, double Roll)
	{
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
		CabMoves(*Part);
		Part->SetStaticMesh(EdgeBasic(TEXT("Cube")));
		if (Sheet)
		{
			UMaterialInstanceDynamic* Lit = UMaterialInstanceDynamic::Create(Sheet, this);
			Lit->SetVectorParameterValue(TEXT("Glow"), Red);
			Lit->SetScalarParameterValue(TEXT("GlowPower"), Power);
			Lit->SetScalarParameterValue(TEXT("Thick"), Thick);
			Part->SetMaterial(0, Lit);
		}
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetupAttachment(Board);
		Part->SetRelativeTransform(FTransform(FRotator(0, 0, Roll), FVector(0, Y, Z) * CabUnits::CmPerM, FVector(0.05, Wide, Tall)));
		Part->RegisterComponent();
	};
	Bar(0, 0, WideM, TallM, 0.3, 0.35, 0);
	for (const double S : { -1.0, 1.0 })
	{
		Bar(0, S * TallM / 2, WideM + 0.8, 0.8, 0.95, 6, 0);
		Bar(S * WideM / 2, 0, 0.8, TallM, 0.95, 6, 0);
		// Lines that go on past the sign, so that it is clear that this is an edge
		Bar(S * WideM * 0.82, 0, WideM * 0.5, 0.35, 0.8, 4, 0);
		// A crossed field at each end
		for (const double R : { -45.0, 45.0 }) { Bar(S * (WideM / 2 - TallM * 0.2), TallM * 0.12, 1, TallM * 0.32, 0.95, 6, R); }
	}
	for (int32 Line = 0; Line < 2; ++Line)
	{
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
		Text->SetupAttachment(Board);
		if (Letters) { Text->SetTextMaterial(Letters); }
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetWorldSize(TallM * (Line ? 0.13 : 0.34) * CabUnits::CmPerM);
		Text->SetCastShadow(false);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetRelativeLocation(FVector(0.3, 0, TallM * (Line ? -0.24 : 0.12)) * CabUnits::CmPerM);
		Text->RegisterComponent();
		Words.Add(Text);
	}
	Board->SetVisibility(false, true);
	Boards.Add(Board);
	Signs.AddDefaulted();
}

void ACabEdgeWall::Fly(double ClockS, double Seconds)
{
	if (Signs.IsEmpty()) { return; }
	TArray<FVector> Players;
	bool bAlarm = false;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It)
	{
		if (!It->Flight() || !It->Damage() || It->Damage()->IsWrecked()) { continue; }
		Players.Add(It->Flight()->State.Place);
		bAlarm |= CabEdge::Grid(Players.Last()) < 1;
	}
	// The fans, where somebody sees them turn
	bool bTurned = false;
	double Nearest = FansHeardM;
	FVector Loudest = FVector::ZeroVector;
	const double Spin = FMath::Fmod(ClockS * FanDegS, 360.0);
	for (int32 i = 0; i < FanPlace.Num() && Fans && Players.Num(); ++i)
	{
		double Away = UE_DOUBLE_BIG_NUMBER;
		for (const FVector& One : Players) { Away = FMath::Min(Away, FVector::Dist(One, FanPlace[i])); }
		if (Away < Nearest) { Nearest = Away; Loudest = FanPlace[i]; }
		if (Away > FansWithinM) { continue; }
		FTransform Now = FanAt[i];
		Now.SetRotation(Now.GetRotation() * FQuat(FVector::ForwardVector, FMath::DegreesToRadians(Spin)));
		Fans->UpdateInstanceTransform(i, Now, false, false, true);
		bTurned = true;
	}
	if (bTurned) { Fans->MarkRenderStateDirty(); }
	if (Nearest < FansHeardM)
	{
		Ear->SetWorldLocation(CabUnits::ToUnreal(Loudest));
		FanLoop.Feed(FansLoud, [this](TArrayView<int16> Out16s) { FanVoice.Make(Out16s, TEXT("fans")); });
	}
	else { FanLoop.Stop(); }
	if (bAlarm) { AlarmLoop.Feed(AlarmLoud, [this](TArrayView<int16> Out16s) { AlarmVoice.Make(Out16s, TEXT("alarm")); }); }
	else { AlarmLoop.Stop(); }

	// The signs
	for (FSign& One : Signs) { One.bWanted = false; }
	TArray<TPair<FSpot, bool>> New;
	for (const FVector& Place : Players)
	{
		for (const FSpot& Spot : Lattice.Near(Place))
		{
			const bool bBack = FVector::DotProduct(Place, SideOut(Spot.Side)) > Lattice.AtM;
			FSign* Is = Signs.FindByPredicate([&](const FSign& One) { return One.bShown && One.Spot == Spot && One.bBack == bBack; });
			if (Is) { Is->bWanted = true; }
			else { New.Add({ Spot, bBack }); }
		}
	}
	for (const TPair<FSpot, bool>& Ask : New)
	{
		const int32 i = Signs.IndexOfByPredicate([](const FSign& One) { return !One.bShown; });
		if (i == INDEX_NONE) { break; }
		FSign& One = Signs[i];
		One = { Ask.Key, true, true, Ask.Value, 0 };
		const FColor Colour = Ask.Value ? FColor(120, 255, 170) : FColor(255, 232, 200);
		Words[i * 2]->SetText(FText::FromString(Ask.Value ? Home : Turn));
		Words[i * 2 + 1]->SetText(FText::FromString(Ask.Value ? HomeMore : Ends));
		for (int32 Line = 0; Line < 2; ++Line) { Words[i * 2 + Line]->SetTextRenderColor(Colour); }
		Boards[i]->SetWorldLocationAndRotation(CabUnits::ToUnreal(Lattice.PlaceOf(Ask.Key)), (FRotator(0, -90.0 * Ask.Key.Side + (Ask.Value ? 0 : 180), 0)));
		Boards[i]->SetWorldScale3D(FVector(1, 1, 0.01));
		Boards[i]->SetVisibility(true, true);
	}
	for (int32 i = 0; i < Signs.Num(); ++i)
	{
		FSign& One = Signs[i];
		if (!One.bShown) { continue; }
		const double Was = One.Open;
		One.Open = FMath::Clamp(One.Open + (One.bWanted ? 1 : -1) * Seconds / GrowsS, 0.0, 1.0);
		if (One.Open <= 0 && !One.bWanted) { One.bShown = false; Boards[i]->SetVisibility(false, true); continue; }
		// It opens from a line of light
		if (Was != One.Open) { Boards[i]->SetWorldScale3D(FVector(1, 1, FMath::Max(0.01, FMath::InterpEaseOut(0.0, 1.0, One.Open, 2.0)))); }
	}
}
