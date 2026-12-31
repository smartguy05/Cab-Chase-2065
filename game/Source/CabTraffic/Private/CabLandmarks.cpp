#include "CabLandmarks.h"

#include "CabHorn.h"
#include "CabMoving.h"
#include "CabPawn.h"

#include "CabContent.h"
#include "CabGaps.h"
#include "CabSignals.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabLandmarks, Log, All);

ACabLandmarks::ACabLandmarks()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // Until there is something that moves
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabLandmarks::BuildPress(const FTransform& Where)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("compactor.")) + Name).Get(0); };
	Press = { P(TEXT("open_s")), P(TEXT("shut_s")), FMath::Max(0.01, P(TEXT("slides_s"))), P(TEXT("warns_s")) };
	JawM = P(TEXT("jaw_m")), LampPower = P(TEXT("lamp_power")), PressHeardM = P(TEXT("heard_m"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (Press.OpenS + Press.ShutS <= 0 || !Cube || !Paint) { return; }
	PressAt = NewObject<USceneComponent>(this, TEXT("Press"));
	PressAt->SetupAttachment(RootComponent);
	PressAt->SetWorldTransform(Where);
	PressAt->RegisterComponent();
	for (const TCHAR* Name : { TEXT("press_left"), TEXT("press_right") })
	{
		UStaticMeshComponent* Jaw = NewObject<UStaticMeshComponent>(this, Name);
		Jaw->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), Name, Name, Name)));
		Jaw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CabMoves(*Jaw);
		Jaw->SetupAttachment(PressAt);
		Jaw->RegisterComponent();
		Jaws.Add(Jaw);
	}
	Plate = NewObject<UBoxComponent>(this, TEXT("Plate"));
	Plate->SetBoxExtent(FVector(260, 50, 260));
	Plate->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Plate->SetCollisionObjectType(ECC_WorldDynamic);
	Plate->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plate->SetupAttachment(PressAt);
	Plate->RegisterComponent();
	PressLamps = UMaterialInstanceDynamic::Create(Paint, this);
	PressLamps->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
	// A frame of light on the walls, above the jaws. Its own Y goes up the chute, as the model looks down it
	for (int32 i = 0; i < 4; ++i)
	{
		UStaticMeshComponent* Bar = NewObject<UStaticMeshComponent>(this);
		Bar->SetStaticMesh(Cube);
		Bar->SetMaterial(0, PressLamps);
		Bar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bar->SetCastShadow(false);
		Bar->SetupAttachment(PressAt);
		const double Side = i % 2 ? 244 : -244;
		Bar->SetRelativeTransform(FTransform(FQuat::Identity, i < 2 ? FVector(Side, 160, 0) : FVector(0, 160, Side), i < 2 ? FVector(0.1, 0.5, 4.6) : FVector(4.6, 0.5, 0.1)));
		Bar->RegisterComponent();
	}
	SetActorTickEnabled(true);
	MovePress();
}

void ACabLandmarks::BuildSign(const FTransform& Rim)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("chute_sign.")) + Name).Get(0); };
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (!Cube || !Paint) { return; }
	SignPower = P(TEXT("lamp_power")), SignRunsS = FMath::Max(0.1, P(TEXT("runs_s")));
	auto Lamp = [&]
	{
		UMaterialInstanceDynamic* Its = UMaterialInstanceDynamic::Create(Paint, this);
		Its->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Its->SetVectorParameterValue(TEXT("Glow"), CabSignals::Good());
		Its->SetScalarParameterValue(TEXT("GlowPower"), SignPower);
		return Its;
	};
	// Metres from the middle of the rim. The cube is a metre
	auto Bar = [&](UMaterialInterface* Its, const FVector& AtM, const FRotator& Turn, const FVector& SizeM)
	{
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(this);
		One->SetStaticMesh(Cube);
		One->SetMaterial(0, Its);
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCastShadow(false);
		One->SetupAttachment(RootComponent);
		One->SetWorldTransform(FTransform(Turn, Rim.GetLocation() + AtM * CabUnits::CmPerM, SizeM));
		One->RegisterComponent();
	};
	const double Frame = P(TEXT("frame_m")), Aside = P(TEXT("aside_m")), First = P(TEXT("first_m")), Each = P(TEXT("each_m")), Arm = P(TEXT("arm_m")), Thick = P(TEXT("thick_m"));
	EdgeLamp = Lamp();
	UMaterialInterface* Edge = EdgeLamp;
	for (const double Side : { -1.0, 1.0 })
	{
		Bar(Edge, FVector(Side * Frame, 0, 0.6), FRotator::ZeroRotator, FVector(Thick / 2, Frame * 2, Thick / 2));
		Bar(Edge, FVector(0, Side * Frame, 0.6), FRotator::ZeroRotator, FVector(Frame * 2, Thick / 2, Thick / 2));
	}
	const int32 Count = FMath::RoundToInt32(P(TEXT("arrows")));
	for (int32 i = 0; i < Count; ++i)
	{
		UMaterialInstanceDynamic* Its = Lamp();
		ArrowLamps.Add(Its);
		const double Tip = First + Each * (Count - 1 - i), Reach = Arm / 2 * UE_DOUBLE_INV_SQRT_2;
		for (const double Side : { -1.0, 1.0 })
		{
			// Two that cross, so that it is an arrow from everywhere
			for (const double Yaw : { 0.0, 90.0 })
			{
				for (const double Half : { -1.0, 1.0 })
				{
					const FVector Out = FRotator(0, Yaw, 0).RotateVector(FVector(0, Half * Reach, Reach));
					Bar(Its, FVector(Side * Aside, Side * Aside, Tip) + Out, (FQuat(FRotator(0, Yaw, 0)) * FRotationMatrix::MakeFromXZ(FVector::ForwardVector, FVector(0, Half, 1)).ToQuat()).Rotator(), FVector(Thick, Thick, Arm));
				}
			}
		}
	}
	SetActorTickEnabled(true);
}

void ACabLandmarks::BuildRubbish(const FVector& FromM, const FVector& ToM)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto P = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("rubbish.")) + Name).Get(0); };
	Rubbish = FCabRubbish{ P(TEXT("every_s")), P(TEXT("warns_s")), P(TEXT("fall_ms")), P(TEXT("spread_s")) };
	RubbishAboveM = P(TEXT("above_m")), RubbishHitM = P(TEXT("hit_m")), RubbishScratch = P(TEXT("scratch"));
	RubbishNearM = P(TEXT("near_m")), RubbishAgainS = P(TEXT("again_s"));
	const TSharedPtr<FJsonValue> List = Content->Value(TEXT("tuning"), TEXT("rubbish.pieces"));
	const TArray<TSharedPtr<FJsonValue>>* Kinds = nullptr;
	if (Rubbish.EveryS <= 0 || Rubbish.FallMs <= 0 || !PressAt || !List || !List->TryGetArray(Kinds) || Kinds->IsEmpty()) { return; }
	ChuteTop = FromM, ChuteWay = (ToM - FromM).GetSafeNormal(), ChuteM = FVector::Dist(FromM, ToM);
	RubbishAt = NewObject<USceneComponent>(this, TEXT("Rubbish"));
	RubbishAt->SetupAttachment(RootComponent);
	RubbishAt->SetWorldLocation(CabUnits::ToUnreal(FromM));
	RubbishAt->RegisterComponent();
	for (int32 i = 0; i < FMath::RoundToInt32(P(TEXT("many"))); ++i)
	{
		const FString Name = (*Kinds)[i % Kinds->Num()]->AsString();
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(this);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *Name, *Name, *Name)));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CabMoves(*One);
		One->SetupAttachment(RootComponent);
		One->SetVisibility(false);
		One->RegisterComponent();
		PieceParts.Add(One);
	}
	RubbishPieces.SetNum(PieceParts.Num());
	const double HeardM = P(TEXT("heard_m"));
	FHeard& One = Sounds.AddDefaulted_GetRef();
	One.Kind = TEXT("rubbish");
	One.At = RubbishAt->GetComponentLocation();
	One.Loud = Content->Tuning(TEXT("sounds.loud.rubbish")).Get(0);
	One.Voice.Share = 0;
	One.Loop.Fit(RubbishAt, TEXT("Sound_rubbish"), 15, HeardM);
	SetActorTickEnabled(true);
}

void ACabLandmarks::MoveRubbish(double Seconds)
{
	const FVector PressPlace = CabUnits::ToMetres(PressAt->GetComponentLocation());
	const double AboveM = RubbishAboveM, AsideM = FCabContent::Current()->Tuning(TEXT("rubbish.aside_m")).Get(0);
	bool bAnybody = false;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ACabPawn* Who = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
		if (!Who || !Who->Flight()) { continue; }
		// Once for each time that a cab comes near
		if (FVector::Dist(Who->Flight()->State.Place, ChuteTop) > RubbishNearM) { Arrived.Remove(Who); continue; }
		bAnybody = true;
		if (!Arrived.Contains(Who) && Rubbish.Hurry(RubbishAgainS)) { Arrived.Add(Who); }
	}
	if (!bAnybody) { Rubbish.Wait(Seconds); }
	const bool bBegins = Rubbish.Step(Seconds, Press, PressS, FVector::Dist(ChuteTop, PressPlace) + AboveM, ChuteM + AboveM);
	if (bBegins)
	{
		UE_LOG(LogCabLandmarks, Log, TEXT("Rubbish falls, with %d cabs near"), Arrived.Num());
		WasHit.Reset();
		for (FPiece& One : RubbishPieces)
		{
			One.AfterS = FMath::FRand() * Rubbish.SpreadS;
			One.Aside = FVector(FMath::FRandRange(-1.0, 1.0), FMath::FRandRange(-1.0, 1.0), 0) * AsideM;
			One.Spin = FMath::VRand() * FMath::FRandRange(60.0, 320.0);
			One.Pushed = FVector::ZeroVector;
		}
	}
	const bool bWarns = Rubbish.Warns() || (Rubbish.Falls() && Rubbish.FallS < Rubbish.SpreadS + 2);
	if (EdgeLamp) { EdgeLamp->SetVectorParameterValue(TEXT("Glow"), bWarns ? CabSignals::Fair() : CabSignals::Good()); }
	for (UMaterialInstanceDynamic* One : ArrowLamps) { One->SetVectorParameterValue(TEXT("Glow"), bWarns ? CabSignals::Fair() : CabSignals::Good()); }
	const FVector HeadM = ChuteTop + ChuteWay * FMath::Max(0.0, Rubbish.Fell(Rubbish.FallS - Rubbish.SpreadS / 2) - AboveM);
	RubbishAt->SetWorldLocation(CabUnits::ToUnreal(Rubbish.Falls() ? HeadM : ChuteTop));
	for (FHeard& One : Sounds)
	{
		if (One.Kind != "rubbish") { continue; }
		One.At = RubbishAt->GetComponentLocation();
		One.Voice.Share = Rubbish.Falls() ? 1 : Rubbish.Warns() ? 0.35 : 0;
	}
	const bool bFalls = Rubbish.Falls();
	for (int32 i = 0; i < RubbishPieces.Num(); ++i)
	{
		FPiece& One = RubbishPieces[i];
		const double For = Rubbish.FallS - One.AfterS, DownM = Rubbish.Fell(For) - AboveM;
		const bool bShows = bFalls && For > 0 && DownM < ChuteM;
		PieceParts[i]->SetVisibility(bShows);
		if (!bShows) { continue; }
		FVector At = ChuteTop + ChuteWay * DownM + One.Aside + One.Pushed;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			ACabPawn* Who = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
			if (!Who || !Who->Flight() || !Who->Damage() || Who->Damage()->IsWrecked()) { continue; }
			const FVector Off = At - Who->Flight()->State.Place;
			if (Off.Size() > RubbishHitM) { continue; }
			// It bounces off to the wall and goes on
			One.Pushed += FVector(Off.X, Off.Y, 0).GetSafeNormal(UE_SMALL_NUMBER, FVector(1, 0, 0)) * (RubbishHitM - Off.Size() + 0.2);
			if (WasHit.Contains(Who)) { continue; }
			WasHit.Add(Who);
			// Light things: once for all of them, and never the end of a cab
			Who->Damage()->Take(FMath::Min(RubbishScratch, FMath::Max(0.0, Who->Damage()->Health() - 1)), Who->Flight()->State.Pitch < -45 ? ECabArea::Rear : ECabArea::Roof);
			CabHorn::Thud(this, Who->GetActorLocation(), 0.25);
			Who->Rumble().Tap("scrape");
			UE_LOG(LogCabLandmarks, Log, TEXT("Rubbish hit a cab %.0f m down the chute"), DownM);
		}
		// Out of nothing above it, and gone where the chute ends
		const double Size = FMath::Clamp(For * 4, 0.01, 1.0) * FMath::Clamp((ChuteM - DownM) / 10, 0.01, 1.0);
		const FVector Turn = One.Spin * For;
		PieceParts[i]->SetWorldTransform(FTransform(FRotator(Turn.X, Turn.Y, Turn.Z), CabUnits::ToUnreal(At), FVector(Size)));
	}
}

double ACabLandmarks::FreeBelow(const FVector& PlaceM, double Ms) const
{
	if (!PressAt) { return UE_DOUBLE_BIG_NUMBER; }
	const FVector At = CabUnits::FromUnreal(PressAt->GetComponentLocation());
	const double Below = PlaceM.Z - At.Z;
	// Between the jaws already, or too far away for it to matter
	if (Below < 4 || Below > 80 || FVector::DistSquaredXY(PlaceM, At) > 30 * 30) { return UE_DOUBLE_BIG_NUMBER; }
	constexpr double SlowestMs = 8, MarginS = 0.4;
	const double ThereS = Below / FMath::Max(SlowestMs, Ms) + MarginS;
	for (double In = FMath::Max(0.0, ThereS - 2 * MarginS); In <= ThereS; In += 0.1) { if (Press.Shut(PressS + In) > 0.3) { return Below; } }
	return UE_DOUBLE_BIG_NUMBER;
}

void ACabLandmarks::MovePress()
{
	const double Shut = Press.Shut(PressS);
	for (int32 i = 0; i < Jaws.Num(); ++i) { Jaws[i]->SetRelativeLocation(FVector((i ? -1 : 1) * JawM * Shut * CabUnits::CmPerM, 0, 0)); }
	PressLamps->SetVectorParameterValue(TEXT("Glow"), Press.Warns(PressS) ? CabSignals::Bad() : CabSignals::Good());
	PressLamps->SetScalarParameterValue(TEXT("GlowPower"), LampPower);
	const bool bShut = Shut > 0.5;
	if (bShut == bPressWas) { return; }
	if (bShut)
	{
		// Never on a cab that is already between them. It lets that one through
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
			if (Who && FVector::Dist(Who->GetActorLocation(), PressAt->GetComponentLocation()) < 400) { return; }
		}
	}
	bPressWas = bShut;
	Plate->SetCollisionEnabled(bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); bShut && It; ++It)
	{
		const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
		if (Who && FVector::Dist(Who->GetActorLocation(), PressAt->GetComponentLocation()) < PressHeardM * CabUnits::CmPerM) { CabHorn::Thud(this, PressAt->GetComponentLocation(), 1); break; }
	}
}

void ACabLandmarks::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SignS += DeltaSeconds;
	for (int32 i = 0; i < ArrowLamps.Num(); ++i)
	{
		// Brightest one after another, from the top down. None ever goes out
		const double Since = FMath::Frac(SignS / SignRunsS - double(i) / ArrowLamps.Num());
		ArrowLamps[i]->SetScalarParameterValue(TEXT("GlowPower"), SignPower * (0.25 + 0.75 * FMath::Square(1 - Since)));
	}
	if (PressAt)
	{
		PressS += DeltaSeconds;
		MovePress();
		if (RubbishAt) { MoveRubbish(DeltaSeconds); }
	}
	const double Was = HeartS;
	if (BeatS > 0) { HeartS = FMath::Fmod(HeartS + DeltaSeconds, BeatS); }
	for (FHeard& One : Sounds)
	{
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			ACabPawn* Who = It->IsValid() ? Cast<ACabPawn>((*It)->GetPawn()) : nullptr;
			// The rubbish is moving, and fades by itself
			const double AwayM = Who ? FVector::Dist(Who->GetActorLocation(), One.At) / CabUnits::CmPerM : FarM;
			bNear |= AwayM < FarM;
			// Its beat is felt more than heard
			if (Who && One.Kind == "heart" && HeartS < Was && AwayM < FarM) { Who->Rumble().Tap("heart", 1 - AwayM / FarM); }
		}
		if (!bNear || One.Voice.Share <= 0) { One.Loop.Stop(); continue; }
		if (!One.Loop.Sounds() && One.Kind == "heart") { One.Voice.Begin(HeartS); }
		One.Loop.Feed(One.Loud, [&](TArrayView<int16> Out) { One.Voice.Make(Out, One.Kind); });
	}
	if (!Wheel || !Crosshead || BeatS <= 0) { return; }
	const double Turn = HeartS / BeatS * 360;
	Wheel->SetRelativeRotation(FRotator(-Turn, 0, 0));
	Crosshead->SetRelativeLocation(FVector(0, 0, -StrokeM * FMath::Sin(FMath::DegreesToRadians(Turn)) * CabUnits::CmPerM));
}

TOptional<FVector> ACabLandmarks::MiddleOf(const FString& Model, const TArray<double>& Slot) const
{
	const FTransform* Its = Stands.Find(Model);
	return Its && Slot.Num() == 5 ? CabUnits::ToMetres(Its->TransformPosition(FVector(Slot[0], -Slot[1], Slot[2]) * CabUnits::CmPerM)) : TOptional<FVector>();
}

// Slot is the middle, as the model is made, then how wide along its X, and how high
bool ACabLandmarks::Through(const FString& Model, const FVector& FromM, const FVector& ToM, const TArray<double>& Slot) const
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

void ACabLandmarks::Build()
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	if (!Cube || !Paint || !FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/landmarks.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root)
	{
		UE_LOG(LogCabLandmarks, Error, TEXT("There are no landmarks: Grey/landmarks.json or a material is missing"));
		return;
	}
	// The platforms of the trams are made of the same parts
	TArray<TSharedPtr<FJsonObject>> Files = { Root };
	TSharedPtr<FJsonObject> Ends;
	if (FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/platforms.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Ends) && Ends) { Files.Add(Ends); }
	else { UE_LOG(LogCabLandmarks, Error, TEXT("There are no tram platforms: Grey/platforms.json is missing")); }
	auto Rows = [&](const TCHAR* Name)
	{
		TArray<TSharedPtr<FJsonValue>> Out;
		for (const TSharedPtr<FJsonObject>& One : Files) { Out.Append(One->GetArrayField(Name)); }
		return Out;
	};
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double PeopleFarM = Content->Tuning(TEXT("dropoffs.people_far_m")).Get(0), PiecesFarM = Content->Tuning(TEXT("dropoffs.far_m")).Get(0);
	auto Number = [](const TArray<TSharedPtr<FJsonValue>>& Row, int32 i) { return Row[i]->AsNumber(); };
	auto At = [&](const TArray<TSharedPtr<FJsonValue>>& Row, int32 i) { return CabUnits::ToUnreal(FVector(Number(Row, i), Number(Row, i + 1), Number(Row, i + 2))); };
	auto Many = [&](const FString& Name, UStaticMesh* Mesh, const TArray<FTransform>& Where, double CullM)
	{
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, *Name);
		All->SetStaticMesh(Mesh);
		All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		All->SetCanEverAffectNavigation(false);
		if (CullM > 0) { All->SetCullDistances(CullM * 0.85 * CabUnits::CmPerM, CullM * CabUnits::CmPerM); }
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(Where, false, true);
		return All;
	};
	auto Lit = [&](const FLinearColor& Colour, float Power)
	{
		UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Paint, this);
		Made->SetVectorParameterValue(TEXT("Colour"), Power > 0 ? FLinearColor::Black : Colour);
		Made->SetVectorParameterValue(TEXT("Glow"), Power > 0 ? Colour : FLinearColor::Black);
		Made->SetScalarParameterValue(TEXT("GlowPower"), Power);
		return Made;
	};

	int32 Models = 0;
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("models")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FString Name = Row[0]->AsString();
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
		if (!Mesh) { UE_LOG(LogCabLandmarks, Error, TEXT("The model of %s was not found"), *Name); continue; }
		UStaticMeshComponent* Model = NewObject<UStaticMeshComponent>(this, *Name);
		Model->SetStaticMesh(Mesh);
		// Lanterns give way
		const bool bSolid = Mesh->GetBodySetup() && Mesh->GetBodySetup()->CollisionTraceFlag == CTF_UseComplexAsSimple;
		Model->SetCollisionProfileName(bSolid ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		if (bSolid) { Model->SetCollisionObjectType(ECC_WorldDynamic); }
		Model->SetupAttachment(RootComponent);
		Model->SetWorldTransform(FTransform(FRotator(0, -Number(Row, 4), 0), At(Row, 1), FVector(Number(Row, 5))));
		Model->RegisterComponent();
		Stands.Add(Name, Model->GetComponentTransform());
		++Models;
		if (!bSolid) { continue; }
		// Cabs fly between its parts. Whoever looks for a way, such as the GPS, sees a plain box, which is much quicker
		const FBox Around = Mesh->GetBoundingBox();
		UBoxComponent* Whole = NewObject<UBoxComponent>(this, *(TEXT("Whole_") + Name));
		Whole->SetBoxExtent(Around.GetExtent());
		Whole->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Whole->SetCollisionObjectType(ECC_WorldStatic);
		Whole->SetCollisionResponseToAllChannels(ECR_Ignore);
		Whole->SetupAttachment(RootComponent);
		Whole->SetWorldTransform(FTransform(Around.GetCenter()) * Model->GetComponentTransform());
		Whole->RegisterComponent();
	}

	// Chute 7 and the Big Pipe: many pieces that lean, solid, and flown inside
	TMap<FString, TArray<FTransform>> Pipes;
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("pipes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FVector Side(Number(Row, 4), -Number(Row, 5), Number(Row, 6)), Up(Number(Row, 7), -Number(Row, 8), Number(Row, 9));
		Pipes.FindOrAdd(Row[0]->AsString()).Add(FTransform(FRotationMatrix::MakeFromXZ(Side, Up).ToQuat(), At(Row, 1)));
	}
	for (const TPair<FString, TArray<FTransform>>& One : Pipes)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabLandmarks, Error, TEXT("The model of %s was not found"), *One.Key); continue; }
		if (One.Key == TEXT("press")) { BuildPress(One.Value[0]); }
		if (One.Key == TEXT("rim")) { for (const FTransform& Its : One.Value) { BuildSign(Its); } }
		UInstancedStaticMeshComponent* All = Many(TEXT("Pipe_") + One.Key, Mesh, One.Value, 0);
		if (One.Key == TEXT("duct") || One.Key == TEXT("rim") || One.Key == TEXT("press")) { continue; } // The walls stand for them
		All->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		All->SetCollisionObjectType(ECC_WorldDynamic);
	}
	if (const TArray<FTransform>* Rims = Pipes.Find(TEXT("rim")), * Ducts = Pipes.Find(TEXT("duct")); Rims && Ducts && Rims->Num() && Ducts->Num())
	{
		const FTransform* Lowest = &(*Ducts)[0];
		for (const FTransform& Its : *Ducts) { if (Its.GetLocation().Z < Lowest->GetLocation().Z) { Lowest = &Its; } }
		const FVector Top = CabUnits::ToMetres((*Rims)[0].GetLocation()), Low = CabUnits::ToMetres(Lowest->GetLocation());
		constexpr double HalfDuctM = 5;
		BuildRubbish(Top, Low + (Low - Top).GetSafeNormal() * HalfDuctM);
	}
	for (const TSharedPtr<FJsonValue>& One : Root->GetArrayField(TEXT("walls")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FVector Side(Number(Row, 3), -Number(Row, 4), Number(Row, 5)), Up(Number(Row, 6), -Number(Row, 7), Number(Row, 8));
		UBoxComponent* Wall = NewObject<UBoxComponent>(this);
		Wall->SetBoxExtent(FVector(Number(Row, 9), Number(Row, 10), Number(Row, 11)) * CabUnits::CmPerM);
		Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Wall->SetCollisionObjectType(ECC_WorldDynamic);
		Wall->SetupAttachment(RootComponent);
		Wall->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Side, Up).ToQuat(), At(Row, 0)));
		Wall->RegisterComponent();
	}

	if (const FTransform* Heart = Stands.Find(TEXT("heart")))
	{
		BeatS = Content->Tuning(TEXT("heart.beat_s")).Get(0), StrokeM = Content->Tuning(TEXT("heart.stroke_m")).Get(0);
		USceneComponent* Middle = NewObject<USceneComponent>(this, TEXT("HeartMiddle"));
		Middle->SetupAttachment(RootComponent);
		Middle->SetWorldTransform(*Heart);
		Middle->RegisterComponent();
		auto Part = [&](const TCHAR* Name)
		{
			UStaticMeshComponent* Its = NewObject<UStaticMeshComponent>(this, Name);
			Its->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), Name, Name, Name)));
			Its->SetCollisionEnabled(ECollisionEnabled::NoCollision); // It turns inside the solid frame
			CabMoves(*Its);
			Its->SetupAttachment(Middle);
			Its->RegisterComponent();
			return Its;
		};
		Wheel = Part(TEXT("heart_wheel"));
		Crosshead = Part(TEXT("heart_crosshead"));
		SetActorTickEnabled(true);
	}
	NearM = Content->Tuning(TEXT("sounds.place_near_m")).Get(0), FarM = Content->Tuning(TEXT("sounds.place_far_m")).Get(0);
	for (const TCHAR* Kind : { TEXT("heart"), TEXT("organ"), TEXT("bins") })
	{
		const FTransform* Its = Stands.Find(Kind);
		if (!Its || FarM <= NearM) { continue; }
		USceneComponent* From = NewObject<USceneComponent>(this, *(FString(TEXT("Heard_")) + Kind));
		From->SetupAttachment(RootComponent);
		From->SetWorldLocation(Its->GetLocation());
		From->RegisterComponent();
		FHeard& One = Sounds.AddDefaulted_GetRef();
		One.Kind = Kind;
		One.At = Its->GetLocation();
		One.Loud = Content->Tuning(FString(TEXT("sounds.loud.")) + Kind).Get(0);
		One.Voice.BeatS = FMath::Max(1.0, BeatS);
		One.Loop.Fit(From, *(FString(TEXT("Sound_")) + Kind), NearM, FarM - NearM);
		SetActorTickEnabled(true);
	}

	TMap<FString, TArray<FTransform>> Pieces, Boxes;
	for (const TSharedPtr<FJsonValue>& One : Rows(TEXT("pieces")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FTransform Its(FRotator(0, -Number(Row, 4), 0), At(Row, 1));
		Pieces.FindOrAdd(Row[0]->AsString()).Add(Its);
		// Only to bump into: the counter and what is behind it
		if (Row[0]->AsString().StartsWith(TEXT("stall_"))) { Boxes.FindOrAdd(TEXT("felt")).Add(FTransform(FVector(0, 80, 200)) * Its); Boxes[TEXT("felt")].Last().SetScale3D(FVector(5.2, 4, 4)); }
	}
	for (const TSharedPtr<FJsonValue>& One : Rows(TEXT("boxes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		Boxes.FindOrAdd(Row[0]->AsString()).Add(FTransform(FRotator(0, -Number(Row, 4), 0), At(Row, 1), FVector(Number(Row, 5), Number(Row, 6), Number(Row, 7))));
	}
	for (const TSharedPtr<FJsonValue>& One : Rows(TEXT("ropes")))
	{
		const TArray<TSharedPtr<FJsonValue>>& Row = One->AsArray();
		const FQuat Turn = FRotator(Number(Row, 4), -Number(Row, 3), 0).Quaternion();
		const double Long = Number(Row, 5);
		Boxes.FindOrAdd(TEXT("rope")).Add(FTransform(Turn, At(Row, 0) + Turn.GetForwardVector() * Long / 2 * CabUnits::CmPerM, FVector(Long, 0.14, 0.14)));
	}
	for (const TPair<FString, TArray<FTransform>>& One : Pieces)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s.SM_%s"), *One.Key, *One.Key, *One.Key));
		if (!Mesh) { UE_LOG(LogCabLandmarks, Error, TEXT("The model %s is missing"), *One.Key); continue; }
		const bool bPerson = One.Key.StartsWith(TEXT("person_"));
		UInstancedStaticMeshComponent* All = Many(One.Key, Mesh, One.Value, bPerson ? PeopleFarM : PiecesFarM);
		if (bPerson) { All->SetWorldPositionOffsetDisableDistance(FMath::RoundToInt32(PeopleFarM * 0.4 * CabUnits::CmPerM)); }
	}
	for (const TPair<FString, TArray<FTransform>>& One : Boxes)
	{
		UInstancedStaticMeshComponent* All = Many(TEXT("Box_") + One.Key, Cube, One.Value, 0);
		const bool bLight = One.Key == TEXT("light");
		All->SetMaterial(0, bLight ? Lit(FLinearColor(1.f, 0.72f, 0.4f), 1.2f) : Lit(One.Key == TEXT("deck") ? FLinearColor(0.011f, 0.012f, 0.012f) : FLinearColor(0.025f, 0.05f, 0.045f), 0));
		if (One.Key == TEXT("felt")) { All->SetVisibility(false); }
		if (!bLight && One.Key != TEXT("rope")) { All->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName); }
	}
	UE_LOG(LogCabLandmarks, Display, TEXT("%d landmarks with %d ropes"), Models, Root->GetArrayField(TEXT("ropes")).Num());
}
