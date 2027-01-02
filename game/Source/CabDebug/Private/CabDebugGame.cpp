#include "CabDebugGame.h"

#include "CabContent.h"
#include "ContentStreaming.h"
#include "CabLedges.h"
#include "CabTrafficModel.h"
#include "CabTrafficActors.h"
#include "CabCity.h"
#include "CabDebugSwitches.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabGreyDistrict.h"
#include "CabLaw.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabRemapScreen.h"
#include "CabUnits.h"
#include "CabWanted.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabDebug, Log, All);

namespace
{
	constexpr double ChaseHeat = 50; // Level 2, where a chase starts
	// Unreal hides its own warnings in a picture that it is asked for, and those are what the picture may be about
	void TakePicture(const FString& File)
	{
		FScreenshotRequest::RequestScreenshot(File, true, false);
		GAreScreenMessagesEnabled = true;
	}

	constexpr double SlowMs = 33.4;  // Two frames at 60 a second, which can be felt
}

// ---- Drawing. Plain: the list on the left, and the last answer on the right. It never takes the focus or a click

class SCabDebugScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabDebugScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, TSharedRef<FCabDebugRegistry> InRegistry, TSharedRef<FCabDebugMenu> InMenu)
	{
		Registry = InRegistry;
		Menu = InMenu;
		SetVisibility(EVisibility::HitTestInvisible);
		SetCanTick(true);
		auto Words = [this](FString (SCabDebugScreen::* What)() const)
		{
			return SNew(STextBlock).AutoWrapText(true).Font_Lambda([this] { return Font; }).Text_Lambda([this, What] { return FText::FromString((this->*What)()); });
		};
		ChildSlot
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.8f)).Padding(16.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.5f).Padding(0.f, 0.f, 16.f, 0.f)[Words(&SCabDebugScreen::List)]
				+ SHorizontalBox::Slot().FillWidth(0.5f)[Words(&SCabDebugScreen::Answer)]
			]
		];
	}

	virtual void Tick(const FGeometry& Geometry, const double Time, const float Seconds) override
	{
		SCompoundWidget::Tick(Geometry, Time, Seconds);
		const FVector2f Pixels(Geometry.GetAbsoluteSize());
		const float Text = FCabRemapSizes::For(FIntPoint(FMath::RoundToInt(Pixels.X), FMath::RoundToInt(Pixels.Y))).Text;
		Font = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(1, FMath::FloorToInt(Text / FMath::Max(0.01f, Geometry.Scale) * 72.f / 96.f)));
	}

private:
	TSharedPtr<FCabDebugRegistry> Registry;
	TSharedPtr<FCabDebugMenu> Menu;
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 14);

	FString List() const
	{
		FString Out = Registry->Word(TEXT("debug.title")) + TEXT("\n") + FString::Join(Registry->Run(TEXT("show_frame_time"), INDEX_NONE, {}).Lines, TEXT("\n")) + TEXT("\n");
		const TArray<FCabDebugRow> Rows = Menu->Rows();
		for (int32 i = 0; i < Rows.Num(); ++i) { Out += (i == Menu->Selected() ? TEXT("\n> ") : TEXT("\n    ")) + Rows[i].Text; }
		Out += TEXT("\n\n") + Registry->Word(TEXT("debug.help"));
		return Out;
	}
	FString Answer() const { return Menu->LastResult() ? FString::Join(Menu->LastResult()->Lines, TEXT("\n")) : FString(); }
};

// ---- What the menu gets from the rest of the game

FCabDebugSources UCabDebugHost::ContentSources()
{
	FCabDebugSources Out;
	Out.Word = [](const FString& Id) { return FCabContent::Current()->Text(Id).Get(FString()); };
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto Range = [&Content](const TCHAR* Path)
	{
		TArray<double> Ends;
		const TSharedPtr<FJsonValue> Found = Content->Value(TEXT("map/districts"), Path);
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Found && Found->TryGetArray(List)) { for (const TSharedPtr<FJsonValue>& One : *List) { Ends.Add(One->AsNumber()); } }
		return Ends;
	};
	const TArray<double> X = Range(TEXT("city.x")), Y = Range(TEXT("city.y")), Floors = Range(TEXT("city.floors"));
	if (X.Num() == 2 && Y.Num() == 2 && Floors.Num() == 2)
	{
		const FBox City(FVector(X[0], Y[0], Floors[0] * CabUnits::FloorM), FVector(X[1], Y[1], Floors[1] * CabUnits::FloorM));
		Out.City = [City] { return City; };
	}
	Out.TuningNames = [] { return FCabContent::Current()->TuningPaths(); };
	Out.Tuning = [](const FString& Name)
	{
		const TSharedRef<const FCabContent> Now = FCabContent::Current();
		TOptional<FCabDebugTuning> Found;
		if (const TOptional<FString> Value = Now->TuningText(Name))
		{
			Found.Emplace();
			Found->Value = *Value;
			Found->Pack = Now->TuningPack(Name);
			for (const FCabOverride& Change : Now->Overrides())
			{
				if (Change.Table == TEXT("tuning") && Change.Id.IsEmpty() && Change.Field.Equals(Name, ESearchCase::CaseSensitive)) { Found->Overridden.Add(Change.Loser); }
			}
		}
		return Found;
	};
	Out.Packs = []
	{
		const TSharedRef<const FCabContent> Now = FCabContent::Current();
		auto Known = [](const FString& Text, const TCHAR* Otherwise) { return Text.IsEmpty() ? FString(Otherwise) : Text; };
		TArray<FCabDebugPack> List;
		FCabDebugPack& Ours = List.AddDefaulted_GetRef();
		Ours.Id = TEXT("game");
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Ours.Version, GGameIni);
		Ours.Version = Known(Ours.Version, TEXT("?"));
		Ours.State = Now->IsReady() ? ECabDebugPackState::On : ECabDebugPackState::Broken;
		Ours.Messages = Now->Problems();
		for (const FCabPackReport& Pack : Now->Packs())
		{
			FCabDebugPack& One = List.AddDefaulted_GetRef();
			One.Id = Known(Pack.Id, *Pack.Folder);
			One.Version = Known(Pack.Version, TEXT("?"));
			One.State = Pack.bOn ? ECabDebugPackState::On : ECabDebugPackState::Broken;
			if (!Pack.bOn)
			{
				One.Messages.Add(Pack.Message);
				const FString Where = Pack.ProblemFile + (Pack.ProblemId.IsEmpty() ? TEXT("") : TEXT(": ")) + Pack.ProblemId;
				if (!Where.IsEmpty()) { One.Messages.Add(Where); }
			}
		}
		for (const FString& Folder : Now->SwitchedOff()) { List.Add({ Folder, TEXT("?"), ECabDebugPackState::Off, {} }); }
		return List;
	};
	Out.Reload = [](TArray<FString>& Messages)
	{
		const bool bDone = FCabContent::Reload(Messages);
		for (const FCabPackReport& Pack : FCabContent::Current()->Packs())
		{
			if (!Pack.bOn) { Messages.Add(Pack.Message); }
		}
		return bDone;
	};
	return Out;
}

void UCabDebugHost::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FCabDebugSources Sources = ContentSources();
	const TWeakObjectPtr<UCabDebugHost> Weak(this);
	Sources.Players = [Weak]
	{
		TArray<int32> Out;
		if (Weak.IsValid()) { for (const ULocalPlayer* Local : Weak->GetGameInstance()->GetLocalPlayers()) { Out.Add(Local->GetPlatformUserId().GetInternalId()); } }
		return Out;
	};
	Sources.MovePawn = [Weak](int32 Player, const FVector& Metres, FString& Why)
	{
		const ULocalPlayer* Local = Weak.IsValid() ? Weak->FindPlayer(Player) : nullptr;
		return CabDebug::TeleportPawn(Local && Local->PlayerController ? Local->PlayerController->GetPawn() : nullptr, Metres, Why);
	};
	Sources.Layout = [Weak](int32 Player)
	{
		TArray<FCabDebugBinding> Out;
		const ULocalPlayer* Local = Weak.IsValid() ? Weak->FindPlayer(Player) : nullptr;
		UCabInputHost* Shared = Weak.IsValid() ? Weak->GetGameInstance()->GetSubsystem<UCabInputHost>() : nullptr;
		if (!Local || !Shared || !Shared->IsReady()) { return Out; }
		const FCabControls& Controls = Shared->Controls();
		const FCabPlayerControls& Mine = Shared->Choices().Player(Shared->SeatOf(Local));
		for (const FCabAction& Action : Controls.Actions())
		{
			Out.Add({ Action.Name, CabPrompt::Action(Controls, Mine, ECabDevice::Gamepad, Action.Id), CabPrompt::Action(Controls, Mine, ECabDevice::Keyboard, Action.Id) });
		}
		return Out;
	};
	Sources.Frames = [Weak] { return Weak.IsValid() ? Weak->Times.Get() : FCabDebugFrames(); };
	Registry = MakeShared<FCabDebugRegistry>(Sources);
	// A new system's commands are added here, with Registry->Add. See game/README.md.
	AddFlightCommands();

	FString File;
	if (FParse::Value(FCommandLine::Get(), TEXT("-CabScript="), File))
	{
		if (!FFileHelper::LoadFileToStringArray(Lines, *File)) { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: there is no script %s"), *File); }
	}

	UGameInstance* Game = GetGameInstance();
	Game->OnLocalPlayerAddedEvent.AddUObject(this, &UCabDebugHost::Joined);
	Game->OnLocalPlayerRemovedEvent.AddUObject(this, &UCabDebugHost::Left);
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UCabDebugHost::EveryFrame));
	if (FSlateApplication::IsInitialized())
	{
		Activation = FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(this, [this](bool) { LetGo(); });
	}
}

void UCabDebugHost::Deinitialize()
{
	for (TPair<int32, FMine>& One : Menus)
	{
		Hide(FindPlayer(One.Key), One.Value);
		HideHint(FindPlayer(One.Key), One.Value);
	}
	Menus.Reset();
	UGameInstance* Game = GetGameInstance();
	Game->OnLocalPlayerAddedEvent.RemoveAll(this);
	Game->OnLocalPlayerRemovedEvent.RemoveAll(this);
	FTSTicker::RemoveTicker(Ticker);
	if (FSlateApplication::IsInitialized()) { FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(Activation); }
	if (UGameViewportClient* View = Game->GetGameViewportClient())
	{
		if (View->OnOverrideInputKey().IsBoundToObject(this)) { View->OnOverrideInputKey().Unbind(); }
		if (View->OnOverrideInputAxis().IsBoundToObject(this)) { View->OnOverrideInputAxis().Unbind(); }
	}
	Super::Deinitialize();
}

// Step 2.2: which cab flies, and how it is going. The flight tests count crashes and compare cabs.
void UCabDebugHost::AddFlightCommands()
{
	using EOut = ECabDebugOutcome;
	const TWeakObjectPtr<UCabDebugHost> Weak(this);
	auto CabOf = [Weak](int32 Player) -> ACabPawn*
	{
		const ULocalPlayer* Local = Weak.IsValid() ? Weak->FindPlayer(Player) : nullptr;
		return Local && Local->PlayerController ? Cast<ACabPawn>(Local->PlayerController->GetPawn()) : nullptr;
	};
	auto Word = [](const TCHAR* Id) { return FCabContent::Current()->Text(Id).Get(Id); };
	auto Add = [this](FName Id, TArray<FCabDebugValueSpec> Values, FCabDebugRun Run)
	{
		FCabDebugCommand Command;
		Command.Id = Id;
		Command.Word = TEXT("debug.") + Id.ToString();
		Command.Values = MoveTemp(Values);
		Command.Run = MoveTemp(Run);
		FString Why;
		if (!Registry->Add(Command, Why)) { UE_LOG(LogCabDebug, Error, TEXT("Debug menu: %s: %s"), *Id.ToString(), *Why); }
	};

	FCabDebugValueSpec Which;
	Which.Word = TEXT("debug.value.cab");
	Which.Type = ECabDebugType::Choice;
	Which.Choices = []
	{
		TArray<FString> Ids;
		for (const FCabCab& One : FCabContent::Current()->Cabs()) { Ids.Add(One.Id); }
		return Ids;
	};
	Add("set_cab", { Which }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		FString Why;
		if (!Pawn) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		if (!Pawn->UseCab(Values[0].Choice, Why)) { return { EOut::Refused, { CabDebug::OneLine(Why) } }; }
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	Add("show_flight", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		const ACabPawn* Pawn = CabOf(Player);
		const FCabFlightModel* Flight = Pawn ? Pawn->Flight() : nullptr;
		if (!Flight) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		const FCabCab* Cab = Content->Cab(Flight->Numbers().Cab);
		const FCabFlightState& S = Flight->State;
		return { EOut::Done, {
			Cab ? CabDebug::OneLine(Cab->Name) : Flight->Numbers().Cab,
			Content->Fill(Word(TEXT("flight.speed")), { { TEXT("speed"), FString::FromInt(FMath::RoundToInt(FMath::Abs(S.Kmh()))) } }),
			Content->Fill(Word(TEXT("flight.floor")), { { TEXT("floor"), FString::FromInt(FMath::FloorToInt(S.Place.Z / CabUnits::FloorM)) } }),
			FString::Printf(TEXT("%s %d"), *Word(TEXT("debug.crashes")), Pawn->Crashes()) } };
	});
	Add("go_to_start", {}, [Weak, CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		const FCabGreyDistrict* District = FCabGreyDistrict::Current();
		const ULocalPlayer* Local = Weak.IsValid() ? Weak->FindPlayer(Player) : nullptr;
		if (!Pawn || !District || !Local) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Pawn->PutAt(District->StartFor(UCabInputHost::Seat(Local)), District->StartHeading);
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	FCabDebugValueSpec Place;
	Place.Word = TEXT("debug.value.place");
	Place.Type = ECabDebugType::Choice;
	Place.Choices = []
	{
		TArray<FString> Ids;
		for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
		{
			const FString Kind = One->Text(TEXT("kind"));
			if (Kind == TEXT("stop") || Kind == TEXT("garage") || Kind == TEXT("passenger_stop")) { Ids.Add(One->Id); }
		}
		return Ids;
	};
	Add("gps_to", { Place }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		UCabNavigator* Navigator = UCabNavigator::Of(CabOf(Player));
		if (!Navigator || !Navigator->GoTo(Values[0].Choice)) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	FCabDebugValueSpec Level;
	Level.Word = TEXT("debug.value.tuning");
	Level.Type = ECabDebugType::Number;
	Level.Max = 100;
	Level.Start = 40;
	Level.Step = 10;
	Add("set_heat", { Level }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		UCabWanted* Wanted = UCabWanted::Of(CabOf(Player));
		if (!Wanted || !Wanted->Heat()) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Wanted->Heat()->SetHeat(Values[0].Number);
		Wanted->TipOff();
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	Add("start_chase", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		UCabWanted* Wanted = UCabWanted::Of(CabOf(Player));
		if (!Wanted || !Wanted->StartChase(ChaseHeat)) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	// For the log: does the GPS lead to every stop of the city, and what stands in its way near the stop
	Add("check_ways", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		const ACabPawn* Pawn = CabOf(Player);
		const UCabCity* City = Pawn ? UCabCity::Of(Pawn) : nullptr;
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		FCabRouteFinder Finder;
		FString Why;
		if (!City || !City->IsOpen() || !FCabRouteFinder::Read(*Content, Finder, Why)) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		const FCabAirTest Clear = UCabNavigator::ClearAir(Pawn, Content->Tuning(TEXT("gps.clear_m")).Get(0));
		FCollisionObjectQueryParams Kinds(ECC_WorldDynamic);
		Kinds.AddObjectTypesToQuery(ECC_WorldStatic);
		Kinds.AddObjectTypesToQuery(ECC_PhysicsBody);
		int32 Stops = 0, Short = 0, Meets = 0;
		double Slowest = 0;
		for (const FCabItem* One : Content->All(TEXT("map/places/places")))
		{
			const FString Kind = One->Text(TEXT("kind"));
			if (Kind != TEXT("stop") && Kind != TEXT("passenger_stop") && Kind != TEXT("garage")) { continue; }
			const FVector To(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
			++Stops;
			const double Began = FPlatformTime::Seconds();
			const FCabRoute Route = Finder.Find(City->Network(), Pawn->Flight()->State.Place, {}, To, Clear);
			const double Took = (FPlatformTime::Seconds() - Began) * 1000;
			Slowest = FMath::Max(Slowest, Took);
			const TArray<FVector>& Path = Route.Path.Places;
			if (Path.IsEmpty() || !Path.Last().Equals(To, 1))
			{
				++Short;
				UE_LOG(LogCabDebug, Display, TEXT("WAYS %s at %s is not reached: the way ends at %s, after %.0f ms"), *One->Id, *To.ToCompactString(), Path.Num() ? *Path.Last().ToCompactString() : TEXT("the start"), Took);
				continue;
			}
			// As wide as a cab, and not the last metres, where the ledge is
			TSet<FString> Seen;
			for (int32 i = 1; i < Path.Num(); ++i)
			{
				if (Route.Legs.Num() && Route.Path.Along[i] <= Route.Legs.Last().ToM + 1) { continue; }
				const FVector End = i == Path.Num() - 1 ? Path[i] - (Path[i] - Path[i - 1]).GetClampedToMaxSize(8) : Path[i];
				TArray<FHitResult> Hits;
				Pawn->GetWorld()->SweepMultiByObjectType(Hits, CabUnits::ToUnreal(Path[i - 1]), CabUnits::ToUnreal(End), FQuat::Identity, Kinds, FCollisionShape::MakeSphere(1.2f * CabUnits::CmPerM), FCollisionQueryParams(SCENE_QUERY_STAT(CabWays), false, Pawn));
				for (const FHitResult& Hit : Hits)
				{
					if (!Hit.GetComponent() || Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block || (Hit.GetActor() && Hit.GetActor()->IsA<ACabTraffic>())) { continue; }
					Seen.Add(FString::Printf(TEXT("%s/%s %.0f m before"), *GetNameSafe(Hit.GetActor() ? Hit.GetActor()->GetClass() : nullptr), *GetNameSafe(Hit.GetComponent()), FVector::Dist(CabUnits::FromUnreal(Hit.Location), To)));
				}
			}
			Meets += Seen.Num() > 0;
			if (Seen.Num()) { UE_LOG(LogCabDebug, Display, TEXT("WAYS %s meets %s"), *One->Id, *FString::Join(Seen, TEXT(", "))); }
		}
		UE_LOG(LogCabDebug, Display, TEXT("WAYS %d stops: %d not reached, %d with something in the way, slowest %.0f ms"), Stops, Short, Meets, Slowest);
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	FCabDebugValueSpec Template;
	Template.Word = TEXT("debug.value.job");
	Template.Type = ECabDebugType::Choice;
	Template.Choices = []
	{
		TArray<FString> Ids;
		for (const FCabItem* One : FCabContent::Current()->All(TEXT("jobs/templates"))) { Ids.Add(One->Id); }
		return Ids;
	};
	Add("start_job", { Template }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		UCabJobs* Jobs = UCabJobs::Of(CabOf(Player));
		if (!Jobs || !Jobs->Start(Values[0].Choice)) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	Add("wave", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		UCabJobs* Jobs = UCabJobs::Of(CabOf(Player));
		if (!Jobs || Jobs->Ride()) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Jobs->HailSoon();
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	// Straight to where the ride goes next, standing still, so that a whole job can be tried in a minute
	Add("go_to_goal", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		const UCabJobs* Jobs = UCabJobs::Of(Pawn);
		const FCabJobPlace* To = Jobs && Jobs->Ride() ? Jobs->Ride()->Target() : Jobs && Jobs->Waver() ? &Jobs->Waver()->From : nullptr;
		if (!To) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Pawn->PutAt(To->Place, Pawn->Flight()->State.Nose);
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	// Behind the nearest flying depot, to see its delivery drones
	Add("go_to_depot", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		const ACabGiants* Ships = nullptr;
		if (Pawn) { for (TActorIterator<ACabGiants> It(Pawn->GetWorld()); It; ++It) { Ships = *It; } }
		int32 Best = INDEX_NONE;
		for (int32 i = 0; Ships && i < Ships->Count(); ++i)
		{
			if (Ships->IdOf(i) == TEXT("apiary") && (Best == INDEX_NONE || FVector::DistSquared(Ships->PlaceOf(i), Pawn->Flight()->State.Place) < FVector::DistSquared(Ships->PlaceOf(Best), Pawn->Flight()->State.Place))) { Best = i; }
		}
		if (Best == INDEX_NONE) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		const FVector Way = Ships->WayOf(Best);
		Pawn->PutAt(Ships->PlaceOf(Best) - Way * 60 + FVector(0, 0, 3), FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	// For films: before the nearest billboard that works, or with 1 the nearest that is broken
	Add("go_to_board", { Level }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		const FCabCityLook* Looks = nullptr;
		if (Pawn) { for (TActorIterator<ACabGreyTowers> It(Pawn->GetWorld()); It; ++It) { if (It->Looks()) { Looks = It->Looks(); } } }
		const FCabBillboard* Best = nullptr;
		if (Looks) { for (const FCabBillboard& One : Looks->Billboards())
		{
			const FVector From = Pawn->Flight()->State.Place;
			if (One.State == FMath::RoundToInt32(Values[0].Number) && (!Best || FVector::DistSquared(One.Place, From) < FVector::DistSquared(Best->Place, From))) { Best = &One; }
		} }
		if (!Best) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		const double Turn = FMath::DegreesToRadians(Best->Yaw);
		Pawn->PutAt(Best->Place + FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0) * FMath::Max(Best->WideM, Best->HighM) * 1.3 - FVector(0, 0, Best->HighM * 0.3), Best->Yaw + 180);
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	Add("set_id", { Level }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		UCabWanted* Wanted = UCabWanted::Of(CabOf(Player));
		if (!Wanted || !Wanted->Heat()) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Wanted->Heat()->bTracksId = true; // As with a criminal in the back
		Wanted->Heat()->SetId(Values[0].Number);
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	Add("show_police_sight", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		UCabLaw* Law = UCabLaw::Of(CabOf(Player));
		if (!Law || !Law->Model()) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Law->bShowSight = !Law->bShowSight;
		static const TCHAR* const Kinds[] = { TEXT("wrench"), TEXT("snake"), TEXT("drip") };
		static const TCHAR* const Duties[] = { TEXT("patrol"), TEXT("follow"), TEXT("chase"), TEXT("search"), TEXT("leave"), TEXT("disabled") };
		TArray<FString> Lines = { Word(TEXT("debug.done")) };
		for (const FCabPoliceUnit& One : Law->Model()->Units())
		{
			Lines.Add(FString::Printf(TEXT("%s %d: %s, %.0f m, %.0f km/h%s"), Kinds[(int32)One.Kind], One.Id, Duties[(int32)One.Duty], FVector::Dist(One.Place, CabOf(Player)->Flight()->State.Place), One.SpeedMs * 3.6, One.bSees ? TEXT(" (*)") : TEXT("")));
		}
		return { EOut::Done, Lines };
	});
	FCabDebugValueSpec Where, HowMuch;
	Where.Word = TEXT("debug.value.area");
	Where.Type = ECabDebugType::Choice;
	Where.Choices = []
	{
		TArray<FString> Names;
		for (int32 i = 0; i < CabDamage::Areas; ++i) { Names.Add(CabDamage::Name((ECabArea)i)); }
		return Names;
	};
	HowMuch.Word = TEXT("debug.value.percent");
	HowMuch.Type = ECabDebugType::Number;
	HowMuch.Max = 100;
	HowMuch.Start = 10;
	HowMuch.Step = 5;
	Add("hurt_cab", { Where, HowMuch }, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		if (!Pawn || !Pawn->Damage()) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		for (int32 i = 0; i < CabDamage::Areas; ++i)
		{
			if (Values[0].Choice == CabDamage::Name((ECabArea)i)) { Pawn->Damage()->Take(Values[1].Number, (ECabArea)i); }
		}
		return { EOut::Done, { FString::Printf(TEXT("%s %.0f%%"), *Word(TEXT("debug.health")), Pawn->Damage()->Health()) } };
	});
	Add("repair_cab", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		if (!Pawn || !Pawn->Damage()) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Pawn->Damage()->RepairTo(100);
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
	Add("reset_crashes", {}, [CabOf, Word](int32 Player, const TArray<FCabDebugValue>&) -> FCabDebugResult
	{
		ACabPawn* Pawn = CabOf(Player);
		if (!Pawn) { return { EOut::Refused, { Word(TEXT("debug.no_pawn")) } }; }
		Pawn->ResetCrashes();
		return { EOut::Done, { Word(TEXT("debug.done")) } };
	});
}

ULocalPlayer* UCabDebugHost::FindPlayer(int32 Player) const
{
	for (ULocalPlayer* Local : GetGameInstance()->GetLocalPlayers())
	{
		if (Local && Local->GetPlatformUserId().GetInternalId() == Player) { return Local; }
	}
	return nullptr;
}

void UCabDebugHost::Joined(ULocalPlayer* Local)
{
	const int32 Player = Local->GetPlatformUserId().GetInternalId();
	Menus.Add(Player, { MakeShared<FCabDebugMenu>(Registry.ToSharedRef(), Player), nullptr });
	// The view does not exist yet when this starts, but it does by the time somebody plays
	if (UGameViewportClient* View = GetGameInstance()->GetGameViewportClient())
	{
		View->OnOverrideInputKey().BindUObject(this, &UCabDebugHost::OnKey);
		View->OnOverrideInputAxis().BindUObject(this, &UCabDebugHost::OnAxis);
	}
}

void UCabDebugHost::Left(ULocalPlayer* Local)
{
	const int32 Player = Local->GetPlatformUserId().GetInternalId();
	if (FMine* Mine = Menus.Find(Player)) { Hide(Local, *Mine); HideHint(Local, *Mine); }
	Menus.Remove(Player);
}

bool UCabDebugHost::OnKey(FInputKeyEventArgs& Args)
{
	ULocalPlayer* Local = GEngine->GetLocalPlayerFromInputDevice(GetGameInstance()->GetGameViewportClient(), Args.InputDevice);
	const int32 Player = Local ? Local->GetPlatformUserId().GetInternalId() : INDEX_NONE;
	if (!Menus.Contains(Player)) { return false; }
	const TSharedRef<FCabDebugMenu> Menu = Menus[Player].Menu.ToSharedRef();
	if (Args.Event == IE_Pressed && CabDebug::IsChaseKey(Args.Key) && !Menu->IsOpen())
	{
		const FCabDebugResult Said = Registry->Run(TEXT("start_chase"), Player, {});
		UE_LOG(LogCabDebug, Display, TEXT("Chase button, player %d: %s"), Player, *FString::Join(Said.Lines, TEXT(" ")));
	}
	if (Args.Event == IE_Pressed && Args.Key == CabDebug::PictureKey())
	{
		const FString File = FPaths::ProjectSavedDir() / TEXT("Seen") / FDateTime::Now().ToString() + TEXT(".png");
		TakePicture(File);
		UE_LOG(LogCabDebug, Display, TEXT("Picture for the developer: %s"), *FPaths::ConvertRelativePathToFull(File));
		return true;
	}
	const bool bTaken = Menu->HandleKey(Player, Args.Key, Args.Event);
	// A command may have made somebody leave
	FMine* Mine = Menus.Find(Player);
	if (Mine && Menu->IsOpen() && !Mine->Drawn) { Show(*Local, *Mine); }
	if (Mine && !Menu->IsOpen()) { Hide(Local, *Mine); }
	return bTaken;
}

bool UCabDebugHost::OnAxis(FInputKeyEventArgs& Args, float& Delta, float&, int32&)
{
	const ULocalPlayer* Local = GEngine->GetLocalPlayerFromInputDevice(GetGameInstance()->GetGameViewportClient(), Args.InputDevice);
	const int32 Player = Local ? Local->GetPlatformUserId().GetInternalId() : INDEX_NONE;
	if (const FMine* Mine = Menus.Find(Player))
	{
		// The game still hears of it, so that a stick at rest is at rest there too
		Delta = Mine->Menu->FilterAxis(Player, Delta);
		Args.AmountDepressed = Mine->Menu->FilterAxis(Player, Args.AmountDepressed);
	}
	return false;
}

// One line of the script after another, as soon as somebody has a cab. The words are in game/README.md.
void UCabDebugHost::RunScript(double Seconds)
{
	ULocalPlayer* Local = GetGameInstance()->GetFirstGamePlayer();
	ACabPawn* Pawn = Local && Local->PlayerController ? Cast<ACabPawn>(Local->PlayerController->GetPawn()) : nullptr;
	if (!Pawn || !Pawn->Flight() || Lines.IsEmpty()) { return; }
	WaitS -= Seconds;
	// The script goes on when the job is over
	if (bAuto)
	{
		bAuto = Auto.Step(Seconds);
		if (bAuto) { return; }
		WaitS = 0.5;
	}
	UGameViewportClient* View = GetGameInstance()->GetGameViewportClient();
	const FInputDeviceId Pad = IPlatformInputDeviceMapper::Get().GetPrimaryInputDeviceForUser(Local->GetPlatformUserId());
	if (View)
	{
		const ACabPlayerController* Theirs = Cast<ACabPlayerController>(Pawn->GetController());
		for (const TPair<FKey, float>& One : Held)
		{
			if (Theirs && Theirs->IsInScreen())
			{
				FSlateApplication::Get().ProcessAnalogInputEvent(FAnalogInputEvent(One.Key, FModifierKeysState(), 0, false, 0, 0, One.Value));
				continue;
			}
			View->InputAxis(FInputKeyEventArgs(View->Viewport, Pad, One.Key, One.Value, (float)Seconds, 1, 0));
		}
	}
	while (WaitS <= 0 && !Lines.IsEmpty())
	{
		const FString Line = Lines[0].TrimStartAndEnd();
		Lines.RemoveAt(0);
		TArray<FString> Words;
		Line.ParseIntoArrayWS(Words);
		if (Words.IsEmpty() || Line.StartsWith(TEXT("#"))) { continue; }
		UE_LOG(LogCabDebug, Display, TEXT("CabDebug: script: %s"), *Line);
		if (Words[0] == TEXT("wait") && Words.Num() == 2) { WaitS = FCString::Atod(*Words[1]); }
		else if (Words[0] == TEXT("auto") && Words.Num() == 2)
		{
			Auto.Begin(*Pawn, FCString::Atod(*Words[1]));
			bAuto = true;
			return;
		}
		else if (Words[0] == TEXT("quit")) { FPlatformMisc::RequestExit(false); }
		else if (Words[0] == TEXT("shot") && Words.Num() == 2)
		{
			TakePicture(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Shots") / Words[1] + TEXT(".png")));
			WaitS = 0.2; // It is taken at the end of a frame
		}
		else if (Words[0] == TEXT("goal") && Words.Num() == 3)
		{
			// Where the job goes next, so many metres before the stop, turned so far from looking at its pier
			const UCabJobs* Jobs = UCabJobs::Of(Pawn);
			const FCabJobPlace* To = Jobs && Jobs->Ride() ? Jobs->Ride()->Target() : Jobs && Jobs->Waver() ? &Jobs->Waver()->From : nullptr;
			const FCabLedge* Pier = To ? CabLedges::OfStop(To->Id) : nullptr;
			if (To && !Pier) { Pier = CabLedges::All().FindByPredicate([&](const FCabLedge& One) { return FVector::Dist(One.Place, To->Place) < 5; }); }
			if (To) { Pawn->PutAt(To->Place + (Pier ? Pier->Out : FVector::ZeroVector) * FCString::Atod(*Words[1]), (Pier ? Pier->Yaw + 180 : 0) + FCString::Atod(*Words[2])); }
		}
		else if (Words[0] == TEXT("place") && Words.Num() == 5) { Pawn->PutAt(FVector(FCString::Atod(*Words[1]), FCString::Atod(*Words[2]), FCString::Atod(*Words[3])), FCString::Atod(*Words[4])); }
		else if (Words[0] == TEXT("frames"))
		{
			// How long the frames took since the last time that this was asked
			double Sum = 0, Worst = 0;
			int32 Slow = 0;
			for (const double Ms : FilmMs) { Sum += Ms; Worst = FMath::Max(Worst, Ms); Slow += Ms > SlowMs; }
			UE_LOG(LogCabDebug, Display, TEXT("CabDebug: %d frames: average %.1f ms, worst %.1f ms, %d over %.0f ms"), FilmMs.Num(), Sum / FMath::Max(1, FilmMs.Num()), Worst, Slow, SlowMs);
			const double Per = FMath::Max(1, FilmMs.Num());
			UE_LOG(LogCabDebug, Display, TEXT("CabDebug: of that the game %.1f ms, drawing %.1f ms, the graphics card %.1f ms"), FilmParts.X / Per, FilmParts.Y / Per, FilmParts.Z / Per);
			FilmParts = FVector::ZeroVector;
			FilmMs.Reset();
		}
		else if (Words[0] == TEXT("fly"))
		{
			FCabFlightInput In;
			for (int32 i = 1; i < Words.Num(); ++i)
			{
				FString Name, Value;
				if (!Words[i].Split(TEXT("="), &Name, &Value)) { Name = Words[i]; Value = TEXT("1"); }
				const double Much = FCString::Atod(*Value);
				if (Name == TEXT("steer")) { In.Steer = Much; }
				else if (Name == TEXT("tilt")) { In.Tilt = Much; }
				else if (Name == TEXT("honk")) { In.bHonk = Much > 0; }
				else if (Name == TEXT("climb")) { In.Climb = Much; }
				else if (Name == TEXT("accelerate")) { In.Accelerate = Much; }
				else if (Name == TEXT("brake")) { In.Brake = Much; }
				else if (Name == TEXT("boost")) { In.bBoost = Much > 0; }
				else if (Name == TEXT("drop")) { In.bHardDrop = Much > 0; }
				else if (Name == TEXT("drift")) { In.bDrift = Much > 0; }
				else if (Name == TEXT("dark")) { In.bDark = Much > 0; }
				else { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: script: nothing is called %s"), *Name); }
			}
			Pawn->Script = In;
		}
		else if (Words[0] == TEXT("hold") && Words.Num() == 3)
		{
			// As if the player's own gamepad did it, so that the sticks can be tested too
			Pawn->Script.Reset();
			const FKey Key(*Words[1]);
			if (!Key.IsValid() || !Key.IsGamepadKey() || !Key.IsAnalog()) { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: script: a gamepad has no stick or trigger called %s"), *Words[1]); }
			else { Held.Add(Key, FCString::Atof(*Words[2])); }
		}
		else if ((Words[0] == TEXT("press") || Words[0] == TEXT("down") || Words[0] == TEXT("up")) && Words.Num() == 2)
		{
			// A button of the player's own gamepad, or a key: down and up again, or only one of them
			const FKey Key(*Words[1]);
			if (!View || !Key.IsValid()) { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: script: there is no button or key called %s"), *Words[1]); }
			else if (const ACabPlayerController* Theirs = Cast<ACabPlayerController>(Pawn->GetController()); Theirs && Theirs->IsInScreen())
			{
				// An open screen hears of keys in another way
				FSlateApplication& Slate = FSlateApplication::Get();
				const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
				if (Words[0] != TEXT("up")) { Slate.ProcessKeyDownEvent(Event); }
				if (Words[0] != TEXT("down")) { Slate.ProcessKeyUpEvent(Event); }
			}
			else { for (const EInputEvent Event : { IE_Pressed, IE_Released }) { if (Words[0] == (Event == IE_Pressed ? TEXT("up") : TEXT("down"))) { continue; } View->InputKey(FInputKeyEventArgs(View->Viewport, Pad, Key, Event, Event == IE_Pressed ? 1.f : 0.f, false, 0)); } }
		}
		else if (Words[0] == TEXT("police") && Words.Num() >= 4)
		{
			// To look at a unit: so far ahead and to the right of the cab, turned by so much, and perhaps after a hard hit
			UCabLaw* Law = UCabLaw::Of(Pawn);
			UCabWanted* Wanted = UCabWanted::Of(Pawn);
			const TArray<FString> Kinds = { TEXT("wrench"), TEXT("snake"), TEXT("drip") };
			const int32 Kind = Kinds.IndexOfByKey(Words[1]);
			if (!Law || !Law->Model() || !Wanted || Kind == INDEX_NONE) { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: script: there are no police called %s"), *Words[1]); continue; }
			const FCabFlightState& State = Pawn->Flight()->State;
			const double Turn = FMath::DegreesToRadians(State.Nose), Far = FCString::Atod(*Words[2]), Right = FCString::Atod(*Words[3]);
			const FVector Place = State.Place + FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0) * Far + FVector(FMath::Sin(Turn), -FMath::Cos(Turn), 0) * Right + FVector(0, 0, 1);
			const double Across = Words.Num() > 4 ? FCString::Atod(*Words[4]) : 0;
			const int32 Id = Law->Model()->Put((ECabUnit)Kind, Place, State.Nose + Across, ECabDuty::Chase, (int32)Wanted->GetUniqueID());
			if (Words.Num() > 5 && Words[5] == TEXT("hit")) { Law->Model()->Hit(Id, FVector(1000, 0, 0)); }
		}
		else if (Words[0] == TEXT("knock") && Words.Num() == 2)
		{
			// Throws all traffic within 80 m to the right of the cab, as if something of the same size had hit it this fast
			UCabCity* City = UCabCity::Of(Pawn);
			FCabTrafficModel* Cars = City && City->Traffic() ? City->Traffic()->Model() : nullptr;
			if (!Cars) { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: script: there is no traffic")); continue; }
			const double Turn = FMath::DegreesToRadians(Pawn->Flight()->State.Nose);
			TArray<int32> Near;
			for (const FCabTrafficVehicle& One : Cars->Vehicles()) { if (FVector::Dist(One.Place, Pawn->Flight()->State.Place) < 80) { Near.Add(One.Id); } }
			for (const int32 Id : Near) { Cars->Hit(Id, FVector(FMath::Sin(Turn), -FMath::Cos(Turn), 0) * FCString::Atod(*Words[1]) / 3.6); }
			UE_LOG(LogCabDebug, Display, TEXT("CabDebug: script: %d vehicles knocked"), Near.Num());
		}
		else if (Words[0] == TEXT("run") && Words.Num() >= 2)
		{
			const FCabDebugResult Said = Registry->Run(FName(*Words[1]), Local->GetPlatformUserId().GetInternalId(), TArray<FString>(Words.GetData() + 2, Words.Num() - 2));
			for (const FString& One : Said.Lines) { UE_LOG(LogCabDebug, Display, TEXT("CabDebug: %s"), *One); }
		}
		else if (Words[0] == TEXT("console") && Words.Num() >= 2)
		{
			// The engine's own commands, such as ProfileGPU
			Words.RemoveAt(0);
			GEngine->Exec(GetWorld(), *FString::Join(Words, TEXT(" ")));
		}
		else { UE_LOG(LogCabDebug, Error, TEXT("CabDebug: script: this can't be read")); }
	}
}

// Unreal writes warnings of its own on the screen, many of them nowhere else. The developer saw a red one on 31 December 2026
void UCabDebugHost::WatchScreen(double Now)
{
	if (Now - PoolLookedAt < 0.5) { return; }
	PoolLookedAt = Now;
	auto Say = [this](const FString& Text)
	{
		// Without its numbers, or one that counts would be written again and again
		FString Kind;
		for (const TCHAR One : Text) { if (!FChar::IsDigit(One)) { Kind.AppendChar(One); } }
		bool bKnown = false;
		ScreenSaid.Add(Kind, &bKnown);
		if (!bKnown) { UE_LOG(LogCabDebug, Warning, TEXT("On the screen: %s"), *Text); }
	};
	if (FCoreDelegates::OnGetOnScreenMessages.IsBound())
	{
		FCoreDelegates::FSeverityMessageMap Others;
		FCoreDelegates::OnGetOnScreenMessages.Broadcast(Others);
		for (const auto& One : Others) { Say(One.Value.ToString()); }
	}
	const IRenderAssetStreamingManager& Textures = IStreamingManager::Get().GetTextureStreamingManager();
	const int64 Mb = 1024 * 1024, Over = Textures.GetMemoryOverBudget() / Mb, Need = Textures.GetRequiredPoolSize() / Mb;
	if (const UWorld* World = GetGameInstance()->GetWorld(); World && World->NumLightingUnbuiltObjects > 0) { Say(FString::Printf(TEXT("%d objects without built light"), World->NumLightingUnbuiltObjects)); }
	if (Over > 0) { Say(FString::Printf(TEXT("the textures need %lld MB more than they may have"), Over)); }
	if (Need > MostPoolMb + 50) { MostPoolMb = Need; UE_LOG(LogCabDebug, Display, TEXT("The textures want %lld MB of %lld"), Need, Textures.GetPoolSize() / Mb); }
}

bool UCabDebugHost::EveryFrame(float)
{
	const double Now = FPlatformTime::Seconds();
	if (LastFrame > 0) { Times.Add(Now - LastFrame); }
	if (LastFrame > 0)
	{
		FilmMs.Add((Now - LastFrame) * 1000);
		FilmParts += FVector(FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		if (const double Ms = FilmMs.Last(); Ms > 60 && Now - SlowSaidAt > 0.2)
		{
			SlowSaidAt = Now;
			UE_LOG(LogCabDebug, Display, TEXT("Slow frame: %.0f ms. The game %.0f, drawing %.0f, the graphics card %.0f"), Ms, FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
		}
		RunScript(Now - LastFrame);
	}
	LastFrame = Now;
	WatchScreen(Now);
	for (TPair<int32, FMine>& One : Menus)
	{
		// A screen takes that player's keys before they get here, and their releases with them
		const ULocalPlayer* Local = FindPlayer(One.Key);
		const ACabPlayerController* Controller = Local ? Cast<ACabPlayerController>(Local->PlayerController) : nullptr;
		if (Controller && Controller->IsInScreen()) { One.Value.Menu->LetGo(); }
		if (Local && !One.Value.Hint) { ShowHint(*FindPlayer(One.Key), One.Value); }
	}
	return true;
}

void UCabDebugHost::LetGo()
{
	for (TPair<int32, FMine>& One : Menus) { One.Value.Menu->LetGo(); }
}

void UCabDebugHost::Show(ULocalPlayer& Local, FMine& Mine)
{
	// The cab lets go of everything held, but keeps its toggles, so that a hiding cab stays dark
	if (Local.PlayerController) { Local.PlayerController->FlushPressedKeys(); }
	if (!Local.ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	Mine.Drawn = SNew(SCabDebugScreen, Registry.ToSharedRef(), Mine.Menu.ToSharedRef());
	Local.ViewportClient->AddViewportWidgetForPlayer(&Local, Mine.Drawn.ToSharedRef(), 200);
}

void UCabDebugHost::ShowHint(ULocalPlayer& Local, FMine& Mine)
{
	if (!Local.ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	const TWeakObjectPtr<ULocalPlayer> Who(&Local);
	Mine.Hint = SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(24.f)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ShadowOffset(FVector2D(1, 1)).ColorAndOpacity(FLinearColor::White)
			.Text_Lambda([Who]
			{
				const APlayerController* Player = Who.IsValid() ? Who->PlayerController : nullptr;
				const UCabWanted* Wanted = Player ? UCabWanted::Of(Player->GetPawn()) : nullptr;
				if (!Wanted || !Wanted->Heat()) { return FText::GetEmpty(); }
				if (Wanted->Heat()->IsHunted()) { return FText::GetEmpty(); }
				return FText::FromString(FCabContent::Current()->Text(TEXT("debug.chase_hint")).Get(FString()));
			})
		];
	Local.ViewportClient->AddViewportWidgetForPlayer(&Local, Mine.Hint.ToSharedRef(), 12);
}

void UCabDebugHost::Hide(ULocalPlayer* Local, FMine& Mine)
{
	if (Mine.Drawn && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Mine.Drawn.ToSharedRef()); }
	Mine.Drawn.Reset();
}

void UCabDebugHost::HideHint(ULocalPlayer* Local, FMine& Mine)
{
	if (Mine.Hint && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Mine.Hint.ToSharedRef()); }
	Mine.Hint.Reset();
}

// ---- The switches for scripts

class FCabDebugModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		if (GIsEditor || IsRunningCommandlet() || !CabDebug::ReadSwitches(FCommandLine::Get()).ShouldQuit()) { return; }
		FCoreDelegates::OnFEngineLoopInitComplete.AddStatic([]
		{
			// Without our own content, nothing can be answered
			const FCabDebugSources Sources = FCabContent::Current()->IsReady() ? UCabDebugHost::ContentSources() : FCabDebugSources();
			const FCabDebugAnswer Said = CabDebug::Answer(CabDebug::ReadSwitches(FCommandLine::Get()), Sources);
			for (const FString& Line : Said.Lines) { UE_LOG(LogCabDebug, Display, TEXT("%s"), *Line); }
			FPlatformMisc::RequestExitWithStatus(false, (uint8)Said.ExitCode);
		});
	}
};

IMPLEMENT_MODULE(FCabDebugModule, CabDebug)
