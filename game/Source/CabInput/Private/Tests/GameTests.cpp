#include "InputTestTools.h"
#include "CabInputGame.h"
#include "CabPauseScreen.h"
#include "CabContent.h"
#include "CabRemapScreen.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "UObject/GCObjectScopeGuard.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace CabInputTest;

// screens.md, Pause: what it offers depends on whether there is a job.
CAB_INPUT_TEST(FCabInputPauseRowsTest, "Screen.PauseOffersWhatFitsTheJob")
bool FCabInputPauseRowsTest::RunTest(const FString&)
{
	using ERow = ECabPauseRow;
	const FCabPauseMenu Free({}), Job({}, FCabPauseJob{ TEXT("A"), TEXT("B"), true }), Waved({}, FCabPauseJob{ TEXT("A"), TEXT("B"), false });
	TestTrue(TEXT("Without a job, the board"), Free.Rows().Contains(ERow::Jobs) && !Free.Rows().Contains(ERow::Leave) && !Free.Rows().Contains(ERow::Again));
	TestTrue(TEXT("During one, again or leave"), !Job.Rows().Contains(ERow::Jobs) && Job.Rows().Contains(ERow::Leave) && Job.Rows().Contains(ERow::Again));
	TestTrue(TEXT("Whoever waved can only be left"), Waved.Rows().Contains(ERow::Leave) && !Waved.Rows().Contains(ERow::Again));
	FCabPauseMenu Menu({}, FCabPauseJob{});
	Menu.Down(EKeys::Up);
	TestTrue(TEXT("Up from the first is the last"), Menu.Rows()[Menu.Focus()] == ERow::Quit);
	return true;
}

// The parts joined together in a running game with two players, from Unreal's own keys to the actions. CLAUDE.md: never assume
// a single player. build-guide.md, 2.1: an action is remapped on the screen that pause opens. PlayerInputTests.cpp does them all.
CAB_INPUT_TEST(FCabInputGameTest, "Game.KeysReachTheirOwnPlayer")
bool FCabInputGameTest::RunTest(const FString&)
{
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("InputGameTest"), File = Folder / TEXT("controls.json");
	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	UGameInstance* Game = NewObject<UGameInstance>(GEngine);
	const FGCObjectScopeGuard Keep(Game);
	Game->InitializeStandalone();
	UWorld* World = Game->GetWorld();
	UCabInputHost* Host = Game->GetSubsystem<UCabInputHost>();
	ACabPlayerController* Players[2] = {};
	bool bReady = TestTrue(TEXT("The game's own content gives the controls"), Host && Host->IsReady());
	if (bReady)
	{
		Host->UseFile(File); // Never the developer's own
		// A window's inside without the window. A local player finds its world through it
		UGameViewportClient* View = NewObject<UGameViewportClient>(GEngine);
		Game->GetWorldContext()->GameViewport = View;
		View->Init(*Game->GetWorldContext(), Game, false);
		World->SetGameMode(FURL()); // The one named in DefaultEngine.ini
		World->InitializeActorsForPlay(FURL());
		World->BeginPlay();
		for (int32 i = 0; i < 2; ++i)
		{
			ULocalPlayer* Local = NewObject<ULocalPlayer>(GEngine);
			Game->AddLocalPlayer(Local, FPlatformUserId::CreateFromInternalId(i));
			FString Error;
			Local->SpawnPlayActor(FString(), Error, World);
			Players[i] = Cast<ACabPlayerController>(Local->PlayerController);
			bReady &= TestTrue(FString::Printf(TEXT("The game gives each player their own input. %s"), *Error), Players[i] && Players[i]->Cab());
		}
	}
	if (bReady)
	{
		auto Frame = [World]
		{
			++GFrameCounter; // Unreal ticks nothing twice in one frame
			World->Tick(LEVELTICK_All, 1.f / 60.f);
		};
		auto Key = [&](int32 Player, FKey Which, bool bDown)
		{
			Players[Player]->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f, false, 0));
			Frame();
		};
		auto Boosts = [&](int32 Player) { return Players[Player]->Cab()->Get("boost").bActive; };
		auto Choose = [&](int32 Row, FKey Which)
		{
			Players[1]->RemapScreen()->Click(Row);
			Players[1]->RemapScreen()->Down(Which);
			Players[1]->RemapScreen()->Up(Which);
		};
		Frame();
		Key(1, EKeys::Gamepad_LeftThumbstick, true);
		TestTrue(TEXT("The left stick boosts the second player only"), Boosts(1) && !Boosts(0));
		Key(1, EKeys::Gamepad_LeftThumbstick, false);
		TestFalse(TEXT("Letting go ends it"), Boosts(1));

		// Unreal has a dead zone of its own, 25%, which must not get in the way of the player's
		Players[1]->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, EKeys::Gamepad_LeftX, 0.2f, 1.f / 60.f, 1, 0));
		Frame();
		TestTrue(TEXT("A small push steers"), Players[1]->Cab()->Get("steer").Push.X > 0.1);
		Players[1]->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, EKeys::Gamepad_LeftX, 0.f, 1.f / 60.f, 1, 0));
		Frame();
		TestTrue(TEXT("And stops"), Players[1]->Cab()->Get("steer").Push.IsZero());

		Key(1, EKeys::Gamepad_Special_Right, true);
		Key(1, EKeys::Gamepad_Special_Right, false);
		TestTrue(TEXT("Pause opens its screen for that player only"), Players[1]->PauseMenu() && !Players[0]->PauseMenu());
		TestTrue(TEXT("and stops the game for everybody"), World->IsPaused());
		auto Tap = [&](FKey Which)
		{
			Players[1]->PauseMenu()->Down(Which);
			if (Which == EKeys::Gamepad_FaceButton_Bottom) { TestFalse(TEXT("Nothing happens until the button is up"), Players[1]->PauseMenu()->Choice().IsSet()); }
			Players[1]->PauseMenu()->Up(Which);
			Players[1]->PauseChosen();
		};
		Tap(EKeys::Gamepad_Special_Right);
		TestTrue(TEXT("The same button goes on"), !Players[1]->PauseMenu() && !World->IsPaused());
		Players[1]->OpenPauseScreen();
		while (Players[1]->PauseMenu()->Rows()[Players[1]->PauseMenu()->Focus()] != ECabPauseRow::Settings) { Tap(EKeys::Gamepad_DPad_Down); }
		Tap(EKeys::Gamepad_FaceButton_Bottom);
		// docs/gameplay/screens.md, Settings
		TestTrue(TEXT("The settings open from there, and the game stays stopped"), Players[1]->ListMenu() && !Players[1]->PauseMenu() && World->IsPaused());
		auto Pick = [&](FKey Which)
		{
			if (!Players[1]->ListMenu()) { return; }
			Players[1]->ListMenu()->Down(Which);
			Players[1]->ListMenu()->Up(Which);
			Players[1]->ListChosen();
		};
		const TArray<FCabOptionPage>& Pages = Host->OptionList().Pages;
		const int32 Comfort = Pages.IndexOfByPredicate([](const FCabOptionPage& One) { return One.Id == "comfort"; });
		if (TestTrue(TEXT("There is a page for comfort"), Pages.IsValidIndex(Comfort)))
		{
			for (int32 i = 0; i <= Comfort; ++i) { Pick(EKeys::Gamepad_DPad_Down); }
			Pick(EKeys::Gamepad_FaceButton_Bottom);
			for (const FCabOptionPage& Page : Pages)
			{
				for (const FCabOption& One : Page.Options)
				{
					const FString About = FCabContent::Current()->Text(TEXT("set.about.") + One.Id.ToString().ToLower()).Get(FString());
					TestTrue(*FString::Printf(TEXT("%s says what it does"), *One.Id.ToString()), One.Id == "brightness" || One.Id == "volume_all" || One.About.Num() || !About.IsEmpty());
				}
			}
			const int32 Was = Host->OptionsVersion();
			TestEqual(TEXT("The view leans at first"), Host->Option(1, "lean"), 2.0);
			Pick(EKeys::Gamepad_DPad_Right);
			Pick(EKeys::Gamepad_DPad_Right);
			Pick(EKeys::Gamepad_DPad_Right);
			TestEqual(TEXT("Right goes to the last and stops"), Host->Option(1, "lean"), 0.0);
			TestEqual(TEXT("That is this player's own"), Host->Option(0, "lean"), 2.0);
			TestTrue(TEXT("and everybody who uses it can tell"), Host->OptionsVersion() > Was);
			Pick(EKeys::Gamepad_FaceButton_Bottom);
			TestEqual(TEXT("Accept goes round"), Host->Option(1, "lean"), 2.0);
			Pick(EKeys::Gamepad_DPad_Left);
			Pick(EKeys::Gamepad_DPad_Right);
			Host->UseFile(File);
			TestEqual(TEXT("It was saved"), Host->OptionSet(1, "lean").Get(-1), 1.0);
			for (int32 i = 0; i < Pages[Comfort].Options.Num(); ++i) { Pick(EKeys::Gamepad_DPad_Down); }
			Pick(EKeys::Gamepad_FaceButton_Bottom); // Put it all back
			Pick(EKeys::Gamepad_DPad_Down);
			Pick(EKeys::Gamepad_FaceButton_Bottom);
			TestFalse(TEXT("Put back, it is as if it was never set"), Host->OptionSet(1, "lean").IsSet());
			Pick(EKeys::Gamepad_FaceButton_Right);
			for (int32 i = 0; i <= Comfort; ++i) { Pick(EKeys::Gamepad_DPad_Up); }
			Host->SetOption(1, "volume_all", 40);
			TestEqual(TEXT("How loud it is belongs to everybody"), Host->Option(0, "volume_all"), 40.0);
			Host->ResetOptions(0, "sound");
		}
		Pick(EKeys::Gamepad_FaceButton_Bottom);
		TestTrue(TEXT("Remap controls opens from there, and the game stays stopped"), Players[1]->RemapScreen() && World->IsPaused());
		if (Players[1]->RemapScreen())
		{
			const int32 Row = Players[1]->RemapScreen()->Rows().IndexOfByPredicate([](const FCabRemapRow& One) { return One.Kind == ECabRemapRow::Button && One.Slot.Action == "boost"; });
			Choose(Row, EKeys::Gamepad_LeftShoulder);
			Players[1]->RemapScreen()->Click(0); // Swap
			Key(1, EKeys::Gamepad_LeftShoulder, true);
			TestFalse(TEXT("Nothing flies the cab while the screen is open"), Boosts(1));
			Key(1, EKeys::Gamepad_LeftShoulder, false);
			Players[1]->CloseRemapScreen();
			TestTrue(TEXT("Back to the settings"), Players[1]->ListMenu() && World->IsPaused());
			Pick(EKeys::Gamepad_FaceButton_Right);
			TestTrue(TEXT("Back to pause"), Players[1]->PauseMenu() && World->IsPaused());
			Players[1]->ClosePauseScreen();
			TestFalse(TEXT("and on"), World->IsPaused());
			Frame();
			Key(1, EKeys::Gamepad_LeftShoulder, true);
			Key(0, EKeys::Gamepad_LeftShoulder, true);
			TestTrue(TEXT("The new button boosts, for that player only"), Boosts(1) && !Boosts(0));
		}
		// build-guide.md, 4.5: unplugging the controller. Unreal sends no key releases then
		auto Unplug = [&]
		{
			Game->HandleInputDeviceConnectionChange(EInputDeviceConnectionState::Disconnected, Players[1]->GetLocalPlayer()->GetPlatformUserId(), INPUTDEVICEID_NONE);
		};
		Players[1]->InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, EKeys::Gamepad_LeftX, 0.8f, 1.f / 60.f, 1, 0));
		Frame();
		TestTrue(TEXT("Boosting and steering"), Boosts(1) && Players[1]->Cab()->Get("steer").Push.X > 0.5);
		Unplug();
		TestTrue(TEXT("The game waits for whoever lost their controller"), Players[1]->PauseMenu() && !Players[0]->PauseMenu() && World->IsPaused());
		Unplug();
		TestTrue(TEXT("Once is enough"), Players[1]->PauseMenu() && World->IsPaused());
		Players[1]->ClosePauseScreen();
		TestFalse(TEXT("and goes on after"), World->IsPaused());
		Frame();
		TestTrue(TEXT("Nothing stays held without a controller"), !Boosts(1) && Players[1]->Cab()->Get("steer").Push.IsZero());
		TestTrue(TEXT("The other player's is still there"), Players[0]->Cab()->Get("tilt").Value.X < 0);
		Players[1]->OpenRemapScreen();
		Players[1]->RemapScreen()->Down(EKeys::Gamepad_FaceButton_Bottom);
		Unplug();
		TestTrue(TEXT("The screen stays, but holds nothing"), Players[1]->RemapScreen() && !Players[1]->RemapScreen()->IsAnythingHeld());
		Players[1]->CloseRemapScreen();
		Players[1]->OpenRemapScreen();
		Players[1]->RemapScreen()->Down(EKeys::Gamepad_FaceButton_Right);
		Unplug();
		TestNull(TEXT("One that waited for Back to be let go closes"), Players[1]->RemapScreen());

		FCabControlSettings Saved(Host->Controls());
		FString Message;
		TestTrue(TEXT("The change was saved at once"), IFileManager::Get().FileExists(*File) && Saved.Load(File, Message)
			&& Saved.Player(1).Gamepad.Buttons.FindRef({ "boost" }) == FCabButton{ EKeys::Gamepad_LeftShoulder });

		FFileHelper::SaveStringToFile(TEXT("broken"), *File);
		Host->UseFile(File);
		TestEqual(TEXT("A damaged file has something to say, once"), Host->TakeMessage(), Host->Controls().Word(TEXT("problem.controls")));
		TestTrue(TEXT("Then nothing"), Host->TakeMessage().IsEmpty());
	}
	World->BeginTearingDown();
	World->EndPlay(EEndPlayReason::Quit);
	Game->Shutdown();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	return true;
}

#endif
