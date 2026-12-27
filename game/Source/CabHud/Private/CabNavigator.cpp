#include "CabNavigator.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabNavigatorScreen.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabHud, Log, All);

namespace
{
	constexpr double SubtitleS = 4;
	constexpr double RibbonEveryM = 10;
	constexpr double RibbonFromM = 14;
	constexpr double RibbonToM = 260;
	constexpr double BeamM = 60;
}

UCabNavigator::UCabNavigator()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

UCabNavigator* UCabNavigator::Of(const APawn* Pawn) { return Pawn ? Pawn->FindComponentByClass<UCabNavigator>() : nullptr; }
const UCabCity* UCabNavigator::City() const { return UCabCity::Of(this); }
const ACabPawn* UCabNavigator::Cab() const { return Cast<ACabPawn>(GetOwner()); }

void UCabNavigator::BeginPlay()
{
	Super::BeginPlay();
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FString Problem;
	FCabRouteFinder Finder;
	FCabGuideNumbers Numbers;
	FCabLaneAssistNumbers Assist;
	if (!FCabRouteFinder::Read(*Content, Finder, Problem) || !FCabGuideNumbers::Read(*Content, Numbers, Problem) || !FCabLaneAssistNumbers::Read(*Content, Assist, Problem))
	{
		UE_LOG(LogCabHud, Error, TEXT("There is no GPS: %s"), *Problem);
		return;
	}
	Way = MakeUnique<FCabGuide>(Finder, Numbers);
	Lane = MakeUnique<FCabLaneAssist>(Assist);
	WarnAheadS = Content->Tuning(TEXT("flight.assists.collision_warning_s")).Get(0);
	GlideDeg = Content->Tuning(TEXT("flight.assists.wall_glide_deg")).Get(0);

	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner()))
	{
		const TWeakObjectPtr<UCabNavigator> Weak(this);
		Pawn->Assist = [Weak](const FCabFlightState& State, const FCabFlightNumbers& Flight, FCabFlightInput& Input, bool bMouse, bool bIdle)
		{
			UCabNavigator* Me = Weak.Get();
			const UCabCity* Here = Me ? Me->City() : nullptr;
			if (!Here || !Here->IsOpen() || !Me->Lane) { return false; }
			if (bMouse && !bIdle)
			{
				Me->Lane->LetGo();
				return false;
			}
			// The mouse says where to go all the time, so it must already be in the lane before the assist may hold it
			const ECabAssist Chosen = Me->Lane->Setting;
			if (bMouse && Chosen == ECabAssist::Full) { Me->Lane->Setting = ECabAssist::Light; }
			Me->Lane->Step(Here->Network(), State, Flight, Me->Way->Route().IsSet() ? &Me->Way->Route() : nullptr, Input);
			Me->Lane->Setting = Chosen;
			return Me->Lane->IsHolding();
		};
	}

	Ribbon = NewObject<UInstancedStaticMeshComponent>(GetOwner(), TEXT("Ribbon"));
	Ribbon->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Ribbon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ribbon->SetCastShadow(false);
	Ribbon->SetOnlyOwnerSee(true); // Each player has their own
	Ribbon->SetUsingAbsoluteLocation(true);
	Ribbon->SetUsingAbsoluteRotation(true);
	Ribbon->SetUsingAbsoluteScale(true);
	if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
	{
		UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
		Lamp->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Lamp->SetVectorParameterValue(TEXT("Glow"), FLinearColor(0.95f, 0.15f, 1.f));
		Lamp->SetScalarParameterValue(TEXT("GlowPower"), 4.f);
		Ribbon->SetMaterial(0, Lamp);
	}
	Ribbon->SetupAttachment(GetOwner()->GetRootComponent());
	Ribbon->RegisterComponent();
}

void UCabNavigator::EndPlay(const EEndPlayReason::Type Reason)
{
	HideScreen();
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) { Pawn->Assist = nullptr; }
	Super::EndPlay(Reason);
}

bool UCabNavigator::GoTo(const FString& PlaceId)
{
	const FCabItem* Place = FCabContent::Current()->Find(TEXT("map/places/places"), PlaceId);
	if (!Place || !Way) { return false; }
	const TOptional<double> X = Place->Number(TEXT("x")), Y = Place->Number(TEXT("y")), Floor = Place->Number(TEXT("floor"));
	if (!X || !Y || !Floor) { return false; }
	Way->GoTo(FVector(*X, *Y, *Floor * CabUnits::FloorM), Place->Text(TEXT("name")));
	return true;
}

void UCabNavigator::Say(const FCabGuideLine& Line)
{
	// The standard voice's own words, until the voices are recorded and the settings have a choice
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	TArray<FString> Choices;
	for (const FCabItem* One : Content->All(TEXT("script")))
	{
		if (One->File == TEXT("script/gps.csv") && One->Text(TEXT("speaker")) == TEXT("gps_standard") && One->Text(TEXT("trigger")) == Line.Say.ToString()) { Choices.Add(One->Text(TEXT("text"))); }
	}
	if (Choices.IsEmpty()) { return; }
	Words = Choices[FMath::RandHelper(Choices.Num())];
	if (Line.Floor > 0) { Words += TEXT(" ") + Content->Fill(Content->Text(TEXT("flight.floor")).Get(FString()), { { TEXT("floor"), FString::FromInt(Line.Floor) } }); }
	if (Line.Metres > 0) { Words = Content->Fill(Content->Text(TEXT("flight.gps_in")).Get(FString()), { { TEXT("metres"), FString::FromInt(Line.Metres) }, { TEXT("what"), Words } }); }
	WordsS = SubtitleS;
}

// docs/gameplay/flight-feel.md, Collision warning: something solid on the present course, met hard enough to hurt.
void UCabNavigator::LookAhead()
{
	Danger.Reset();
	const ACabPawn* Pawn = Cab();
	const FCabFlightModel* Flight = Pawn->Flight();
	if (Pawn->IsDark() || !Flight) { return; }
	const FVector Velocity = Flight->State.Velocity();
	if (Velocity.Size() * 3.6 < Flight->Numbers().CrashFromKmh) { return; }
	const FVector From = Pawn->GetActorLocation(), To = From + CabUnits::ToUnreal(Velocity * WarnAheadS);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabWarning), false, Pawn);
	FHitResult Hit;
	const FVector Half = Flight->Numbers().SizeM * CabUnits::CmPerM / 2;
	if (!GetWorld()->SweepSingleByChannel(Hit, From, To, Pawn->GetActorQuat(), ECC_Pawn, FCollisionShape::MakeBox(Half * 0.95), Params) || Hit.bStartPenetrating) { return; }
	const double Into = -FVector::DotProduct(CabUnits::ToUnreal(Velocity), Hit.Normal) / CabUnits::CmPerM;
	if (Into * 3.6 < Flight->Numbers().CrashFromKmh || FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Into / Velocity.Size(), 0.0, 1.0))) < GlideDeg) { return; }
	Danger = FCabWarning{ Pawn->GetActorQuat().UnrotateVector((Hit.ImpactPoint - From).GetSafeNormal()), Hit.Time * WarnAheadS };
}

void UCabNavigator::DrawRibbon()
{
	TArray<FTransform> Pieces;
	if (Way && Way->HasTarget())
	{
		auto Piece = [&](const FVector& Middle, const FVector& Along, const FVector& SizeM)
		{
			Pieces.Add(FTransform(FRotationMatrix::MakeFromX(FVector(Along.X, -Along.Y, Along.Z)).ToQuat(), CabUnits::ToUnreal(Middle), SizeM));
		};
		const FCabRoute& Route = Way->Route();
		if (Route.IsSet() && Way->State() == ECabGuideState::OnRoute)
		{
			const double Start = FMath::CeilToDouble((Way->AlongM() + RibbonFromM) / RibbonEveryM) * RibbonEveryM;
			for (double At = Start; At < FMath::Min(Way->AlongM() + RibbonToM, Route.Path.LengthM()); At += RibbonEveryM)
			{
				FVector Along;
				const FVector Middle = Route.Path.At(At, &Along);
				Piece(Middle + CabLane::Right(Along) * 3 - FVector(0, 0, 2.2), Along, FVector(RibbonEveryM * 0.55, 0.22, 0.06));
			}
		}
		// A thin beam marks the place itself from far away
		Piece(Way->TargetPlace(), FVector::UpVector, FVector(BeamM, 0.25, 0.25));
	}
	const int32 Have = Ribbon->GetInstanceCount();
	if (Have != Pieces.Num())
	{
		Ribbon->ClearInstances();
		Ribbon->AddInstances(Pieces, false, true);
	}
	else if (Have) { Ribbon->BatchUpdateInstancesTransforms(0, Pieces, true, true, true); }
}

void UCabNavigator::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self)
{
	Super::TickComponent(DeltaSeconds, Kind, Self);
	const ACabPawn* Pawn = Cab();
	const UCabCity* Here = City();
	if (!Pawn || !Pawn->Flight() || !Here || !Here->IsOpen() || !Way) { return; }
	ShowScreen();
	const FCabFlightState& State = Pawn->Flight()->State;
	TArray<FCabGuideLine> Lines;
	Way->Update(Here->Network(), State.Place, State.Travel, FMath::Abs(State.Speed), DeltaSeconds, Lines);
	WordsS -= DeltaSeconds;
	if (WordsS <= 0) { Words.Reset(); }
	for (const FCabGuideLine& One : Lines)
	{
		UE_LOG(LogCabHud, Log, TEXT("GPS: %s %d %d"), *One.Say.ToString(), One.Floor, One.Metres);
		Say(One);
	}
	LookAhead();
	DrawRibbon();
}

void UCabNavigator::ShowScreen()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	if (Shown || !Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	Shown = CabNavigatorScreen::Make(this);
	Local->ViewportClient->AddViewportWidgetForPlayer(Local, Shown.ToSharedRef(), 10);
	ShownFor = Local;
}

void UCabNavigator::HideScreen()
{
	ULocalPlayer* Local = ShownFor.Get();
	if (Shown && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Shown.ToSharedRef()); }
	Shown.Reset();
}
