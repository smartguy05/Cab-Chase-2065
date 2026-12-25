#include "CabInputGame.h"

#include "CabContent.h"
#include "CabInputMapping.h"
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
#include "InputMappingContext.h"
#include "Misc/App.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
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
	ShowHint();
}

// Until there is a city, the game is a black screen, which looks broken. This says what to press. It goes when step 2.2 adds the towers.
void ACabPlayerController::ShowHint()
{
	UGameViewportClient* View = GetLocalPlayer()->ViewportClient;
	const FCabItem* Words = FCabContent::Current()->Find(TEXT("text"), TEXT("start.empty"));
	if (Hint || !View || !Words || !FSlateApplication::IsInitialized()) { return; }
	const FString Text = Words->Text(TEXT("text"));
	const TWeakObjectPtr<ACabPlayerController> Weak = this;
	auto Line = [&](ECabDevice Device)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 20)).Justification(ETextJustify::Center).Text_Lambda([Weak, Text, Device]
		{
			const ACabPlayerController* Me = Weak.Get();
			UCabInputHost* Shared = Me && !Me->Rules ? Me->Host() : nullptr;
			return Shared ? FText::FromString(Text.Replace(TEXT("{name}"), *CabPrompt::Action(Shared->Controls(), Shared->Choices().Player(Me->PlayerIndex()), Device, "pause"))) : FText::GetEmpty();
		});
	};
	Hint = SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
		+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Bottom).HAlign(HAlign_Center)[Line(ECabDevice::Gamepad)]
		+ SVerticalBox::Slot().FillHeight(1.f).VAlign(VAlign_Top).HAlign(HAlign_Center)[Line(ECabDevice::Keyboard)];
	View->AddViewportWidgetForPlayer(GetLocalPlayer(), Hint.ToSharedRef(), 0);
}

// Unreal does not say that the keys of an unplugged gamepad were let go, so the cab would fly on with them held.
void ACabPlayerController::DeviceChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId)
{
	if (State != EInputDeviceConnectionState::Disconnected || !Input || !GetLocalPlayer() || GetLocalPlayer()->GetPlatformUserId() != User) { return; }
	Input->ReleaseAll();
	FlushPressedKeys();
	Before.Reset();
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
		const float Value = Rules ? 0.f : Enhanced->GetActionValue(Pair.Value).Get<float>();
		float& Old = Before.FindOrAdd(Pair.Key);
		// Mouse movement is new in every frame. For the rest, only a change is news
		if (Value != Old || Pair.Key == EKeys::MouseX || Pair.Key == EKeys::MouseY) { Input->Raw(Pair.Key, Value); }
		Old = Value;
	}
	Input->Tick(FApp::GetDeltaTime()); // Real time, because a tap is as long in a slowed or paused game
	Events = Input->TakeEvents();

	if (Rules)
	{
		// The keys must reach the open screen, whatever took the focus, or nobody could close it
		const TSharedPtr<FSlateUser> User = GetLocalPlayer() ? GetLocalPlayer()->GetSlateUser() : nullptr;
		if (User && Drawn && !User->IsWidgetInFocusPath(Drawn)) { User->SetFocus(Drawn.ToSharedRef()); }
		return;
	}
	// Until there is a pause screen, pause opens the only screen there is
	if (Events.ContainsByPredicate([](const FCabInputEvent& Event) { return Event.bStarted && Event.Action == "pause"; })) { OpenRemapScreen(); }
}

bool ACabPlayerController::HasTheMouse() const
{
	const TSharedPtr<const FSlateUser> User = GetLocalPlayer() ? GetLocalPlayer()->GetSlateUser() : nullptr;
	return User && User->GetUserIndex() == (int32)FSlateApplication::CursorUserIndex;
}

void ACabPlayerController::OpenRemapScreen()
{
	UCabInputHost* Shared = Host();
	if (Rules || !Shared || !Input) { return; }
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
	View->AddViewportWidgetForPlayer(GetLocalPlayer(), Drawn.ToSharedRef(), 100);
	if (HasTheMouse())
	{
		// Only for whoever has the mouse, because this changes the whole window
		SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(Drawn).SetHideCursorDuringCapture(false));
		SetShowMouseCursor(true);
	}
}

void ACabPlayerController::CloseRemapScreen()
{
	if (!Rules) { return; }
	// First, because losing the focus makes the screen ask to be closed again
	const TSharedPtr<SCabRemapScreen> Old = MoveTemp(Drawn);
	const TSharedPtr<FCabRemapScreen> OldRules = MoveTemp(Rules);
	ULocalPlayer* Local = GetLocalPlayer();
	if (Old && Local && Local->ViewportClient)
	{
		Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Old.ToSharedRef());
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

void ACabPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGameInstance* Game = GetGameInstance()) { Game->OnInputDeviceConnectionChange.RemoveAll(this); }
	CloseRemapScreen();
	if (Hint && GetLocalPlayer() && GetLocalPlayer()->ViewportClient) { GetLocalPlayer()->ViewportClient->RemoveViewportWidgetForPlayer(GetLocalPlayer(), Hint.ToSharedRef()); }
	Hint.Reset();
	Super::EndPlay(Reason);
}
