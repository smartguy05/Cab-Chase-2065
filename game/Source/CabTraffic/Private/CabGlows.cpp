#include "CabGlows.h"

#include "CabContent.h"
#include "CabGaps.h"
#include "CabMoving.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabGlows, Log, All);

namespace
{
	// No white, amber or red: those are searchlights and the Sweeper
	const TPair<const TCHAR*, FLinearColor> Glows[] = {
		{ TEXT("pink"), FLinearColor(1.f, 0.12f, 0.5f) }, { TEXT("turquoise"), FLinearColor(0.05f, 0.95f, 0.75f) }, { TEXT("green"), FLinearColor(0.12f, 1.f, 0.16f) },
		{ TEXT("blue"), FLinearColor(0.1f, 0.3f, 1.f) }, { TEXT("violet"), FLinearColor(0.5f, 0.12f, 1.f) } };
	constexpr int32 Bulbs = 20, Spokes = 10;
	constexpr double BeforeM = 2.6; // Clear of the pipes on the walls
}

ACabGlows::ACabGlows()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	PrimaryActorTick.bCanEverTick = true;
}

void ACabGlows::Build()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("smog.glows.")) + Name).Get(0); };
	UMaterialInterface* Soft = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Glow.M_Glow"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	FString Text;
	TSharedPtr<FJsonObject> Root;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Soft || !Paint || !Letters || !Ball || !Cube || !FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/glows.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root || !Root->TryGetArrayField(TEXT("glows"), List))
	{
		UE_LOG(LogCabGlows, Error, TEXT("There are no lit landmarks: Grey/glows.json or a material is missing"));
		return;
	}
	const double SeenM = G(TEXT("seen_m")), LampFarM = 160;
	TurnS = FMath::Max(1.0, G(TEXT("wheel_turn_s")));

	auto Lit = [&](const FLinearColor& Colour, float Power)
	{
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Paint, this);
		Made->SetVectorParameterValue(TEXT("Colour"), Power > 0 ? FLinearColor::Black : Colour);
		Made->SetVectorParameterValue(TEXT("Glow"), Power > 0 ? Colour : FLinearColor::Black);
		Made->SetScalarParameterValue(TEXT("GlowPower"), Power);
		return Made;
	};
	auto Haze = [&](const FLinearColor& Colour, double Power)
	{
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Soft, this);
		Made->SetVectorParameterValue(TEXT("Colour"), Colour);
		Made->SetScalarParameterValue(TEXT("Near"), G(TEXT("near_m")));
		Made->SetScalarParameterValue(TEXT("Seen"), SeenM);
		Made->SetScalarParameterValue(TEXT("GlowPower"), Power);
		return Made;
	};
	auto Many = [&](USceneComponent* On, UStaticMesh* Mesh, UMaterialInterface* Its, const TArray<FTransform>& Where, double FarM)
	{
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
		if (On != RootComponent) { CabMoves(*Part); }
		Part->SetStaticMesh(Mesh);
		Part->SetMaterial(0, Its);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->SetCullDistances(FarM * CabUnits::CmPerM, FarM * CabUnits::CmPerM);
		Part->SetupAttachment(On);
		Part->RegisterComponent();
		Part->AddInstances(Where, false, false);
	};

	for (const TSharedPtr<FJsonValue>& Row : *List)
	{
		const TArray<TSharedPtr<FJsonValue>>& Its = Row->AsArray();
		const FCabItem* Item = Its.Num() == 5 ? Content->Find(TEXT("map/places/places"), Its[0]->AsString()) : nullptr;
		const TArray<double> Size = Item ? Content->TuningList(TEXT("smog.glows.size_m.") + Item->Id) : TArray<double>();
		if (Size.Num() != 2) { continue; }
		const FVector Place(Its[1]->AsNumber(), Its[2]->AsNumber(), Its[3]->AsNumber());
		const double Yaw = Its[4]->AsNumber(), Turn = FMath::DegreesToRadians(Yaw), Wide = Size[0], Tall = Size[1];
		const FVector Out(FMath::Cos(Turn), FMath::Sin(Turn), 0), Left(Out.Y, -Out.X, 0); // Left for whoever looks at it
		const FQuat Facing = FRotator(0, -Yaw, 0).Quaternion(); // X out of the wall
		const FString Glow = Item->Text(TEXT("glow"));

		if (Glow == TEXT("many"))
		{
			Wheel = NewObject<USceneComponent>(this);
			Wheel->SetupAttachment(RootComponent);
			Wheel->SetWorldLocationAndRotation(CabUnits::ToUnreal(Place), Facing);
			Wheel->RegisterComponent();
			// In its own plane: X is the axle
			const double R = Tall / 2;
			WheelM = R;
			auto On = [&](double Deg, double Far) { const double A = FMath::DegreesToRadians(Deg); return FVector(0, FMath::Cos(A), FMath::Sin(A)) * Far * CabUnits::CmPerM; };
			TArray<FTransform> Iron, Legs;
			const double Each = 360.0 / Bulbs;
			for (const double Side : { -1.2, 1.2 })
			{
				const FVector Aside(Side * CabUnits::CmPerM, 0, 0);
				for (int32 i = 0; i < Bulbs; ++i) { Iron.Add(FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians((i + 0.5) * Each)), On((i + 0.5) * Each, R * FMath::Cos(FMath::DegreesToRadians(Each / 2))) + Aside, FVector(0.3, 0.3, 2 * R * FMath::Sin(FMath::DegreesToRadians(Each / 2))))); }
				for (int32 i = 0; i < Spokes; ++i) { Iron.Add(FTransform(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(i * 360.0 / Spokes)), On(i * 360.0 / Spokes, R / 2) + Aside, FVector(0.22, R, 0.22))); }
				// Two legs down into the water, wide apart
				for (const double Foot : { -1.0, 1.0 })
				{
					const FVector Top = Place + Out * Side * 2.2, Down = Place + Out * Side * 2.2 + Left * Foot * R * 0.55 - FVector(0, 0, Place.Z);
					const FVector Way(Down.X - Top.X, -(Down.Y - Top.Y), Down.Z - Top.Z);
					Legs.Add(FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(), CabUnits::ToUnreal((Top + Down) / 2), FVector(0.7, 0.7, Way.Size())));
				}
			}
			Iron.Add(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(5, 1.6, 1.6)));
			UMaterialInterface* Rust = Lit(FLinearColor(0.07f, 0.04f, 0.025f), 0);
			Many(Wheel, Cube, Rust, Iron, SeenM);
			Many(RootComponent, Cube, Rust, Legs, SeenM);
			for (int32 c = 0; c < UE_ARRAY_COUNT(Glows); ++c)
			{
				TArray<FTransform> Lamps, Clouds;
				for (int32 i = c; i < Bulbs; i += UE_ARRAY_COUNT(Glows))
				{
					Lamps.Add(FTransform(FQuat::Identity, On(i * Each, R), FVector(1.1)));
					Clouds.Add(FTransform(FQuat::Identity, On(i * Each, R), FVector(22)));
				}
				Many(Wheel, Ball, Lit(Glows[c].Value, 2.5), Lamps, LampFarM);
				Many(Wheel, Ball, Haze(Glows[c].Value, G(TEXT("power")) * 1.3), Clouds, SeenM);
			}
			continue;
		}

		const auto* Known = Algo::FindByPredicate(Glows, [&](const auto& One) { return Glow == One.Key; });
		if (!Known) { UE_LOG(LogCabGlows, Error, TEXT("%s glows %s, which has no colour"), *Item->Id, *Glow); continue; }
		const FLinearColor Colour = Known->Value;
		// Bigger than the sign, and a little before the wall
		const double Cloud = FMath::Max(FMath::Max(Wide, Tall) * 2.1, 46.0);
		Many(RootComponent, Ball, Haze(Colour, G(TEXT("power"))), { FTransform(FQuat::Identity, CabUnits::ToUnreal(Place + Out * 5), FVector(Cloud)) }, SeenM + Cloud);
		TArray<FTransform> Bars, Back;
		auto Bar = [&](TArray<FTransform>& Into, double Across, double Up, const FVector& Its3) { Into.Add(FTransform(Facing, CabUnits::ToUnreal(Place + Left * Across + FVector(0, 0, Up) + Out * (BeforeM + Its3.X / 2)), Its3)); };
		TArray<FString> Lines;
		for (int32 i = 1; ; ++i)
		{
			const TOptional<FString> Said = Content->Text(FString::Printf(TEXT("sign.%s.%d"), *Item->Id, i));
			if (!Said) { break; }
			Lines.Add(*Said);
		}
		if (Lines.Num())
		{
			UMaterialInstanceDynamic* Lettering = UMaterialInstanceDynamic::Create(Letters, this);
			Lettering->SetScalarParameterValue(TEXT("GlowPower"), 2.2f);
			Bar(Back, 0, 0, FVector(0.4, Wide, Tall));
			for (const double Edge : { -1.0, 1.0 }) { Bar(Bars, 0, Edge * (Tall / 2 - 0.2), FVector(0.6, Wide, 0.25)); }
			const double RowM = (Tall - 1) / Lines.Num();
			for (int32 i = 0; i < Lines.Num(); ++i)
			{
				UTextRenderComponent* Words = NewObject<UTextRenderComponent>(this);
				Words->SetupAttachment(RootComponent);
				Words->SetText(FText::FromString(Lines[i]));
				Words->SetTextMaterial(Lettering);
				Words->SetWorldSize(RowM * 1.05 * CabUnits::CmPerM);
				Words->SetTextRenderColor(Colour.ToFColor(true));
				Words->SetHorizontalAlignment(EHTA_Center);
				Words->SetVerticalAlignment(EVRTA_TextCenter);
				Words->SetCastShadow(false);
				Words->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Words->SetCullDistance(LampFarM * CabUnits::CmPerM);
				Words->SetWorldLocationAndRotation(CabUnits::ToUnreal(Place + Out * (BeforeM + 0.6) + FVector(0, 0, ((Lines.Num() - 1) / 2.0 - i) * RowM)), Facing);
				Words->RegisterComponent();
				const double Needs = Words->GetTextLocalSize().Y / CabUnits::CmPerM;
				if (Needs > 0) { Words->SetXScale(FMath::Min(1.3, (Wide - 1.5) / Needs)); }
			}
		}
		else if (Tall > Wide * 2)
		{
			// A lamp on every floor
			for (double Up = -Tall / 2 + 1.5; Up < Tall / 2; Up += CabUnits::FloorM) { for (const double Across : { -Wide / 2 + 1, Wide / 2 - 1 }) { Bar(Bars, Across, Up, FVector(0.5, 1.6, 0.35)); } }
		}
		else
		{
			// One lamp in a window
			Bar(Bars, 0, 0, FVector(0.12, 1.5, 1.9));
			Bar(Back, 0, 0, FVector(0.08, 2, 2.4));
			for (const double Up : { 0.0, 1.0 }) { Bar(Back, 0, Up - 0.3, FVector(0.2, Up ? 0.1 : 1.5, Up ? 1.9 : 0.1)); }
		}
		Many(RootComponent, Cube, Lit(Colour, 1.5), Bars, LampFarM);
		if (Back.Num()) { Many(RootComponent, Cube, Lit(FLinearColor(0.012f, 0.014f, 0.014f), 0), Back, LampFarM); }
	}

	for (const FCabItem* Each : Content->All(TEXT("map/places/places")))
	{
		const FCabItem& One = *Each;
		if (One.Text(TEXT("kind")) != TEXT("landmark") || One.Number(TEXT("heard_m")).Get(0) <= 0) { continue; }
		Falls = FVector(One.Number(TEXT("x")).Get(0), One.Number(TEXT("y")).Get(0), One.Number(TEXT("floor")).Get(0) * CabUnits::FloorM / 2);
		FallsHeardM = One.Number(TEXT("heard_m")).Get(0);
		FallsLoud = G(TEXT("falls_loud"));
		FallsAt = NewObject<USceneComponent>(this);
		FallsAt->SetupAttachment(RootComponent);
		FallsAt->SetWorldLocation(CabUnits::ToUnreal(Falls));
		FallsAt->RegisterComponent();
		// Down the back wall of the Overflow
		const TArray<double> Foot = Content->TuningList(TEXT("smog.glows.falls_water.middle_m"));
		if (Foot.Num() != 3) { UE_LOG(LogCabGlows, Error, TEXT("The Falls have no water: smog.glows.falls_water is not right")); }
		else
		{
			const FVector Out = FRotator(0, G(TEXT("falls_water.faces")), 0).Vector(), Half = FVector(-Out.Y, Out.X, 0) * G(TEXT("falls_water.wide_m")) / 2, Lands(Foot[0], Foot[1], Foot[2]);
			Pour(TEXT("falls_water."), Lands - Half, Lands + Half, Out);
			// A cab has room behind it, all the way down
			FallsTopM = G(TEXT("falls_water.top_m"));
			NobodySees(TEXT("FallsWater"), Lands - Half, Lands + Half, FallsTopM);
		}
		// And in front of the alley Behind the Falls, out of a broken main far above
		const FCabItem* Way = Content->Find(TEXT("map/routes/lines"), TEXT("SUM_OF_A01"));
		const TArray<double> Along = Content->TuningList(TEXT("smog.glows.curtain.along_m"));
		const TArray<TSharedPtr<FJsonValue>>* Via = nullptr;
		if (!Way || Along.Num() != 2 || !Way->Fields->TryGetArrayField(TEXT("via"), Via) || Via->IsEmpty()) { UE_LOG(LogCabGlows, Error, TEXT("No water comes down before the alley Behind the Falls: smog.glows.curtain or the alley is missing")); }
		else
		{
			const FVector Start(Falls.X, Falls.Y, G(TEXT("curtain.foot_m"))), Next((*Via)[0]->AsObject()->GetNumberField(TEXT("x")), (*Via)[0]->AsObject()->GetNumberField(TEXT("y")), Start.Z);
			const FVector On = (Next - Start).GetSafeNormal(), Left(-On.Y, On.X, 0), Away = Left * G(TEXT("curtain.away_m"));
			Pour(TEXT("curtain."), Start + On * Along[0] + Away, Start + On * Along[1] + Away, Left);
			NobodySees(TEXT("Curtain"), Start + On * Along[0] + Away, Start + On * Along[1] + Away, G(TEXT("curtain.top_m")));
		}
		Water.Fit(FallsAt, TEXT("Falls"), G(TEXT("falls_near_m")), FallsHeardM - G(TEXT("falls_near_m")));
	}
	UE_LOG(LogCabGlows, Display, TEXT("%d lit landmarks, and the Falls are heard from %.0f m"), List->Num(), FallsHeardM);
}

// No eye and no beam of the police gets through the water. Everything else does
void ACabGlows::NobodySees(const TCHAR* Name, const FVector& FromM, const FVector& ToM, double TopM)
{
	const double TallM = TopM - FromM.Z;
	const FVector On = (ToM - FromM).GetSafeNormal();
	UBoxComponent* Blind = NewObject<UBoxComponent>(this, Name);
	Blind->SetBoxExtent(FVector(FVector::Dist(FromM, ToM) / 2, 0.5, TallM / 2) * CabUnits::CmPerM);
	Blind->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Blind->SetCollisionObjectType(ECC_Destructible);
	Blind->SetCollisionResponseToAllChannels(ECR_Ignore);
	Blind->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Blind->SetCanEverAffectNavigation(false);
	Blind->SetupAttachment(RootComponent);
	Blind->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(FVector(On.X, -On.Y, 0), FVector::UpVector).ToQuat(), CabUnits::ToUnreal((FromM + ToM) / 2 + FVector(0, 0, TallM / 2))));
	Blind->RegisterComponent();
}

// Two sheets of water from one end of its foot to the other, and spray where they land. Out: to the side that they are seen from
void ACabGlows::Pour(const FString& Numbers, const FVector& FromM, const FVector& ToM, const FVector& Out)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto G = [&](const TCHAR* Name) { return Content->Tuning(TEXT("smog.glows.") + Numbers + Name).Get(0); };
	UMaterialInterface* Wet = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Water.M_Water"));
	UMaterialInterface* Mist = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Puff.M_Puff"));
	UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const FVector Lands = (FromM + ToM) / 2;
	const double WideM = FVector::Dist2D(FromM, ToM), TallM = G(TEXT("top_m")) - Lands.Z;
	if (!Wet || !Mist || !Plane || !Ball || TallM <= 0) { UE_LOG(LogCabGlows, Error, TEXT("No water for smog.glows.%s: a number or a material is missing"), *Numbers); return; }
	// Two sheets, one behind the other, that do not fall alike
	for (int32 i = 0; i < 2; ++i)
	{
		UStaticMeshComponent* Sheet = NewObject<UStaticMeshComponent>(this);
		Sheet->SetStaticMesh(Plane);
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Wet, this);
		Look->SetScalarParameterValue(TEXT("Seed"), i);
		Look->SetScalarParameterValue(TEXT("GlowPower"), G(TEXT("bright")));
		Look->SetScalarParameterValue(TEXT("Wide"), WideM);
		Look->SetScalarParameterValue(TEXT("Tall"), TallM);
		Look->SetScalarParameterValue(TEXT("Lip"), FMath::Max(0.1, G(TEXT("lip_m"))));
		Sheet->SetMaterial(0, Look);
		Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sheet->SetCastShadow(false);
		Sheet->SetupAttachment(RootComponent);
		// The plane lies in its own X and Y. Its Y goes down the fall
		Sheet->SetWorldTransform(FTransform(FRotationMatrix::MakeFromYZ(FVector(0, 0, -1), FVector(Out.X, -Out.Y, 0)).ToQuat(), CabUnits::ToUnreal(Lands + Out * i * 0.9 + FVector(0, 0, TallM / 2)), FVector(WideM - i * 5, TallM, 1)));
		Sheet->RegisterComponent();
	}
	// Spray where it lands
	const double SeenM = G(TEXT("spray_seen_m"));
	UInstancedStaticMeshComponent* Spray = NewObject<UInstancedStaticMeshComponent>(this);
	Spray->SetStaticMesh(Ball);
	Spray->SetMaterial(0, Mist);
	Spray->SetNumCustomDataFloats(3);
	Spray->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Spray->SetCastShadow(false);
	Spray->SetCullDistances(SeenM * CabUnits::CmPerM, SeenM * CabUnits::CmPerM);
	Spray->SetupAttachment(RootComponent);
	Spray->RegisterComponent();
	FRandomStream Random(60);
	for (int32 i = 0, Most = FMath::RoundToInt32(G(TEXT("spray"))); i < Most; ++i)
	{
		const double Its = Random.FRandRange(9.f, 17.f);
		Spray->AddInstance(FTransform(FQuat::Identity, CabUnits::ToUnreal(FMath::Lerp(FromM, ToM, (i + 0.5) / Most) + Out * Random.FRandRange(-1.f, 5.f) + FVector(0, 0, Its * 0.12)), FVector(Its, Its, Its * 0.8)), true);
		const float About[] = { -1, 0.55f, Random.FRandRange(0.f, 90.f) };
		Spray->SetCustomData(i, MakeArrayView(About, 3), true);
	}
}

TOptional<FVector> ACabGlows::WheelMark() const
{
	return Wheel ? CabUnits::ToMetres(Wheel->GetComponentLocation()) - FVector(0, 0, WheelM / 2) : TOptional<FVector>();
}

bool ACabGlows::ThroughWheel(const FVector& FromM, const FVector& ToM, double ClearM) const
{
	if (!Wheel) { return false; }
	auto Seen = [&](const FVector& M) { return Wheel->GetComponentTransform().InverseTransformPosition(CabUnits::ToUnreal(M)) / CabUnits::CmPerM; };
	return CabGaps::BetweenSpokes(Seen(FromM), Seen(ToM), Spokes, 1, WheelM, ClearM);
}

void ACabGlows::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Wheel) { Wheel->AddLocalRotation(FRotator(0, 0, 360 / TurnS * DeltaSeconds)); }
	// It roars along its whole height, so it is heard from where it is nearest to a player
	double Nearest = FallsHeardM;
	FVector From = Falls;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (!Who) { continue; }
		const FVector Here = CabUnits::ToMetres(Who->GetActorLocation()), Level(Falls.X, Falls.Y, FMath::Clamp(Here.Z, Falls.Z, FMath::Max(Falls.Z, FallsTopM)));
		if (const double Far = FVector::Dist(Here, Level); Far < Nearest) { Nearest = Far; From = Level; }
	}
	const bool bHeard = Nearest < FallsHeardM;
	if (bHeard) { FallsAt->SetWorldLocation(CabUnits::ToUnreal(From)); }
	if (!bHeard || FallsHeardM <= 0) { Water.Stop(); return; }
	// Much low rumble, some spray, and it swells a little
	auto Keep = [](double Hz) { return 1 - FMath::Exp(-2 * UE_DOUBLE_PI * Hz / CabVoices::Rate); };
	const double Deep = Keep(110), Body = Keep(700), Spray = Keep(4200);
	Water.Feed(FallsLoud, [&](TArrayView<int16> Out)
	{
		for (int16& Sample : Out)
		{
			const double Noise = Dice.FRandRange(-1.f, 1.f);
			Low += (Noise - Low) * Deep;
			Mid += (Noise - Mid) * Body;
			High += (Noise - High) * Spray;
			Surge += 1.0 / CabVoices::Rate;
			const double Swell = 1 + 0.18 * FMath::Sin(Surge * 1.1) + 0.1 * FMath::Sin(Surge * 2.7);
			Sample = int16(FMath::Clamp(FMath::Tanh((Low * 5 + Mid * 1.1 + High * 0.18) * 0.5 * Swell) * 26000, -32000.0, 32000.0));
		}
	});
}
