#include "CityLook.h"

#include "Chance.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "MarkerRules.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "SceneAssets.h"

using namespace CabTest;

// How long this class takes, in the recording. The other columns are Unreal's own.
CSV_DEFINE_CATEGORY(CabLook, true);

namespace
{
	constexpr int32 BoardData = 6;  // Own data of a board or a sign. See the board material
	constexpr int32 HaloData = 6;
	constexpr int32 BeamData = 3;
	constexpr int32 MarkerData = 6;
	constexpr int32 MarkerSignData = 9;
	constexpr int32 PuffDataCount = 7;
	constexpr double SunPower = 7;

	double Kmh(const FVector& Velocity) { return Velocity.Size() * 3.6; }

	FTransform Facing(const FVector& Metres, const FVector& Way, const FVector& Scale)
	{
		return FTransform(FRotationMatrix::MakeFromXZ(Way, FVector::UpVector).ToQuat(), Metres * 100, Scale);
	}

	// The width of a box that faces along x or y.
	double WidthOf(const FBoard& Board) { return Board.Box.GetSize()[Board.Facing.X != 0 ? 1 : 0]; }

	float StateOf(const FBoard& Board) { return Board.bDead ? 0 : Board.bFlickers ? 2 : 1; }
}

int32 ACityLook::PoliceFor(int32 Players, int32 NearCars, const FLookSettings& Look)
{
	return FMath::Min(NearCars, FMath::DivideAndRoundUp(Look.Searchlights, FMath::Max(1, Players)));
}

bool ACityLook::Start(const FSettings& InSettings, const FLookSettings& InLook, const FDressSettings& InDress, EQuality InQuality,
	UDirectionalLightComponent* InSun, USkyLightComponent* InSky, UExponentialHeightFogComponent* InFogPart, int32 Players, FString& Error)
{
	Settings = InSettings;
	Look = InLook;
	Giants = GorgeGiants(InSettings, InLook);
	Dress = InDress;
	FogKind = FogKindFor(InQuality, true);
	bLow = InQuality == EQuality::Low;
	Sun = InSun;
	Sky = InSky;
	Fog = InFogPart;

	TArray<FString> Names = {TEXT("SM_Board"), TEXT("SM_Sign"), TEXT("SM_Halo"), TEXT("SM_Beam"), TEXT("SM_Puff"), TEXT("SM_Walkway"), TEXT("SM_Cable"), TEXT("SM_Marker"), TEXT("SM_MarkerSign")};
	for (int32 Kind = 0; Kind < DetailKindCount; ++Kind)
	{
		Names.Add(FString::Printf(TEXT("SM_Detail_%d"), Kind));
	}
	CleanWall = LoadObject<UMaterialInterface>(nullptr, *LookPath(TEXT("MI_DetailHigh")));
	UMaterialParameterCollection* Light = LoadObject<UMaterialParameterCollection>(nullptr, *LightPath());
	bool bGood = CleanWall && Light;
	for (const FString& Name : Names)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *LookPath(Name));
		bGood &= Mesh != nullptr;
		Meshes.Add(*Name, Mesh);
	}
	if (!bGood)
	{
		Error = TEXT("some generated assets are missing. Run generate.sh first");
		return false;
	}
	for (const TCHAR* Name : {TEXT("SM_Board"), TEXT("SM_Sign"), TEXT("SM_Halo"), TEXT("SM_Marker"), TEXT("SM_MarkerSign")})
	{
		Clocks.Add(UMaterialInstanceDynamic::Create(Meshes[Name]->GetMaterial(0), this));
	}
	Clocks[0]->SetScalarParameterValue(TEXT("Glow"), float(Dress.BoardGlow));
	Clocks[1]->SetScalarParameterValue(TEXT("Glow"), float(Dress.SignGlow));
	for (const int32 Marker : {3, 4})
	{
		Clocks[Marker]->SetScalarParameterValue(TEXT("FadeIn"), float(Look.MarkerFadeIn * 100));
	}
	Clocks[3]->SetScalarParameterValue(TEXT("Every"), float(Look.MarkerPulse));
	GetWorld()->GetParameterCollectionInstance(Light)->SetScalarParameterValue(TEXT("TrimLight"), float(bLow ? Dress.LowTrimLight : Dress.TrimLight));
	GetWorld()->GetParameterCollectionInstance(Light)->SetScalarParameterValue(TEXT("WallLamps"), float(Dress.WallLamps));
	GetWorld()->GetParameterCollectionInstance(Light)->SetScalarParameterValue(TEXT("VehicleLight"), float(Dress.VehicleLight));

	Fog->SetVolumetricFog(FogKind == EFogKind::Volumetric);
	Fog->SetVolumetricFogDistance(float(Dress.FogVolume * 100));
	Fog->SetVolumetricFogScatteringDistribution(0.35f);

	const auto Lamp = [&](auto*& Part)
	{
		using FPart = std::remove_reference_t<decltype(*Part)>;
		Part = NewObject<FPart>(this);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetIntensityUnits(ELightUnits::Candelas);
		Part->SetIntensity(0);
		Part->SetCastShadows(false); // Many small lamps with shadows would cost far more than they show
		Part->SetVolumetricScatteringIntensity(float(Dress.LampFog));
	};
	for (int32 I = 0; I < Dress.AdvertLights * Players; ++I)
	{
		UPointLightComponent* Part;
		Lamp(Part);
		Part->SetVisibility(false);
		Part->RegisterComponent();
		AdvertLamps.Add(Part);
	}
	AdvertLights.SetNum(AdvertLamps.Num());
	for (int32 I = 0; I < Players; ++I)
	{
		USpotLightComponent* Part;
		Lamp(Part);
		Part->SetLightColor(FLinearColor(1, 0.86f, 0.62f));
		Part->SetOuterConeAngle(float(Dress.HeadlightAngle / 2));
		Part->SetInnerConeAngle(float(Dress.HeadlightAngle / 5));
		Part->RegisterComponent();
		Headlights.Add(Part);

		// The roof sign lights the cab itself, so that it is never only a black shape
		UPointLightComponent* Roof;
		Lamp(Roof);
		Roof->SetLightColor(FLinearColor(1, 0.7f, 0.3f));
		Roof->SetIntensity(float(Dress.RoofSignPower));
		Roof->SetAttenuationRadius(1500);
		Roof->RegisterComponent();
		RoofLamps.Add(Roof);
	}
	for (int32 I = 0; I < Players * PoliceFor(Players, MAX_int32, Look); ++I)
	{
		USpotLightComponent* Part;
		Lamp(Part);
		Part->SetLightColor(FLinearColor(0.75f, 0.88f, 1));
		Part->SetIntensity(float(Dress.SearchlightPower));
		Part->SetAttenuationRadius(float(Look.SearchlightReach * 100));
		Part->SetOuterConeAngle(float(Look.SearchlightBeam / 2));
		Part->SetInnerConeAngle(float(Look.SearchlightBeam / 4));
		Part->RegisterComponent();
		Searchlights.Add(Part);
	}
	Beams = NewPart(Meshes[TEXT("SM_Beam")], nullptr, BeamData, false);
	Beams->SetMobility(EComponentMobility::Movable);
	Beams->RegisterComponent();
	Puffs = NewPart(Meshes[TEXT("SM_Puff")], nullptr, PuffDataCount, false);
	Puffs->SetMobility(EComponentMobility::Movable);
	Puffs->RegisterComponent();
	return true;
}

FString ACityLook::Summary() const
{
	const TCHAR* const Fogs[] = {TEXT("plain"), TEXT("cheap"), TEXT("volumetric")};
	return FString::Printf(TEXT("effects on, fog %s, %d blocks with billboards, %d with signs and detail, %d advert lights, %d headlights, %d searchlights"),
		Fogs[int32(FogKind)], Far.Num(), Near.Num(), AdvertLamps.Num(), Headlights.Num(), Searchlights.Num());
}

double ACityLook::Seed(const FBlock& Block, int32 Index) const
{
	return FChance({Settings.Seed, 31, Block.X, Block.Y, Block.Z, Index}).Next();
}

// ---- Blocks ----

UInstancedStaticMeshComponent* ACityLook::NewPart(UStaticMesh* Mesh, UMaterialInterface* First, int32 OwnData, bool bShadow)
{
	UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Static);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCanEverAffectNavigation(false);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCastShadow(bShadow);
	Part->SetStaticMesh(Mesh);
	if (First)
	{
		Part->SetMaterial(0, First);
	}
	Part->SetNumCustomDataFloats(OwnData);
	return Part;
}

void ACityLook::AddPart(FDressed& To, UStaticMesh* Mesh, UMaterialInterface* First, int32 OwnData, bool bShadow, const TArray<FTransform>& Places, const TArray<float>& Data, double Reach)
{
	if (Places.IsEmpty())
	{
		return;
	}
	// One group for each block, filled before it is registered. So a block that comes or goes never
	// makes Unreal work on the others again.
	UInstancedStaticMeshComponent* Part = NewPart(Mesh, First, OwnData, bShadow);
	const TArray<FPrimitiveInstanceId> Ids = Part->AddInstancesById(Places, true, false);
	for (int32 I = 0; I < Ids.Num() && OwnData > 0; ++I)
	{
		Part->SetCustomDataById(Ids[I], TArrayView<const float>(Data).Slice(I * OwnData, OwnData));
	}
	if (!To.Boards.IsEmpty() && To.Parts.IsEmpty())
	{
		To.BoardIds = Ids;
	}
	if (Reach > 0)
	{
		Part->SetCullDistances(0, int32(Reach * 100));
	}
	Part->RegisterComponent();
	To.Parts.Add(Part);
}

ACityLook::FDressed ACityLook::DressFar(const FBlock& Block)
{
	CSV_SCOPED_TIMING_STAT(CabLook, DressAdverts);
	FDressed Dressed;
	Dressed.Boards = BoardsIn(Block, Settings, Look, Giants);
	Dressed.Moving.Init(false, Dressed.Boards.Num());
	TArray<FTransform> Places, Glows;
	TArray<float> Data, GlowData;
	for (int32 I = 0; I < Dressed.Boards.Num(); ++I)
	{
		const FBoard& Board = Dressed.Boards[I];
		const FVector Middle = Board.Box.GetCenter();
		const double Wide = WidthOf(Board);
		const double High = Board.Box.GetSize().Z;
		const float OwnSeed = float(Seed(Block, I));
		Places.Add(Facing(Middle, Board.Facing, FVector(1, Wide, High)));
		Data.Append({float(Board.Picture), StateOf(Board), OwnSeed, 0, float(Wide), float(High)});
		const double Strength = Dress.Halo * Haze(Middle.Z, Look);
		if (!Board.bDead && Strength > 0.05)
		{
			const FLinearColor Colour = PictureColours[Board.Picture] * float(Strength);
			Glows.Add(Facing(Middle + Board.Facing * 1.2, Board.Facing, FVector(1, Wide * 2 + 12, High * 2 + 12)));
			GlowData.Append({Colour.R, Colour.G, Colour.B, StateOf(Board), OwnSeed, float(Dress.HaloFade * FogDensity(Middle.Z, Look))});
		}
	}
	AddPart(Dressed, Meshes[TEXT("SM_Board")], Clocks[0], BoardData, false, Places, Data);
	AddPart(Dressed, Meshes[TEXT("SM_Halo")], Clocks[2], HaloData, false, Glows, GlowData);
	return Dressed;
}

ACityLook::FDressed ACityLook::DressNear(const FBlock& Block)
{
	CSV_SCOPED_TIMING_STAT(CabLook, DressDetail);
	FDressed Dressed;
	TArray<FTransform> Places, Glows;
	TArray<float> Data, GlowData;
	const TArray<FBoard> Signs = SignsIn(Block, Settings, Look);
	for (int32 I = 0; I < Signs.Num(); ++I)
	{
		const FBoard& Sign = Signs[I];
		const FVector Middle = Sign.Box.GetCenter();
		const double Wide = WidthOf(Sign);
		const double High = Sign.Box.GetSize().Z;
		const float OwnSeed = float(Seed(Block, 1000 + I));
		const int32 Tint = int32(Seed(Block, 2000 + I) * UE_ARRAY_COUNT(NeonColours));
		Places.Add(Facing(Middle, Sign.Facing, FVector(1, Wide, High)));
		Data.Append({float(Sign.Picture), StateOf(Sign), OwnSeed, float(Tint), float(Wide), float(High)});
		const double Strength = Dress.Halo * Haze(Middle.Z, Look);
		if (!Sign.bDead && Strength > 0.1)
		{
			const FLinearColor Colour = NeonColours[Tint] * float(Strength);
			Glows.Add(Facing(Middle + Sign.Facing * 0.8, Sign.Facing, FVector(1, Wide * 2.5 + 6, High * 2 + 6)));
			GlowData.Append({Colour.R, Colour.G, Colour.B, StateOf(Sign), OwnSeed, float(Dress.HaloFade * FogDensity(Middle.Z, Look))});
		}
	}
	AddPart(Dressed, Meshes[TEXT("SM_Sign")], Clocks[1], BoardData, false, Places, Data);
	AddPart(Dressed, Meshes[TEXT("SM_Halo")], Clocks[2], HaloData, false, Glows, GlowData);

	UMaterialInterface* Wall = LayerAt((Block.Z + 0.5) * Settings.BlockSize.Z, Look) >= ELayer::Glassline ? CleanWall.Get() : nullptr;
	TArray<FTransform> Kinds[DetailKindCount];
	for (const FDetail& Detail : DetailsIn(Block, Settings, Look, Dress))
	{
		const FVector Size = Detail.Box.GetSize();
		const FVector& Made = DetailSizes[int32(Detail.Kind)];
		const int32 Axis = Detail.Facing.X != 0 ? 0 : 1;
		FVector Base = Detail.Box.GetCenter() - Detail.Facing * Size[Axis] / 2;
		Base.Z = Detail.Box.Min.Z;
		Kinds[int32(Detail.Kind)].Add(Facing(Base, Detail.Facing, FVector(Size[Axis] / Made.Z, Size[1 - Axis] / Made.X, Size.Z / Made.Y)));
	}
	for (int32 Kind = 0; Kind < DetailKindCount; ++Kind)
	{
		AddPart(Dressed, Meshes[*FString::Printf(TEXT("SM_Detail_%d"), Kind)], Wall, 0, true, Kinds[Kind], {});
	}

	TArray<FTransform> Walkways, Cables;
	for (const FLink& Link : LinksIn(Block, Settings, Look))
	{
		// They reach through the space in front of both walls.
		const FVector Along = (Link.To - Link.From).GetSafeNormal();
		const FVector From = Link.From - Along * WallSkin;
		const double Length = FVector::Distance(Link.From, Link.To) + 2 * WallSkin;
		const FVector Size = Link.Box.GetSize();
		const double Wide = Along.X != 0 ? Size.Y : Size.X;
		(Link.bCable ? Cables : Walkways).Add(Facing(From, Along, FVector(Length / LinkLength, Link.bCable ? 1 : Wide / WalkwayWidth, 1)));
	}
	AddPart(Dressed, Meshes[TEXT("SM_Walkway")], Wall, 0, true, Walkways, {});
	AddPart(Dressed, Meshes[TEXT("SM_Cable")], nullptr, 0, false, Cables, {});
	AddMarkers(Dressed, Block);
	return Dressed;
}

void ACityLook::AddMarkers(FDressed& To, const FBlock& Block)
{
	const double Bar = 0.14 * Dress.MarkerThick; // How thick the bars of arrows and gates are
	TArray<FTransform> Bars, Words;
	TArray<float> BarData, WordData;
	const TArray<FMarker> Markers = MarkersIn(Block, Settings, Look);
	for (int32 I = 0; I < Markers.Num(); ++I)
	{
		const FMarker& Marker = Markers[I];
		if (Marker.bDead)
		{
			continue; // A dead hologram cannot be seen at all
		}
		const ELayer Layer = LayerAt(Marker.Position.Z, Look);
		const int32 Which = int32(Layer) - 1;
		const FLinearColor Colour = MarkerColours[Which] * float(MarkerGlow(Layer, Look) * Dress.MarkerLight);
		const float State = Marker.bFlickers ? 2 : 1;
		const float OwnSeed = float(Seed(Block, 3000 + I));
		const FVector Way = Marker.Facing;
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Way);
		const FVector Up = FVector::UpVector;
		const FVector Half = Marker.Size / 2;
		const auto AddBar = [&](const FVector& From, const FVector& Until, double Thick, float Phase)
		{
			const FVector Along = Until - From;
			Bars.Add(Facing(Marker.Position + (From + Until) / 2, Along, FVector(Along.Size(), Thick, Thick)));
			BarData.Append({Colour.R, Colour.G, Colour.B, State, OwnSeed, Phase});
		};
		const auto AddWords = [&](const FVector& At, double Wide, double High, bool bGate)
		{
			// They face the traffic that comes
			Words.Add(Facing(Marker.Position + At, -Way, FVector(1, Wide, High)));
			WordData.Append({Colour.R, Colour.G, Colour.B, State, OwnSeed, float(Which * 3 + int32(OwnSeed * 2.99f)), float(Wide), float(High), bGate ? 1.f : 0.f});
		};
		switch (Marker.Kind)
		{
		case EMarker::EdgeLight:
			AddBar(-Way * Half.X, Way * Half.X, Marker.Size.Y * Dress.MarkerThick, -1);
			break;
		case EMarker::Arrow:
		{
			// Like a roof, so that it is an arrow from behind and from above
			const FVector Flow = FMath::Abs(Way.X) > FMath::Abs(Way.Y) ? FVector(FMath::Sign(Way.X), 0, 0) : FVector(0, FMath::Sign(Way.Y), 0);
			const float Phase = float(FMath::Frac(Marker.Position.Dot(Flow) / (ArrowsInAWave * Look.MarkerArrowEvery)));
			const FVector Tip = Way * (Half.X - Bar) + Up * (Half.Z - Bar);
			AddBar(-Way * (Half.X - Bar) - Side * (Half.Y - Bar) - Up * (Half.Z - Bar), Tip, Bar, Phase);
			AddBar(-Way * (Half.X - Bar) + Side * (Half.Y - Bar) - Up * (Half.Z - Bar), Tip, Bar, Phase);
			break;
		}
		case EMarker::Gate:
			for (const double End : {-1.0, 1.0})
			{
				AddBar(Side * End * (Half.Y - Bar / 2) - Up * Half.Z, Side * End * (Half.Y - Bar / 2) + Up * Half.Z, Bar, -1);
				AddBar(-Side * Half.Y + Up * End * (Half.Z - Bar / 2), Side * Half.Y + Up * End * (Half.Z - Bar / 2), Bar, -1);
			}
			AddWords(Up * (Half.Z - 0.6), Marker.Size.Y - 0.6, 0.7, true);
			break;
		case EMarker::JunctionSign:
			AddWords(FVector::ZeroVector, Marker.Size.Y, Marker.Size.Z, false);
			break;
		}
	}
	AddPart(To, Meshes[TEXT("SM_Marker")], Clocks[3], MarkerData, false, Bars, BarData, Look.MarkerFadeIn);
	AddPart(To, Meshes[TEXT("SM_MarkerSign")], Clocks[4], MarkerSignData, false, Words, WordData, Look.MarkerFadeIn);
}

void ACityLook::Drop(FDressed& Dressed)
{
	for (UInstancedStaticMeshComponent* Part : Dressed.Parts)
	{
		Part->DestroyComponent();
	}
}

void ACityLook::Plan(const TArray<FViewer>& Viewers)
{
	const auto Compare = [&](TMap<FBlock, FDressed>& Shown, TArray<FBlock>& Queue, double Reach)
	{
		const TArray<FBlock> Wanted = SeenBlocks(Viewers, Reach, Settings, Look, Dress);
		TSet<FBlock> Keep;
		Keep.Reserve(Wanted.Num());
		Queue.Reset();
		for (const FBlock& Block : Wanted)
		{
			Keep.Add(Block);
			if (!Shown.Contains(Block))
			{
				Queue.Add(Block);
			}
		}
		for (auto It = Shown.CreateIterator(); It; ++It)
		{
			if (!Keep.Contains(It.Key()))
			{
				Drop(It.Value());
				It.RemoveCurrent();
			}
		}
	};
	Compare(Far, FarQueue, Dress.BoardReach);
	Compare(Near, NearQueue, Settings.FullDetail);

	// Billboards move only near a camera. Unreal gets one number again for each one that changes.
	for (TPair<FBlock, FDressed>& Pair : Far)
	{
		FDressed& Dressed = Pair.Value;
		if (Dressed.Boards.IsEmpty())
		{
			continue;
		}
		// Every board is inside its block, so most blocks can be passed over without looking at each board.
		const FVector Low = FVector(Pair.Key.X, Pair.Key.Y, Pair.Key.Z) * Settings.BlockSize;
		const FBox Block(Low, Low + Settings.BlockSize);
		const bool bNear = Viewers.ContainsByPredicate([&](const FViewer& Viewer) { return Block.ComputeSquaredDistanceToPoint(Viewer.Position) <= FMath::Square(Look.BoardMoves); });
		if (!bNear && Dressed.MovingCount == 0)
		{
			continue;
		}
		for (int32 I = 0; I < Dressed.Boards.Num(); ++I)
		{
			const bool bMoves = BoardMoves(Dressed.Boards[I], Viewers, Look);
			if (bMoves != Dressed.Moving[I])
			{
				Dressed.Moving[I] = bMoves;
				Dressed.MovingCount += bMoves ? 1 : -1;
				Dressed.Parts[0]->SetCustomDataValueById(Dressed.BoardIds[I], 3, bMoves);
			}
		}
	}
	ChooseLights(Viewers);
}

// ---- Light and fog ----

void ACityLook::ShowMood(const TArray<FViewer>& Viewers)
{
	double Lowest = MAX_dbl;
	double Highest = -MAX_dbl;
	for (const FViewer& Viewer : Viewers)
	{
		Lowest = FMath::Min(Lowest, Viewer.Position.Z);
		Highest = FMath::Max(Highest, Viewer.Position.Z);
	}
	if (FMath::Abs(Lowest - MoodLowest) < 5 && FMath::Abs(Highest - MoodHighest) < 5)
	{
		return; // Nobody could see the difference
	}
	MoodLowest = Lowest;
	MoodHighest = Highest;
	const double Height = (Lowest + Highest) / 2;

	const FDrawnFog Drawn = FogToDraw(Lowest, Highest, Look);
	FExponentialHeightFogData Smog;
	Smog.FogDensity = float(Drawn.SmogDensity);
	Smog.FogHeightFalloff = float(Drawn.SmogFalloff);
	Smog.FogHeightOffset = 0;
	Fog->SetWorldLocation(FVector(0, 0, Drawn.Height * 100));
	Fog->SetFogDensity(float(Drawn.Density));
	Fog->SetFogHeightFalloff(float(Drawn.Falloff));
	Fog->SetSecondFogData(Smog);
	Mood = MoodAt(Height, Look, Dress);
	Sun->SetIntensity(float(SunPower * Mood.Daylight * (bLow ? Dress.LowSun : 1)));
	Sky->SetIntensity(float(Mood.Daylight * (bLow ? Dress.LowSky : 1)));
	Fog->SetFogInscatteringColor(FLinearColor(float(Mood.Red), float(Mood.Green), float(Mood.Blue)));
	Fog->SetSkyAtmosphereAmbientContributionColorScale(FLinearColor(1, 1, 1) * float(0.5 * Mood.Daylight));
	const double Most = FMath::Max3(Mood.Red, Mood.Green, Mood.Blue);
	const auto Byte = [&](double Value) { return uint8(FMath::RoundToInt32(255 * FMath::Lerp(0.55, 0.95, Most > 0 ? Value / Most : 1))); };
	Fog->SetVolumetricFogAlbedo(FColor(Byte(Mood.Red), Byte(Mood.Green), Byte(Mood.Blue)));
	// The part of its own colour that Unreal gives only to the far fog. Without it there would be an edge.
	Fog->SetVolumetricFogEmissive(FLinearColor(float(Mood.Red), float(Mood.Green), float(Mood.Blue)) * float(FogDensity(Height, Look) * 100));
}

void ACityLook::ChooseLights(const TArray<FViewer>& Viewers)
{
	// The boards that light the camera's surroundings most: big, near and working.
	struct FBest
	{
		double Worth;
		FBlock Block;
		int32 Board;
	};
	TArray<FBest> Best;
	for (const TPair<FBlock, FDressed>& Pair : Far)
	{
		for (int32 I = 0; Pair.Value.MovingCount > 0 && I < Pair.Value.Boards.Num(); ++I)
		{
			const FBoard& Board = Pair.Value.Boards[I];
			if (!Pair.Value.Moving[I])
			{
				continue;
			}
			double Worth = 0;
			for (const FViewer& Viewer : Viewers)
			{
				const FVector Nearest = Board.Box.GetClosestPointTo(Viewer.Position);
				Worth = FMath::Max(Worth, WidthOf(Board) * Board.Box.GetSize().Z * SeenThrough(Viewer.Position, Nearest, Look) / (400 + FVector::DistSquared(Viewer.Position, Nearest)));
			}
			Best.Add({Worth, Pair.Key, I});
		}
	}
	Best.Sort([](const FBest& A, const FBest& B) { return A.Worth > B.Worth; });
	Best.SetNum(FMath::Min(Best.Num(), AdvertLights.Num()));

	// A light that stays keeps its place. The others fade out first, so that nothing jumps.
	for (FAdvertLight& Light : AdvertLights)
	{
		const int32 Found = Best.IndexOfByPredicate([&](const FBest& B) { return B.Board == Light.Board && B.Block == Light.Block; });
		if (Light.Board >= 0 && Found == INDEX_NONE)
		{
			Light.Target = 0;
		}
		else if (Found != INDEX_NONE)
		{
			Best.RemoveAt(Found);
		}
	}
	int32 Used = 0;
	for (int32 I = 0; I < AdvertLights.Num() && Used < Best.Num(); ++I)
	{
		FAdvertLight& Light = AdvertLights[I];
		if (Light.Power > 0.01f * Dress.AdvertPowerMost || (Light.Board >= 0 && Light.Target > 0))
		{
			continue;
		}
		const FBest Next = Best[Used++];
		const FBoard& Board = Far[Next.Block].Boards[Next.Board];
		const double Wide = WidthOf(Board);
		const double High = Board.Box.GetSize().Z;
		Light.Block = Next.Block;
		Light.Board = Next.Board;
		Light.Seed = Seed(Next.Block, Next.Board);
		Light.State = StateOf(Board);
		Light.Target = float(FMath::Min(Dress.AdvertPower * Wide * High, Dress.AdvertPowerMost));
		Light.Power = 0;
		UPointLightComponent* Lamp = AdvertLamps[I];
		const double Away = FMath::Clamp(0.35 * FMath::Min(Wide, High), 2.0, 20.0);
		Lamp->SetWorldLocation((Board.Box.GetCenter() + Board.Facing * Away) * 100);
		Lamp->SetAttenuationRadius(float(FMath::Clamp(2.2 * FMath::Max(Wide, High), 25.0, 130.0) * 100));
		Lamp->SetSourceRadius(float(0.2 * FMath::Min(Wide, High) * 100));
		Lamp->SetLightColor(PictureColours[Board.Picture]);
	}
}

void ACityLook::ShowLights(double Time, double Step)
{
	for (int32 I = 0; I < AdvertLights.Num(); ++I)
	{
		FAdvertLight& Light = AdvertLights[I];
		Light.Power = FMath::FInterpConstantTo(Light.Power, Light.Target, float(Step), float(Dress.AdvertPowerMost) * 3);
		UPointLightComponent* Lamp = AdvertLamps[I];
		if (Lamp->IsVisible() != (Light.Power > 0))
		{
			Lamp->SetVisibility(Light.Power > 0);
		}
		if (Light.Power <= 0)
		{
			Light.Board = -1;
			continue;
		}
		// The same slow flicker as the board itself. See Flicker in LookAssets.cpp
		const auto Chance = [](double X) { return FMath::Frac(FMath::Sin(X * 127.1 + 11.7) * 43758.5453); };
		const double Slow = Chance(FMath::FloorToDouble(Time * 1.3 + Light.Seed * 7) + Light.Seed * 31);
		const float Now = Light.Power * (Light.State < 1.5f ? 1 : Slow < 0.35 ? 0.06f : Slow < 0.7 ? 0.6f : 0.8f);
		if (!FMath::IsNearlyEqual(Lamp->Intensity, Now, 0.02f * Now))
		{
			Lamp->SetIntensity(Now);
		}
	}
}

void ACityLook::ShowBeams(double Time, const TArray<FMover>& Cabs, const TArray<FMover>& Cars)
{
	TArray<FTransform> Places;
	TArray<float> Data;
	const auto AddBeam = [&](const FVector& From, const FVector& Way, double Reach, double Degrees, const FLinearColor& Colour, double Strength)
	{
		const double Wide = Reach * FMath::Tan(FMath::DegreesToRadians(Degrees / 2));
		Places.Add(Facing(From, Way, FVector(Reach, Wide, Wide)));
		Data.Append({Colour.R * float(Strength), Colour.G * float(Strength), Colour.B * float(Strength)});
	};
	for (int32 I = 0; I < Cabs.Num(); ++I)
	{
		const FMover& Cab = Cabs[I];
		const FVector Way = Cab.Place.GetUnitAxis(EAxis::X);
		const FVector Side = Cab.Place.GetUnitAxis(EAxis::Y);
		const double Reach = HeadlightReach(Cab.Position.Z, Look);
		const FVector Nose = Cab.Position + Way * 2.7 - Cab.Place.GetUnitAxis(EAxis::Z) * 0.2;
		Headlights[I]->SetWorldLocationAndRotation(Nose * 100, FRotationMatrix::MakeFromX(Way).ToQuat());
		RoofLamps[I]->SetWorldLocation((Cab.Position - Way * 2.2 + Cab.Place.GetUnitAxis(EAxis::Z) * 2) * 100);
		if (!FMath::IsNearlyEqual(Headlights[I]->AttenuationRadius, Reach * 100, 50.0))
		{
			// Unreal fades a lamp out before the end of its reach, so a longer reach needs more light
			Headlights[I]->SetAttenuationRadius(float(Reach * 100));
			Headlights[I]->SetIntensity(float(Dress.HeadlightPower * FMath::Square(Reach / Look.HeadlightSmog)));
		}
		const double Strength = Dress.Beam * 0.5 * Haze(Cab.Position.Z, Look);
		for (const double Way2 : {-0.72, 0.72})
		{
			AddBeam(Nose + Side * Way2, Way, Reach * 0.7, 16, FLinearColor(1, 0.8f, 0.5f), Strength);
		}
	}
	for (int32 I = 0; I < Searchlights.Num(); ++I)
	{
		const FMover& Car = Cars[I];
		const FVector Way = SearchlightDirection(I, Time, Car.Velocity, Look);
		const FVector From = Car.Position + Car.Velocity.GetSafeNormal() * 2 - FVector(0, 0, 0.9);
		Searchlights[I]->SetWorldLocationAndRotation(From * 100, FRotationMatrix::MakeFromX(Way).ToQuat());
		AddBeam(From, Way, Look.SearchlightReach, Look.SearchlightBeam, FLinearColor(0.7f, 0.86f, 1), Dress.Beam * Haze(Car.Position.Z, Look));
	}
	if (Beams->GetInstanceCount() != Places.Num())
	{
		Beams->ClearInstances();
		Beams->AddInstances(Places, false, true, false);
	}
	Beams->BatchUpdateInstancesTransforms(0, Places, true, false, true);
	Beams->SetCustomData(0, Places.Num() - 1, Data, true);
}

// ---- Smog trails ----

void ACityLook::ShowPuffs(double Time, const TArray<FViewer>& Viewers, TFunctionRef<FMover(int32, double)> CabAt, const TArray<FMover>& Cars)
{
	PuffPlaces.Reset();
	PuffData.Reset();
	const FVector* Eye = nullptr;
	// Puffs go round the path of the vehicle in two curls that turn against each other, and drift out as they age.
	const auto Add = [&](const FMover& From, double Speed, double Age, double Part, double Drop, double Scale, double Weight)
	{
		const double Left = TrailStrength(Speed, Age, Look);
		const double Strength = Dress.PuffStrength * Weight * Left * Haze(From.Position.Z, Look);
		if (Strength < 0.004)
		{
			PuffPlaces.Add(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
			PuffData.AddZeroed(PuffDataCount);
			return;
		}
		const double Wild = SwirlStrength(Speed, Look);
		const double Hand = Part < 0.5 ? -1 : 1;
		const double Angle = Hand * (Part * 40 + (2 + 7 * Wild) * Age);
		const FVector Way = From.Place.GetUnitAxis(EAxis::X);
		const FVector Side = From.Place.GetUnitAxis(EAxis::Y);
		const FVector Up = From.Place.GetUnitAxis(EAxis::Z);
		const double Out = Scale * (0.9 + (0.4 + 1.1 * Wild) * Age);
		const FVector At = From.Position - Way * Drop + Side * (Hand * 1.3 * Scale + Out * FMath::Cos(Angle)) + Up * (Out * 0.8 * FMath::Sin(Angle) - 0.2);
		const double Size = 2 * Scale * (Dress.PuffSize + Dress.PuffGrowth * Age);
		const FVector ToEye = (*Eye - At).GetSafeNormal();
		PuffPlaces.Add(FTransform(FRotationMatrix::MakeFromXZ(ToEye, Up).ToQuat(), At * 100, FVector(1, Size, Size)));
		// Lit by the fog's own colour, with a little of the lifts' teal while it is new
		const float New = float(FMath::Exp(-3 * Age)) * 0.05f;
		const float Lift = 3.2f;
		PuffData.Append({float(Strength), float(Age / Look.Trail), float(Part), float(Hand * (0.4 + Wild)), float(Mood.Red) * Lift + 0.2f * New, float(Mood.Green) * Lift + New, float(Mood.Blue) * Lift + 0.8f * New});
	};
	const auto Random = [](int64 I, int32 Which) { return Hash({int32(I), Which, 41}) / 4294967296.0; };

	for (int32 Player = 0; Player < Viewers.Num(); ++Player)
	{
		Eye = &Viewers[Player].Position;
		const FMover Now = CabAt(Player, Time);
		const double Speed = Kmh(Now.Velocity);
		for (int32 I = 0; I < Dress.Wisps; ++I)
		{
			// From the nose to well behind the tail, then again as a new puff
			const double Turns = Time * FMath::Max(1.0, Now.Velocity.Size()) / 24 + double(I) / Dress.Wisps;
			const double Part = FMath::Frac(Turns);
			Add(Now, Speed, 0.6 * Part, Random(FMath::FloorToInt64(Turns), I), 14 * Part - 3, 0.7 + 0.5 * Part, FMath::Min(1.0, 5 * Part * (1 - Part)));
		}
		for (int32 I = 0; I < Dress.TrailPuffs; ++I)
		{
			// Each puff stays where it was made. Every one is made again when its time is over
			const double Turns = Time / Look.Trail + double(I) / Dress.TrailPuffs;
			const double Age = FMath::Frac(Turns) * Look.Trail;
			const FMover Then = CabAt(Player, FMath::Max(0.0, Time - Age));
			Add(Then, Kmh(Then.Velocity), Age, Random(FMath::FloorToInt64(Turns), 100 + I), 2.6, 1, FMath::Min(1.0, Age * 4));
		}
		// The other cars near this camera. They fly straight, so their trails are straight too
		const int32 Each = Cars.Num() / Viewers.Num();
		TArray<TPair<double, int32>, TInlineAllocator<128>> Nearest;
		for (int32 I = Player * Each; I < (Player + 1) * Each; ++I)
		{
			Nearest.Add({FVector::DistSquared(Cars[I].Position, *Eye), I});
		}
		Nearest.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
		for (int32 N = 0; N < Dress.TrailCars; ++N)
		{
			for (int32 I = 0; I < Dress.CarPuffs; ++I)
			{
				if (N >= Nearest.Num())
				{
					Add(Now, 0, Look.Trail, 0, 0, 0, 0);
					continue;
				}
				FMover Car = Cars[Nearest[N].Value];
				const double Turns = Time / Look.Trail + double(I) / Dress.CarPuffs;
				const double Age = FMath::Frac(Turns) * Look.Trail;
				Car.Position -= Car.Velocity * Age;
				Add(Car, Kmh(Car.Velocity), Age, Random(FMath::FloorToInt64(Turns), Nearest[N].Value * 100 + I), 2.6, 0.8, 0.7 * FMath::Min(1.0, Age * 4));
			}
		}
	}
	if (Puffs->GetInstanceCount() != PuffPlaces.Num())
	{
		Puffs->ClearInstances();
		Puffs->AddInstances(PuffPlaces, false, true, false);
	}
	Puffs->BatchUpdateInstancesTransforms(0, PuffPlaces, true, false, true);
	Puffs->SetCustomData(0, PuffPlaces.Num() - 1, PuffData, true);
}

// ---- Every frame ----

void ACityLook::Update(double Time, const TArray<FViewer>& Viewers, TFunctionRef<FMover(int32, double)> CabAt, const TArray<FMover>& Cars)
{
	{
		CSV_SCOPED_TIMING_STAT(CabLook, Blocks);
		// By the clock, so that a slow computer does not look for near blocks less often. Not in the
		// same frame as dressing them, so that the two never add up to one slow frame.
		const double Now = FPlatformTime::Seconds();
		int32 Left = 0;
		bPlannedLastFrame = !bPlannedLastFrame && (!bPlanned || Now - PlannedAt >= Dress.PlanEvery);
		if (bPlannedLastFrame)
		{
			CSV_SCOPED_TIMING_STAT(CabLook, Plan);
			bPlanned = true;
			PlannedAt = Now;
			Plan(Viewers);
		}
		else
		{
			Left = BlocksToDress(Now - DressedAt, Dress);
			DressedAt = Now;
		}
		const auto Work = [&](TArray<FBlock>& Queue, TMap<FBlock, FDressed>& Shown, FDressed (ACityLook::*Make)(const FBlock&), int32 Cost)
		{
			while (Left > 0 && !Queue.IsEmpty())
			{
				const FBlock Block = Queue[0];
				Queue.RemoveAt(0, EAllowShrinking::No);
				Shown.Add(Block, (this->*Make)(Block));
				Left -= Cost;
			}
		};
		Work(NearQueue, Near, &ACityLook::DressNear, 2); // Takes several times as long as the billboards
		Work(FarQueue, Far, &ACityLook::DressFar, 1);
	}
	CSV_SCOPED_TIMING_STAT(CabLook, Moving);
	for (UMaterialInstanceDynamic* Clock : Clocks)
	{
		Clock->SetScalarParameterValue(TEXT("Clock"), float(Time));
	}
	ShowMood(Viewers);
	ShowLights(Time, FMath::Clamp(Time - Before, 0.0, 0.1));
	Before = Time;
	TArray<FMover> Cabs;
	for (int32 Player = 0; Player < Viewers.Num(); ++Player)
	{
		Cabs.Add(CabAt(Player, Time));
	}
	ShowBeams(Time, Cabs, Cars);
	ShowPuffs(Time, Viewers, CabAt, Cars);
}
