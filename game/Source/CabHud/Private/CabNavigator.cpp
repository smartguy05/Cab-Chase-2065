#include "CabNavigator.h"

#include "CabCity.h"
#include "CabChimes.h"
#include "CabContent.h"
#include "CabInputGame.h"
#include "CabNavigatorScreen.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabUnits.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CabMoving.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabHud, Log, All);

namespace
{
	// It begins at the cab and not on a lane, so the cab would hide it if it were lower
	constexpr double ShortAboveM = 3.5;
	const FLinearColor RibbonGlow(0.95f, 0.15f, 1.f), VikGlow(1.f, 0.16f, 0.f);
	constexpr double SubtitleS = 4;
	constexpr double MarkEveryM = 6, MarkToM = 110, MarkAsideM = 1.6; // The way of lane assist. First draft
	constexpr double RibbonEveryM = 10;
	constexpr double RibbonFromM = 14;
	constexpr double RibbonToM = 260;
	constexpr double BeamM = 60;
	constexpr double BeamAboveM = 4; // A cab fits under it
	constexpr double TourM = 700;      // About how far the next stop is
	constexpr double TourLeastM = 450;
	constexpr double TourRestS = 5;
	constexpr int32 TourRemembers = 6;
	constexpr double BehindCostsM = 800; // A stop straight behind counts as this much too far
	constexpr double BeamPerM = 1 / 150.0; // Thicker from far away, so that it can still be seen
}

UCabNavigator::UCabNavigator()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

UCabNavigator* UCabNavigator::Of(const APawn* Pawn) { return Pawn ? Pawn->FindComponentByClass<UCabNavigator>() : nullptr; }
const UCabCity* UCabNavigator::City() const { return UCabCity::Of(this); }
const ACabPawn* UCabNavigator::Cab() const { return Cast<ACabPawn>(GetOwner()); }

FCabAirTest UCabNavigator::ClearAir(const AActor* Who, double ClearM)
{
	return [Weak = TWeakObjectPtr<const AActor>(Who), ClearM](const FVector& From, const FVector& To)
	{
		const UWorld* World = Weak.IsValid() ? Weak->GetWorld() : nullptr;
		if (!World) { return true; }
		// Buildings and what stands for good in the alleys. Whatever moves will be somewhere else by then
		FCollisionObjectQueryParams Fixed(ECC_WorldStatic);
		Fixed.AddObjectTypesToQuery(ECC_PhysicsBody);
		const FCollisionShape Ball = FCollisionShape::MakeSphere(ClearM * CabUnits::CmPerM);
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(CabAirWay), false, Weak.Get());
		return From.Equals(To) ? !World->OverlapAnyTestByObjectType(CabUnits::ToUnreal(From), FQuat::Identity, Fixed, Ball, Params)
			: !World->SweepTestByObjectType(CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FQuat::Identity, Fixed, Ball, Params);
	};
}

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
	const double ClearM = Content->Tuning(TEXT("gps.clear_m")).Get(0);
	Way->Clear = ClearAir(GetOwner(), ClearM);
	Lane = MakeUnique<FCabLaneAssist>(Assist);
	Lane->MostBehind = [Me = TWeakObjectPtr<UCabNavigator>(this)](const FVector& Place, const FVector& Way, double UntilM, double Ms)
	{
		double Most = UE_DOUBLE_BIG_NUMBER;
		const UCabCity* Here = Me.IsValid() ? Me->City() : nullptr;
		auto Behind = [&](const FVector& Its, const FVector& Velocity)
		{
			Most = FMath::Min(Most, FCabLaneAssist::Behind(Its - Place, Velocity, Way, UntilM, Ms));
		};
		if (Here && Here->Traffic() && Here->Traffic()->Model()) { for (const FCabTrafficVehicle& One : Here->Traffic()->Model()->Vehicles()) { Behind(One.Place, One.Velocity()); } }
		if (Me.IsValid() && Me->Others) { Me->Others(Behind); }
		return Most;
	};
	NoticeX = Content->Tuning(TEXT("heat.noticed.speeding_from_x")).Get(1.25);
	DangerAgainS = Content->Tuning(TEXT("sounds.danger_again_s")).Get(3);
	PulseEvery = Content->Tuning(TEXT("rumble_danger_every")).Get(0.3);
	WarnAheadS = Content->Tuning(TEXT("flight.assists.collision_warning_s")).Get(0);
	GlideDeg = Content->Tuning(TEXT("flight.assists.wall_glide_deg")).Get(0);

	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner()))
	{
		const TWeakObjectPtr<UCabNavigator> Weak(this);
		Pawn->Assist = [Weak](const FCabFlightState& State, const FCabFlightNumbers& Flight, FCabFlightInput& Input, FCabPointer* Pointer, bool bMouseStill)
		{
			UCabNavigator* Me = Weak.Get();
			const UCabCity* Here = Me ? Me->City() : nullptr;
			if (!Here || !Here->IsOpen() || !Me->Lane) { return false; }
			// The lanes that go by outside of a pipe are none of its business
			if (CastChecked<ACabPawn>(Me->GetOwner())->IsInTube()) { Me->Lane->LetGo(); return false; }
			const FCabRoute* Route = Me->Way->Route().IsSet() ? &Me->Way->Route() : nullptr;
			if (Pointer) { return Me->Lane->StepPointed(Here->Network(), State, Flight, Route, *Pointer, bMouseStill, Input); }
			Me->Lane->Step(Here->Network(), State, Flight, Route, Input);
			return Me->Lane->IsHolding();
		};
	}

	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner()))
	{
		Pawn->Tube = [Weak = TWeakObjectPtr<UCabNavigator>(this)](const FVector& Place, double Ms, bool bOnNose, FCabTube& Out)
		{
			const UCabCity* Here = Weak.IsValid() ? Weak->City() : nullptr;
			return Here && Here->IsOpen() && Here->TubeAt(Place, Ms, bOnNose, Out);
		};
	}

	Ribbon = MakeStrip(TEXT("Ribbon"), RibbonGlow, 4);
	LaneMark = MakeStrip(TEXT("LaneMark"), FLinearColor(0.1f, 0.9f, 1.f), 2.5);
}

UInstancedStaticMeshComponent* UCabNavigator::MakeStrip(const TCHAR* Called, const FLinearColor& Glow, float Power)
{
	UInstancedStaticMeshComponent* Strip = NewObject<UInstancedStaticMeshComponent>(GetOwner(), Called);
	CabMoves(*Strip);
	Strip->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Strip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Strip->SetCastShadow(false);
	Strip->SetOnlyOwnerSee(true); // Each player has their own
	Strip->SetUsingAbsoluteLocation(true);
	Strip->SetUsingAbsoluteRotation(true);
	Strip->SetUsingAbsoluteScale(true);
	if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
	{
		UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Paint, this);
		Lamp->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
		Lamp->SetVectorParameterValue(TEXT("Glow"), Glow);
		Lamp->SetScalarParameterValue(TEXT("GlowPower"), Power);
		Strip->SetMaterial(0, Lamp);
	}
	Strip->SetupAttachment(GetOwner()->GetRootComponent());
	Strip->RegisterComponent();
	return Strip;
}

void UCabNavigator::EndPlay(const EEndPlayReason::Type Reason)
{
	HideScreen();
	if (ACabPawn* Pawn = Cast<ACabPawn>(GetOwner())) 
	{
		Pawn->Assist = nullptr;
		Pawn->Tube = nullptr;
		Pawn->SpeedSign.Reset();
	}
	Super::EndPlay(Reason);
}

bool UCabNavigator::GoTo(const FString& PlaceId)
{
	const FCabItem* Place = FCabContent::Current()->Find(TEXT("map/places/places"), PlaceId);
	if (!Place) { return false; }
	const TOptional<double> X = Place->Number(TEXT("x")), Y = Place->Number(TEXT("y")), Floor = Place->Number(TEXT("floor"));
	if (!X || !Y || !Floor) { return false; }
	return GoTo(PlaceId, FVector(*X, *Y, *Floor * CabUnits::FloorM), Place->Text(TEXT("name")));
}

bool UCabNavigator::GoTo(const FString& Id, const FVector& Place, const FString& Name)
{
	if (!Way) { return false; }
	if (Goal != Id) { CabChimes::Play(this, "route"); }
	Way->GoTo(Place, Name);
	Goal = Id;
	GoalPlace = Place;
	GoalName = Name;
	bThere = false;
	bOff = false;
	NextStopS = 0;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Words = Content->Fill(Content->Text(TEXT("flight.gps_to")).Get(FString()), { { TEXT("place"), Way->TargetName() } });
	WordsS = SubtitleS;
	UE_LOG(LogCabHud, Log, TEXT("GPS: to %s"), *Id);
	return true;
}

void UCabNavigator::GoNowhere()
{
	Goal.Reset();
	Words.Reset();
	if (Way) { Way->Stop(); }
}

void UCabNavigator::SwitchOff(bool bNow)
{
	if (!Way || bNow == bOff) { return; }
	UE_LOG(LogCabHud, Log, TEXT("GPS: %s"), bNow ? TEXT("off") : TEXT("on"));
	if (!bNow && !Goal.IsEmpty()) { GoTo(FString(Goal), FVector(GoalPlace), FString(GoalName)); }
	bOff = bNow;
	if (bOff) { Way->Stop(); }
	Words.Reset();
}

bool UCabNavigator::HasVik() const { return Cab() && Cab()->Built().Changed(TEXT("shortcuts"), 0) > 0; }

void UCabNavigator::KeepToRoads(bool bNow)
{
	if (bNow == bRoads) { return; }
	bRoads = bNow;
	if (bNow)
	{
		bVikBefore = bVik;
		bVik = false; // The button still brings him back, for whoever wants him
	}
	else { bVik = bVikBefore; }
}

void UCabNavigator::AskVik()
{
	const bool bNow = HasVik() && bVik;
	if (bNow == Way->IsShortcut()) { return; }
	Way->Shortcut(bNow);
	// His line has another colour, so that nobody takes it for a road
	if (UMaterialInstanceDynamic* Lamp = Cast<UMaterialInstanceDynamic>(Ribbon->GetMaterial(0))) { Lamp->SetVectorParameterValue(TEXT("Glow"), bNow ? VikGlow : RibbonGlow); }
	UE_LOG(LogCabHud, Log, TEXT("GPS: %s"), bNow ? TEXT("shortcuts") : TEXT("roads"));
	Words = FCabContent::Current()->Text(bNow ? TEXT("vik.on") : bRoads ? TEXT("vik.waits") : TEXT("vik.off")).Get(FString());
	WordsS = SubtitleS;
}

void UCabNavigator::NextStop()
{
	const FCabFlightState& State = Cab()->Flight()->State;
	const FString Here = City()->Network().LayerAt(State.Place.Z);
	FString Best;
	double BestOff = 1e9;
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
	{
		const FString Kind = One->Text(TEXT("kind"));
		if ((Kind != TEXT("stop") && Kind != TEXT("passenger_stop")) || Toured.Contains(One->Id)) { continue; }
		const TOptional<double> X = One->Number(TEXT("x")), Y = One->Number(TEXT("y")), Floor = One->Number(TEXT("floor"));
		if (!X || !Y || !Floor) { continue; }
		const FVector Place(*X, *Y, *Floor * CabUnits::FloorM);
		const double Away = FVector::Dist(Place, State.Place), Turn = FMath::DegreesToRadians(State.Nose);
		const double Behind = (1 - FVector2D::DotProduct(FVector2D(Place - State.Place).GetSafeNormal(), FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)))) / 2;
		const double Off = FMath::Abs(Away - TourM) + Behind * BehindCostsM;
		if (Away < TourLeastM || Off >= BestOff || City()->Network().LayerAt(Place.Z) != Here) { continue; }
		Best = One->Id;
		BestOff = Off;
	}
	NextStopS = TourRestS; // Nothing near? Then look again later
	if (Best.IsEmpty() || !GoTo(Best)) { return; }
	Toured.Add(Best);
	if (Toured.Num() > TourRemembers) { Toured.RemoveAt(0); }
}

void UCabNavigator::Say(const FCabGuideLine& Line)
{
	// The standard voice's own words, until the voices are recorded and the settings have a choice
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	if (Way->IsShortcut())
	{
		if (const TOptional<FString> His = Content->Text(TEXT("vik.") + Line.Say.ToString())) { Words = *His; WordsS = SubtitleS; }
		return;
	}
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

FString UCabNavigator::SignWords() const
{
	const FCabTurnSign* Sign = TurnSign();
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	// Whatever comes after it, turning round is first
	if (Sign && Sign->Say == "u_turn") { return Content->Text(TEXT("flight.turn_round")).Get(FString()); }
	if (!Words.IsEmpty() || !Sign) { return Words; }
	const FString Far = FString::FromInt(FMath::RoundToInt32(Sign->AheadM / 10) * 10);
	return Content->Fill(Content->Text(TEXT("flight.gps_far")).Get(FString()), { { TEXT("metres"), Far } });
}

// docs/gameplay/flight-feel.md, Collision warning: something solid on the present course, met hard enough to hurt.
void UCabNavigator::LookAhead()
{
	Danger.Reset();
	const ACabPawn* Pawn = Cab();
	const FCabFlightModel* Flight = Pawn->Flight();
	if (Pawn->IsDark() || !Flight || !bWarns) { return; }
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
		if (Route.IsSet() && Way->State() == ECabGuideState::OnRoute && LineAs > 0)
		{
			// It goes along the lane that the cab holds, if that is on the route
			const FCabRouteNetwork& Network = City()->Network();
			auto LegAt = [&](double At) { return Route.Legs.FindByPredicate([At](const FCabRouteLeg& One) { return At >= One.FromM && At <= One.ToM; }); };
			const FCabRouteLeg* Here = LegAt(Way->AlongM());
			const bool bHeld = Lane && Lane->IsHolding() && Here && Here->Line == Lane->HeldLine();
			auto AsideAt = [&](double At)
			{
				double Sum = 0;
				for (const double Near : { -10.0, 0.0, 10.0 }) { if (const FCabRouteLeg* Leg = bHeld ? LegAt(At + Near) : nullptr) { Sum += Network.Lines()[Leg->Line].RowAside(Lane->HeldRow()) / 3; } }
				return Sum;
			};
			const double Start = FMath::CeilToDouble((Way->AlongM() + RibbonFromM) / RibbonEveryM) * RibbonEveryM;
			for (double At = Start; At < FMath::Min(Way->AlongM() + RibbonToM, Route.Path.LengthM()); At += RibbonEveryM)
			{
				FVector Along;
				const FVector Middle = Route.Path.At(At, &Along);
				Piece(Way->IsShortcut() ? Middle + FVector(0, 0, ShortAboveM) : Middle + CabLane::Right(Along) * (3 + AsideAt(At)) - FVector(0, 0, 2.2), Along, FVector(RibbonEveryM * (LineAs > 1 ? 0.6 : 0.15), LineAs > 1 ? 0.8 : 0.4, 0.08));
			}
		}
		// A beam marks the place itself from far away
		const double Thick = FMath::Max(0.8, FVector::Dist(Way->TargetPlace(), Cab()->Flight()->State.Place) * BeamPerM);
		Piece(Way->TargetPlace() + FVector(0, 0, BeamM / 2 + BeamAboveM), FVector::UpVector, FVector(BeamM, Thick, Thick));
	}
	Show(*Ribbon, Pieces);

	// Two thin lines along the way that lane assist follows, so that nobody has to guess which lane it took
	Pieces.Reset();
	if (Lane && Lane->IsHolding())
	{
		const FCabRouteNetwork& Network = City()->Network();
		const FCabLaneTrip Trip = Lane->Trip();
		const double Now = Trip.AlongOf(Network, Cab()->Flight()->State.Place);
		for (double At = FMath::CeilToDouble((Now + RibbonFromM) / MarkEveryM) * MarkEveryM; At < Now + MarkToM; At += MarkEveryM)
		{
			FVector Along;
			const FVector Middle = Trip.At(Network, At, Along);
			const double Aside = Lane->HeldAside(Network, At);
			for (const double Side : { -MarkAsideM, MarkAsideM })
			{
				Pieces.Add(FTransform(FRotationMatrix::MakeFromX(FVector(Along.X, -Along.Y, Along.Z)).ToQuat(), CabUnits::ToUnreal(Middle + CabLane::Right(Along) * (Aside + Side) - FVector(0, 0, 1.6)), FVector(MarkEveryM * 0.7, 0.12, 0.06)));
			}
		}
	}
	Show(*LaneMark, Pieces);
}

void UCabNavigator::Show(UInstancedStaticMeshComponent& Strip, const TArray<FTransform>& Pieces)
{
	const int32 Have = Strip.GetInstanceCount();
	if (Have != Pieces.Num())
	{
		Strip.ClearInstances();
		Strip.AddInstances(Pieces, false, true);
	}
	else if (Have) { Strip.BatchUpdateInstancesTransforms(0, Pieces, true, true, true); }
}

void UCabNavigator::TickComponent(float DeltaSeconds, ELevelTick Kind, FActorComponentTickFunction* Self)
{
	Super::TickComponent(DeltaSeconds, Kind, Self);
	const ACabPawn* Pawn = Cab();
	const UCabCity* Here = City();
	if (!Pawn || !Pawn->Flight() || !Here || !Here->IsOpen() || !Way) { return; }
	ShowScreen();
	const FCabFlightState& State = Pawn->Flight()->State;
	if (const int32 Now = ACabPlayerController::OptionsVersion(Pawn); Now != SetAs)
	{
		SetAs = Now;
		if (Lane) { Lane->Setting = (ECabAssist)FMath::RoundToInt(ACabPlayerController::OptionOf(Pawn, "lane_assist")); }
		bWarns = ACabPlayerController::OptionOf(Pawn, "collision") > 0;
		LineAs = FMath::RoundToInt(ACabPlayerController::OptionOf(Pawn, "gps_line"));
	}
	if (const ACabPlayerController* Player = Cast<ACabPlayerController>(Pawn->GetController()))
	{
		for (const FCabInputEvent& Event : Player->CabEvents()) 
		{
			if (!Event.bStarted || Event.Action != "gps") { continue; }
			// With Cousin Vik aboard: his way, the ordinary one, none
			if (HasVik() && !bOff && bVik) { bVik = false; }
			else
			{
				SwitchOff(!bOff);
				bVik |= !bOff;
			}
		}
	}
	if (bTours && !bOff)
	{
		NextStopS -= DeltaSeconds;
		if (NextStopS <= 0 && (!Way->HasTarget() || bThere)) { NextStop(); }
	}
	AskVik();
	TArray<FCabGuideLine> Lines;
	Way->Update(Here->Network(), State.Place, State.Travel, FMath::Abs(State.Speed), DeltaSeconds, Lines);
	Way->Point(State.Place, State.Nose, FMath::Abs(State.Speed), DeltaSeconds);
	WordsS -= DeltaSeconds;
	if (WordsS <= 0) { Words.Reset(); }
	for (const FCabGuideLine& One : Lines)
	{
		UE_LOG(LogCabHud, Log, TEXT("GPS: %s %d %d"), *One.Say.ToString(), One.Floor, One.Metres);
		Say(One);
		if (One.Say == "arrived")
		{
			bThere = true;
			CabChimes::Play(this, "arrived");
			NextStopS = TourRestS;
		}
	}
	LookAhead();
	PulseS -= DeltaSeconds;
	// Once when it begins. In dense traffic it would never end
	if (Danger && DangerS <= 0) { CabChimes::Play(this, "danger", Danger->Towards.Y); }
	DangerS = Danger ? DangerAgainS : DangerS - DeltaSeconds;
	if (Danger && PulseS <= 0)
	{
		// Quicker as it comes closer, on the side where it is
		PulseS = FMath::Max(0.12, Danger->InS * PulseEvery);
		CastChecked<ACabPawn>(GetOwner())->Rumble().Tap("danger", 1, Danger->Towards.Y);
	}
	SignS -= DeltaSeconds;
	if (SignS <= 0 && Lane)
	{
		SignS = SignEveryS;
		FCabSpeedSign Sign;
		Sign.NoticeX = NoticeX;
		const FCabRoute* Route = Way->Route().IsSet() ? &Way->Route() : nullptr;
		ACabPawn* Mine = CastChecked<ACabPawn>(GetOwner());
		// Cousin Vik has never heard of a limit
		if (!(Way->IsShortcut() && Way->HasTarget()) && !Pawn->IsDark() && !Pawn->IsInTube() && Lane->SafeSpeed(Here->Network(), State, Pawn->Flight()->Numbers(), Route, Sign.NowMs, Sign.SignMs, Sign.bCurve)) { Mine->SpeedSign = Sign; }
		else { Mine->SpeedSign.Reset(); }
	}
	DrawRibbon();
}

void UCabNavigator::ShowScreen()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Player = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	if (Shown || !Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	Shown = CabNavigatorScreen::Make(this);
	Shown->SetVisibility(ACabPlayerController::HudSeen(Local));
	Local->ViewportClient->AddViewportWidgetForPlayer(Local, Shown.ToSharedRef(), 10);
	ShownFor = Local;
}

void UCabNavigator::HideScreen()
{
	ULocalPlayer* Local = ShownFor.Get();
	if (Shown && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Shown.ToSharedRef()); }
	Shown.Reset();
}
