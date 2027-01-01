#include "CabChute.h"

#include "CabContent.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabSignals.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabChute, Log, All);

ACabChute::ACabChute()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabChute::Build(const FTransform& Rim, const FTransform& PressPlace, const FVector& LowM, const FVector& BellM, int32 Number, int32 Order)
{
	const FVector TopM = CabUnits::ToMetres(Rim.GetLocation());
	BuildPress(PressPlace);
	// Each in its own time, so that they are never all shut at once
	PressS = Order * 2.7;
	BuildSign(Rim);
	BuildRubbish(TopM, LowM);
	if (Number != 7) { BuildNumber(BellM, (TopM - LowM).GetSafeNormal(), Number); } // The model of that one has it
}

void ACabChute::BuildNumber(const FVector& BellM, const FVector& Up, int32 Number)
{
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	if (!Letters) { return; }
	// Where the plates are on the model: this far out from the middle of the chute, and this far up. One side has pipes instead
	constexpr double OutM = 3.99, UpM = 11.74, SizeM = 4.4;
	const FVector Side = FVector::CrossProduct(FVector(0, 1, 0), Up).GetSafeNormal();
	const FVector Outs[] = { FVector(0, -1, 0), FVector(0, 1, 0), -Side };
	for (const FVector& Out : Outs)
	{
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
		Text->SetupAttachment(RootComponent);
		Text->SetText(FText::FromString(FString::Printf(TEXT("%02d"), Number)));
		Text->SetTextMaterial(Letters);
		Text->SetWorldSize(SizeM * CabUnits::CmPerM);
		Text->SetTextRenderColor(FColor(255, 190, 110));
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetCastShadow(false);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		const FVector OutU(Out.X, -Out.Y, Out.Z), UpU(Up.X, -Up.Y, Up.Z);
		Text->SetWorldLocationAndRotation(CabUnits::ToUnreal(BellM + Up * UpM + Out * OutM), FRotationMatrix::MakeFromXZ(OutU, UpU).Rotator());
		Text->RegisterComponent();
	}
}

void ACabChute::BuildPress(const FTransform& Where)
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

void ACabChute::BuildSign(const FTransform& Rim)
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

void ACabChute::BuildRubbish(const FVector& FromM, const FVector& ToM)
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
	HeardM = P(TEXT("heard_m"));
	Loud = Content->Tuning(TEXT("sounds.loud.rubbish")).Get(0);
	Voice.Share = 0;
	Loop.Fit(RubbishAt, TEXT("Sound_rubbish"), 15, HeardM);
	SetActorTickEnabled(true);
}

void ACabChute::MoveRubbish(double Seconds)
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
		UE_LOG(LogCabChute, Log, TEXT("Rubbish falls, with %d cabs near"), Arrived.Num());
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
	Voice.Share = Rubbish.Falls() ? 1 : Rubbish.Warns() ? 0.35 : 0;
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
			UE_LOG(LogCabChute, Log, TEXT("Rubbish hit a cab %.0f m down the chute"), DownM);
		}
		// Out of nothing above it, and gone where the chute ends
		const double Size = FMath::Clamp(For * 4, 0.01, 1.0) * FMath::Clamp((ChuteM - DownM) / 10, 0.01, 1.0);
		const FVector Turn = One.Spin * For;
		PieceParts[i]->SetWorldTransform(FTransform(FRotator(Turn.X, Turn.Y, Turn.Z), CabUnits::ToUnreal(At), FVector(Size)));
	}
}

double ACabChute::FreeBelow(const FVector& PlaceM, double Ms) const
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

void ACabChute::MovePress()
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

void ACabChute::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SignS += DeltaSeconds;
	for (int32 i = 0; i < ArrowLamps.Num(); ++i)
	{
		// Brightest one after another, from the top down. None ever goes out
		const double Since = FMath::Frac(SignS / SignRunsS - double(i) / ArrowLamps.Num());
		ArrowLamps[i]->SetScalarParameterValue(TEXT("GlowPower"), SignPower * (0.25 + 0.75 * FMath::Square(1 - Since)));
	}
	if (!PressAt) { return; }
	PressS += DeltaSeconds;
	MovePress();
	if (!RubbishAt) { return; }
	MoveRubbish(DeltaSeconds);
	bool bNear = false;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
		bNear |= Who && FVector::Dist(Who->GetActorLocation(), RubbishAt->GetComponentLocation()) < (HeardM + 15) * CabUnits::CmPerM;
	}
	if (!bNear || Voice.Share <= 0) { Loop.Stop(); return; }
	Loop.Feed(Loud, [&](TArrayView<int16> Out) { Voice.Make(Out, TEXT("rubbish")); });
}
