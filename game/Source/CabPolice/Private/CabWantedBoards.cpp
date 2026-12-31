#include "CabWantedBoards.h"

#include "CabContent.h"
#include "CabFlightModel.h"
#include "CabGreyDistrict.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/GameInstance.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"

FCabWantedBoardNumbers FCabWantedBoardNumbers::Read()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto N = [&](const TCHAR* Name) { return Content->Tuning(FString(TEXT("wanted_billboards.")) + Name).Get(0); };
	FCabWantedBoardNumbers T;
	T.FromLevel = FMath::RoundToInt32(N(TEXT("from_heat_level")));
	T.AllFromLevel = FMath::RoundToInt32(N(TEXT("all_from_heat_level")));
	T.Share = N(TEXT("share_at_level_3"));
	T.AheadM = N(TEXT("switch_ahead_m"));
	T.BackM = N(TEXT("back_after_m"));
	T.AheadDeg = N(TEXT("ahead_deg"));
	TArray<FString> Not;
	const TSharedPtr<FJsonValue> List = Content->Value(TEXT("tuning"), TEXT("wanted_billboards.not_in"));
	if (List) { for (const TSharedPtr<FJsonValue>& One : List->AsArray()) { Not.Add(One->AsString()); } }
	for (const FCabItem* One : Content->All(TEXT("map/districts/layers")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (Not.Contains(One->Id) && One->Fields && One->Fields->TryGetArrayField(TEXT("floors"), Floors) && Floors->Num() == 2) { T.NotIn.Add(FVector2D((*Floors)[0]->AsNumber(), (*Floors)[1]->AsNumber()) * CabUnits::FloorM); }
	}
	return T;
}

bool FCabWantedBoardNumbers::Wants(const FVector& Board, float Seed, int32 State, const FVector& Cab, const FVector& Going, int32 Level, bool bHas) const
{
	constexpr int32 Dead = 2;
	if (Level <= 0 || State == Dead) { return false; }
	const FVector To = Board - Cab;
	// Once it has one, it keeps it until the cab is far away or nobody wants it any more
	if (bHas) { return To.SizeSquared() < BackM * BackM; }
	if (Level < FromLevel || To.SizeSquared() > AheadM * AheadM) { return false; }
	if (Level < AllFromLevel && FMath::Frac(Seed * 7.31f) >= Share) { return false; }
	if (NotIn.ContainsByPredicate([&](const FVector2D& One) { return Board.Z >= One.X && Board.Z < One.Y; })) { return false; }
	return FVector::DotProduct(To.GetSafeNormal(), Going) >= FMath::Cos(FMath::DegreesToRadians(AheadDeg / 2));
}

void UCabWantedBoards::Step(ACabPawn& Cab, int32 Level, double Seconds)
{
	constexpr double EveryS = 0.25;
	WaitS -= Seconds;
	if (WaitS > 0 || (Has.IsEmpty() && Level <= 0)) { return; }
	WaitS = EveryS;
	if (!Towers.IsValid())
	{
		Numbers = FCabWantedBoardNumbers::Read();
		for (TActorIterator<ACabGreyTowers> It(Cab.GetWorld()); It; ++It) { if (It->Looks()) { Towers = *It; } }
	}
	if (!Towers.IsValid() || !Cab.Flight()) { return; }
	// With two players it would give away which cab is the real one
	const bool bAlone = Cab.GetGameInstance() && Cab.GetGameInstance()->GetNumLocalPlayers() < 2;
	const FCabFlightState& State = Cab.Flight()->State;
	const double Turn = FMath::DegreesToRadians(State.Nose);
	const FVector Going = State.Velocity().Size() > 3 ? State.Velocity().GetSafeNormal() : FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0);
	const TArray<FCabBillboard>& All = Towers->Looks()->Billboards();
	if (Level < Numbers.FromLevel && Has.IsEmpty()) { bTaken = false; return; }
	for (int32 i = 0; i < All.Num(); ++i)
	{
		const bool bHas = Has.Contains(i), bWants = bAlone && Numbers.Wants(All[i].Place, All[i].Seed, All[i].State, State.Place, Going, Level, bHas);
		if (bWants == bHas) { continue; }
		if (bWants && !bTaken) { Picture(Cab); }
		if (bWants) { Has.Add(i); } else { Has.Remove(i); }
		Towers->SetWanted(i, bWants);
	}
}

void UCabWantedBoards::End()
{
	if (Towers.IsValid()) { for (const int32 One : Has) { Towers->SetWanted(One, false); } }
	Has.Reset();
	bTaken = false;
}

// One picture, when they first want the cab, so with the colours and the dents that it has then
void UCabWantedBoards::Picture(ACabPawn& Cab)
{
	constexpr int32 Pixels = 768;
	constexpr float ViewDeg = 24;
	bTaken = true;
	TArray<UPrimitiveComponent*> Parts;
	const FTransform Stands = Cab.Portrait(Parts);
	USceneCaptureComponent2D* Lens = NewObject<USceneCaptureComponent2D>(&Cab);
	Lens->bCaptureEveryFrame = Lens->bCaptureOnMovement = false;
	Lens->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	for (UPrimitiveComponent* One : Parts) { Lens->ShowOnlyComponents.Add(One); }
	Lens->FOVAngle = ViewDeg;
	Lens->ShowFlags.SetFog(false);
	Lens->ShowFlags.SetLumenGlobalIllumination(false);
	Lens->ShowFlags.SetLumenReflections(false);
	Lens->ShowFlags.SetDynamicShadows(false);
	// From the front, a little to one side and above
	const FVector From = Stands.TransformVectorNoScale(FVector(1, 0.62, 0.36).GetSafeNormal());
	const double AwayM = Cab.Flight()->Numbers().SizeM.X * 0.46 / FMath::Tan(FMath::DegreesToRadians(ViewDeg / 2));
	Lens->SetUsingAbsoluteLocation(true);
	Lens->SetUsingAbsoluteRotation(true);
	Lens->SetupAttachment(Cab.GetRootComponent());
	Lens->RegisterComponent();
	Lens->SetWorldLocationAndRotation(Stands.GetLocation() + From * AwayM * CabUnits::CmPerM, FRotationMatrix::MakeFromXZ(-From, Stands.GetUnitAxis(EAxis::Z)).ToQuat());
	auto Take = [&](TObjectPtr<UTextureRenderTarget2D>& Into, ESceneCaptureSource What)
	{
		if (!Into)
		{
			Into = NewObject<UTextureRenderTarget2D>(this);
			Into->RenderTargetFormat = RTF_RGBA16f;
			Into->ClearColor = FLinearColor::Black;
			Into->bAutoGenerateMips = true;
			Into->InitAutoFormat(Pixels, Pixels);
		}
		Lens->TextureTarget = Into;
		Lens->CaptureSource = What;
		Lens->CaptureScene();
	};
	Take(Paint, ESceneCaptureSource::SCS_BaseColor);
	Take(Way, ESceneCaptureSource::SCS_Normal);
	Lens->DestroyComponent();
	Towers->SetWantedPicture(Paint, Way, (From + FVector(0, 0, 0.8) + Stands.GetUnitAxis(EAxis::Y) * 0.4).GetSafeNormal());
}
