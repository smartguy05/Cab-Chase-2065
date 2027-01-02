#include "CabInputGame.h"

#include "CabChimes.h"
#include "CabContent.h"
#include "CabSignals.h"
#include "CabSofter.h"
#include "CabInputMapping.h"
#include "CabMenuKeys.h"
#include "CabPauseScreen.h"
#include "CabRemapScreen.h"
#include "AudioDevice.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/UserInterfaceSettings.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Scalability.h"
#include "UnrealClient.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "InputAction.h"
#include "Kismet/KismetSystemLibrary.h"
#include "InputMappingContext.h"
#include "Misc/App.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabInput, Log, All);

namespace
{
	// Every screen sounds the same, whoever draws it, so this listens in front of all of them. It takes nothing away from them.
	class FCabMenuEars : public IInputProcessor
	{
	public:
		explicit FCabMenuEars(const UGameInstance* InGame) : Game(InGame) {}
		virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
		{
			static const TSet<FKey> Turns = { EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Tab };
			const ECabMenuKey Does = CabMenuKey(Event.GetKey());
			const bool bEnds = Does == ECabMenuKey::Accept || Does == ECabMenuKey::Back;
			if ((Does == ECabMenuKey::None && !Turns.Contains(Event.GetKey())) || (bEnds && Event.IsRepeat())) { return false; }
			Sound(Does == ECabMenuKey::Accept ? "accept" : Does == ECabMenuKey::Back ? "back" : "move");
			return false;
		}
		virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& Event) override
		{
			if (Event.GetEffectingButton() == EKeys::LeftMouseButton) { Sound("move"); }
			return false;
		}
		virtual const TCHAR* GetDebugName() const override { return TEXT("CabMenuEars"); }

	private:
		void Sound(FName Kind) const
		{
			if (!Game.IsValid()) { return; }
			for (const ULocalPlayer* One : Game->GetLocalPlayers())
			{
				const ACabPlayerController* Theirs = One ? Cast<ACabPlayerController>(One->PlayerController) : nullptr;
				if (Theirs && Theirs->IsInScreen()) { CabChimes::Play(Theirs, Kind); return; }
			}
		}
		TWeakObjectPtr<const UGameInstance> Game;
	};
}

bool UCabInputHost::ReadControls(const FCabContent& Content, FCabControls& Out, FString& OutProblem)
{
	const TSharedRef<FJsonObject> Numbers = MakeShared<FJsonObject>();
	for (const TCHAR* Group : { TEXT("flight"), TEXT("controls") })
	{
		if (const TSharedPtr<FJsonValue> Value = Content.Value(TEXT("tuning"), Group)) { Numbers->SetField(Group, Value); }
	}
	FString Json;
	FJsonSerializer::Serialize(Numbers, TJsonWriterFactory<>::Create(&Json));
	FCabInputTuning Tuning;
	if (!FCabInputTuning::Read(Json, Tuning, OutProblem)) { return false; }

	TMap<FString, FString> Words;
	for (const FCabItem* Item : Content.All(TEXT("text"))) { Words.Add(Item->Id, Item->Text(TEXT("text"))); }

	FString Csv = TEXT("id,name,gamepad_how,gamepad,keyboard_how,keyboard\n");
	for (const FCabControl& Row : Content.Controls())
	{
		TArray<FString> Cells = { Row.Id, Row.Name, Row.GamepadHow, Row.Gamepad, Row.KeyboardHow, Row.Keyboard };
		for (FString& Cell : Cells) { Cell = TEXT("\"") + Cell.Replace(TEXT("\""), TEXT("\"\"")) + TEXT("\""); }
		Csv += FString::Join(Cells, TEXT(",")) + TEXT("\n");
	}
	return FCabControls::Read(Csv, Words, Tuning, Out, OutProblem);
}

void UCabInputHost::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FString Problem;
	bool bRead = ReadControls(*FCabContent::Current(), Actions, Problem);
	if (!bRead)
	{
		// A pack can pass every check of the content and still leave numbers or names that cannot work together.
		// The player must be able to press something, so go on with ours.
		UE_LOG(LogCabInput, Warning, TEXT("The controls cannot be used with these packs, so ours are used instead. %s"), *Problem);
		FCabContentOptions Ours;
		Ours.GameFolder = FCabContent::GameFolder();
		bRead = ReadControls(*FCabContent::Load(Ours), Actions, Problem);
	}
	if (!bRead)
	{
		UE_LOG(LogCabInput, Error, TEXT("Our own controls cannot be used: %s"), *Problem);
		return;
	}
	if (!FCabOptionList::Read(*FCabContent::Current(), Options, Problem)) { UE_LOG(LogCabInput, Error, TEXT("Nothing can be set: %s"), *Problem); }
	Settings = MakeUnique<FCabControlSettings>(Actions);
	Resized = FViewport::ViewportResizedEvent.AddWeakLambda(this, [this](FViewport*, uint32) { UseResolution(); });
	Loaded = FCoreUObjectDelegates::PostLoadMapWithWorld.AddWeakLambda(this, [this](UWorld*) { UseLoudness(); }); // Unreal goes back to full when it loads
	UseFile(FCabControlSettings::DefaultPath());
	if (FSlateApplication::IsInitialized())
	{
		Ears = MakeShared<FCabMenuEars>(GetGameInstance());
		FSlateApplication::Get().RegisterInputPreProcessor(Ears);
	}
	UE_LOG(LogCabInput, Display, TEXT("The controls are ready: %d actions, %d buttons to choose for each device"), Actions.Actions().Num(), Actions.Slots().Num());
}

void UCabInputHost::UseFile(const FString& Path)
{
	if (!IsReady()) { return; }
	File = Path;
	Message.Empty();
	if (!Settings->Load(File, Message)) { UE_LOG(LogCabInput, Warning, TEXT("%s (%s)"), *Message, *File); }
	++Version;
	UseShared();
}

void UCabInputHost::Deinitialize()
{
	if (Ears && FSlateApplication::IsInitialized()) { FSlateApplication::Get().UnregisterInputPreProcessor(Ears); }
	Ears.Reset();
	FViewport::ViewportResizedEvent.Remove(Resized);
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(Loaded);
	Super::Deinitialize();
}

TOptional<double> UCabInputHost::OptionSet(int32 Player, FName Id) const
{
	const FCabOption* One = Options.Find(Id);
	const TMap<FName, double>* Mine = One && Settings ? Settings->Options.Find(One->bShared ? FCabControlSettings::Shared : Player) : nullptr;
	const double* Value = Mine ? Mine->Find(Id) : nullptr;
	return Value ? One->Sound(*Value) : TOptional<double>();
}

double UCabInputHost::Option(int32 Player, FName Id) const
{
	const FCabOption* One = Options.Find(Id);
	return OptionSet(Player, Id).Get(One ? One->Start : 0);
}

void UCabInputHost::SetOption(int32 Player, FName Id, double Value)
{
	const FCabOption* One = Options.Find(Id);
	if (!One || !Settings) { return; }
	Settings->Options.FindOrAdd(One->bShared ? FCabControlSettings::Shared : Player).Add(Id, One->Sound(Value));
	++Version;
	Save();
	if (One->bShared) { UseShared(); }
}

void UCabInputHost::ResetOptions(int32 Player, FName Page)
{
	const FCabOptionPage* Its = Options.Pages.FindByPredicate([Page](const FCabOptionPage& One) { return One.Id == Page; });
	if (!Its || !Settings) { return; }
	// Set to its start while it is used, and then forgotten
	for (const FCabOption& One : Its->Options) { Settings->Options.FindOrAdd(One.bShared ? FCabControlSettings::Shared : Player).Add(One.Id, One.Start); }
	UseShared();
	for (const FCabOption& One : Its->Options) { Settings->Options.FindOrAdd(One.bShared ? FCabControlSettings::Shared : Player).Remove(One.Id); }
	++Version;
	Save();
}

void UCabInputHost::UseLoudness()
{
	if (const TOptional<double> Loud = OptionSet(FCabControlSettings::Shared, "volume_all"))
	{
		// Ears count in steps of times, not of plus
		if (FAudioDevice* Device = GEngine ? GEngine->GetMainAudioDeviceRaw() : nullptr) { Device->SetTransientPrimaryVolume(FMath::Square(*Loud / 100)); }
	}
}

void UCabInputHost::UseShared()
{
	const int32 All = FCabControlSettings::Shared;
	UseLoudness();
	CabChimes::SetLoudness(Option(All, "volume_effects") / 100, Option(All, "volume_screens") / 100);
	CabSignals::SetClear(Option(All, "colours") > 0);
	CabSofter::SetLights(Option(All, "flashing") > 0);
	if (!GEngine || !FApp::CanEverRender()) { return; }
	GetMutableDefault<UUserInterfaceSettings>()->ApplicationScale = float(Option(All, "display_scale") / 100);
	if (const TOptional<double> Bright = OptionSet(All, "brightness")) { GEngine->DisplayGamma = 2.2 * *Bright / 100; }
	{
		// Always, because our levels are not Unreal's
		const double Level = Option(All, "preset");
		Scalability::FQualityLevels Now = Scalability::GetQualityLevels();
		const int32 At = FMath::RoundToInt(Level) - 1;
		auto Of = [&](const TCHAR* Name, int32 Old) { const TArray<double>* Its = Options.Quality.Find(Name); return Its && Its->IsValidIndex(At) ? FMath::RoundToInt((*Its)[At]) : Old; };
		Now.SetViewDistanceQuality(Of(TEXT("ViewDistance"), Now.ViewDistanceQuality));
		Now.SetAntiAliasingQuality(Of(TEXT("AntiAliasing"), Now.AntiAliasingQuality));
		Now.SetShadowQuality(Of(TEXT("Shadow"), Now.ShadowQuality));
		Now.SetGlobalIlluminationQuality(Of(TEXT("GlobalIllumination"), Now.GlobalIlluminationQuality));
		Now.SetReflectionQuality(Of(TEXT("Reflection"), Now.ReflectionQuality));
		Now.SetPostProcessQuality(Of(TEXT("PostProcess"), Now.PostProcessQuality));
		Now.SetTextureQuality(Of(TEXT("Texture"), Now.TextureQuality));
		Now.SetEffectsQuality(Of(TEXT("Effects"), Now.EffectsQuality));
		Now.SetFoliageQuality(Of(TEXT("Foliage"), Now.FoliageQuality));
		Now.SetShadingQuality(Of(TEXT("Shading"), Now.ShadingQuality));
		Scalability::SetQualityLevels(Now);
	}
	// What nobody has chosen stays as the engine starts, except where this machine has a start of its own
	auto SetOrOwn = [this](FName Id)
	{
		const FCabOption* One = Options.Find(Id);
		const TOptional<double> Is = OptionSet(FCabControlSettings::Shared, Id);
		return Is || !One || !One->bOwnStart ? Is : TOptional<double>(One->Start);
	};
	if (UGameUserSettings* Picture = GEngine->GetGameUserSettings())
	{
		if (const TOptional<double> Most = SetOrOwn("frame_limit")) { Picture->SetFrameRateLimit(*Most); GEngine->SetMaxFPS(*Most); }
		const TOptional<double> Whole = SetOrOwn("fullscreen");
		const EWindowMode::Type Want = Whole && *Whole > 0 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
		if (Whole && Picture->GetFullscreenMode() != Want)
		{
			// Without a border it is the desktop's own size, so nothing can go black
			Picture->SetFullscreenMode(Want);
			Picture->SetScreenResolution(Want == EWindowMode::Windowed ? FIntPoint(1920, 1080) : Picture->GetDesktopResolution());
			Picture->ApplyResolutionSettings(false);
		}
	}
	UseResolution();
}

// The window may be larger than what is drawn. Unreal's own upscaling makes up the rest.
void UCabInputHost::UseResolution()
{
	const UGameViewportClient* View = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	IConsoleVariable* Share = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
	if (!View || !View->Viewport || !Share) { return; }
	const int32 High = View->Viewport->GetSizeXY().Y;
	if (High > 0) { Share->Set((float)FMath::Clamp(100 * Option(FCabControlSettings::Shared, "resolution") / High, 25.0, 100.0), ECVF_SetByGameSetting); }
}

FString UCabInputHost::Save() const
{
	FString Problem;
	if (Settings && !Settings->Save(File, Problem)) { UE_LOG(LogCabInput, Warning, TEXT("%s (%s)"), *Problem, *File); }
	return Problem;
}

UCabInputHost* ACabPlayerController::Host() const
{
	const UGameInstance* Game = GetGameInstance();
	UCabInputHost* Found = Game ? Game->GetSubsystem<UCabInputHost>() : nullptr;
	return Found && Found->IsReady() ? Found : nullptr;
}

int32 ACabPlayerController::PlayerIndex() const
{
	return UCabInputHost::Seat(GetLocalPlayer());
}

int32 UCabInputHost::SeatOf(const ULocalPlayer* Player) const
{
	if (!Player) { return 0; }
	const TArray<ULocalPlayer*>& Here = GetGameInstance()->GetLocalPlayers();
	int32 Free = INDEX_NONE;
	for (int32 i = 0; i < Seats.Num(); ++i)
	{
		const ULocalPlayer* Its = Seats[i].Get();
		if (Its == Player) { return i; }
		if (Free == INDEX_NONE && (!Its || !Here.Contains(Its))) { Free = i; }
	}
	if (Free == INDEX_NONE) { Free = Seats.AddDefaulted(); }
	Seats[Free] = Player;
	return Free;
}

int32 UCabInputHost::Seat(const ULocalPlayer* Player)
{
	const UGameInstance* Game = Player ? Player->GetGameInstance() : nullptr;
	const UCabInputHost* Host = Game ? Game->GetSubsystem<UCabInputHost>() : nullptr;
	return Host ? Host->SeatOf(Player) : 0;
}

void ACabPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	UCabInputHost* Shared = Host();
	if (!GetLocalPlayer() || !Shared) { return; }
	Input = MakeUnique<FCabPlayerInput>(Shared->Controls(), Shared->Choices().Player(PlayerIndex()));
	UseChoices();
	GetGameInstance()->OnInputDeviceConnectionChange.AddUniqueDynamic(this, &ACabPlayerController::DeviceChanged);
}

// Unreal does not say that the keys of an unplugged gamepad were let go, so the cab would fly on with them held.
void ACabPlayerController::DeviceChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId)
{
	if (State != EInputDeviceConnectionState::Disconnected || !Input || !GetLocalPlayer() || GetLocalPlayer()->GetPlatformUserId() != User) { return; }
	// Whoever flies with keys and mouse does not miss it
	const bool bMissed = !IsInScreen() && Input->LastDevice() == ECabDevice::Gamepad;
	Input->ReleaseAll();
	FlushPressedKeys();
	Before.Reset();
	if (Pausing)
	{
		Pausing->ReleaseAll();
		PauseChosen();
	}
	if (Listing)
	{
		Listing->ReleaseAll();
		ListChosen();
	}
	if (Shopping)
	{
		Shopping->ReleaseAll();
		ShopChosen();
	}
	if (OwnDrawn) { OwnLetGo.ExecuteIfBound(); }
	if (bMissed) { OpenPauseScreen(true); }
	if (!Rules) { return; }
	Rules->ReleaseAll();
	if (Rules->WantsToClose()) { CloseRemapScreen(); } // It only waited for the last key to be let go
}

// Gives Enhanced Input the keys of this player's layouts, and takes away the old ones.
void ACabPlayerController::UseChoices()
{
	UCabInputHost* Shared = Host();
	UEnhancedInputLocalPlayerSubsystem* Enhanced = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Shared || !Enhanced || !Input) { return; }
	const FCabPlayerControls& Mine = Shared->Choices().Player(PlayerIndex());
	Input->SetChoices(Mine);
	Before.Reset();
	FModifyContextOptions AtOnce;
	AtOnce.bForceImmediately = true;
	if (Mapping) { Enhanced->RemoveMappingContext(Mapping, AtOnce); }
	Mapping = CabInputMapping::Make(this, Mine, Keys);
	Enhanced->AddMappingContext(Mapping, 0, AtOnce);
}

void ACabPlayerController::PostProcessInput(const float DeltaTime, const bool bGamePaused)
{
	Super::PostProcessInput(DeltaTime, bGamePaused);
	const UEnhancedPlayerInput* Enhanced = Cast<UEnhancedPlayerInput>(PlayerInput);
	if (!Input || !Enhanced) { return; }
	for (const TPair<FKey, UInputAction*>& Pair : Keys)
	{
		const float Value = IsInScreen() ? 0.f : Enhanced->GetActionValue(Pair.Value).Get<float>();
		float& Old = Before.FindOrAdd(Pair.Key);
		// Mouse movement is new in every frame. For the rest, only a change is news
		if (Value != Old || Pair.Key == EKeys::MouseX || Pair.Key == EKeys::MouseY) { Input->Raw(Pair.Key, Value); }
		Old = Value;
	}
	Input->Tick(FApp::GetDeltaTime()); // Real time, because a tap is as long in a slowed or paused game
	Events = Input->TakeEvents();

	if (IsInScreen())
	{
		// The keys must reach the open screen, whatever took the focus, or nobody could close it
		const TSharedPtr<FSlateUser> User = GetLocalPlayer() ? GetLocalPlayer()->GetSlateUser() : nullptr;
		const TSharedPtr<SWidget> Front = Drawn ? StaticCastSharedPtr<SWidget>(Drawn) : PauseDrawn ? StaticCastSharedPtr<SWidget>(PauseDrawn) : OwnDrawn ? OwnDrawn : ShopDrawn ? StaticCastSharedPtr<SWidget>(ShopDrawn) : ListDrawn;
		if (User && Front && !User->IsWidgetInFocusPath(Front)) { User->SetFocus(Front.ToSharedRef()); }
		return;
	}
	if (Events.ContainsByPredicate([](const FCabInputEvent& Event) { return Event.bStarted && Event.Action == "pause"; })) { OpenPauseScreen(); }
}

bool ACabPlayerController::HasTheMouse() const
{
	const TSharedPtr<const FSlateUser> User = GetLocalPlayer() ? GetLocalPlayer()->GetSlateUser() : nullptr;
	return User && User->GetUserIndex() == (int32)FSlateApplication::CursorUserIndex;
}

void ACabPlayerController::ShowScreen(const TSharedRef<SWidget>& Screen)
{
	GetLocalPlayer()->ViewportClient->AddViewportWidgetForPlayer(GetLocalPlayer(), Screen, 100);
	if (HasTheMouse())
	{
		// Only for whoever has the mouse, because this changes the whole window
		SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(Screen).SetHideCursorDuringCapture(false));
		SetShowMouseCursor(true);
	}
}

void ACabPlayerController::HideScreen(const TSharedPtr<SWidget>& Screen)
{
	ULocalPlayer* Local = GetLocalPlayer();
	if (Screen && Local && Local->ViewportClient)
	{
		Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Screen.ToSharedRef());
		if (HasTheMouse())
		{
			SetInputMode(FInputModeGameOnly());
			SetShowMouseCursor(false);
		}
		else if (const TSharedPtr<FSlateUser> User = Local->GetSlateUser())
		{
			FSlateApplication::Get().SetUserFocusToGameViewport(User->GetUserIndex());
		}
	}
	FlushPressedKeys();
}

TSet<FKey> ACabPlayerController::KeysOf(FName Action) const
{
	TSet<FKey> Mine;
	if (UCabInputHost* Shared = Host()) { for (const ECabDevice Device : { ECabDevice::Gamepad, ECabDevice::Keyboard }) { Mine.Add(Shared->Choices().Player(PlayerIndex()).For(Device).Buttons.FindRef({ Action }).Key); } }
	return Mine;
}

void ACabPlayerController::OpenPauseScreen(bool bControllerGone)
{
	UCabInputHost* Shared = Host();
	if (IsInScreen() || !Shared || !Input) { return; }
	const FCabControls& Controls = Shared->Controls();
	const TOptional<FCabPauseJob> Job = JobNow ? JobNow() : TOptional<FCabPauseJob>();
	Pausing = MakeShared<FCabPauseMenu>(KeysOf("pause"), Job);
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();
	// Goes on only when everybody who paused is done
	SetPause(true, FCanUnpause::CreateWeakLambda(this, [this] { return !IsInScreen(); }));

	if (!GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	TArray<FString> Rows;
	for (const ECabPauseRow Row : Pausing->Rows())
	{
		static const TCHAR* const Ids[] = { TEXT("pause.resume"), TEXT("pause.map"), TEXT("pause.jobs"), TEXT("pause.restart"), TEXT("pause.leave"), TEXT("pause.progress"), TEXT("pause.help"), TEXT("pause.settings"), TEXT("pause.to_title"), TEXT("title.quit") };
		static_assert(UE_ARRAY_COUNT(Ids) == (int32)ECabPauseRow::Quit + 1);
		Rows.Add(Controls.Word(Ids[(int32)Row]));
	}
	PauseDrawn = SNew(SCabPauseScreen, Pausing.ToSharedRef()).Title(Controls.Word(bControllerGone ? TEXT("pause.controller") : TEXT("pause.title")))
		.About(Job ? Job->Title + TEXT("\n") + Controls.Word(TEXT("pause.goal")) + TEXT(": ") + Job->Goal : FString()).Words(Rows)
		.OnChosen(FSimpleDelegate::CreateUObject(this, &ACabPlayerController::PauseChosen));
	ShowScreen(PauseDrawn.ToSharedRef());
}

void ACabPlayerController::ClosePauseScreen()
{
	if (!Pausing) { return; }
	// First, because losing the focus calls back
	const TSharedPtr<SCabPauseScreen> Old = MoveTemp(PauseDrawn);
	const TSharedPtr<FCabPauseMenu> OldMenu = MoveTemp(Pausing);
	HideScreen(Old);
	SetPause(false);
}

void ACabPlayerController::PauseChosen()
{
	const TOptional<ECabPauseRow> Chosen = Pausing ? Pausing->Choice() : TOptional<ECabPauseRow>();
	if (!Chosen) { return; }
	if (*Chosen == ECabPauseRow::Quit)
	{
		UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
		return;
	}
	const TPair<ECabPauseRow, const FSimpleDelegate*> Elsewhere[] = { { ECabPauseRow::Title, &OnTitle }, { ECabPauseRow::Map, &OnMap }, { ECabPauseRow::Progress, &OnProgress }, { ECabPauseRow::Help, &OnHelp },
		{ ECabPauseRow::Jobs, &OnJobs }, { ECabPauseRow::Again, &OnAgain }, { ECabPauseRow::Leave, &OnLeave } };
	for (const auto& [Row, Does] : Elsewhere)
	{
		if (*Chosen != Row || !Does->IsBound()) { continue; }
		ClosePauseScreen();
		Does->Execute();
		return;
	}
	if (*Chosen == ECabPauseRow::Settings)
	{
		// The game stays paused behind it, and pause comes back afterwards
		const TSharedPtr<SCabPauseScreen> Old = MoveTemp(PauseDrawn);
		const TSharedPtr<FCabPauseMenu> OldMenu = MoveTemp(Pausing);
		HideScreen(Old);
		OpenSettings([this] { OpenPauseScreen(); });
		return;
	}
	ClosePauseScreen();
}

bool ACabPlayerController::OpenList(const FCabListPage& Page, TFunction<void(int32)> InChosen)
{
	if (Pausing || Rules || Shopping || OwnDrawn || !Input) { return false; }
	const TSharedPtr<SWidget> Old = MoveTemp(ListDrawn);
	const TSharedPtr<FCabListMenu> OldMenu = MoveTemp(Listing);
	if (Old) { HideScreen(Old); }
	Listing = MakeShared<FCabListMenu>(Page.Rows.Num(), Page.Focus);
	for (int32 i = 0; i < Page.Values.Num(); ++i) { if (Page.Values[i]) { Listing->Sets.Add(i); } }
	Listing->Change = Page.Change;
	OnListChosen = MoveTemp(InChosen);
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();
	SetPause(true, FCanUnpause::CreateWeakLambda(this, [this] { return !IsInScreen(); }));
	if (!GetLocalPlayer() || !GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized()) { return true; }
	ListDrawn = SNew(SCabListScreen, Listing.ToSharedRef()).Page(Page).OnChosen(FSimpleDelegate::CreateUObject(this, &ACabPlayerController::ListChosen));
	ShowScreen(ListDrawn.ToSharedRef());
	return true;
}

void ACabPlayerController::ListChosen()
{
	const TOptional<int32> Chosen = Listing ? Listing->Choice() : TOptional<int32>();
	if (!Chosen || !OnListChosen) { return; }
	// It may open another page, which brings its own
	const TFunction<void(int32)> Tell = MoveTemp(OnListChosen);
	OnListChosen = nullptr;
	Tell(*Chosen);
}

void ACabPlayerController::HideList()
{
	const TSharedPtr<SWidget> Old = MoveTemp(ListDrawn);
	const TSharedPtr<FCabListMenu> OldMenu = MoveTemp(Listing);
	OnListChosen = nullptr;
	HideScreen(Old);
	Before.Reset();
}

void ACabPlayerController::CloseList()
{
	if (!Listing) { return; }
	HideList();
	SetPause(false);
}

bool ACabPlayerController::OpenShop(const FCabShopPage& Page, TFunction<void(const FCabShopChoice&)> InChosen)
{
	if (Pausing || Rules || Listing || OwnDrawn || !Input) { return false; }
	OnShopChosen = MoveTemp(InChosen);
	if (Shopping)
	{
		Shopping->SetPage(Page);
		if (ShopDrawn) { ShopDrawn->Rebuild(); }
		return true;
	}
	if (const TSharedPtr<SWidget> Old = MoveTemp(ListDrawn)) { HideScreen(Old); }
	Shopping = MakeShared<FCabShopMenu>();
	Shopping->SetPage(Page);
	Shopping->SetGamepad(Input->LastDevice() == ECabDevice::Gamepad);
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();
	SetPause(true, FCanUnpause::CreateWeakLambda(this, [this] { return !IsInScreen(); }));
	if (!GetLocalPlayer() || !GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized()) { return true; }
	ShopDrawn = SNew(SCabShopScreen, Shopping.ToSharedRef()).OnChosen(FSimpleDelegate::CreateUObject(this, &ACabPlayerController::ShopChosen));
	ShowScreen(ShopDrawn.ToSharedRef());
	return true;
}

void ACabPlayerController::ShopChosen()
{
	while (Shopping)
	{
		const TOptional<FCabShopChoice> Chosen = Shopping->Next();
		if (!Chosen || !OnShopChosen) { return; }
		const TFunction<void(const FCabShopChoice&)> Tell = OnShopChosen; // It may set the next one
		Tell(*Chosen);
	}
}

void ACabPlayerController::CloseShop()
{
	if (!Shopping) { return; }
	const TSharedPtr<SWidget> Old = MoveTemp(ShopDrawn);
	const TSharedPtr<FCabShopMenu> OldMenu = MoveTemp(Shopping);
	OnShopChosen = nullptr;
	HideScreen(Old);
	Before.Reset();
	SetPause(false);
}

bool ACabPlayerController::OpenOwn(const TSharedRef<SWidget>& Screen, const FSimpleDelegate& LetGo, bool bStops)
{
	if (IsInScreen() || !Input || !GetLocalPlayer() || !GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized()) { return false; }
	OwnDrawn = Screen;
	OwnLetGo = LetGo;
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();
	if (bStops) { SetPause(true, FCanUnpause::CreateWeakLambda(this, [this] { return !IsInScreen(); })); }
	ShowScreen(Screen);
	return true;
}

void ACabPlayerController::CloseOwn()
{
	if (!OwnDrawn) { return; }
	const TSharedPtr<SWidget> Old = MoveTemp(OwnDrawn);
	OwnLetGo.Unbind();
	HideScreen(Old);
	Before.Reset();
	SetPause(false);
}

TAttribute<EVisibility> ACabPlayerController::HudSeen(const ULocalPlayer* Local)
{
	return TAttribute<EVisibility>::CreateLambda([Weak = TWeakObjectPtr<const ULocalPlayer>(Local)]
	{
		const ACabPlayerController* Me = Weak.IsValid() ? Cast<ACabPlayerController>(Weak->PlayerController) : nullptr;
		return Me && (Me->Shopping || Me->OwnDrawn) ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
	});
}

namespace
{
	double OptionFor(const ULocalPlayer* Local, FName Id)
	{
		const UGameInstance* Game = Local ? Local->GetGameInstance() : nullptr;
		const UCabInputHost* Shared = Game ? Game->GetSubsystem<UCabInputHost>() : nullptr;
		return Shared ? Shared->Option(UCabInputHost::Seat(Local), Id) : ACabPlayerController::OptionOf(nullptr, Id);
	}
}

const ULocalPlayer* ACabPlayerController::LocalOf(const AActor* Cab)
{
	const APawn* Pawn = Cast<APawn>(Cab);
	const APlayerController* Whose = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	return Whose ? Whose->GetLocalPlayer() : nullptr;
}

TSharedRef<SWidget> ACabPlayerController::Part(const AActor* Cab, FName Id, const TSharedRef<SWidget>& Inside) { return Part(LocalOf(Cab), Id, Inside); }

TSharedRef<SWidget> ACabPlayerController::Part(const ULocalPlayer* Local, FName Id, const TSharedRef<SWidget>& Inside)
{
	return SNew(SBox).Visibility_Lambda([Weak = TWeakObjectPtr<const ULocalPlayer>(Local), Id] { return OptionFor(Weak.Get(), Id) > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Inside];
}

double ACabPlayerController::MapTimes(const ULocalPlayer* Local)
{
	const double Set = OptionFor(Local, "gps_map") / 100;
	return Local && Local->Size.X < 1 ? FMath::Min(Set, 1.0) : Set;
}

void ACabPlayerController::OpenRemapScreen()
{
	UCabInputHost* Shared = Host();
	if (IsInScreen() || !Shared || !Input) { return; }
	Rules = MakeShared<FCabRemapScreen>(Shared->Controls(), Shared->Choices(), PlayerIndex(), Input->LastDevice());
	Rules->OnChanged = [this]
	{
		UseChoices();
		if (UCabInputHost* Everybody = Host()) { Rules->Tell(Everybody->Save()); }
	};
	Rules->Tell(Shared->TakeMessage());
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();

	UGameViewportClient* View = GetLocalPlayer()->ViewportClient;
	if (!View || !FSlateApplication::IsInitialized()) { return; }
	Drawn = SNew(SCabRemapScreen, Rules.ToSharedRef()).OnClose(FSimpleDelegate::CreateUObject(this, &ACabPlayerController::CloseRemapScreen));
	ShowScreen(Drawn.ToSharedRef());
}

void ACabPlayerController::CloseRemapScreen()
{
	if (!Rules) { return; }
	// First, because losing the focus makes the screen ask to be closed again
	const TSharedPtr<SCabRemapScreen> Old = MoveTemp(Drawn);
	const TSharedPtr<FCabRemapScreen> OldRules = MoveTemp(Rules);
	HideScreen(Old);
	if (const TFunction<void()> Then = MoveTemp(AfterRemap)) { AfterRemap = nullptr; Then(); }
}

double ACabPlayerController::OptionOf(const APawn* Pawn, FName Id)
{
	const ACabPlayerController* Me = Pawn ? Cast<ACabPlayerController>(Pawn->GetController()) : nullptr;
	const UGameInstance* Game = Pawn ? Pawn->GetGameInstance() : nullptr;
	const UCabInputHost* Shared = Game ? Game->GetSubsystem<UCabInputHost>() : nullptr;
	if (Shared) { return Shared->Option(Me ? Me->PlayerIndex() : INDEX_NONE, Id); }
	// A world without a game, as in a test
	static const FCabOptionList Starts = [] { FCabOptionList Made; FString Problem; FCabOptionList::Read(*FCabContent::Current(), Made, Problem); return Made; }();
	const FCabOption* One = Starts.Find(Id);
	return One ? One->Start : 0;
}

int32 ACabPlayerController::OptionsVersion(const APawn* Pawn)
{
	const UGameInstance* Game = Pawn ? Pawn->GetGameInstance() : nullptr;
	const UCabInputHost* Shared = Game ? Game->GetSubsystem<UCabInputHost>() : nullptr;
	// The same cab may get its player later
	return Shared ? Shared->OptionsVersion() * 2 + (Pawn->GetController() ? 1 : 0) : 0;
}

void ACabPlayerController::OpenSettings(TFunction<void()> Then)
{
	AfterSettings = MoveTemp(Then);
	OpenSettingsPage(NAME_None);
	if (!Listing) { SettingsLeft(); }
}

void ACabPlayerController::SettingsLeft()
{
	const TFunction<void()> Then = MoveTemp(AfterSettings);
	AfterSettings = nullptr;
	if (Listing) { CloseList(); }
	else { SetPause(false); }
	if (Then) { Then(); }
}

void ACabPlayerController::OpenSettingsPage(FName Which, int32 Focus)
{
	UCabInputHost* Shared = Host();
	if (!Shared) { return; }
	const FCabControls& Words = Shared->Controls();
	const TArray<FCabOptionPage>& Pages = Shared->OptionList().Pages;
	FCabListPage Page;
	Page.Focus = Focus;
	const int32 At = Pages.IndexOfByPredicate([Which](const FCabOptionPage& One) { return One.Id == Which; });
	if (At == INDEX_NONE)
	{
		Page.Title = Words.Word(TEXT("pause.settings"));
		Page.Rows.Add(Words.Word(TEXT("set.controls")));
		for (const FCabOptionPage& One : Pages) { Page.Rows.Add(Words.Word(TEXT("set.") + One.Id.ToString())); }
		Page.Rows.Add(Words.Word(TEXT("set.back")));
		OpenList(Page, [this, Pages](int32 Row)
		{
			if (Row == 0)
			{
				const TFunction<void()> Then = AfterSettings;
				AfterSettings = nullptr;
				HideList();
				OpenRemapScreen();
				AfterRemap = [this, Then] { OpenSettings(Then); };
				if (!Rules) { AfterRemap = nullptr; SetPause(false); if (Then) { Then(); } }
				return;
			}
			if (Pages.IsValidIndex(Row - 1)) { OpenSettingsPage(Pages[Row - 1].Id); }
			else { SettingsLeft(); }
		});
		return;
	}
	const TArray<FCabOption> Options = Pages[At].Options;
	const int32 Me = PlayerIndex();
	Page.Title = Words.Word(TEXT("set.") + Which.ToString());
	for (const FCabOption& One : Options)
	{
		Page.Rows.Add(Words.Word(TEXT("set.") + One.Id.ToString()));
		Page.Values.Add([Shared, One, Me] { return One.Says(Shared->Option(Me, One.Id)); });
	}
	Page.Rows.Add(Words.Word(TEXT("set.reset")));
	Page.Rows.Add(Words.Word(TEXT("set.back")));
	Page.Change = [Shared, Options, Me](int32 Row, int32 By, bool bRound)
	{
		if (Options.IsValidIndex(Row)) { Shared->SetOption(Me, Options[Row].Id, Options[Row].Next(Shared->Option(Me, Options[Row].Id), By, bRound)); }
	};
	TArray<FString> About;
	for (const FCabOption& One : Options)
	{
		// Unreal may know the same name with a capital letter
		const TOptional<FString> Its = FCabContent::Current()->Text(TEXT("set.about.") + One.Id.ToString().ToLower());
		About.Add(Its.Get(FString()));
	}
	Page.Note = [Shared, Options, About, Me](int32 Row)
	{
		if (!Options.IsValidIndex(Row)) { return FString(); }
		const FString Its = Options[Row].Tells(Shared->Option(Me, Options[Row].Id));
		return Its.IsEmpty() ? About[Row] : Its;
	};
	OpenList(Page, [this, Which, At, Many = Options.Num()](int32 Row)
	{
		if (Row != Many) { OpenSettingsPage(NAME_None, At + 1); return; }
		const UCabInputHost* Its = Host();
		FCabListPage Ask;
		Ask.Title = Its->Controls().Word(TEXT("set.reset"));
		Ask.Text = Its->Controls().Word(TEXT("set.reset_ask"));
		Ask.Rows = { Its->Controls().Word(TEXT("set.back")), Its->Controls().Word(TEXT("set.reset")) };
		OpenList(Ask, [this, Which, Many](int32 Answer)
		{
			if (Answer == 1) { Host()->ResetOptions(PlayerIndex(), Which); }
			OpenSettingsPage(Which, Many);
		});
	});
}

void ACabPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGameInstance* Game = GetGameInstance()) { Game->OnInputDeviceConnectionChange.RemoveAll(this); }
	AfterRemap = nullptr;
	AfterSettings = nullptr;
	CloseRemapScreen();
	ClosePauseScreen();
	CloseOwn();
	CloseList();
	Super::EndPlay(Reason);
}
