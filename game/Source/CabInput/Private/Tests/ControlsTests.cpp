#include "InputTestTools.h"
#include "CabPlayerInput.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace CabInputTest;

// gameplay-systems.md, the table under "Flying": the actions and what they start on.
CAB_INPUT_TEST(FCabInputDefaultsTest, "Controls.DefaultsMatchTheTable")
bool FCabInputDefaultsTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }

	struct FCase { FCabSlot Slot; FCabButton Gamepad; FCabButton Keyboard; };
	const FCase Cases[] = {
		{ { "steer", ECabPart::Left }, { EKeys::Gamepad_LeftX, -1 }, { EKeys::A } },
		{ { "steer", ECabPart::Right }, { EKeys::Gamepad_LeftX, 1 }, { EKeys::D } },
		{ { "climb", ECabPart::Up }, { EKeys::Gamepad_RightTriggerAxis, 1 }, { EKeys::SpaceBar } },
		{ { "climb", ECabPart::Down }, { EKeys::Gamepad_LeftTriggerAxis, 1 }, { EKeys::LeftControl } },
		{ { "look", ECabPart::Left }, { EKeys::Gamepad_RightX, -1 }, { EKeys::MouseX, -1 } },
		{ { "look", ECabPart::Right }, { EKeys::Gamepad_RightX, 1 }, { EKeys::MouseX, 1 } },
		{ { "look", ECabPart::Up }, { EKeys::Gamepad_RightY, 1 }, { EKeys::MouseY, 1 } },
		{ { "look", ECabPart::Down }, { EKeys::Gamepad_RightY, -1 }, { EKeys::MouseY, -1 } },
		{ { "free_look" }, {}, { EKeys::RightMouseButton } }, // A gamepad looks around with a stick
		{ { "accelerate" }, { EKeys::Gamepad_LeftY, 1 }, { EKeys::W } },
		{ { "brake" }, { EKeys::Gamepad_LeftY, -1 }, { EKeys::S } },
		{ { "boost" }, { EKeys::Gamepad_LeftThumbstick }, { EKeys::LeftShift } },
		{ { "hard_drop" }, { EKeys::Gamepad_FaceButton_Right }, { EKeys::F } },
		{ { "tilt", ECabPart::Left }, { EKeys::Gamepad_LeftShoulder }, { EKeys::V } },
		{ { "tilt", ECabPart::Right }, { EKeys::Gamepad_RightShoulder }, { EKeys::B } },
		{ { "drift" }, { EKeys::Gamepad_FaceButton_Left }, { EKeys::Q } },
		{ { "headlights" }, { EKeys::Gamepad_FaceButton_Top }, { EKeys::L } },
		{ { "go_dark" }, { EKeys::Gamepad_FaceButton_Top }, { EKeys::C } },
		{ { "accessory_1" }, { EKeys::Gamepad_DPad_Left }, { EKeys::One } },
		{ { "accessory_2" }, { EKeys::Gamepad_DPad_Right }, { EKeys::Two } },
		{ { "assist" }, { EKeys::Gamepad_DPad_Down }, { EKeys::E } },
		{ { "radio", ECabPart::Left }, { EKeys::Gamepad_DPad_Left }, { EKeys::Z } },
		{ { "radio", ECabPart::Right }, { EKeys::Gamepad_DPad_Right }, { EKeys::X } },
		{ { "gps" }, { EKeys::Gamepad_DPad_Up }, { EKeys::G } },
		{ { "roof_light" }, { EKeys::Gamepad_DPad_Up }, { EKeys::T } },
		{ { "horn" }, { EKeys::Gamepad_FaceButton_Bottom }, { EKeys::H } },
		{ { "look_behind" }, { EKeys::Gamepad_RightThumbstick }, { EKeys::R } },
		{ { "city_map" }, { EKeys::Gamepad_Special_Left }, { EKeys::M } },
		{ { "pause" }, { EKeys::Gamepad_Special_Right }, { EKeys::Escape } },
	};
	TestEqual(TEXT("Number of slots"), Controls.Slots().Num(), (int32)UE_ARRAY_COUNT(Cases));
	for (const FCase& Case : Cases)
	{
		TestTrue(SlotText(Case.Slot) + TEXT(" is a slot"), Controls.Slots().Contains(Case.Slot));
		TestEqual(SlotText(Case.Slot) + TEXT(" needs a gamepad button"), Controls.Slots(ECabDevice::Gamepad).Contains(Case.Slot), Case.Gamepad.IsValid());
		TestTrue(SlotText(Case.Slot) + TEXT(" on a gamepad"), Controls.DefaultButton(ECabDevice::Gamepad, Case.Slot) == Case.Gamepad);
		TestTrue(SlotText(Case.Slot) + TEXT(" on a keyboard"), Controls.DefaultButton(ECabDevice::Keyboard, Case.Slot) == Case.Keyboard);
	}

	// Only the pairs in the table share a button, and only on a gamepad.
	TestTrue(TEXT("Headlights and go dark share"), Controls.MayShare(ECabDevice::Gamepad, { "headlights" }, { "go_dark" }));
	TestTrue(TEXT("Roof light and GPS share, either way round"), Controls.MayShare(ECabDevice::Gamepad, { "roof_light" }, { "gps" }));
	TestTrue(TEXT("A tap changes the station, and holding it uses an accessory"), Controls.MayShare(ECabDevice::Gamepad, { "radio", ECabPart::Left }, { "accessory_1" })
		&& Controls.MayShare(ECabDevice::Gamepad, { "radio", ECabPart::Right }, { "accessory_2" }));
	TestFalse(TEXT("Not on a keyboard"), Controls.MayShare(ECabDevice::Keyboard, { "headlights" }, { "go_dark" }));
	TestFalse(TEXT("Not a tap with somebody else's hold"), Controls.MayShare(ECabDevice::Gamepad, { "headlights" }, { "accelerate" }));

	// "Holds can be changed to toggles."
	TArray<FString> CanToggle;
	for (const FCabAction& Action : Controls.Actions())
	{
		if (Action.bCanToggle) { CanToggle.Add(Action.Id.ToString()); }
	}
	TestEqual(TEXT("Holds"), FString::Join(CanToggle, TEXT(" ")), FString(TEXT("free_look accelerate brake boost drift go_dark look_behind")));
	return true;
}

// technical-plan.md, "Rules": a broken file is reported by name. A pack may bring one, so nothing may crash.
CAB_INPUT_TEST(FCabInputBadControlsTest, "Controls.ABrokenFileIsRefused")
bool FCabInputBadControlsTest::RunTest(const FString&)
{
	const FString Good = Content(TEXT("controls.csv")).Replace(TEXT("\r\n"), TEXT("\n"));
	const TMap<FString, FString> AllWords = Words();
	const FString BoostRow = TEXT("boost,Boost,Hold,Left stick,Hold,Left Shift\n");
	if (!TestTrue(TEXT("The row used here is still in the file"), Good.Contains(BoostRow))) { return false; }

	FCabControls Kept;
	FString Problem;
	TestTrue(TEXT("Windows line ends and a byte order mark are fine"),
		FCabControls::Read(TEXT("\xFEFF") + Good.Replace(TEXT("\n"), TEXT("\r\n")), AllWords, Numbers(), Kept, Problem));
	const int32 Before = Kept.Slots().Num();
	TestTrue(TEXT("Something was read"), Before > 0);

	struct FCase { const TCHAR* What; const TCHAR* Row; const TCHAR* Names; };
	const FCase Cases[] = {
		{ TEXT("An unknown button"), TEXT("boost,Boost,Hold,Banana,Hold,Left Shift\n"), TEXT("boost") },
		{ TEXT("A keyboard key for the gamepad"), TEXT("boost,Boost,Hold,Left Shift,Hold,Left Shift\n"), TEXT("boost") },
		{ TEXT("No button"), TEXT("boost,Boost,Hold,,Hold,Left Shift\n"), TEXT("boost") },
		{ TEXT("An unknown way to press"), TEXT("boost,Boost,Lick,A,Press,Left Shift\n"), TEXT("boost") },
		{ TEXT("Too few columns"), TEXT("boost,Boost\n"), TEXT("boost") },
		{ TEXT("No name"), TEXT("boost,,Press,A,Press,Left Shift\n"), TEXT("boost") },
		{ TEXT("The same action twice"), TEXT("boost,Boost,Hold,A,Hold,Left Shift\nboost,Boost,Hold,Left stick,Hold,Left Shift\n"), TEXT("boost") },
		{ TEXT("An action that a gamepad cannot do without"), TEXT("boost,Boost,None,,Press,Left Shift\n"), TEXT("boost") },
		{ TEXT("Two presses on one button"), TEXT("boost,Boost,Hold,B,Hold,Left Shift\n"), TEXT("boost") },
	};
	for (const FCase& Case : Cases)
	{
		Problem.Empty();
		TestFalse(Case.What, FCabControls::Read(Good.Replace(*BoostRow, Case.Row), AllWords, Numbers(), Kept, Problem));
		TestTrue(FString::Printf(TEXT("%s: the problem names the action, not \"%s\""), Case.What, *Problem), Problem.Contains(Case.Names));
	}
	const FString NoPause = Good.Replace(TEXT("pause,Pause,Press,Menu,Press,Esc"), TEXT(""));
	Problem.Empty();
	TestFalse(TEXT("Without pause nobody could reach the menu"), FCabControls::Read(NoPause, AllWords, Numbers(), Kept, Problem));
	TestTrue(TEXT("It says that pause is missing"), Problem.Contains(TEXT("pause")));
	TestFalse(TEXT("An empty file"), FCabControls::Read(TEXT(""), AllWords, Numbers(), Kept, Problem));
	TestEqual(TEXT("What was read before is still there"), Kept.Slots().Num(), Before);
	return true;
}

// flight-feel.md, "Controller": dead zone 8% and easing of 0.15 seconds, from tuning.json.
CAB_INPUT_TEST(FCabInputTuningTest, "Controls.NumbersComeFromTuning")
bool FCabInputTuningTest::RunTest(const FString&)
{
	const FString Good = Content(TEXT("tuning.json"));
	FCabInputTuning Read;
	FString Problem;
	if (!TestTrue(TEXT("content/tuning.json has every number"), FCabInputTuning::Read(Good, Read, Problem)))
	{
		AddError(Problem);
		return false;
	}
	TestEqual(TEXT("Dead zone"), Read.DeadZone, 0.08f);
	TestEqual(TEXT("Keyboard easing"), Read.KeyboardEaseSeconds, 0.15f);
	TestTrue(TEXT("Holding and double tapping take some time"), Read.HoldSeconds > 0.f && Read.DoubleTapSeconds > 0.f);
	TestTrue(TEXT("Letting go is lower than pressing"), Read.ReleaseAt > 0.f && Read.ReleaseAt < Read.PressAt && Read.PressAt < 1.f);
	TestTrue(TEXT("The dead zone can be adjusted, but never covers the whole stick"),
		Read.DeadZoneStep > 0.f && Read.DeadZoneMost > Read.DeadZone && Read.DeadZoneMost < 1.f);
	TestTrue(TEXT("The last third does most of the turning"), FCabPlayerInput::ShapeSteering(2.f / 3.f, Read.SteerPower) < 0.5f);

	// A pack may change any of them.
	const FCabInputTuning Before = Read;
	const TCHAR* Bad[] = { TEXT("\"stick_dead_zone\": 1"), TEXT("\"stick_dead_zone\": -0.1"), TEXT("\"stick_dead_zone\": \"lots\""), TEXT("\"other\": 0") };
	for (const TCHAR* Change : Bad)
	{
		Problem.Empty();
		const FString Text = Good.Replace(TEXT("\"stick_dead_zone\": 0.08"), Change);
		TestNotEqual(TEXT("The number was found and changed"), Text, Good);
		TestFalse(FString::Printf(TEXT("Refused: %s"), Change), FCabInputTuning::Read(Text, Read, Problem));
		TestTrue(TEXT("It names the number"), Problem.Contains(TEXT("stick_dead_zone")));
	}
	const TCHAR* TooMuch[][3] = {
		{ TEXT("hold_s"), TEXT("\"hold_s\": 0.3"), TEXT("\"hold_s\": 1000") }, // Nobody could go dark on a gamepad
		{ TEXT("double_tap_s"), TEXT("\"double_tap_s\": 0.3"), TEXT("\"double_tap_s\": 1000") },
		{ TEXT("slip_s"), TEXT("\"slip_s\": 0.1"), TEXT("\"slip_s\": 100") },
		{ TEXT("mouse_push"), TEXT("\"mouse_push\": 60"), TEXT("\"mouse_push\": 100000") },
		{ TEXT("gamepad_upside_down"), TEXT("\"gamepad_upside_down\": true"), TEXT("\"gamepad_upside_down\": 1") },
		{ TEXT("mouse_speed"), TEXT("\"mouse_speed\": 1"), TEXT("\"mouse_speed\": 50") },
	};
	for (const auto& Change : TooMuch)
	{
		const FString Text = Good.Replace(Change[1], Change[2]);
		TestNotEqual(TEXT("The number was found and changed"), Text, Good);
		TestTrue(FString::Printf(TEXT("Refused by name: %s"), Change[2]), !FCabInputTuning::Read(Text, Read, Problem) && Problem.Contains(Change[0]));
	}
	TestFalse(TEXT("Not JSON"), FCabInputTuning::Read(TEXT("{"), Read, Problem));
	TestEqual(TEXT("Nothing changed"), Read.DeadZone, Before.DeadZone);
	return true;
}

// Unreal reports a push on a stick or trigger in two ways. Both must be the same button, or clashes would be missed.
CAB_INPUT_TEST(FCabInputButtonTest, "Controls.EveryButtonHasOneIdentity")
bool FCabInputButtonTest::RunTest(const FString&)
{
	struct FCase { FKey Key; float Value; FCabButton Button; const TCHAR* Text; };
	const FCase Cases[] = {
		{ EKeys::Gamepad_LeftStick_Left, 1.f, { EKeys::Gamepad_LeftX, -1 }, TEXT("Gamepad_LeftX-") },
		{ EKeys::Gamepad_LeftX, -0.7f, { EKeys::Gamepad_LeftX, -1 }, TEXT("Gamepad_LeftX-") },
		{ EKeys::Gamepad_RightStick_Up, 1.f, { EKeys::Gamepad_RightY, 1 }, TEXT("Gamepad_RightY+") },
		{ EKeys::Gamepad_LeftTrigger, 1.f, { EKeys::Gamepad_LeftTriggerAxis, 1 }, TEXT("Gamepad_LeftTriggerAxis+") },
		{ EKeys::Gamepad_LeftTriggerAxis, 0.6f, { EKeys::Gamepad_LeftTriggerAxis, 1 }, TEXT("Gamepad_LeftTriggerAxis+") },
		{ EKeys::MouseY, -12.f, { EKeys::MouseY, -1 }, TEXT("MouseY-") },
		{ EKeys::Gamepad_LeftThumbstick, 1.f, { EKeys::Gamepad_LeftThumbstick }, TEXT("Gamepad_LeftThumbstick") },
		{ EKeys::MouseScrollUp, 1.f, { EKeys::MouseScrollUp }, TEXT("MouseScrollUp") },
		{ EKeys::SpaceBar, 1.f, { EKeys::SpaceBar }, TEXT("SpaceBar") },
	};
	for (const FCase& Case : Cases)
	{
		TestTrue(FString::Printf(TEXT("%s from %s"), Case.Text, *Case.Key.ToString()), FCabButton::From(Case.Key, Case.Value) == Case.Button);
		TestEqual(TEXT("As text"), Case.Button.ToText(), FString(Case.Text));
		FCabButton Back;
		TestTrue(TEXT("And back"), FCabButton::FromText(Case.Text, Back) && Back == Case.Button);
	}
	for (const FKey& Key : { EKeys::Invalid, EKeys::AnyKey, EKeys::Mouse2D, EKeys::Gamepad_Left2D })
	{
		TestFalse(Key.ToString() + TEXT(" is not a button"), FCabButton::From(Key).IsValid());
	}
	TestFalse(TEXT("A stick in the middle is not a button"), FCabButton::From(EKeys::Gamepad_LeftX, 0.f).IsValid());
	for (const TCHAR* Text : { TEXT(""), TEXT("+"), TEXT("Banana"), TEXT("SpaceBar+"), TEXT("Gamepad_LeftX"), TEXT("Gamepad_LeftX--"), TEXT("Gamepad_LeftTriggerAxis-") })
	{
		FCabButton Back;
		TestFalse(FString::Printf(TEXT("\"%s\" is refused"), Text), FCabButton::FromText(Text, Back));
	}
	return true;
}

#endif
