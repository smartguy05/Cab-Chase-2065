#include "InputTestTools.h"
#include "CabLayout.h"
#include "HAL/FileManager.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace CabInputTest;

// gameplay-systems.md: "Every control can be remapped, on both controller and keyboard."
CAB_INPUT_TEST(FCabInputRemapAllTest, "Remap.EveryActionToEveryKindOfButton")
bool FCabInputRemapAllTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }

	const TArray<FCabButton> Targets[] = {
		{ // Every button and direction that a standard gamepad has. No others may be needed
			{ EKeys::Gamepad_FaceButton_Bottom }, { EKeys::Gamepad_FaceButton_Right }, { EKeys::Gamepad_FaceButton_Left }, { EKeys::Gamepad_FaceButton_Top },
			{ EKeys::Gamepad_LeftShoulder }, { EKeys::Gamepad_RightShoulder }, { EKeys::Gamepad_LeftTriggerAxis, 1 }, { EKeys::Gamepad_RightTriggerAxis, 1 },
			{ EKeys::Gamepad_LeftThumbstick }, { EKeys::Gamepad_RightThumbstick }, { EKeys::Gamepad_Special_Left }, { EKeys::Gamepad_Special_Right },
			{ EKeys::Gamepad_DPad_Up }, { EKeys::Gamepad_DPad_Down }, { EKeys::Gamepad_DPad_Left }, { EKeys::Gamepad_DPad_Right },
			{ EKeys::Gamepad_LeftX, -1 }, { EKeys::Gamepad_LeftX, 1 }, { EKeys::Gamepad_LeftY, -1 }, { EKeys::Gamepad_LeftY, 1 },
			{ EKeys::Gamepad_RightX, -1 }, { EKeys::Gamepad_RightX, 1 }, { EKeys::Gamepad_RightY, -1 }, { EKeys::Gamepad_RightY, 1 } },
		{ { EKeys::J }, { EKeys::Enter }, { EKeys::Up }, { EKeys::NumPadZero }, { EKeys::F5 }, { EKeys::RightControl },
			{ EKeys::LeftMouseButton }, { EKeys::MiddleMouseButton }, { EKeys::ThumbMouseButton }, { EKeys::ThumbMouseButton2 }, { EKeys::MouseScrollUp }, { EKeys::MouseScrollDown } },
	};
	int32 Tried = 0;
	for (ECabDevice Device : BothDevices)
	{
		const FCabLayout Start = FCabLayout::Default(Controls, Device);
		TestTrue(FString::Printf(TEXT("The defaults are sound on a %s"), DeviceName(Device)), Start.IsSound(Controls, Device));
		TestEqual(TEXT("The dead zone starts at the number in the tuning"), Start.DeadZone, Controls.Tuning().DeadZone);
		TestEqual(TEXT("Only a gamepad starts upside down"), Start.bInvertClimb, Device == ECabDevice::Gamepad);
		for (const FCabSlot& Slot : Controls.Slots(Device))
		{
			for (const FCabButton& Button : Targets[(int32)Device])
			{
				FCabLayout Layout = Start;
				const bool bDone = CabRemap::Apply(Controls, Device, Layout, Slot, Button, true);
				++Tried;
				if (!bDone || !(Layout.Buttons.FindRef(Slot) == Button) || !Layout.IsSound(Controls, Device))
				{
					AddError(FString::Printf(TEXT("%s could not be moved to %s, or it left a clash or an action without a button"), *SlotText(Slot), *Button.ToText()));
				}
			}
		}
	}
	TestEqual(TEXT("Everything was tried"), Tried, 28 * 24 + 29 * 12);
	return true;
}

// "The remapping screen warns about clashes." text.csv, set.remap_clash: "Swap them?"
CAB_INPUT_TEST(FCabInputClashTest, "Remap.ClashesAreFoundAndSwapped")
bool FCabInputClashTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabButton Click{ EKeys::Gamepad_LeftThumbstick }, X{ EKeys::Gamepad_FaceButton_Left }, Y{ EKeys::Gamepad_FaceButton_Top }, Up{ EKeys::Gamepad_DPad_Up };
	const FCabLayout Start = FCabLayout::Default(Controls, ECabDevice::Gamepad);

	struct FCase { const TCHAR* What; FCabSlot Slot; FCabButton Button; TArray<FCabSlot> Clashes; };
	const FCase Cases[] = {
		{ TEXT("Its own button"), { "boost" }, Click, {} },
		{ TEXT("Somebody else's"), { "boost" }, X, { { "drift" } } },
		{ TEXT("A button with a tap and a hold"), { "boost" }, Y, { { "headlights" }, { "go_dark" } } },
		{ TEXT("A tap onto another pair"), { "headlights" }, Up, { { "gps" }, { "roof_light" } } },
		{ TEXT("Half of the pair onto a button"), { "headlights" }, Click, { { "boost" } } },
		{ TEXT("Another direction of the same action"), { "steer", ECabPart::Left }, { EKeys::Gamepad_LeftX, 1 }, { { "steer", ECabPart::Right } } },
	};
	for (const FCase& Case : Cases)
	{
		const FCabRemapCheck Check = CabRemap::Check(Controls, ECabDevice::Gamepad, Start, Case.Slot, Case.Button);
		TestEqual(FString(Case.What) + TEXT(": answer"), (int32)Check.Answer, (int32)(Case.Clashes.IsEmpty() ? FCabRemapCheck::Free : FCabRemapCheck::Clash));
		TestEqual(FString(Case.What) + TEXT(": how many clash"), Check.Clashes.Num(), Case.Clashes.Num());
		for (const FCabSlot& Slot : Case.Clashes) { TestTrue(FString(Case.What) + TEXT(": names ") + SlotText(Slot), Check.Clashes.Contains(Slot)); }

		FCabLayout Layout = Start;
		TestEqual(FString(Case.What) + TEXT(": without a yes, only a free button changes"),
			CabRemap::Apply(Controls, ECabDevice::Gamepad, Layout, Case.Slot, Case.Button, false), Case.Clashes.IsEmpty());
		TestTrue(FString(Case.What) + TEXT(": and nothing else did"), Layout == Start);
	}

	// Everything on both buttons changes places, so the pair stays together and nothing is lost.
	FCabLayout Layout = Start;
	TestTrue(TEXT("Boost swaps with the pair on Y"), CabRemap::Apply(Controls, ECabDevice::Gamepad, Layout, { "boost" }, Y, true));
	TestTrue(TEXT("Boost is on Y, and both others on the left stick"), Layout.Buttons.FindRef({ "boost" }) == Y
		&& Layout.Buttons.FindRef({ "headlights" }) == Click && Layout.Buttons.FindRef({ "go_dark" }) == Click);
	TestTrue(TEXT("Swapping back gives the defaults"), CabRemap::Apply(Controls, ECabDevice::Gamepad, Layout, { "headlights" }, Y, true) && Layout == Start);
	return true;
}

// What must never be possible, so that pause always works and no action is stuck on something that cannot be pressed.
CAB_INPUT_TEST(FCabInputRefusedTest, "Remap.UnsuitableButtonsAreRefused")
bool FCabInputRefusedTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabSlot LookLeft{ "look", ECabPart::Left };
	struct FCase { const TCHAR* What; ECabDevice Device; FCabSlot Slot; FCabButton Button; FCabRemapCheck::EAnswer Answer; };
	const FCase Cases[] = {
		{ TEXT("Esc belongs to pause"), ECabDevice::Keyboard, { "boost" }, { EKeys::Escape }, FCabRemapCheck::Refused },
		{ TEXT("Right click cannot change places with mouse movement"), ECabDevice::Keyboard, LookLeft, { EKeys::RightMouseButton }, FCabRemapCheck::Clash },
		{ TEXT("Mouse movement cannot boost"), ECabDevice::Keyboard, { "boost" }, { EKeys::MouseX, 1 }, FCabRemapCheck::Refused },
		{ TEXT("A key is not on a gamepad"), ECabDevice::Gamepad, { "boost" }, { EKeys::J }, FCabRemapCheck::Refused },
		{ TEXT("A gamepad button is not on a keyboard"), ECabDevice::Keyboard, { "boost" }, { EKeys::Gamepad_FaceButton_Left }, FCabRemapCheck::Refused },
		{ TEXT("No button at all"), ECabDevice::Keyboard, { "boost" }, {}, FCabRemapCheck::Refused },
		{ TEXT("An action that does not exist"), ECabDevice::Keyboard, { "fly_to_the_moon" }, { EKeys::J }, FCabRemapCheck::Refused },
		{ TEXT("Looking would push the horn onto the mouse"), ECabDevice::Keyboard, LookLeft, { EKeys::H }, FCabRemapCheck::Clash },
		{ TEXT("Pause would push the horn onto Esc"), ECabDevice::Keyboard, { "pause" }, { EKeys::H }, FCabRemapCheck::Clash },
	};
	for (const FCase& Case : Cases)
	{
		const FCabLayout Start = FCabLayout::Default(Controls, Case.Device);
		FCabLayout Layout = Start;
		const FCabRemapCheck Check = CabRemap::Check(Controls, Case.Device, Layout, Case.Slot, Case.Button);
		TestEqual(Case.What, (int32)Check.Answer, (int32)Case.Answer);
		TestFalse(FString(Case.What) + TEXT(": no swap is offered"), Check.bCanSwap);
		TestFalse(FString(Case.What) + TEXT(": even when asked to"), CabRemap::Apply(Controls, Case.Device, Layout, Case.Slot, Case.Button, true));
		TestTrue(FString(Case.What) + TEXT(": nothing changed"), Layout == Start);
	}

	// Looking can move to keys and back to the mouse.
	FCabLayout Layout = FCabLayout::Default(Controls, ECabDevice::Keyboard);
	TestTrue(TEXT("Look left on J"), CabRemap::Apply(Controls, ECabDevice::Keyboard, Layout, LookLeft, { EKeys::J }, false));
	TestTrue(TEXT("Back on the mouse"), CabRemap::Apply(Controls, ECabDevice::Keyboard, Layout, LookLeft, { EKeys::MouseX, -1 }, false));
	return true;
}

// "Saves separate layouts for each device, and can reset to these defaults." CLAUDE.md: never assume a single player.
// technical-plan.md, "Saves": settings and controls are stored separately for each computer.
CAB_INPUT_TEST(FCabInputSettingsTest, "Settings.EachPlayerAndDeviceIsKeptApart")
bool FCabInputSettingsTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabLayout Gamepad = FCabLayout::Default(Controls, ECabDevice::Gamepad), Keyboard = FCabLayout::Default(Controls, ECabDevice::Keyboard);
	const FCabSlot Boost{ "boost" };

	FCabControlSettings Settings(Controls);
	TestTrue(TEXT("A new player has the defaults"), Settings.Player(1).Gamepad == Gamepad && Settings.Player(1).Keyboard == Keyboard);
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Settings.Player(1).Gamepad, Boost, { EKeys::Gamepad_LeftTriggerAxis, 1 }, true);
	Settings.Player(1).Gamepad.bInvertClimb = false;
	Settings.Player(1).Gamepad.DeadZone = 0.03f;
	CabRemap::Apply(Controls, ECabDevice::Keyboard, Settings.Player(1).Keyboard, Boost, { EKeys::ThumbMouseButton }, false);
	Settings.Player(1).Keyboard.Toggled.Add("drift");
	Settings.Player(1).Keyboard.bMouseFlies = false;
	Settings.Player(1).Keyboard.MouseSpeed = 0.5f;
	const FCabPlayerControls Changed = Settings.Player(1);
	TestFalse(TEXT("The gamepad changed"), Changed.Gamepad == Gamepad);
	TestFalse(TEXT("The keyboard changed"), Changed.Keyboard == Keyboard);
	TestTrue(TEXT("The first player did not"), Settings.Player(0).Gamepad == Gamepad && Settings.Player(0).Keyboard == Keyboard);

	// Through a real file and back.
	const FString Path = FPaths::ProjectSavedDir() / TEXT("InputTest") / TEXT("controls.json");
	FString Message;
	TestTrue(TEXT("Saved"), Settings.Save(Path, Message));
	FCabControlSettings Loaded(Controls);
	TestTrue(TEXT("Loaded"), Loaded.Load(Path, Message));
	TestTrue(TEXT("The second player's choices came back"), Loaded.Player(1).Gamepad == Changed.Gamepad && Loaded.Player(1).Keyboard == Changed.Keyboard);
	TestTrue(TEXT("And the first player's"), Loaded.Player(0).Gamepad == Gamepad && Loaded.Player(0).Keyboard == Keyboard);

	// Reset is for one device of one player.
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Loaded.Player(0).Gamepad, Boost, { EKeys::Gamepad_FaceButton_Left }, true);
	Loaded.Reset(1, ECabDevice::Gamepad);
	TestTrue(TEXT("Reset: buttons, dead zone and the rest"), Loaded.Player(1).Gamepad == Gamepad);
	TestTrue(TEXT("Reset leaves the other device"), Loaded.Player(1).Keyboard == Changed.Keyboard);
	TestFalse(TEXT("Reset leaves the other player"), Loaded.Player(0).Gamepad == Gamepad);
	IFileManager::Get().DeleteDirectory(*FPaths::GetPath(Path), false, true);

	// A file cannot be written inside a file.
	const FString Impossible = FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath()) / TEXT("controls.json");
	Message.Empty();
	TestFalse(TEXT("A failed save says so"), Settings.Save(Impossible, Message));
	TestEqual(TEXT("In plain words"), Message, Controls.Word(TEXT("problem.controls_save")));
	TestFalse(TEXT("And the words exist"), Message.IsEmpty());
	TestFalse(TEXT("There is a place for the file"), FCabControlSettings::DefaultPath().IsEmpty());
	TestFalse(TEXT("Apart from the game saves"), FCabControlSettings::DefaultPath().Contains(TEXT("SaveGames")));
	return true;
}

// A damaged settings file gives the defaults and a plain message. It never crashes, and never leaves an action without a button.
CAB_INPUT_TEST(FCabInputDamagedTest, "Settings.ADamagedFileGivesTheDefaults")
bool FCabInputDamagedTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabLayout Gamepad = FCabLayout::Default(Controls, ECabDevice::Gamepad), Keyboard = FCabLayout::Default(Controls, ECabDevice::Keyboard);
	auto File = [](const TCHAR* Player, const TCHAR* Layout) { return FString::Printf(TEXT("{\"version\":1,\"players\":{\"%s\":{\"gamepad\":{%s}}}}"), Player, Layout); };
	const FString Good = File(TEXT("0"), TEXT("\"buttons\":{\"boost\":\"Gamepad_FaceButton_Left\",\"drift\":\"Gamepad_FaceButton_Bottom\"},\"dead_zone\":0.03"));

	struct FCase { const TCHAR* What; FString Text; };
	const FCase Cases[] = {
		{ TEXT("Empty"), TEXT("") },
		{ TEXT("Cut short"), Good.Left(Good.Len() / 2) },
		{ TEXT("Not JSON"), TEXT("\x01\x02 rubbish") },
		{ TEXT("A list"), TEXT("[]") },
		{ TEXT("Players are not a group"), TEXT("{\"version\":1,\"players\":7}") },
		{ TEXT("No version"), TEXT("{\"players\":{}}") },
		{ TEXT("A player below nought"), File(TEXT("-1"), TEXT("")) },
		{ TEXT("A player who is not a number"), File(TEXT("me"), TEXT("")) },
		{ TEXT("Buttons are a list"), File(TEXT("0"), TEXT("\"buttons\":[1]")) },
		{ TEXT("An unknown button"), File(TEXT("0"), TEXT("\"buttons\":{\"boost\":\"Banana\"}")) },
		{ TEXT("A button that is a number"), File(TEXT("0"), TEXT("\"buttons\":{\"boost\":4}")) },
		{ TEXT("A key for a gamepad"), File(TEXT("0"), TEXT("\"buttons\":{\"boost\":\"SpaceBar\"}")) },
		{ TEXT("A dead zone that covers the stick"), File(TEXT("0"), TEXT("\"dead_zone\":1")) },
		{ TEXT("A dead zone below nought"), File(TEXT("0"), TEXT("\"dead_zone\":-0.1")) },
		{ TEXT("A dead zone too big for any number"), File(TEXT("0"), TEXT("\"dead_zone\":1e999")) },
		{ TEXT("A toggle that is a number"), File(TEXT("0"), TEXT("\"toggled\":[4]")) },
		{ TEXT("A mouse that stands still"), File(TEXT("0"), TEXT("\"mouse_speed\":0")) },
		{ TEXT("Neither on nor off"), File(TEXT("0"), TEXT("\"mouse_flies\":1")) },
		{ TEXT("The wrong kind of answer"), File(TEXT("0"), TEXT("\"invert_climb\":\"maybe\"")) },
	};
	for (const FCase& Case : Cases)
	{
		FCabControlSettings Settings(Controls);
		Settings.Player(1).Gamepad.bInvertClimb = false;
		FString Message;
		TestFalse(FString(Case.What) + TEXT(" is damage"), Settings.FromText(Case.Text, Message));
		TestEqual(FString(Case.What) + TEXT(": the player is told"), Message, Controls.Word(TEXT("problem.controls")));
		TestFalse(FString(Case.What) + TEXT(": in real words"), Message.IsEmpty());
		TestTrue(FString(Case.What) + TEXT(": everybody has the defaults"), Settings.Player(0).Gamepad == Gamepad
			&& Settings.Player(0).Keyboard == Keyboard && Settings.Player(1).Gamepad == Gamepad);
	}

	// Not damage: a file from before an action was added, and one that mentions an action whose pack has gone.
	FCabControlSettings Settings(Controls);
	FString Message;
	TestTrue(TEXT("A file with only some actions"), Settings.FromText(Good, Message));
	TestTrue(TEXT("Its choices are used"), Settings.Player(0).Gamepad.Buttons.FindRef({ "boost" }) == FCabButton{ EKeys::Gamepad_FaceButton_Left }
		&& Settings.Player(0).Gamepad.DeadZone == 0.03f);
	TestTrue(TEXT("The rest are the defaults"), Settings.Player(0).Gamepad.IsSound(Controls, ECabDevice::Gamepad) && Settings.Player(0).Keyboard == Keyboard);
	Settings.FromText(File(TEXT("0"), TEXT("\"buttons\":{\"boost\":\"Gamepad_FaceButton_Left\"}")), Message);
	TestTrue(TEXT("A missing action whose default is taken never leaves a clash"), Settings.Player(0).Gamepad.IsSound(Controls, ECabDevice::Gamepad));
	TestTrue(TEXT("An unknown action is left out"), Settings.FromText(File(TEXT("0"), TEXT("\"buttons\":{\"fly_to_the_moon\":\"Gamepad_FaceButton_Left\"}")), Message)
		&& Settings.Player(0).Gamepad == Gamepad);
	Message.Empty();
	TestTrue(TEXT("No file yet is not damage"), Settings.Load(FPaths::ProjectSavedDir() / TEXT("InputTest/none.json"), Message) && Message.IsEmpty());
	return true;
}

// An update of the game, or a pack that comes or goes, may change every rule that a choice depends on. technical-plan.md: a pack
// "never stops the game from starting", so it must not cost everybody their buttons either.
CAB_INPUT_TEST(FCabInputNewRulesTest, "Settings.ChoicesOutliveNewControls")
bool FCabInputNewRulesTest::RunTest(const FString&)
{
	FCabControls Old;
	if (!Load(*this, Old)) { return false; }
	FString Csv = Content(TEXT("controls.csv")), Problem, Message;
	const TCHAR* Changes[][2] = {
		{ TEXT("Hold,Y,Hold,C"), TEXT("Hold,D-pad down,Hold,C") }, // Go dark leaves the headlights, and joins the assist
		{ TEXT("Press,D-pad down,"), TEXT("Tap,D-pad down,") },
		{ TEXT("Hold,X,Hold,Q"), TEXT("Hold,X,Press,Q") },         // Drift is no longer held
	};
	for (const auto& Change : Changes)
	{
		TestTrue(FString(Change[0]) + TEXT(" is in the file"), Csv.Contains(Change[0]));
		Csv = Csv.Replace(Change[0], Change[1]);
	}
	FCabInputTuning Smaller = Numbers();
	Smaller.DeadZoneMost = 0.1f;
	FCabControls New;
	if (!TestTrue(TEXT("The new controls work"), FCabControls::Read(Csv, Words(), Smaller, New, Problem))) { AddError(Problem); return false; }

	FCabControlSettings Before(Old);
	for (int32 Player : { 0, 1 })
	{
		FCabPlayerControls& Mine = Before.Player(Player);
		Mine.Gamepad.DeadZone = 0.3f;
		Mine.Gamepad.bInvertClimb = false;
		Mine.Keyboard.Toggled = { "drift", "brake" };
	}
	const FCabSlot Boost{ "boost" }, Horn{ "horn" };
	const FCabButton LeftShoulder{ EKeys::Gamepad_LeftShoulder }, J{ EKeys::J };
	CabRemap::Apply(Old, ECabDevice::Gamepad, Before.Player(1).Gamepad, Boost, LeftShoulder, true);
	CabRemap::Apply(Old, ECabDevice::Keyboard, Before.Player(1).Keyboard, Horn, J, false);

	FCabControlSettings After(New);
	TestTrue(TEXT("New controls are not damage"), After.FromText(Before.ToText(), Message) && Message.IsEmpty());
	for (int32 Player : { 0, 1 })
	{
		const FCabPlayerControls& Mine = After.Player(Player);
		TestTrue(TEXT("Nothing clashes"), Mine.Gamepad.IsSound(New, ECabDevice::Gamepad) && Mine.Keyboard.IsSound(New, ECabDevice::Keyboard));
		TestTrue(TEXT("Who no longer fits gets the new default"), Mine.Gamepad.Buttons.FindRef({ "go_dark" }) == FCabButton{ EKeys::Gamepad_DPad_Down }
			&& Mine.Gamepad.Buttons.FindRef({ "headlights" }) == FCabButton{ EKeys::Gamepad_FaceButton_Top });
		TestEqual(TEXT("The dead zone goes down to the new limit"), Mine.Gamepad.DeadZone, 0.1f);
		TestTrue(TEXT("Only the toggle that still applies stays"), Mine.Keyboard.Toggled.Num() == 1 && Mine.Keyboard.Toggled.Contains("brake"));
		TestTrue(TEXT("The rest is kept"), !Mine.Gamepad.bInvertClimb);
	}
	TestTrue(TEXT("So are the second player's own buttons"), After.Player(1).Gamepad.Buttons.FindRef(Boost) == LeftShoulder
		&& After.Player(1).Keyboard.Buttons.FindRef(Horn) == J);

	// Going dark has a button to itself and boost is new, so there are more actions than buttons. Only this gamepad starts again
	const FString Text = Before.ToText(), Split = TEXT("\"go_dark\": \"Gamepad_FaceButton_Top\"");
	TestTrue(TEXT("The button is in the file"), Text.Contains(Split));
	FCabControlSettings Full(Old);
	TestTrue(TEXT("Too few buttons is not damage"), Full.FromText(Text.Replace(*Split, TEXT("\"go_dark\": \"Gamepad_FaceButton_Bottom\"")).Replace(TEXT("\"boost\""), TEXT("\"old_boost\"")), Message));
	TestTrue(TEXT("The gamepad has the default buttons"), Full.Player(0).Gamepad.Buttons.OrderIndependentCompareEqual(FCabLayout::Default(Old, ECabDevice::Gamepad).Buttons));
	TestTrue(TEXT("The other choices are kept"), !Full.Player(0).Gamepad.bInvertClimb && Full.Player(1).Keyboard.Buttons.FindRef(Horn) == J);
	return true;
}

#endif
