#include "CabSights.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabGaps.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabSights, Log, All);

namespace
{
	double Number(const TCHAR* Name) { return FCabContent::Current()->Tuning(FString(TEXT("sights.")) + Name).Get(0); }
	constexpr int32 Spokes = 6;
	constexpr double HubM = 1.3, RimM = 13.1; // As in tools/rooms/sights.py
}

ACabSights::ACabSights()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

double ACabSights::Beat(double S, double EachS, double MissEveryS)
{
	if (EachS <= 0) { return 1; }
	const double Soft = 0.5 - 0.5 * FMath::Cos(S / EachS * UE_DOUBLE_TWO_PI);
	// For one beat it only gets halfway, twice
	const bool bMiss = MissEveryS > 0 && FMath::Fmod(S, MissEveryS) > MissEveryS - EachS;
	return bMiss ? 0.45 * (0.5 - 0.5 * FMath::Cos(S / EachS * 2 * UE_DOUBLE_TWO_PI)) : Soft;
}

double ACabSights::Turned(double Now, double Wanted, double Most, double Step)
{
	return Now + FMath::Clamp(FMath::Clamp(Wanted, -Most, Most) - Now, -Step, Step);
}

void ACabSights::Build(const FJsonObject& Streets)
{
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Streets.TryGetArrayField(TEXT("sights"), List)) { UE_LOG(LogCabSights, Error, TEXT("The landmarks have no places: run tools/grey_district/sights.py and streets.py")); return; }
	for (const TSharedPtr<FJsonValue>& One : *List)
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		const FString Name = Row[0]->AsString();
		FTransform Where = CabFacing(FVector(N(1), N(2), N(3)), N(4), 0);
		Where.SetScale3D(FVector(N(5)));
		if (Name == TEXT("ticker")) { MakeTicker(Row); continue; }
		if (Name == TEXT("soap")) { MakeSoap(Where); continue; }
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/sight_%s/SM_sight_%s.SM_sight_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabSights, Error, TEXT("The model of the landmark %s was not found"), *Name); continue; }
		UStaticMeshComponent* Its = NewObject<UStaticMeshComponent>(this, *Name);
		Its->SetStaticMesh(Mesh);
		Its->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Plain boxes stand for them
		Its->SetCanEverAffectNavigation(false);
		Its->SetupAttachment(RootComponent);
		Its->SetWorldTransform(Where);
		if (Name == TEXT("wheel")) { CabMoves(*Its); Wheel = Its; }
		if (Name == TEXT("needle_tip"))
		{
			for (int32 i = 0; i < Its->GetNumMaterials(); ++i)
			{
				UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Its->GetMaterial(i), this);
				Its->SetMaterial(i, Made);
				Tip.Add(Made);
				TipPower.Add(Made->K2_GetScalarParameterValue(TEXT("GlowPower")));
			}
		}
		Its->RegisterComponent();
		Stands.Add(Name, Where);
	}
	// What there are many of, such as the rings in the Drop and the figures on them
	const TArray<TSharedPtr<FJsonValue>>* Many = nullptr;
	TMap<FString, TArray<FTransform>> Alike;
	if (!Streets.TryGetArrayField(TEXT("many"), Many)) { UE_LOG(LogCabSights, Error, TEXT("The Drop has no rings: run tools/grey_district/drop.py and streets.py")); return; }
	for (const TSharedPtr<FJsonValue>& One : *Many)
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		Alike.FindOrAdd(Row[0]->AsString()).Add(CabFacing(FVector(Row[1]->AsNumber(), Row[2]->AsNumber(), Row[3]->AsNumber()), Row[4]->AsNumber(), 0));
	}
	for (const TPair<FString, TArray<FTransform>>& One : Alike)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/sight_%s/SM_sight_%s.SM_sight_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabSights, Error, TEXT("The model %s was not found"), *One.Key); continue; }
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *One.Key);
		All->SetStaticMesh(Mesh);
		All->SetCollisionEnabled(ECollisionEnabled::NoCollision); // Plain boxes stand for them
		All->SetCanEverAffectNavigation(false);
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(One.Value, false, true);
	}
	// What they stand on, where there was no roof as large
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	TMap<FString, TArray<FTransform>> Floors;
	for (const TSharedPtr<FJsonValue>& One : Streets.GetArrayField(TEXT("plinths")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		auto N = [&](int32 i) { return Row[i]->AsNumber(); };
		Floors.FindOrAdd(Row[7]->AsString()).Add(FTransform(FRotator(0, -N(6), 0), CabUnits::ToUnreal(FVector(N(0), N(1), N(2))), FVector(N(3), N(4), N(5)) * 2));
	}
	for (const TPair<FString, TArray<FTransform>>& One : Floors)
	{
		if (!Cube || !Paint) { break; }
		UMaterialInstanceDynamic* Stone = UMaterialInstanceDynamic::Create(Paint, this);
		Stone->SetVectorParameterValue(TEXT("Colour"), One.Key == TEXT("halo") ? FLinearColor(0.62f, 0.58f, 0.52f) : FLinearColor(0.09f, 0.11f, 0.14f));
		Stone->SetScalarParameterValue(TEXT("Roughness"), 0.75f);
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *(TEXT("Floors_") + One.Key));
		All->SetStaticMesh(Cube);
		All->SetMaterial(0, Stone);
		All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(One.Value, false, true);
	}
	UE_LOG(LogCabSights, Display, TEXT("%d landmarks stand, %d letters run round the Ticker"), Stands.Num(), Cells.Num());
}

void ACabSights::MakeSoap(const FTransform& Where)
{
	UStaticMesh* Sheet = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Advert = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/Boards/MI_lather_light.MI_lather_light"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	const TArray<double> Size = FCabContent::Current()->TuningList(TEXT("sights.soap_size_m"));
	if (!Sheet || !Cube || !Advert || !Paint || Size.Num() != 3) { UE_LOG(LogCabSights, Error, TEXT("The Woman with the Soap has no picture or no size")); return; }
	// Her X looks away from the wall
	SoapRest = (Where.GetRotation() * FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI)).Rotator();
	Soap = NewObject<USceneComponent>(this, TEXT("Soap"));
	Soap->SetupAttachment(RootComponent);
	Soap->SetWorldLocationAndRotation(Where.GetLocation(), SoapRest);
	Soap->RegisterComponent();
	const double Scale = Where.GetScale3D().X, Wide = Size[0] * Scale, High = Size[1] * Scale, Deep = Size[2];
	UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Paint, this);
	Dark->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.05f, 0.04f, 0.06f));
	UStaticMeshComponent* Case = NewObject<UStaticMeshComponent>(this, TEXT("SoapCase"));
	Case->SetStaticMesh(Cube);
	Case->SetMaterial(0, Dark);
	Case->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Case->SetCollisionObjectType(ECC_WorldDynamic);
	CabMoves(*Case);
	Case->SetupAttachment(Soap);
	Case->SetRelativeScale3D(FVector(Deep, Wide + 0.8, High + 0.8));
	Case->RegisterComponent();
	// She is on both sides. Other boards change to another advert after a while, and this one only ever shows her
	UMaterialInstanceDynamic* Her = UMaterialInstanceDynamic::Create(Advert, this);
	for (const TCHAR* Which : { TEXT("Picture"), TEXT("Words") }) { Her->SetTextureParameterValue(*(FString(Which) + TEXT("2")), Her->K2_GetTextureParameterValue(Which)); }
	Her->SetVectorParameterValue(TEXT("InkColour2"), Her->K2_GetVectorParameterValue(TEXT("InkColour")));
	for (const double Side : { 1.0, -1.0 })
	{
		UInstancedStaticMeshComponent* Face = NewObject<UInstancedStaticMeshComponent>(this, Side > 0 ? TEXT("SoapFront") : TEXT("SoapBack"));
		Face->SetStaticMesh(Sheet);
		Face->SetMaterial(0, Her);
		Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Face->SetCastShadow(false);
		Face->SetNumCustomDataFloats(5);
		CabMoves(*Face);
		Face->SetupAttachment(Soap);
		Face->SetRelativeRotation(FRotator(0, Side > 0 ? 0 : 180, 0));
		Face->RegisterComponent();
		const float Data[] = { 0, 0.4f, float(Wide), float(High), -1 }; // Works, a number of its own, its size, and no wanted picture
		Face->AddInstance(FTransform(FRotationMatrix::MakeFromXZ(FVector(0, -1, 0), FVector(1, 0, 0)).ToQuat(), FVector((Deep / 2 + 0.06) * CabUnits::CmPerM, 0, 0), FVector(Wide, High, 1)));
		Face->SetCustomData(0, MakeArrayView(Data), true);
	}
}

void ACabSights::MakeTicker(const TArray<TSharedPtr<FJsonValue>>& Row)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	const double CellM = Number(TEXT("ticker_cell_m")), HighM = Number(TEXT("ticker_high_m"));
	if (!Cube || !Paint || !Letters || CellM <= 0) { UE_LOG(LogCabSights, Error, TEXT("The Ticker has no size or no letters")); return; }
	// Up is turquoise, down is orange
	for (int32 i = 1; ; ++i)
	{
		const FString Id = FString::Printf(TEXT("sign.ticker.%d"), i);
		if (!Content->Find(TEXT("text"), Id)) { break; }
		const FString Words = Content->Text(Id).Get(FString());
		const FLinearColor Colour = Words.Contains(TEXT("-")) ? FLinearColor(1.f, 0.32f, 0.03f) : Words.Contains(TEXT("+")) ? FLinearColor(0.1f, 0.95f, 0.8f) : FLinearColor(1.f, 0.85f, 0.6f);
		for (const TCHAR Letter : Words) { Tape.Emplace(Letter, Colour.ToFColor(true)); }
		for (int32 Space = 0; Space < 4; ++Space) { Tape.Emplace(TEXT(' '), FColor::White); }
	}
	TickerAt = FVector(Row[1]->AsNumber(), Row[2]->AsNumber(), Row[3]->AsNumber());
	const double Yaw = Row[4]->AsNumber(), Half[] = { Row[6]->AsNumber(), Row[7]->AsNumber() };
	UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Paint, this);
	Dark->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.012f, 0.013f, 0.016f));
	UInstancedStaticMeshComponent* Band = NewObject<UInstancedStaticMeshComponent>(this, TEXT("TickerBand"));
	Band->SetStaticMesh(Cube);
	Band->SetMaterial(0, Dark);
	Band->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Band->SetupAttachment(RootComponent);
	Band->RegisterComponent();
	// Side by side, each time round the corner to the right of whoever looks at it
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const double Deg = Yaw + 90 * Side, A = FMath::DegreesToRadians(Deg), FarM = Half[Side % 2], LongM = Half[1 - Side % 2] * 2 + 2.4;
		const FVector Out(FMath::Cos(A), FMath::Sin(A), 0), Right(-Out.Y, Out.X, 0);
		Band->AddInstance(FTransform(FRotator(0, -Deg, 0), CabUnits::ToUnreal(TickerAt + Out * (FarM + 0.7)), FVector(1, LongM, HighM)), true);
		const int32 Count = FMath::FloorToInt32(LongM / CellM);
		for (int32 i = 0; i < Count; ++i)
		{
			UTextRenderComponent* Its = NewObject<UTextRenderComponent>(this);
			Its->SetupAttachment(RootComponent);
			Its->SetText(FText::GetEmpty());
			Its->SetTextMaterial(Letters);
			Its->SetWorldSize(HighM * 0.85 * CabUnits::CmPerM);
			Its->SetHorizontalAlignment(EHTA_Center);
			Its->SetVerticalAlignment(EVRTA_TextCenter);
			Its->SetCastShadow(false);
			Its->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Its->SetCullDistance(Number(TEXT("ticker_far_m")) * CabUnits::CmPerM);
			Its->SetWorldLocationAndRotation(CabUnits::ToUnreal(TickerAt + Out * (FarM + 1.3) + Right * ((i - (Count - 1) / 2.0) * LongM / Count)), FRotator(0, -Deg, 0));
			CabMoves(*Its);
			Its->RegisterComponent();
			Cells.Add(Its);
		}
	}
}

TOptional<FVector> ACabSights::MiddleOf(const FString& Model, const TArray<double>& Slot) const
{
	const FTransform* Its = Stands.Find(Model);
	return Its && Slot.Num() == 5 ? CabUnits::ToMetres(Its->TransformPosition(FVector(Slot[0], -Slot[1], Slot[2]) * CabUnits::CmPerM)) : TOptional<FVector>();
}

bool ACabSights::Through(const FString& Model, const FVector& FromM, const FVector& ToM, const TArray<double>& Slot) const
{
	const FTransform* Its = Stands.Find(Model);
	if (!Its || Slot.Num() != 5) { return false; }
	auto Seen = [&](const FVector& M)
	{
		const FVector At = Its->InverseTransformPosition(CabUnits::ToUnreal(M)) / CabUnits::CmPerM;
		return FVector(-At.Y - Slot[1], At.X - Slot[0], At.Z - Slot[2]);
	};
	return CabGaps::ThroughSlot(Seen(FromM), Seen(ToM), Slot[3], Slot[4]);
}

TOptional<FVector> ACabSights::WheelMark() const
{
	return Wheel ? CabUnits::ToMetres(Wheel->GetComponentLocation()) + FVector(0, 0, RimM / 2) : TOptional<FVector>();
}

bool ACabSights::ThroughWheel(const FVector& FromM, const FVector& ToM, double ClearM) const
{
	if (!Wheel) { return false; }
	// Its axle is its Y
	auto Seen = [&](const FVector& M) { const FVector At = Wheel->GetComponentTransform().InverseTransformPosition(CabUnits::ToUnreal(M)) / CabUnits::CmPerM; return FVector(At.Y, At.X, At.Z); };
	return CabGaps::BetweenSpokes(Seen(FromM), Seen(ToM), Spokes, HubM, RimM, ClearM);
}

void ACabSights::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ClockS += DeltaSeconds;
	// Who is nearest to her, and to the letters
	const ACabPawn* Near = nullptr;
	double SoapM = Number(TEXT("soap_seen_m")), TickerM = Number(TEXT("ticker_far_m"));
	bool bReads = false;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ACabPawn* Who = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
		if (!Who) { continue; }
		bReads |= FVector::Dist(Who->GetActorLocation(), CabUnits::ToUnreal(TickerAt)) < TickerM * CabUnits::CmPerM;
		const double AwayM = Soap ? FVector::Dist(Who->GetActorLocation(), Soap->GetComponentLocation()) / CabUnits::CmPerM : SoapM;
		if (AwayM < SoapM) { Near = Who, SoapM = AwayM; }
	}
	if (Soap)
	{
		const double Wanted = Near ? FRotator::NormalizeAxis((Near->GetActorLocation() - Soap->GetComponentLocation()).Rotation().Yaw - SoapRest.Yaw) : 0;
		const double Next = Turned(SoapDeg, Wanted, Number(TEXT("soap_most_deg")), Number(TEXT("soap_turn_deg_s")) * DeltaSeconds);
		if (!FMath::IsNearlyEqual(Next, SoapDeg, 0.001)) { SoapDeg = Next; Soap->SetWorldRotation(FRotator(0, SoapRest.Yaw + SoapDeg, 0)); }
	}
	if (const double TurnS = Number(TEXT("wheel_turn_s")); Wheel && TurnS > 0) { Wheel->AddLocalRotation(FRotator(360 / TurnS * DeltaSeconds, 0, 0)); }
	const double Bright = 0.12 + 0.88 * Beat(ClockS, Number(TEXT("needle_beat_s")), Number(TEXT("needle_miss_every_s")));
	for (int32 i = 0; i < Tip.Num(); ++i) { Tip[i]->SetScalarParameterValue(TEXT("GlowPower"), TipPower[i] * Bright * 2); }
	TickerS += DeltaSeconds;
	if (bReads && !Tape.IsEmpty() && TickerS >= Number(TEXT("ticker_step_s")))
	{
		TickerS = 0;
		TapeAt = (TapeAt + 1) % Tape.Num();
		for (int32 i = 0; i < Cells.Num(); ++i)
		{
			const TPair<TCHAR, FColor>& Its = Tape[(TapeAt + i) % Tape.Num()];
			Cells[i]->SetTextRenderColor(Its.Value);
			Cells[i]->SetText(FText::FromString(FString::Chr(Its.Key)));
		}
	}
}
