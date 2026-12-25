#include "TestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/DefaultPawn.h"

using namespace CabDebugTest;
using EOut = ECabDebugOutcome;

// technical-plan.md: the city is -2500 to 2500 across and 0 to 3500 up, in metres. Never assume one player.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugTeleportTest, "CabChase.CabDebug.Commands.TeleportStaysInTheCity", Flags)
bool FCabDebugTeleportTest::RunTest(const FString&)
{
	FGame Game;
	const FCabDebugRegistry Registry(Game.Sources());
	auto Go = [&Registry](const TCHAR* X, const TCHAR* Y, const TCHAR* Z, int32 Player = 1) { return Registry.Run(TEXT("teleport"), Player, { X, Y, Z }); };

	Is(*this, "Inside", Go(TEXT("120"), TEXT("-340.5"), TEXT("1610")), EOut::Done);
	Is(*this, "One corner", Go(TEXT("-2500"), TEXT("-2500"), TEXT("0")), EOut::Done);
	Is(*this, "The other corner", Go(TEXT("2500"), TEXT("2500"), TEXT("3500")), EOut::Done);
	if (TestEqual("Three moves", Game.Moves.Num(), 3))
	{
		TestEqual("Only the chosen player moves", Game.Moves[0].Key, 1);
		TestEqual("To that place, in metres", Game.Moves[0].Value, FVector(120, -340.5, 1610));
	}
	Game.Moves.Reset();
	Is(*this, "Too far west", Go(TEXT("-2501"), TEXT("0"), TEXT("0")), EOut::BadValue);
	Is(*this, "Too far north", Go(TEXT("0"), TEXT("2501"), TEXT("0")), EOut::BadValue);
	Is(*this, "Under the ground", Go(TEXT("0"), TEXT("0"), TEXT("-1")), EOut::BadValue);
	Is(*this, "Above the city", Go(TEXT("0"), TEXT("0"), TEXT("3501")), EOut::BadValue);
	Is(*this, "Nobody there", Go(TEXT("0"), TEXT("0"), TEXT("10"), 2), EOut::BadPlayer);

	Game.CannotMove = TEXT("There is no cab");
	const FCabDebugResult NoCab = Go(TEXT("0"), TEXT("0"), TEXT("10"));
	Is(*this, "Without a pawn", NoCab, EOut::Refused);
	TestTrue("It says why", Text(NoCab).Contains(Game.CannotMove));
	TestEqual("Nobody moved", Game.Moves.Num(), 0);
	return true;
}

// technical-plan.md: 1 unit in data is 1 metre, and Unreal uses centimetres.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugPawnTest, "CabChase.CabDebug.Commands.TeleportMovesOnePawn", Flags)
bool FCabDebugPawnTest::RunTest(const FString&)
{
	FString Why;
	TestFalse("No pawn", CabDebug::TeleportPawn(nullptr, FVector(1, 2, 3), Why));
	TestFalse("It says why", Why.IsEmpty());

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	const FVector Start(0, 0, 50000);
	APawn* Mine = World->SpawnActor<ADefaultPawn>(Start, FRotator::ZeroRotator);
	APawn* Theirs = World->SpawnActor<ADefaultPawn>(Start + FVector(1000, 0, 0), FRotator::ZeroRotator);
	if (TestTrue("Two pawns", Mine && Theirs))
	{
		TestTrue("Moved", CabDebug::TeleportPawn(Mine, FVector(120, -340.5, 1610), Why));
		// Which way north points is not decided in the docs, so only its distance counts here.
		const FVector Place = Mine->GetActorLocation();
		TestEqual("At that place, in centimetres", FVector(Place.X, FMath::Abs(Place.Y), Place.Z), FVector(12000, 34050, 161000));
		TestEqual("The other stays", Theirs->GetActorLocation(), Start + FVector(1000, 0, 0));
	}
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

// technical-plan.md, Packs: the last one wins, the game shows what was overridden, and a broken pack
// is switched off with a plain message.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugDataTest, "CabChase.CabDebug.Commands.ShowWhereDataCameFrom", Flags)
bool FCabDebugDataTest::RunTest(const FString&)
{
	FGame Game;
	const FCabDebugRegistry Registry(Game.Sources());

	const FCabDebugResult Tuning = Registry.Run(TEXT("show_tuning"), INDEX_NONE, { TEXT("flight.climb_ms") });
	Is(*this, "A number that a pack changed", Tuning, EOut::Done);
	for (const TCHAR* Part : { TEXT("flight.climb_ms"), TEXT("31"), TEXT("mypack"), TEXT("game") }) { TestTrue(FString(TEXT("It shows ")) + Part, Text(Tuning).Contains(Part)); }
	Is(*this, "A number that does not exist", Registry.Run(TEXT("show_tuning"), INDEX_NONE, { TEXT("flight.wings") }), EOut::BadValue);

	const FCabDebugResult Packs = Registry.Run(TEXT("show_packs"), INDEX_NONE, {});
	Is(*this, "The packs", Packs, EOut::Done);
	const FString Shown = Text(Packs);
	const int32 Ours = Shown.Find(TEXT("game")), Mine = Shown.Find(TEXT("mypack")), Bad = Shown.Find(TEXT("badpack"));
	TestTrue("In the order they load", Ours != INDEX_NONE && Ours < Mine && Mine < Bad);
	for (const TCHAR* State : { TEXT("<debug.pack.on>"), TEXT("<debug.pack.off>"), TEXT("<debug.pack.broken>") }) { TestTrue(FString(TEXT("It shows ")) + State, Shown.Contains(State)); }
	TestTrue("It shows what is wrong", Shown.Contains(Game.Packs[2].Messages[0]));
	Game.Packs.Reset();
	Is(*this, "No packs at all", Registry.Run(TEXT("show_packs"), INDEX_NONE, {}), EOut::Done);

	Game.ReloadMessages = { TEXT("badpack is switched off") };
	const FCabDebugResult Good = Registry.Run(TEXT("reload"), INDEX_NONE, {});
	Is(*this, "Reloading beside a broken pack", Good, EOut::Done);
	TestTrue("It passes on the message", Text(Good).Contains(Game.ReloadMessages[0]));
	Game.bReloads = false;
	Game.ReloadMessages.Reset();
	Is(*this, "Reloading that failed", Registry.Run(TEXT("reload"), INDEX_NONE, {}), EOut::Refused);
	TestEqual("Read once each time", Game.Reloads, 2);
	return true;
}

// gameplay-systems.md: every control can be remapped. technical-plan.md: it belongs to that player.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugLayoutTest, "CabChase.CabDebug.Commands.LayoutIsThePlayersOwn", Flags)
bool FCabDebugLayoutTest::RunTest(const FString&)
{
	FGame Game;
	const FCabDebugRegistry Registry(Game.Sources());
	const FString First = Text(Registry.Run(TEXT("show_layout"), 0, {})), Second = Text(Registry.Run(TEXT("show_layout"), 1, {}));
	TestTrue("The first player's buttons", First.Contains(TEXT("Boost")) && First.Contains(TEXT("Left Shift")));
	TestTrue("The second player's buttons", Second.Contains(TEXT("Boost")) && Second.Contains(TEXT("Right shoulder")) && Second.Contains(TEXT("P")));
	TestFalse("Not the first player's", Second.Contains(TEXT("Left Shift")));
	Is(*this, "Nobody's buttons", Registry.Run(TEXT("show_layout"), 5, {}), EOut::BadPlayer);
	return true;
}

// technical-plan.md, Speed budget: frame times are in milliseconds.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugFramesTest, "CabChase.CabDebug.Commands.FrameTimesAreHonest", Flags)
bool FCabDebugFramesTest::RunTest(const FString&)
{
	FCabDebugFrameTimes Times(4);
	TestEqual("Nothing yet", Times.Get().Count, 0);
	TestEqual("Nothing yet is not an error", Times.Get().AverageMs, 0.0);
	for (const double Seconds : { 0.100, 0.010, 0.010, 0.010, 0.030 }) { Times.Add(Seconds); }
	TestEqual("Only the last four count", Times.Get().Count, 4);
	TestEqual("Average", Times.Get().AverageMs, 15.0);
	TestEqual("Worst", Times.Get().WorstMs, 30.0);
	for (const double Nonsense : { 0.0, -1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity() }) { Times.Add(Nonsense); }
	TestEqual("Nonsense changes nothing", Times.Get().AverageMs, 15.0);

	FGame Game;
	Game.Frames = Times.Get();
	const FCabDebugRegistry Registry(Game.Sources());
	const FCabDebugResult Shown = Registry.Run(TEXT("show_frame_time"), INDEX_NONE, {});
	Is(*this, "The readout", Shown, EOut::Done);
	TestTrue("It shows both", Text(Shown).Contains(TEXT("15.0")) && Text(Shown).Contains(TEXT("30.0")));
	return true;
}

#endif
