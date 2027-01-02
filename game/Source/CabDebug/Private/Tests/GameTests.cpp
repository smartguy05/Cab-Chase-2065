#include "TestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "../CabDebugGame.h"
#include "CabContent.h"
#include "CabInputGame.h"
#include "CabUnits.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/DefaultPawn.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "DummyViewport.h"
#include "InputKeyEventArgs.h"
#include "UObject/GCObjectScopeGuard.h"

using namespace CabDebugTest;
using EOut = ECabDebugOutcome;

// The menu joined to a running game with two players, from Unreal's own keys. The other tests use a stand-in for the game.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugGameTest, "CabChase.CabDebug.Game.OneOfTwoPlayersUsesIt", Flags)
bool FCabDebugGameTest::RunTest(const FString&)
{
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	UGameInstance* Game = NewObject<UGameInstance>(GEngine);
	const FGCObjectScopeGuard Keep(Game);
	Game->InitializeStandalone();
	if (UCabInputHost* Input = Game->GetSubsystem<UCabInputHost>()) { Input->UseFile(FPaths::ProjectSavedDir() / TEXT("DebugGameTest/none.json")); } // Never the developer's own
	UWorld* World = Game->GetWorld();
	UGameViewportClient* View = NewObject<UGameViewportClient>(GEngine);
	Game->GetWorldContext()->GameViewport = View;
	View->Init(*Game->GetWorldContext(), Game, false);
	World->SetGameMode(FURL());
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();
	ACabPlayerController* Players[2] = {};
	FInputDeviceId Devices[2] = { INPUTDEVICEID_NONE, INPUTDEVICEID_NONE };
	bool bNewDevice = false;
	for (int32 i = 0; i < 2; ++i)
	{
		const FPlatformUserId User = FPlatformUserId::CreateFromInternalId(i);
		Devices[i] = Mapper.GetPrimaryInputDeviceForUser(User);
		if (!Devices[i].IsValid())
		{
			bNewDevice = true;
			Devices[i] = Mapper.AllocateNewInputDeviceId();
			Mapper.Internal_MapInputDeviceToUser(Devices[i], User, EInputDeviceConnectionState::Connected);
		}
		ULocalPlayer* Local = NewObject<ULocalPlayer>(GEngine);
		Game->AddLocalPlayer(Local, User);
		FString Error;
		Local->SpawnPlayActor(FString(), Error, World);
		Players[i] = Cast<ACabPlayerController>(Local->PlayerController);
		if (Players[i]) { Players[i]->Possess(World->SpawnActor<ADefaultPawn>(FVector(1000 * i, 0, 50000), FRotator::ZeroRotator)); }
	}
	UCabDebugHost* Host = Game->GetSubsystem<UCabDebugHost>();
	if (TestTrue("Two players, each with a menu", Host && Host->Menu(0) && Host->Menu(1) && Players[0] && Players[0]->Cab() && Players[1] && Players[1]->Cab()))
	{
		const TUniquePtr<FDummyViewport> Window = FDummyViewport::Create(TStrongPtrVariant<FViewportClient>(View));
		auto Frame = [World]
		{
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 1.f / 60.f);
		};
		auto Key = [&](int32 Player, FKey Which, bool bDown)
		{
			View->InputKey(FInputKeyEventArgs(Window.Get(), Devices[Player], Which, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f, false, 0));
			Frame();
		};
		auto Tap = [&](int32 Player, FKey Which) { Key(Player, Which, true); Key(Player, Which, false); };
		auto Stick = [&](int32 Player, float Value)
		{
			View->InputAxis(FInputKeyEventArgs(Window.Get(), Devices[Player], EKeys::Gamepad_LeftX, Value, 1.f / 60.f, 1, 0));
			Frame();
		};
		auto Honks = [&](int32 Player) { return Players[Player]->Cab()->Get("horn").bActive; };
		auto Steers = [&](int32 Player) { return Players[Player]->Cab()->Get("steer").Push.X; };
		const FCabDebugKeys Keys = CabDebug::GamepadKeys();
		Frame();

		Key(1, EKeys::Gamepad_FaceButton_Bottom, true);
		TestTrue("Closed, A sounds the horn", Honks(1));
		for (const FKey& One : Keys.Open) { Key(1, One, true); }
		TestTrue("Both sticks open it for that player only", Host->Menu(1)->IsOpen() && !Host->Menu(0)->IsOpen());
		TestFalse("The cab lets go", Honks(1));
		for (const FKey& One : Keys.Open) { Key(1, One, false); }
		Key(1, EKeys::Gamepad_FaceButton_Bottom, false);
		Key(1, EKeys::Gamepad_FaceButton_Bottom, true);
		Stick(1, 0.8f);
		TestTrue("Nothing flies that cab", !Honks(1) && Steers(1) == 0);
		Key(1, EKeys::Gamepad_FaceButton_Bottom, false);
		Key(0, EKeys::Gamepad_FaceButton_Bottom, true);
		Stick(0, 0.8f);
		TestTrue("The other player flies on", Honks(0) && Steers(0) > 0.5);
		Key(0, EKeys::Gamepad_FaceButton_Bottom, false);
		Stick(0, 0.f);

		// The first command is teleport. Up from the first height, for the owner
		while (Host->Menu(1)->Selected() != 1) { Tap(1, Keys.Down); }
		Tap(1, Keys.Accept);
		Tap(1, Keys.Down);
		Tap(1, Keys.Right);
		const FVector Before = Players[0]->GetPawn()->GetActorLocation();
		Tap(1, Keys.Accept);
		// technical-plan.md: the city is 3500 m high, so the middle is 1750. One step north is 10 m, and north is Unreal's -Y
		TestEqual("Teleported", Players[1]->GetPawn()->GetActorLocation(), FVector(0, -1000, 175000));
		TestEqual("The other pawn stays", Players[0]->GetPawn()->GetActorLocation(), Before);
		TestEqual("And back again in metres", CabUnits::FromUnreal(FVector(0, -1000, 175000)), FVector(0, 10, 1750));
		Tap(1, Keys.Back);
		Tap(1, Keys.Back);
		TestFalse("Closed", Host->Menu(1)->IsOpen());
		Stick(1, 0.8f);
		TestTrue("The stick is the cab's again", Steers(1) > 0.5);

		const FCabDebugRegistry& Commands = Host->Commands();
		const FString Tuning = Text(Commands.Run(TEXT("show_tuning"), 0, { TEXT("flight.climb_ms") }));
		TestTrue("A real number, from our own content", Tuning.Contains(TEXT("25")) && Tuning.Contains(TEXT("game")));
		TestTrue("The real buttons", Text(Commands.Run(TEXT("show_layout"), 0, {})).Contains(TEXT("Left Shift")));
		Is(*this, "Real packs", Commands.Run(TEXT("show_packs"), 0, {}), EOut::Done);
		Is(*this, "A real reload", Commands.Run(TEXT("reload"), 0, {}), EOut::Done);
		TestTrue("Each has a number", Players[0]->PlayerIndex() == 0 && Players[1]->PlayerIndex() == 1);
		Game->RemoveLocalPlayer(Players[0]->GetLocalPlayer());
		TestTrue("Whoever leaves takes their menu along", !Host->Menu(0) && Host->Menu(1));
		TestEqual("Whoever stays keeps their number, and so their buttons and save", Players[1]->PlayerIndex(), 1);
		ULocalPlayer* Third = NewObject<ULocalPlayer>(GEngine);
		Game->AddLocalPlayer(Third, FPlatformUserId::CreateFromInternalId(0));
		TestEqual("Whoever joins gets the free one", UCabInputHost::Seat(Third), 0);
	}
	World->BeginTearingDown();
	World->EndPlay(EEndPlayReason::Quit);
	Game->Shutdown();
	if (bNewDevice) { Mapper.Internal_MapInputDeviceToUser(Devices[1], FPlatformUserId::CreateFromInternalId(1), EInputDeviceConnectionState::Disconnected); }
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
