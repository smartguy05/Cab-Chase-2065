#include "CabHarbor.h"

#include "CabContent.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabHarbor, Log, All);

bool FCabAirshipTrip::Read(const FCabContent& Content, FCabAirshipTrip& Out, FString& OutProblem)
{
	auto G = [&](const TCHAR* Name) { return Content.Tuning(FString(TEXT("airships.")) + Name).Get(0); };
	FCabAirshipTrip T;
	T.EveryS = G(TEXT("every_s"));
	T.SlowMs = G(TEXT("slow_kmh")) / 3.6;
	T.CruiseMs = G(TEXT("cruise_kmh")) / 3.6;
	T.SlowMs2 = G(TEXT("faster_slow_ms2"));
	T.FasterMs2 = G(TEXT("faster_ms2"));
	T.BackS = G(TEXT("back_s"));
	T.TurnS = G(TEXT("turn_s"));
	T.ClimbM = G(TEXT("climb_m"));
	T.GoneM = G(TEXT("gone_at_m"));
	T.GoneS = G(TEXT("gone_s"));
	if (!T.Plan())
	{
		OutProblem = TEXT("The numbers of airships in tuning.json do not fit together: a trip takes longer than every_s, or one is missing");
		return false;
	}
	Out = T;
	return true;
}

// Slowly until it has turned, and then faster. The same way back, without the turn.
double FCabAirshipTrip::Far(double S, double& OutMs) const
{
	const double SlowS = SlowMs / SlowMs2, TurnedS = BackS + TurnS, FastS = (CruiseMs - SlowMs) / FasterMs2;
	if (S < SlowS) { OutMs = SlowMs2 * S; return SlowMs2 * S * S / 2; }
	const double First = SlowMs * SlowS / 2 + SlowMs * (FMath::Min(S, TurnedS) - SlowS);
	if (S < TurnedS) { OutMs = SlowMs; return First; }
	const double More = FMath::Min(S - TurnedS, FastS);
	OutMs = SlowMs + FasterMs2 * More;
	return First + SlowMs * More + FasterMs2 * More * More / 2 + CruiseMs * FMath::Max(0.0, S - TurnedS - FastS);
}

bool FCabAirshipTrip::Plan()
{
	if (SlowMs <= 0 || CruiseMs <= SlowMs || SlowMs2 <= 0 || FasterMs2 <= 0 || TurnS <= 0 || BackS + TurnS < SlowMs / SlowMs2 || GoneM <= 0) { return false; }
	double Ms = 0;
	const double Fast = BackS + TurnS + (CruiseMs - SlowMs) / FasterMs2;
	LeaveS = Fast + FMath::Max(0.0, GoneM - Far(Fast, Ms)) / CruiseMs;
	return AwayS() < EveryS;
}

FCabAirshipTrip::FAt FCabAirshipTrip::At(double ClockS) const
{
	FAt Out;
	const double T = FMath::Fmod(FMath::Fmod(ClockS, EveryS) + EveryS, EveryS);
	if (T >= AwayS()) { Out.bMoored = true; return Out; }
	Out.bGone = T >= LeaveS && T < LeaveS + GoneS;
	const bool bBack = T >= LeaveS + GoneS / 2;
	const double S = FMath::Min(LeaveS, bBack ? AwayS() - T : T);
	Out.OutM = Far(S, Out.OutMs);
	Out.UpM = ClimbM * FMath::SmoothStep(BackS / 2, BackS + TurnS, S);
	if (bBack) { Out.OutMs = -Out.OutMs; }
	else { Out.TurnDeg = 180 * FMath::SmoothStep(BackS, BackS + TurnS, S); }
	return Out;
}

ACabHarbor::ACabHarbor() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

int32 ACabHarbor::Moored() const
{
	int32 Many = 0;
	for (const FShip& One : Ships) { Many += One.Is.bMoored; }
	return Many;
}

bool ACabHarbor::Start(FString& OutProblem)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	if (!FCabAirshipTrip::Read(*Content, Trip, OutProblem)) { return false; }
	FString Json;
	TSharedPtr<FJsonObject> Root;
	const TArray<TSharedPtr<FJsonValue>>* At = nullptr;
	double Yaw = 0, Gates = 0;
	if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectDir() / TEXT("Grey/harbor.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), Root) || !Root
		|| !Root->TryGetArrayField(TEXT("terminal"), At) || At->Num() != 3 || !Root->TryGetNumberField(TEXT("yaw"), Yaw) || !Root->TryGetNumberField(TEXT("gates"), Gates) || Gates < 1)
	{
		OutProblem = TEXT("Grey/harbor.json is missing or not whole. Run tools/grey_district/harbor.py");
		return false;
	}
	Middle = FVector((*At)[0]->AsNumber(), (*At)[1]->AsNumber(), (*At)[2]->AsNumber());
	const double GateM = Content->Tuning(TEXT("airships.gate_at_m")).Get(0);
	HeardM = Content->Tuning(TEXT("airships.heard_m")).Get(0);
	TArray<FString> Order;
	if (const TSharedPtr<FJsonValue> Names = Content->Value(TEXT("tuning"), TEXT("airships.order")); Names && Names->Type == EJson::Array) { for (const TSharedPtr<FJsonValue>& One : Names->AsArray()) { Order.Add(One->AsString()); } }
	const int32 Many = FMath::RoundToInt32(Gates);
	for (int32 i = 0; i < Many && Order.Num(); ++i)
	{
		const FString& Id = Order[i % Order.Num()];
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Traffic/%s/SM_%s.SM_%s"), *Id, *Id, *Id));
		if (!Mesh) { UE_LOG(LogCabHarbor, Error, TEXT("The model of the airship %s was not found"), *Id); continue; }
		UStaticMeshComponent* Hull = NewObject<UStaticMeshComponent>(this, *FString::Printf(TEXT("%s_%d"), *Id, i));
		CabMoves(*Hull);
		Hull->SetStaticMesh(Mesh);
		Hull->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		Hull->SetCanEverAffectNavigation(false);
		Hull->SetupAttachment(RootComponent);
		Hull->RegisterComponent();
		Hulls.Add(Hull);
		FShip Ship;
		Ship.OutDeg = Yaw + 360.0 * i / Many;
		Ship.LongM = Mesh->GetBoundingBox().GetSize().X / CabUnits::CmPerM;
		Ship.MooredM = GateM + Mesh->GetBoundingBox().Max.X / CabUnits::CmPerM;
		// Never two at once, and not in the order of the gates
		Ship.StartS = Trip.EveryS * FMath::Frac(i * 0.382);
		Ships.Add(Ship);
	}
	// Its name, over the forecourt
	const double SignM = Content->Tuning(TEXT("airships.sign_m")).Get(0);
	const FCabItem* Place = Content->Find(TEXT("map/places/places"), TEXT("landmark_halo_07"));
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters"));
	for (int32 i = 0; Place && Letters && SignM > 0 && i < Many; i += 2)
	{
		constexpr double OutM = 64.6, UpM = 17.6;
		const double Deg = Yaw + 360.0 * (i + 0.5) / Many, Turn = FMath::DegreesToRadians(Deg);
		UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
		Text->SetupAttachment(RootComponent);
		Text->SetText(FText::FromString(Place->Text(TEXT("name")).ToUpper()));
		Text->SetTextMaterial(Letters);
		Text->SetWorldSize(SignM * CabUnits::CmPerM);
		Text->SetTextRenderColor(FColor(255, 214, 140));
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextBottom);
		Text->SetCastShadow(false);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text->SetWorldLocationAndRotation(CabUnits::ToUnreal(Middle + FVector(FMath::Cos(Turn) * OutM, FMath::Sin(Turn) * OutM, UpM)), FRotator(0, -Deg, 0));
		Text->RegisterComponent();
		// Dark behind it, or the windows outshine it
		UStaticMeshComponent* Board = NewObject<UStaticMeshComponent>(this);
		Board->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
		{
			UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Paint, this);
			Dark->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.008f, 0.012f, 0.018f));
			Dark->SetVectorParameterValue(TEXT("Glow"), FLinearColor::Black);
			Board->SetMaterial(0, Dark);
		}
		Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Board->SetupAttachment(RootComponent);
		const double WideM = Text->GetTextLocalSize().Y / CabUnits::CmPerM;
		Board->SetWorldTransform(FTransform(FRotator(0, -Deg, 0), CabUnits::ToUnreal(Middle + FVector(FMath::Cos(Turn) * (OutM - 0.3), FMath::Sin(Turn) * (OutM - 0.3), UpM + SignM * 0.42)), FVector(0.3, WideM + 2, SignM * 1.15)));
		Board->RegisterComponent();
	}
	Fly(0);
	UE_LOG(LogCabHarbor, Display, TEXT("%d airships, each away for %.0f s of %.0f. %d are moored now"), Ships.Num(), Trip.AwayS(), Trip.EveryS, Moored());
	return true;
}

void ACabHarbor::Fly(double ClockS)
{
	TArray<FVector> Players;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Players.Add(CabUnits::FromUnreal(It->GetActorLocation())); }
	TArray<FCabPassers::FOne> Around;
	for (int32 i = 0; i < Ships.Num(); ++i)
	{
		FShip& Ship = Ships[i];
		const bool bWasMoored = Ship.Is.bMoored;
		Ship.Is = Trip.At(ClockS + Ship.StartS);
		const double Turn = FMath::DegreesToRadians(Ship.OutDeg);
		const FVector Out(FMath::Cos(Turn), FMath::Sin(Turn), 0);
		Ship.Place = Middle + Out * (Ship.MooredM + Ship.Is.OutM) + FVector(0, 0, Ship.Is.UpM);
		Ship.Velocity = Out * Ship.Is.OutMs;
		double Away = UE_DOUBLE_BIG_NUMBER;
		for (const FVector& One : Players) { Away = FMath::Min(Away, FVector::Dist(One, Ship.Place)); }
		if (bWasMoored && !Ship.Is.bMoored && Away < HeardM * 2) { CabHorn::Blast(this, CabUnits::ToUnreal(Ship.Place), Ship.LongM); }
		if (!Ship.Is.bMoored && Away < HeardM)
		{
			FCabPassAsk Ask;
			Ask.LongM = Ship.LongM;
			Ask.SpeedMs = FMath::Max(4.0, FMath::Abs(Ship.Is.OutMs));
			Around.Add({ i + 1, Ship.Place, Ask, Away });
		}
		if (Hulls[i]->IsVisible() == Ship.Is.bGone)
		{
			Hulls[i]->SetVisibility(!Ship.Is.bGone);
			Hulls[i]->SetCollisionEnabled(Ship.Is.bGone ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		}
		// Measured from where its hull really is: one that was left out in its first frame lay at the bottom of the Drop for ever
		const FVector To = CabUnits::ToUnreal(Ship.Place);
		const FRotator Turned(0, -(Ship.OutDeg + 180 + Ship.Is.TurnDeg), 0);
		const double StepCm = FVector::Dist(Hulls[i]->GetComponentLocation(), To);
		if (StepCm < 0.01 && Hulls[i]->GetComponentQuat().Equals(Turned.Quaternion(), 1e-6)) { continue; }
		// Far away nobody sees a small step
		constexpr double SmallCm = 1000;
		if (StepCm < SmallCm && Away > 2500 && (GFrameCounter + i) % 4) { continue; }
		Hulls[i]->SetWorldLocationAndRotation(To, Turned, false, nullptr, ETeleportType::TeleportPhysics);
	}
	Around.Sort([](const FCabPassers::FOne& A, const FCabPassers::FOne& B) { return A.AwayM < B.AwayM; });
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Heard.Hear(RootComponent, TEXT("Heard"), Around, Content->Tuning(TEXT("sounds.loud.trains")).Get(0), HeardM * 0.25, HeardM);
}

FVector ACabHarbor::VelocityOf(const UPrimitiveComponent* Part) const
{
	const int32 i = Hulls.IndexOfByPredicate([Part](const TObjectPtr<UStaticMeshComponent>& One) { return One == Part; });
	return i != INDEX_NONE ? Ships[i].Velocity : FVector::ZeroVector;
}
