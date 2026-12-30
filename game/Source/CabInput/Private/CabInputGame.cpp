#include "CabInputGame.h"

#include "CabContent.h"
#include "CabInputMapping.h"
#include "CabPauseScreen.h"
#include "CabRemapScreen.h"
#include "Dom/JsonObject.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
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
	Settings = MakeUnique<FCabControlSettings>(Actions);
	UseFile(FCabControlSettings::DefaultPath());
	UE_LOG(LogCabInput, Display, TEXT("The controls are ready: %d actions, %d buttons to choose for each device"), Actions.Actions().Num(), Actions.Slots().Num());
}

void UCabInputHost::UseFile(const FString& Path)
{
	if (!IsReady()) { return; }
	File = Path;
	Message.Empty();
	if (!Settings->Load(File, Message)) { UE_LOG(LogCabInput, Warning, TEXT("%s (%s)"), *Message, *File); }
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
	const ULocalPlayer* Local = GetLocalPlayer();
	return Local ? FMath::Max(0, Local->GetIndexInGameInstance()) : 0;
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

	if (CountdownS > 0)
	{
		CountdownS -= FApp::GetDeltaTime();
		if (CountdownS <= 0)
		{
			CountdownS = 0;
			const TSharedPtr<SWidget> Old = MoveTemp(ListDrawn);
			HideScreen(Old);
			Before.Reset();
			SetPause(false);
		}
	}
	if (IsInScreen())
	{
		// The keys must reach the open screen, whatever took the focus, or nobody could close it
		const TSharedPtr<FSlateUser> User = GetLocalPlayer() ? GetLocalPlayer()->GetSlateUser() : nullptr;
		const TSharedPtr<SWidget> Front = Drawn ? StaticCastSharedPtr<SWidget>(Drawn) : PauseDrawn ? StaticCastSharedPtr<SWidget>(PauseDrawn) : CountdownS > 0 ? nullptr : OwnDrawn ? OwnDrawn : ShopDrawn ? StaticCastSharedPtr<SWidget>(ShopDrawn) : ListDrawn;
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

void ACabPlayerController::OpenPauseScreen()
{
	UCabInputHost* Shared = Host();
	if (IsInScreen() || !Shared || !Input) { return; }
	const FCabControls& Controls = Shared->Controls();
	Pausing = MakeShared<FCabPauseMenu>(KeysOf("pause"));
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();
	// Goes on only when everybody who paused is done
	SetPause(true, FCanUnpause::CreateWeakLambda(this, [this] { return !IsInScreen(); }));

	if (!GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	PauseDrawn = SNew(SCabPauseScreen, Pausing.ToSharedRef()).Title(Controls.Word(TEXT("pause.title")))
		.Words({ [Word = Controls.Word(TEXT("pause.resume"))] { return Word; }, [Word = Controls.Word(TEXT("pause.map"))] { return Word; }, [Word = Controls.Word(TEXT("pause.progress"))] { return Word; },
			[Word = Controls.Word(TEXT("set.remap"))] { return Word; },
			[Word = Controls.Word(TEXT("title.quit"))] { return Word; } })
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
	if (*Chosen == ECabPauseRow::Map && OnMap.IsBound())
	{
		ClosePauseScreen();
		OnMap.Execute();
		return;
	}
	if (*Chosen == ECabPauseRow::Progress && OnProgress.IsBound())
	{
		ClosePauseScreen();
		OnProgress.Execute();
		return;
	}
	if (*Chosen == ECabPauseRow::Controls)
	{
		// The game stays paused behind it, and pause comes back afterwards
		const TSharedPtr<SCabPauseScreen> Old = MoveTemp(PauseDrawn);
		const TSharedPtr<FCabPauseMenu> OldMenu = MoveTemp(Pausing);
		HideScreen(Old);
		OpenRemapScreen();
		bBackToPause = Rules.IsValid();
		if (!Rules) { SetPause(false); }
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
	CountdownS = 0;
	Listing = MakeShared<FCabListMenu>(Page.Rows.Num(), Page.Focus);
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

void ACabPlayerController::CloseList(double AfterS)
{
	if (!Listing) { return; }
	const TSharedPtr<SWidget> Old = MoveTemp(ListDrawn);
	const TSharedPtr<FCabListMenu> OldMenu = MoveTemp(Listing);
	OnListChosen = nullptr;
	HideScreen(Old);
	CountDown(AfterS);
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
	CountdownS = 0;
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

void ACabPlayerController::CloseShop(double AfterS)
{
	if (!Shopping) { return; }
	const TSharedPtr<SWidget> Old = MoveTemp(ShopDrawn);
	const TSharedPtr<FCabShopMenu> OldMenu = MoveTemp(Shopping);
	OnShopChosen = nullptr;
	HideScreen(Old);
	CountDown(AfterS);
}

bool ACabPlayerController::OpenOwn(const TSharedRef<SWidget>& Screen, const FSimpleDelegate& LetGo)
{
	if (IsInScreen() || !Input || !GetLocalPlayer() || !GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized()) { return false; }
	OwnDrawn = Screen;
	OwnLetGo = LetGo;
	Input->ReleaseAll(true);
	FlushPressedKeys();
	Before.Reset();
	SetPause(true, FCanUnpause::CreateWeakLambda(this, [this] { return !IsInScreen(); }));
	ShowScreen(Screen);
	return true;
}

void ACabPlayerController::CloseOwn(double AfterS)
{
	if (!OwnDrawn) { return; }
	const TSharedPtr<SWidget> Old = MoveTemp(OwnDrawn);
	OwnLetGo.Unbind();
	HideScreen(Old);
	CountDown(AfterS);
}

TAttribute<EVisibility> ACabPlayerController::HudSeen(const ULocalPlayer* Local)
{
	return TAttribute<EVisibility>::CreateLambda([Weak = TWeakObjectPtr<const ULocalPlayer>(Local)]
	{
		const ACabPlayerController* Me = Weak.IsValid() ? Cast<ACabPlayerController>(Weak->PlayerController) : nullptr;
		return Me && (Me->Shopping || Me->OwnDrawn) ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
	});
}

void ACabPlayerController::CountDown(double AfterS)
{
	Before.Reset();
	if (AfterS <= 0)
	{
		SetPause(false);
		return;
	}
	CountdownS = AfterS;
	if (!GetLocalPlayer() || !GetLocalPlayer()->ViewportClient || !FSlateApplication::IsInitialized() || !Host()) { return; }
	const FString Word = Host()->Controls().Word(TEXT("flight.countdown"));
	const TWeakObjectPtr<ACabPlayerController> Weak(this);
	ListDrawn = SNew(SBox).Visibility(EVisibility::HitTestInvisible).HAlign(HAlign_Center).VAlign(VAlign_Center)
	[
		SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 40)).ShadowOffset(FVector2D(2, 2)).Text_Lambda([Weak, Word]
		{
			return Weak.IsValid() ? FText::FromString(Word.Replace(TEXT("{seconds}"), *FString::FromInt(FMath::CeilToInt(Weak->CountdownS)))) : FText::GetEmpty();
		})
	];
	GetLocalPlayer()->ViewportClient->AddViewportWidgetForPlayer(GetLocalPlayer(), ListDrawn.ToSharedRef(), 100);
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
	if (bBackToPause)
	{
		bBackToPause = false;
		OpenPauseScreen();
	}
}

void ACabPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGameInstance* Game = GetGameInstance()) { Game->OnInputDeviceConnectionChange.RemoveAll(this); }
	bBackToPause = false;
	CloseRemapScreen();
	ClosePauseScreen();
	CountdownS = 0;
	CloseOwn();
	CloseList();
	const TSharedPtr<SWidget> Old = MoveTemp(ListDrawn); // The countdown
	if (Old) { HideScreen(Old); }
	Super::EndPlay(Reason);
}
