#include "TestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/FileHelper.h"
#include "Serialization/Csv/CsvParser.h"

using EOut = ECabDebugOutcome;

namespace CabDebugTest
{
	struct FMenu
	{
		FGame Game;
		TSharedRef<FCabDebugRegistry> Registry = MakeShared<FCabDebugRegistry>(Game.Sources());
		FCabDebugMenu Menu;
		FCabDebugKeys Keys;
		int32 Owner;

		FMenu(int32 InOwner, const FCabDebugKeys& InKeys) : Menu(Registry, InOwner), Keys(InKeys), Owner(InOwner) {}

		// True if the menu took the press.
		bool Press(const FKey& Key)
		{
			const bool bTaken = Menu.HandleKey(Owner, Key, IE_Pressed);
			Menu.HandleKey(Owner, Key, IE_Released);
			return bTaken;
		}
		void Open()
		{
			for (const FKey& Key : Keys.Open) { Menu.HandleKey(Owner, Key, IE_Pressed); }
			for (const FKey& Key : Keys.Open) { Menu.HandleKey(Owner, Key, IE_Released); }
		}
		FCabDebugRow Here() const
		{
			const TArray<FCabDebugRow> Rows = Menu.Rows();
			return Rows.IsValidIndex(Menu.Selected()) ? Rows[Menu.Selected()] : FCabDebugRow();
		}
		// Goes down the list until it is at the command, or at the player if there is no name.
		bool GoTo(FName Command)
		{
			for (int32 i = 0; i <= Menu.Rows().Num(); ++i)
			{
				if (Here().Command == Command && (Here().Kind == ECabDebugRow::Player) == Command.IsNone()) { return true; }
				Press(Keys.Down);
			}
			return false;
		}
		bool LastWas(EOut Outcome) const { return Menu.LastResult().IsSet() && Menu.LastResult()->Outcome == Outcome; }
	};
}
using namespace CabDebugTest;

// screens.md: everything works with a gamepad alone or a keyboard alone. gameplay-systems.md: the game
// uses every button of the gamepad already, so one button alone may not open the menu.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugDevicesTest, "CabChase.CabDebug.Menu.WorksWithEitherDeviceAlone", Flags)
bool FCabDebugDevicesTest::RunTest(const FString&)
{
	for (const bool bGamepad : { true, false })
	{
		const FString Device = bGamepad ? TEXT("Gamepad: ") : TEXT("Keyboard: ");
		FMenu M(0, bGamepad ? CabDebug::GamepadKeys() : CabDebug::KeyboardKeys());
		const TArray<FKey> Moves = { M.Keys.Up, M.Keys.Down, M.Keys.Left, M.Keys.Right, M.Keys.Accept, M.Keys.Back };
		TestEqual(Device + TEXT("six different keys"), TSet<FKey>(Moves).Num(), 6);
		TArray<FKey> All = Moves;
		All.Append(M.Keys.Open);
		for (const FKey& Key : All) { TestTrue(Device + Key.ToString(), Key.IsValid() && Key.IsGamepadKey() == bGamepad && !Key.IsMouseButton() && !Key.IsAnalog()); }
		if (!TestTrue(Device + TEXT("something opens it"), M.Keys.Open.Num() >= (bGamepad ? 2 : 1))) { continue; }

		if (bGamepad)
		{
			for (const FKey& Key : M.Keys.Open) { TestFalse(Device + TEXT("half of it goes to the game"), M.Press(Key)); }
			TestFalse(Device + TEXT("one after the other is not together"), M.Menu.IsOpen());
		}
		M.Open();
		TestTrue(Device + TEXT("open"), M.Menu.IsOpen());
		TestTrue(Device + TEXT("the list has the player and every command"), M.Menu.Rows().Num() == M.Registry->Commands().Num() + 1);

		const FCabDebugCommand* Teleport = M.Registry->Find(TEXT("teleport"));
		if (!TestTrue(Device + TEXT("found teleport"), M.GoTo(TEXT("teleport")) && Teleport && Teleport->Values.Num() == 3)) { continue; }
		const FCabDebugValueSpec X = Teleport->Values[0];
		M.Press(M.Keys.Accept);
		TestTrue(Device + TEXT("a page of three values"), M.Menu.Rows().Num() == 3 && M.Here().Kind == ECabDebugRow::Value);
		TestEqual(Device + TEXT("nothing has moved yet"), M.Game.Moves.Num(), 0);
		M.Press(M.Keys.Right);
		M.Press(M.Keys.Accept);
		// Far past the end, by holding the key down
		const int32 Many = FMath::Min(100000, FMath::CeilToInt32((X.Max - X.Min) / X.Step) + 2);
		M.Menu.HandleKey(0, M.Keys.Left, IE_Pressed);
		for (int32 i = 0; i < Many; ++i) { M.Menu.HandleKey(0, M.Keys.Left, IE_Repeat); }
		M.Menu.HandleKey(0, M.Keys.Left, IE_Released);
		M.Press(M.Keys.Accept);
		if (TestEqual(Device + TEXT("moved twice"), M.Game.Moves.Num(), 2))
		{
			TestEqual(Device + TEXT("one step right"), M.Game.Moves[0].Value.X, FMath::Min(X.Start + X.Step, X.Max));
			TestEqual(Device + TEXT("stopped at the edge"), M.Game.Moves[1].Value.X, X.Min);
		}
		TestTrue(Device + TEXT("the answer is kept to be shown"), M.LastWas(EOut::Done));
		M.Press(M.Keys.Back);
		TestTrue(Device + TEXT("back to the list"), M.Menu.IsOpen() && M.Menu.Rows().Num() > 3);
		M.Press(M.Keys.Back);
		TestFalse(Device + TEXT("back out"), M.Menu.IsOpen());
	}

	// The key that opens it from the keyboard must not be one the game uses.
	FString File;
	TestTrue("controls.csv can be read", FFileHelper::LoadFileToString(File, *Content(TEXT("controls.csv"))));
	const FCsvParser Csv(File);
	TSet<FString> Used;
	for (const auto& Line : Csv.GetRows())
	{
		TArray<FString> Names;
		if (Line.Num() == 6) { FString(Line[5]).ParseIntoArray(Names, TEXT(" or ")); }
		Used.Append(Names);
	}
	TestTrue("The game uses keys", Used.Contains(TEXT("Space")) && Used.Contains(TEXT("Esc")));
	const TArray<FKey> Open = CabDebug::KeyboardKeys().Open;
	TestFalse("And so has the chase", Used.Contains(TEXT("F2")));
	TestTrue("F2 starts it", CabDebug::IsChaseKey(EKeys::F2));
	TestFalse("F4 is free for a picture", Used.Contains(CabDebug::PictureKey().GetDisplayName(false).ToString()));
	TestTrue("F3 is free for the speedometer", !Used.Contains(TEXT("F3")) && CabDebug::IsStyleKey(EKeys::F3));
	TestTrue("The menu has a key of its own", Open.ContainsByPredicate([&Used](const FKey& Key)
	{
		return !Used.Contains(Key.GetDisplayName(false).ToString()) && Key != EKeys::Escape && Key != EKeys::LeftControl;
	}));
	return true;
}

// technical-plan.md: never assume one player. The menu may not steal input from another, or leave a
// button stuck down in the game.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugInputTest, "CabChase.CabDebug.Menu.TakesOnlyItsOwnersInput", Flags)
bool FCabDebugInputTest::RunTest(const FString&)
{
	FMenu M(1, CabDebug::GamepadKeys());
	if (!TestTrue("Two buttons open it", M.Keys.Open.Num() >= 2)) { return false; }
	const FKey Drift = EKeys::Gamepad_FaceButton_Left;

	TestFalse("Closed, a press goes to the game", M.Press(Drift));
	TestEqual("Closed, so does the stick", M.Menu.FilterAxis(1, 0.7), 0.7);
	for (const FKey& Key : M.Keys.Open) { TestFalse("Another player cannot open it", M.Menu.HandleKey(0, Key, IE_Pressed)); }
	TestFalse("Still closed", M.Menu.IsOpen());
	for (const FKey& Key : M.Keys.Open) { M.Menu.HandleKey(0, Key, IE_Released); }
	M.Menu.HandleKey(0, M.Keys.Open[0], IE_Pressed);
	M.Menu.HandleKey(1, M.Keys.Open[1], IE_Pressed);
	TestFalse("Two players cannot open it together", M.Menu.IsOpen());
	M.Menu.HandleKey(0, M.Keys.Open[0], IE_Released);
	M.Menu.HandleKey(1, M.Keys.Open[1], IE_Released);

	TestFalse("Drift goes down in the game", M.Menu.HandleKey(1, Drift, IE_Pressed));
	M.Open();
	TestTrue("Open", M.Menu.IsOpen());
	TestFalse("Drift comes up in the game too", M.Menu.HandleKey(1, Drift, IE_Released));
	TestTrue("Now a press stays in the menu", M.Press(Drift));
	TestEqual("And the stick", M.Menu.FilterAxis(1, 0.7), 0.0);

	const int32 Row = M.Menu.Selected();
	for (const FKey& Key : { M.Keys.Down, M.Keys.Accept, M.Keys.Back, Drift })
	{
		TestFalse("The other player's press goes to the game", M.Menu.HandleKey(0, Key, IE_Pressed));
		TestFalse("And the release", M.Menu.HandleKey(0, Key, IE_Released));
	}
	TestEqual("And the stick", M.Menu.FilterAxis(0, -0.4), -0.4);
	TestFalse("A device that belongs to nobody", M.Menu.HandleKey(INDEX_NONE, M.Keys.Down, IE_Pressed));
	TestTrue("None of it changed the menu", M.Menu.IsOpen() && M.Menu.Selected() == Row && !M.Menu.LastResult().IsSet());

	TestTrue("Back closes it", M.Menu.HandleKey(1, M.Keys.Back, IE_Pressed));
	TestFalse("Closed again", M.Menu.IsOpen());
	TestTrue("Its release does not reach the game", M.Menu.HandleKey(1, M.Keys.Back, IE_Released));
	TestFalse("The next press does", M.Press(M.Keys.Back));
	return true;
}

// The task of step 2.1: commands act on one chosen player.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugTargetTest, "CabChase.CabDebug.Menu.ActsOnTheChosenPlayer", Flags)
bool FCabDebugTargetTest::RunTest(const FString&)
{
	FMenu M(1, CabDebug::KeyboardKeys());
	M.Open();
	TestEqual("The owner to begin with", M.Menu.Target(), 1);
	if (!TestTrue("There is a row for the player", M.GoTo(NAME_None))) { return false; }
	M.Press(M.Keys.Left);
	TestEqual("The other player", M.Menu.Target(), 0);
	TestFalse("Choosing a player does not hand over the menu", M.Menu.HandleKey(0, M.Keys.Down, IE_Pressed));
	TestTrue("Teleport", M.GoTo(TEXT("teleport")));
	M.Press(M.Keys.Accept);
	M.Press(M.Keys.Accept);
	TestTrue("Moves the other player only", M.Game.Moves.Num() == 1 && M.Game.Moves[0].Key == 0);

	// Somebody who has left must not be swapped for somebody else.
	M.Game.Players = { 1 };
	M.Press(M.Keys.Accept);
	TestTrue("The chosen player has left", M.LastWas(EOut::BadPlayer));
	TestEqual("Nobody moved", M.Game.Moves.Num(), 1);
	return true;
}

// The task of step 2.1: "not built yet" does nothing. Commands and choices can go while the menu is open.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugChangesTest, "CabChase.CabDebug.Menu.CopesWithWhatIsMissing", Flags)
bool FCabDebugChangesTest::RunTest(const FString&)
{
	FMenu M(0, CabDebug::KeyboardKeys());
	M.Open();
	if (!TestTrue("Heat is listed", M.GoTo(TEXT("set_heat")))) { return false; }
	TestTrue("As not built yet", M.Here().Text.Contains(TEXT("<debug.not_built>")));
	M.Press(M.Keys.Accept);
	TestTrue("It does nothing, and says so", M.LastWas(EOut::NotBuilt) && M.Here().Kind == ECabDebugRow::Command);

	TestTrue("Tuning", M.GoTo(TEXT("show_tuning")));
	M.Press(M.Keys.Accept);
	M.Press(M.Keys.Right);
	M.Press(M.Keys.Accept);
	TestTrue("The second number of the list", M.LastWas(EOut::Done) && Text(*M.Menu.LastResult()).Contains(TEXT("mypack")));
	M.Game.Tuning.Reset();
	M.Press(M.Keys.Right);
	M.Press(M.Keys.Accept);
	TestTrue("The data was reloaded without it", M.LastWas(EOut::BadValue));
	M.Press(M.Keys.Back);

	int32 Runs = 0;
	FCabDebugCommand Wash;
	Wash.Id = TEXT("wash_cab");
	Wash.Word = TEXT("debug.wash_cab");
	Wash.Values.AddDefaulted_GetRef().Max = 5;
	Wash.Values[0].Word = TEXT("debug.value.soap");
	Wash.Run = [&Runs](int32, const TArray<FCabDebugValue>&) { ++Runs; return FCabDebugResult{ EOut::Done, { TEXT("Clean") } }; };
	FString Why;
	TestTrue("Added while open", M.Registry->Add(Wash, Why));
	TestTrue("It is in the list", M.GoTo(TEXT("wash_cab")));
	M.Press(M.Keys.Accept);
	M.Registry->Remove(TEXT("wash_cab"));
	M.Press(M.Keys.Accept);
	TestEqual("Removed while its page was open, so it does not run", Runs, 0);
	TestTrue("The menu still stands somewhere", M.Menu.Rows().IsValidIndex(M.Menu.Selected()));
	return true;
}

#endif
