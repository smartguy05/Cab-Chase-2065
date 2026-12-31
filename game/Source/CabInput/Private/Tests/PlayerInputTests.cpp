#include "InputTestTools.h"
#include "CabPlayerInput.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

using namespace CabInputTest;

namespace
{
	// One player at 60 frames a second, counting what happens.
	struct FPlayer
	{
		FCabPlayerInput Input;
		TMap<FName, int32> Starts;
		TMap<FName, int32> Ends;
		TMap<FName, FVector2D> Ways; // Of the last start

		FPlayer(const FCabControls& Controls, const FCabPlayerControls& Choices) : Input(Controls, Choices) {}

		void Wait(float Seconds)
		{
			for (int32 Frame = FMath::Max(1, FMath::RoundToInt(Seconds * 60.f)); Frame > 0; --Frame) { Input.Tick(1.f / 60.f); }
			Count();
		}
		void Count()
		{
			for (const FCabInputEvent& Event : Input.TakeEvents()) 
			{
				++(Event.bStarted ? Starts : Ends).FindOrAdd(Event.Action);
				if (Event.bStarted) { Ways.Add(Event.Action, Event.Value); }
			}
		}
		void Press(FKey Key, float Seconds)
		{
			Input.Raw(Key, 1.f);
			Wait(Seconds);
			Input.Raw(Key, 0.f);
			Wait(0.f);
		}
		// "headlights 1/1" for each action, as started/ended, in the order asked for.
		FString Counts(std::initializer_list<const TCHAR*> Actions)
		{
			FString Text;
			for (const TCHAR* Action : Actions) { Text += FString::Printf(TEXT("%d/%d "), Starts.FindRef(Action), Ends.FindRef(Action)); }
			return Text.TrimEnd();
		}
	};

	FCabPlayerControls DefaultChoices(const FCabControls& Controls)
	{
		return { FCabLayout::Default(Controls, ECabDevice::Gamepad), FCabLayout::Default(Controls, ECabDevice::Keyboard) };
	}
}

// gameplay-systems.md: tap Y for headlights and hold Y to go dark. Tap D-pad up for GPS and hold it for the roof light.
// "If going dark is made a toggle, headlights move to a double tap of Y."
CAB_INPUT_TEST(FCabInputTapHoldTest, "Play.TapAndHoldShareAButton")
bool FCabInputTapHoldTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabPlayerControls Normal = DefaultChoices(Controls);
	FCabPlayerControls Toggle = Normal;
	Toggle.Gamepad.Toggled.Add("go_dark");
	Toggle.Keyboard.Toggled.Add("go_dark");
	const FKey Y = EKeys::Gamepad_FaceButton_Top, Up = EKeys::Gamepad_DPad_Up;

	// Times are well away from the limits of 0.3 seconds. Presses are one after another, Gap apart.
	struct FCase { const TCHAR* What; bool bToggle; FKey Key; int32 Presses; float Hold; float Gap; const TCHAR* Tap; const TCHAR* Held; const TCHAR* Counts; };
	const FCase Cases[] = {
		{ TEXT("A tap of Y"), false, Y, 1, 0.1f, 1.f, TEXT("headlights"), TEXT("go_dark"), TEXT("1/1 0/0") },
		{ TEXT("Two quick taps of Y"), false, Y, 2, 0.1f, 0.1f, TEXT("headlights"), TEXT("go_dark"), TEXT("2/2 0/0") },
		{ TEXT("Holding Y"), false, Y, 1, 1.f, 1.f, TEXT("headlights"), TEXT("go_dark"), TEXT("0/0 1/1") },
		{ TEXT("A tap of D-pad up"), false, Up, 1, 0.1f, 1.f, TEXT("gps"), TEXT("roof_light"), TEXT("1/1 0/0") },
		{ TEXT("Holding D-pad up"), false, Up, 1, 1.f, 1.f, TEXT("gps"), TEXT("roof_light"), TEXT("0/0 1/1") },
		{ TEXT("Toggle, one tap"), true, Y, 1, 0.1f, 1.f, TEXT("headlights"), TEXT("go_dark"), TEXT("0/0 1/0") },
		{ TEXT("Toggle, one long press"), true, Y, 1, 1.f, 1.f, TEXT("headlights"), TEXT("go_dark"), TEXT("0/0 1/0") },
		{ TEXT("Toggle, two slow taps"), true, Y, 2, 0.1f, 1.f, TEXT("headlights"), TEXT("go_dark"), TEXT("0/0 1/1") },
		{ TEXT("Toggle, a double tap never goes dark"), true, Y, 2, 0.1f, 0.1f, TEXT("headlights"), TEXT("go_dark"), TEXT("1/1 0/0") },
		{ TEXT("Toggle leaves the other pair alone"), true, Up, 1, 0.1f, 1.f, TEXT("gps"), TEXT("roof_light"), TEXT("1/1 0/0") },
		{ TEXT("On a keyboard they do not share, so one press is enough"), true, EKeys::L, 1, 0.1f, 1.f, TEXT("headlights"), TEXT("go_dark"), TEXT("1/1 0/0") },
	};
	for (const FCase& Case : Cases)
	{
		FPlayer Player(Controls, Case.bToggle ? Toggle : Normal);
		for (int32 Press = 0; Press < Case.Presses; ++Press)
		{
			Player.Press(Case.Key, Case.Hold);
			Player.Wait(Case.Gap);
		}
		Player.Wait(1.f);
		TestEqual(Case.What, Player.Counts({ Case.Tap, Case.Held }), FString(Case.Counts));
	}

	// The developer changed the radio, and the GPS went off with it.
	struct FSlip { const TCHAR* What; float UpFirst; float Both; float RightAfter; const TCHAR* Counts; };
	for (const FSlip& Slip : { FSlip{ TEXT("A slip over D-pad up on the way to the radio"), 0.05f, 0.05f, 0.1f, TEXT("0/0 1/1") },
		FSlip{ TEXT("A slip over the radio on the way to the GPS"), 0.15f, 0.03f, 0.02f, TEXT("1/1 0/0") }, FSlip{ TEXT("Two presses"), 0.1f, -0.3f, 0.1f, TEXT("1/1 1/1") } })
	{
		FPlayer Thumb(Controls, Normal);
		Thumb.Input.Raw(Up, 1.f);
		Thumb.Wait(Slip.UpFirst);
		if (Slip.Both < 0) { Thumb.Input.Raw(Up, 0.f); Thumb.Wait(-Slip.Both); }
		Thumb.Input.Raw(EKeys::Gamepad_DPad_Right, 1.f);
		if (Slip.Both > 0) { Thumb.Wait(Slip.Both); Thumb.Input.Raw(Up, 0.f); }
		Thumb.Wait(Slip.RightAfter);
		Thumb.Input.Raw(EKeys::Gamepad_DPad_Right, 0.f);
		Thumb.Wait(1.f);
		TestEqual(Slip.What, Thumb.Counts({ TEXT("gps"), TEXT("radio") }), FString(Slip.Counts));
	}

	// Alone on its key, a hold starts at once.
	FPlayer Player(Controls, Normal);
	Player.Input.Raw(EKeys::C, 1.f);
	Player.Wait(0.f);
	TestTrue(TEXT("C goes dark without waiting"), Player.Input.Get("go_dark").bActive);
	return true;
}

// "Holds can be changed to toggles", "vertical controls can be inverted", and both are separate for each device and player.
CAB_INPUT_TEST(FCabInputChoicesTest, "Play.TogglesInversionAndLayoutsBelongToOnePlayer")
bool FCabInputChoicesTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	FCabPlayerControls Changed = DefaultChoices(Controls);
	Changed.Gamepad.Toggled.Add("drift");
	Changed.Gamepad.bInvertClimb = false;
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Changed.Gamepad, { "boost" }, { EKeys::Gamepad_LeftShoulder }, true);

	FPlayer First(Controls, DefaultChoices(Controls)), Second(Controls, Changed);
	for (FPlayer* Player : { &First, &Second })
	{
		Player->Input.Raw(EKeys::Gamepad_RightY, 1.f);
		Player->Input.Raw(EKeys::Gamepad_RightTriggerAxis, 1.f);
		Player->Press(EKeys::Gamepad_FaceButton_Left, 0.5f);
		Player->Press(EKeys::Gamepad_LeftShoulder, 0.1f);
	}
	TestEqual(TEXT("First: drift is held, and the shoulder tilts"), First.Counts({ TEXT("drift"), TEXT("boost"), TEXT("tilt") }), FString(TEXT("1/1 0/0 1/1")));
	TestEqual(TEXT("Second: drift stays on, and the shoulder boosts"), Second.Counts({ TEXT("drift"), TEXT("boost"), TEXT("tilt") }), FString(TEXT("1/0 1/1 0/0")));
	TestEqual(TEXT("First: up points down, as it starts"), (float)First.Input.Get("look").Value.Y, -1.f);
	TestEqual(TEXT("Second: up points up"), (float)Second.Input.Get("look").Value.Y, 1.f);
	TestEqual(TEXT("First: the trigger still goes up"), (float)First.Input.Get("climb").Value.Y, 1.f);
	TestEqual(TEXT("Second: and so does this one"), (float)Second.Input.Get("climb").Value.Y, 1.f);
	Second.Press(EKeys::Gamepad_FaceButton_Left, 0.1f);
	TestFalse(TEXT("Second: a second press ends the drift"), Second.Input.Get("drift").bActive);

	// Opening a menu must not end what was toggled, or it would light up a cab that hides. Losing the controller does.
	Second.Press(EKeys::Gamepad_FaceButton_Left, 0.1f);
	Second.Input.ReleaseAll(true);
	Second.Wait(0.1f);
	TestTrue(TEXT("Second: the drift goes on behind a menu"), Second.Input.Get("drift").bActive);
	Second.Input.ReleaseAll();
	Second.Wait(0.1f);
	TestFalse(TEXT("Second: but not without a controller"), Second.Input.Get("drift").bActive);

	Second.Input.Raw(EKeys::Gamepad_RightY, 0.f);
	Second.Input.Raw(EKeys::Gamepad_RightTriggerAxis, 0.f);
	Second.Input.Raw(EKeys::Q, 1.f);
	Second.Input.Raw(EKeys::SpaceBar, 1.f);
	Second.Wait(1.f);
	TestEqual(TEXT("Second: the keyboard is not upside down"), (float)Second.Input.Get("climb").Value.Y, 1.f);
	Second.Input.Raw(EKeys::Q, 0.f);
	Second.Wait(0.f);
	TestFalse(TEXT("Second: and its drift is still a hold"), Second.Input.Get("drift").bActive);
	return true;
}

// flight-feel.md, "Controller": an adjustable dead zone, gentle small movements, gradual triggers, and keys that ease in.
CAB_INPUT_TEST(FCabInputAnalogTest, "Play.SticksTriggersAndKeysFeelRight")
bool FCabInputAnalogTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabPlayerControls Normal = DefaultChoices(Controls);
	FCabPlayerControls Small = Normal;
	Small.Gamepad.DeadZone = 0.02f;
	const float NotANumber = std::numeric_limits<float>::quiet_NaN();

	struct FCase { const TCHAR* What; const FCabPlayerControls& Choices; FKey Key; float Raw; const TCHAR* Action; float Least; float Most; };
	const FCase Cases[] = {
		{ TEXT("Inside the dead zone"), Normal, EKeys::Gamepad_LeftX, 0.079f, TEXT("steer"), 0.f, 0.f },
		{ TEXT("No jump just outside it"), Normal, EKeys::Gamepad_LeftX, 0.09f, TEXT("steer"), 0.0001f, 0.02f },
		{ TEXT("All the way right"), Normal, EKeys::Gamepad_LeftX, 1.f, TEXT("steer"), 1.f, 1.f },
		{ TEXT("All the way left"), Normal, EKeys::Gamepad_LeftX, -1.f, TEXT("steer"), -1.f, -1.f },
		{ TEXT("A smaller dead zone, as chosen"), Small, EKeys::Gamepad_LeftX, 0.05f, TEXT("steer"), 0.01f, 0.05f },
		{ TEXT("A stick that reads too much"), Normal, EKeys::Gamepad_LeftX, 7.f, TEXT("steer"), 1.f, 1.f },
		{ TEXT("A stick that reads nonsense"), Normal, EKeys::Gamepad_LeftX, NotANumber, TEXT("steer"), 0.f, 0.f },
		{ TEXT("Half a trigger is half power"), Normal, EKeys::Gamepad_RightTriggerAxis, 0.5f, TEXT("climb"), 0.5f, 0.5f },
		{ TEXT("Triggers have no dead zone"), Normal, EKeys::Gamepad_RightTriggerAxis, 0.05f, TEXT("climb"), 0.05f, 0.05f },
		{ TEXT("W is full power at once"), Normal, EKeys::W, 1.f, TEXT("accelerate"), 1.f, 1.f },
	};
	for (const FCase& Case : Cases)
	{
		FPlayer Player(Controls, Case.Choices);
		Player.Input.Raw(Case.Key, Case.Raw);
		Player.Wait(0.f);
		const FVector2D Both = Player.Input.Get(Case.Action).Push;
		const float Push = Both.X + Both.Y; // One of them is always 0 here
		TestTrue(FString::Printf(TEXT("%s: %f"), Case.What, Push), FMath::IsFinite(Push) && Push >= Case.Least - 0.0005f && Push <= Case.Most + 0.0005f);
	}

	// The shape of the steering.
	const float Power = Controls.Tuning().SteerPower;
	TestEqual(TEXT("Nothing gives nothing"), FCabPlayerInput::ShapeSteering(0.f, Power), 0.f);
	TestEqual(TEXT("Full gives full"), FCabPlayerInput::ShapeSteering(1.f, Power), 1.f);
	TestTrue(TEXT("The last third does most of the turning"), FCabPlayerInput::ShapeSteering(2.f / 3.f, Power) < 0.5f);
	TestEqual(TEXT("Left is the same as right"), FCabPlayerInput::ShapeSteering(-0.6f, Power), -FCabPlayerInput::ShapeSteering(0.6f, Power));
	FPlayer Shaped(Controls, Normal);
	Shaped.Input.Raw(EKeys::Gamepad_LeftX, 0.7f);
	Shaped.Wait(0.f);
	const FCabActionState Steer = Shaped.Input.Get("steer");
	TestEqual(TEXT("The stick is shaped after its dead zone"), (float)Steer.Value.X, FCabPlayerInput::ShapeSteering(Steer.Push.X, Power));

	// "Keyboard steering eases in over 0.15 seconds", however fast the game runs.
	for (int32 Frames : { 2, 30 })
	{
		FCabPlayerInput Keys(Controls, Normal);
		Keys.Raw(EKeys::D, 1.f);
		for (int32 Frame = 0; Frame < Frames / 2; ++Frame) { Keys.Tick(0.15f / Frames); }
		TestEqual(TEXT("Half way there"), (float)Keys.Get("steer").Push.X, 0.5f, 0.01f);
		for (int32 Frame = 0; Frame < Frames / 2; ++Frame) { Keys.Tick(0.15f / Frames); }
		TestEqual(TEXT("All the way"), (float)Keys.Get("steer").Push.X, 1.f, 0.01f);
		Keys.Raw(EKeys::A, 1.f);
		Keys.Tick(1.f);
		TestEqual(TEXT("Both keys cancel out"), (float)Keys.Get("steer").Push.X, 0.f);
	}

	// The mouse is passed on as it is, and stops when it stops. With keys only, it looks around.
	FCabPlayerControls KeysOnly = Normal;
	KeysOnly.Keyboard.bMouseFlies = false;
	FPlayer Mouse(Controls, KeysOnly);
	Mouse.Input.Raw(EKeys::MouseX, -12.f);
	Mouse.Input.Raw(EKeys::MouseY, 3.f);
	Mouse.Wait(0.f);
	TestTrue(TEXT("Mouse movement"), Mouse.Input.Get("look").Value.Equals(FVector2D(-12., 3.)));
	TestFalse(TEXT("It does not fly"), Mouse.Input.MouseFlies());
	Mouse.Wait(0.f);
	TestTrue(TEXT("A still mouse"), Mouse.Input.Get("look").Value.IsZero());
	return true;
}

// gameplay-systems.md, "Flying with the mouse": the settings, and which device flies.
CAB_INPUT_TEST(FCabInputMouseTest, "Play.TheMouseFliesUntilAGamepadIsTouched")
bool FCabInputMouseTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	FCabPlayerControls Choices = DefaultChoices(Controls);
	Choices.Keyboard.MouseSpeed = 2.f;
	Choices.Keyboard.bInvertClimb = true;
	CabRemap::Apply(Controls, ECabDevice::Keyboard, Choices.Keyboard, { "look", ECabPart::Left }, { EKeys::J }, false);
	FPlayer Player(Controls, Choices);
	auto Move = [&Player](float X, float Y)
	{
		Player.Input.Raw(EKeys::MouseX, X);
		Player.Input.Raw(EKeys::MouseY, Y);
		Player.Wait(0.f);
	};
	TestFalse(TEXT("Not before it is used"), Player.Input.MouseFlies());
	Move(-12.f, 3.f);
	TestTrue(TEXT("Moving it is enough"), Player.Input.MouseFlies());
	TestTrue(TEXT("Twice as fast, and up is down, whatever looks around"), Player.Input.MouseMoved().Equals(FVector2D(-24., -6.)));
	TestTrue(TEXT("It does not look around as well"), Player.Input.Get("look").Value.IsZero());
	Move(0.f, 0.f);
	TestTrue(TEXT("It flies on while the mouse is still"), Player.Input.MouseFlies() && Player.Input.MouseMoved().IsZero());
	Player.Press(EKeys::RightMouseButton, 0.1f);
	TestEqual(TEXT("Right click looks around while it is held"), Player.Counts({ TEXT("free_look") }), FString(TEXT("1/1")));
	Player.Input.Raw(EKeys::Gamepad_LeftX, 0.6f);
	Player.Wait(0.f);
	TestFalse(TEXT("A gamepad takes over at once"), Player.Input.MouseFlies());
	Move(5.f, 0.f);
	TestTrue(TEXT("And the mouse takes it back"), Player.Input.MouseFlies());
	return true;
}

// build-guide.md, 2.1: "Every action can be remapped". The layout tests move them all. This one presses the new buttons.
CAB_INPUT_TEST(FCabInputAllAnswerTest, "Play.EveryActionAnswersItsNewButton")
bool FCabInputAllAnswerTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	for (ECabDevice Device : BothDevices)
	{
		for (const FCabSlot& Slot : Controls.Slots(Device))
		{
			const FCabButton New{ Device == ECabDevice::Keyboard ? EKeys::J : Slot.Action == "tilt" ? EKeys::Gamepad_FaceButton_Bottom : EKeys::Gamepad_LeftShoulder };
			const FString What = SlotText(Slot) + TEXT(" on a ") + DeviceName(Device);
			FCabPlayerControls Choices = DefaultChoices(Controls);
			TestTrue(What + TEXT(" moves"), CabRemap::Apply(Controls, Device, Choices.For(Device), Slot, New, true));
			FPlayer Player(Controls, Choices);
			Player.Press(New.Key, 0.1f); // A tap, then a hold, because some buttons do both
			Player.Wait(0.5f);
			Player.Input.Raw(New.Key, 1.f);
			Player.Wait(0.5f);
			// A tap that shares its button is over at once, so its way is in what it started
			const bool bTaps = Device == ECabDevice::Gamepad && Controls.Find(Slot.Action)->GamepadHow == TEXT("Tap");
			FVector2D Push = bTaps ? Player.Ways.FindRef(Slot.Action) : Player.Input.Get(Slot.Action).Push;
			if (Device == ECabDevice::Gamepad && Slot.Action == "look") { Push.Y = -Push.Y; } // It starts upside down, but not left and right
			TestTrue(What + TEXT(" answers"), Player.Starts.FindRef(Slot.Action) > 0);
			const bool bRightWay = Slot.Part == ECabPart::Left ? Push.X < 0 : Slot.Part == ECabPart::Right ? Push.X > 0 : Slot.Part == ECabPart::Up ? Push.Y > 0 : Slot.Part == ECabPart::Down ? Push.Y < 0 : true;
			TestTrue(What + TEXT(" goes the right way"), bRightWay);
		}
	}
	return true;
}

// Buttons, triggers and sticks can stand in for each other, and nothing sticks when a controller goes away.
CAB_INPUT_TEST(FCabInputPressTest, "Play.AnyButtonCanPressAndNothingSticks")
bool FCabInputPressTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	FCabPlayerControls Choices = DefaultChoices(Controls);
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Choices.Gamepad, { "boost" }, { EKeys::Gamepad_RightTriggerAxis, 1 }, true); // Climbing is now a click of the left stick
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Choices.Gamepad, { "horn" }, { EKeys::Gamepad_RightX, -1 }, true); // Look left is now a click
	CabRemap::Apply(Controls, ECabDevice::Keyboard, Choices.Keyboard, { "pause" }, { EKeys::P }, false);

	FPlayer Player(Controls, Choices);
	// A finger that shakes around the point where it counts as pressed, 0.5, letting go at 0.4.
	for (float Pull : { 0.2f, 0.45f, 0.55f, 0.48f, 0.52f, 0.45f, 1.f, 0.f })
	{
		Player.Input.Raw(EKeys::Gamepad_RightTriggerAxis, Pull);
		Player.Wait(0.f);
	}
	TestEqual(TEXT("A trigger presses once"), Player.Counts({ TEXT("boost") }), FString(TEXT("1/1")));
	Player.Input.Raw(EKeys::Gamepad_RightX, 1.f);
	Player.Wait(0.1f);
	TestEqual(TEXT("The other way does not sound the horn"), Player.Counts({ TEXT("horn") }), FString(TEXT("0/0")));
	Player.Input.Raw(EKeys::Gamepad_RightX, -1.f);
	Player.Input.Raw(EKeys::Gamepad_LeftThumbstick, 1.f);
	Player.Wait(0.1f);
	TestEqual(TEXT("A stick direction sounds the horn"), Player.Counts({ TEXT("horn") }), FString(TEXT("1/0")));
	TestEqual(TEXT("A button gives full power"), (float)Player.Input.Get("climb").Value.Y, 1.f);

	// build-guide.md, 4.5: unplugging the controller.
	Player.Input.ReleaseAll();
	Player.Count();
	TestEqual(TEXT("Everything held ends, once"), Player.Counts({ TEXT("horn"), TEXT("climb") }), FString(TEXT("1/1 1/1")));
	TestEqual(TEXT("No power is left"), (float)Player.Input.Get("climb").Value.Y, 0.f);

	// The same when buttons are changed while something is held.
	Player.Input.Raw(EKeys::Q, 1.f);
	Player.Wait(0.1f);
	Player.Input.SetChoices(DefaultChoices(Controls));
	Player.Count();
	TestEqual(TEXT("A change lets go"), Player.Counts({ TEXT("drift") }), FString(TEXT("1/1")));

	// Esc pauses even if pause has been moved, so the menu can always be reached.
	FPlayer Moved(Controls, Choices);
	Moved.Press(EKeys::P, 0.1f);
	Moved.Press(EKeys::Escape, 0.1f);
	TestEqual(TEXT("Both P and Esc pause"), Moved.Counts({ TEXT("pause") }), FString(TEXT("2/2")));

	// The direction of a two-way action is in its event.
	FCabPlayerInput Radio(Controls, Choices);
	Radio.Raw(EKeys::Gamepad_DPad_Left, 1.f);
	Radio.Tick(0.02f);
	Radio.Raw(EKeys::Gamepad_DPad_Left, 0.f); // A tap. Holding it uses an accessory
	Radio.Tick(0.02f);
	TestTrue(TEXT("It first sees whether the thumb slipped"), Radio.TakeEvents().IsEmpty());
	Radio.Tick(0.1f);
	const TArray<FCabInputEvent> Events = Radio.TakeEvents();
	TestTrue(TEXT("Radio, one station back"), Events.Num() == 1 && Events[0].Action == "radio" && Events[0].bStarted && Events[0].Value.X == -1.);
	return true;
}

// screens.md, "Rules for all screens": button pictures match the device used last.
// gameplay-systems.md: "On-screen prompts always show the player's own buttons."
CAB_INPUT_TEST(FCabInputPromptTest, "Prompts.ShowThePlayersOwnButtons")
bool FCabInputPromptTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabPlayerControls Normal = DefaultChoices(Controls);

	// Until something changes, the words are those in controls.csv.
	const FString Text = Content(TEXT("controls.csv"));
	const FCsvParser Parser(Text);
	int32 Rows = 0;
	for (const TArray<const TCHAR*>& Row : Parser.GetRows())
	{
		if (Row.Num() < 6 || FString(Row[0]) == TEXT("id")) { continue; }
		++Rows;
		const FString OnGamepad = FString(Row[2]) == TEXT("None") ? FString() : FString(Row[2]) + TEXT(" ") + Row[3];
		TestEqual(Row[0], CabPrompt::Action(Controls, Normal, ECabDevice::Gamepad, Row[0]), OnGamepad);
		TestEqual(Row[0], CabPrompt::Action(Controls, Normal, ECabDevice::Keyboard, Row[0]), FString(Row[4]) + TEXT(" ") + Row[5]);
	}
	TestEqual(TEXT("Every action"), Rows, Controls.Actions().Num());

	FCabPlayerControls Changed = Normal;
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Changed.Gamepad, { "steer", ECabPart::Left }, { EKeys::Gamepad_DPad_Left }, true);
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Changed.Gamepad, { "steer", ECabPart::Right }, { EKeys::Gamepad_DPad_Right }, true);
	CabRemap::Apply(Controls, ECabDevice::Gamepad, Changed.Gamepad, { "boost" }, { EKeys::Gamepad_LeftTriggerAxis, 1 }, true);
	Changed.Gamepad.Toggled.Append({ "go_dark", "drift" });
	CabRemap::Apply(Controls, ECabDevice::Keyboard, Changed.Keyboard, { "climb", ECabPart::Up }, { EKeys::J }, false);
	struct FCase { const TCHAR* Action; ECabDevice Device; FString Expected; };
	const FCase Cases[] = {
		{ TEXT("steer"), ECabDevice::Gamepad, TEXT("Press D-pad left or right") },
		{ TEXT("radio"), ECabDevice::Gamepad, TEXT("Push Left stick left or right") },
		{ TEXT("boost"), ECabDevice::Gamepad, TEXT("Hold Left trigger") },
		{ TEXT("climb"), ECabDevice::Gamepad, TEXT("Press Right trigger or Left stick") },
		{ TEXT("accelerate"), ECabDevice::Gamepad, TEXT("Push Left stick up") },
		{ TEXT("climb"), ECabDevice::Keyboard, TEXT("Press J or Left Ctrl") },
		{ TEXT("drift"), ECabDevice::Gamepad, TEXT("Tap X") },
		{ TEXT("go_dark"), ECabDevice::Gamepad, TEXT("Tap Y") },
		{ TEXT("headlights"), ECabDevice::Gamepad, Controls.Word(TEXT("controls.double_tap")) + TEXT(" Y") },
	};
	for (const FCase& Case : Cases) { TestEqual(Case.Action, CabPrompt::Action(Controls, Changed, Case.Device, Case.Action), Case.Expected); }
	TestFalse(TEXT("There are words for a double tap"), Controls.Word(TEXT("controls.double_tap")).IsEmpty());

	TestEqual(TEXT("Only the actions are filled in"),
		CabPrompt::Fill(TEXT("{boost}, {boost}. {name} {=escape.unseen_s} {step:beyond_m} {"), Controls, Normal, ECabDevice::Gamepad),
		FString(TEXT("Hold Left stick, Hold Left stick. {name} {=escape.unseen_s} {step:beyond_m} {")));

	TestEqual(TEXT("Marked for a picture"), CabPrompt::Fill(TEXT("{horn}."), Controls, Normal, ECabDevice::Gamepad, true), FString(TEXT("Press <key id=\"Gamepad_FaceButton_Bottom\">A</>.")));
	TestEqual(TEXT("Each way of a stick has its own"), CabPrompt::Fill(TEXT("{steer}"), Controls, Normal, ECabDevice::Gamepad, true),
		FString(TEXT("Push <key id=\"Gamepad_LeftX_less\">Left stick left</> or <key id=\"Gamepad_LeftX_more\">Left stick right</>")));
	TestEqual(TEXT("A letter needs no id"), CabPrompt::Fill(TEXT("{horn}"), Controls, Normal, ECabDevice::Keyboard, true), FString(TEXT("Press <key id=\"\">H</>")));

	// The device used last. A worn stick that drifts must not flicker the pictures.
	FPlayer Player(Controls, Normal);
	struct FTouch { FKey Key; float Value; ECabDevice Expected; };
	const FTouch Touches[] = {
		{ EKeys::W, 1.f, ECabDevice::Keyboard }, { EKeys::Gamepad_LeftX, 0.05f, ECabDevice::Keyboard }, { EKeys::Gamepad_LeftX, 0.6f, ECabDevice::Gamepad },
		{ EKeys::MouseX, 0.f, ECabDevice::Gamepad }, { EKeys::MouseX, 4.f, ECabDevice::Keyboard }, { EKeys::Gamepad_FaceButton_Bottom, 1.f, ECabDevice::Gamepad },
	};
	for (const FTouch& Touch : Touches)
	{
		Player.Input.Raw(Touch.Key, Touch.Value);
		Player.Wait(0.f);
		TestEqual(FString::Printf(TEXT("After %s at %.2f"), *Touch.Key.ToString(), Touch.Value), DeviceName(Player.Input.LastDevice()), DeviceName(Touch.Expected));
	}
	return true;
}

// CLAUDE.md: text comes from content/. Each button needs a name that a player can tell from every other.
CAB_INPUT_TEST(FCabInputNamesTest, "Prompts.EveryButtonHasItsOwnName")
bool FCabInputNamesTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	TestEqual(TEXT("One way of the left stick"), Controls.ButtonName({ EKeys::Gamepad_LeftX, -1 }), FString(TEXT("Left stick left")));
	TestEqual(TEXT("One way of the right stick"), Controls.ButtonName({ EKeys::Gamepad_RightY, 1 }), FString(TEXT("Right stick up")));
	TestEqual(TEXT("One way of the D-pad"), Controls.ButtonName({ EKeys::Gamepad_DPad_Right }), FString(TEXT("D-pad right")));

	TArray<FKey> Keys;
	EKeys::GetAllKeys(Keys);
	TMap<FString, FCabButton> Seen;
	const FCabSlot Boost{ "boost" };
	for (const FKey& Key : Keys)
	{
		for (float Value : { 1.f, -1.f })
		{
			const FCabButton Button = FCabButton::From(Key, Value);
			if (!Button.IsValid()) { continue; }
			// Only what can really be chosen needs a name.
			const FCabLayout Layout = FCabLayout::Default(Controls, Button.Device());
			if (CabRemap::Check(Controls, Button.Device(), Layout, Boost, Button).Answer == FCabRemapCheck::Refused) { continue; }
			const FString Name = Controls.ButtonName(Button), Row = FCabControls::ButtonWordId(Button);
			const FCabButton* Same = Seen.Find(FString(DeviceName(Button.Device())) + Name);
			if (Name.IsEmpty() || (Same && !(*Same == Button))) { AddError(FString::Printf(TEXT("%s has no name of its own: \"%s\""), *Button.ToText(), *Name)); }
			if (!Row.IsEmpty() && Controls.Word(Row).IsEmpty()) { AddError(FString::Printf(TEXT("text.csv has no row %s for %s"), *Row, *Button.ToText())); }
			Seen.Add(FString(DeviceName(Button.Device())) + Name, Button);
		}
	}
	TestTrue(TEXT("A whole gamepad and a whole keyboard were looked at"), Seen.Num() > 24 + 60);
	for (const FKey& Key : { EKeys::Enter, EKeys::ThumbMouseButton, EKeys::MouseScrollUp, EKeys::LeftShift })
	{
		TestFalse(Key.ToString() + TEXT(" is named in text.csv"), FCabControls::ButtonWordId({ Key }).IsEmpty());
	}
	return true;
}

#endif
