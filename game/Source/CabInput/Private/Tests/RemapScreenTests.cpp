#include "InputTestTools.h"
#include "CabInputMapping.h"
#include "CabRemapScreen.h"
#include "EnhancedActionKeyMapping.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace CabInputTest;
using EState = FCabRemapScreen::EState;

namespace
{
	int32 FindRow(const FCabRemapScreen& Screen, ECabRemapRow Kind, const FCabSlot& Slot = {})
	{
		return Screen.Rows().IndexOfByPredicate([&](const FCabRemapRow& Row) { return Row.Kind == Kind && (Slot.Action.IsNone() || Row.Slot == Slot); });
	}

	void Tap(FCabRemapScreen& Screen, FKey Key)
	{
		Screen.Down(Key);
		Screen.Up(Key);
	}

	// Moves down one row at a time, as a player would. False if it never arrives.
	bool WalkTo(FCabRemapScreen& Screen, ECabRemapRow Kind, const FCabSlot& Slot, FKey UpKey, FKey DownKey)
	{
		const int32 Target = FindRow(Screen, Kind, Slot);
		for (int32 Step = 0; Target != INDEX_NONE && Step < 200 && Screen.Focus() != Target; ++Step) { Tap(Screen, Screen.Focus() < Target ? DownKey : UpKey); }
		return Target != INDEX_NONE && Screen.Focus() == Target;
	}
}

// screens.md: "List of actions, press to change, warning on clashes, reset, separate layouts for each device",
// and "Everything works with a gamepad alone, a keyboard alone, or a mouse." Back goes back one step.
CAB_INPUT_TEST(FCabInputScreenWalkTest, "Screen.WorksWithEachDeviceAlone")
bool FCabInputScreenWalkTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	struct FCase { const TCHAR* What; ECabDevice Shown; FKey UpKey, DownKey, Accept, Back; FCabSlot Slot; FKey NewKey; FCabButton NewButton; const TCHAR* ClashName; FCabSlot Other; };
	const FCase Cases[] = {
		{ TEXT("D-pad"), ECabDevice::Gamepad, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right,
			{ "boost" }, EKeys::Gamepad_LeftTrigger, { EKeys::Gamepad_LeftTriggerAxis, 1 }, TEXT("Climb and dive"), { "climb", ECabPart::Down } },
		{ TEXT("Left stick"), ECabDevice::Gamepad, EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right,
			{ "boost" }, EKeys::Gamepad_RightStick_Up, { EKeys::Gamepad_RightY, 1 }, TEXT("Look around"), { "look", ECabPart::Up } },
		{ TEXT("Keyboard"), ECabDevice::Keyboard, EKeys::Up, EKeys::Down, EKeys::Enter, EKeys::Escape,
			{ "boost" }, EKeys::H, { EKeys::H }, TEXT("Horn"), { "horn" } },
	};
	for (const FCase& Case : Cases)
	{
		FCabControlSettings Settings(Controls);
		const FCabLayout Start = FCabLayout::Default(Controls, Case.Shown);
		FCabRemapScreen Screen(Controls, Settings, 1, Case.Shown);
		int32 Changes = 0;
		Screen.OnChanged = [&Changes] { ++Changes; };
		const FString What = Case.What;

		TestTrue(What + TEXT(": can reach the action"), WalkTo(Screen, ECabRemapRow::Button, Case.Slot, Case.UpKey, Case.DownKey));
		Screen.Down(Case.Accept);
		TestTrue(What + TEXT(": listens"), Screen.State() == EState::Listening);
		TestTrue(What + TEXT(": says for what"), Screen.Message().Contains(TEXT("Boost")) && !Screen.Message().Contains(TEXT("{")));
		Screen.Down(Case.Accept, true);
		TestTrue(What + TEXT(": the press that opened it is not the answer"), Screen.State() == EState::Listening);
		Screen.Up(Case.Accept);

		Screen.Down(Case.NewKey);
		TestTrue(What + TEXT(": asks about the clash"), Screen.State() == EState::Asking && Screen.Choices().Num() == 2);
		TestTrue(What + TEXT(": names what clashes"), Screen.Message().Contains(Case.ClashName) && !Screen.Message().Contains(TEXT("{")));
		Screen.Up(Case.NewKey);
		Tap(Screen, Case.Back);
		TestTrue(What + TEXT(": back changes nothing, and only goes back one step"),
			Screen.State() == EState::List && !Screen.WantsToClose() && Settings.Player(1).For(Case.Shown) == Start && Changes == 0);

		Tap(Screen, Case.Accept);
		Tap(Screen, Case.NewKey);
		Tap(Screen, Case.Accept); // "Swap" comes first
		const FCabLayout& After = Settings.Player(1).For(Case.Shown);
		TestTrue(What + TEXT(": swapped"), After.Buttons.FindRef(Case.Slot) == Case.NewButton && After.Buttons.FindRef(Case.Other) == Start.Buttons.FindRef(Case.Slot));
		TestEqual(What + TEXT(": saved once"), Changes, 1);
		TestTrue(What + TEXT(": only this player's"), Settings.Player(0).For(Case.Shown) == Start);

		TestTrue(What + TEXT(": can reach reset"), WalkTo(Screen, ECabRemapRow::Reset, {}, Case.UpKey, Case.DownKey));
		Tap(Screen, Case.Accept);
		TestTrue(What + TEXT(": asks before the reset, with no chosen"), Screen.State() == EState::Asking && Screen.Focus() == 1);
		Tap(Screen, Case.Accept);
		TestFalse(What + TEXT(": no means no"), Settings.Player(1).For(Case.Shown) == Start);
		Tap(Screen, Case.Accept);
		Tap(Screen, Case.UpKey);
		Tap(Screen, Case.Accept);
		TestTrue(What + TEXT(": yes puts it back"), Settings.Player(1).For(Case.Shown) == Start);
		Tap(Screen, Case.Back);
		TestTrue(What + TEXT(": closes"), Screen.WantsToClose());
	}

	// A mouse alone. A mouse button can be chosen too.
	FCabControlSettings Settings(Controls);
	FCabRemapScreen Screen(Controls, Settings, 0, ECabDevice::Keyboard);
	Screen.Click(FindRow(Screen, ECabRemapRow::Button, { "horn" }));
	TestTrue(TEXT("Mouse: listens"), Screen.State() == EState::Listening);
	Tap(Screen, EKeys::MiddleMouseButton);
	TestTrue(TEXT("Mouse: the horn is on the middle button"), Settings.Player(0).Keyboard.Buttons.FindRef({ "horn" }) == FCabButton{ EKeys::MiddleMouseButton });
	Screen.Click(FindRow(Screen, ECabRemapRow::Reset));
	Screen.Click(0);
	TestTrue(TEXT("Mouse: reset"), Settings.Player(0).Keyboard == FCabLayout::Default(Controls, ECabDevice::Keyboard));
	Screen.Click(1000);
	Screen.Click(-1);
	Screen.Click(FindRow(Screen, ECabRemapRow::Back));
	TestTrue(TEXT("Mouse: closes"), Screen.WantsToClose());
	return true;
}

// The dangers while it waits for a button, and with every flying control moved somewhere else.
CAB_INPUT_TEST(FCabInputScreenSafeTest, "Screen.NobodyIsLockedOut")
bool FCabInputScreenSafeTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabLayout Keyboard = FCabLayout::Default(Controls, ECabDevice::Keyboard), Gamepad = FCabLayout::Default(Controls, ECabDevice::Gamepad);

	// Ways out while listening, even if the device being changed is not plugged in.
	struct FCase { const TCHAR* What; ECabDevice Shown; FKey Key; EState After; };
	const FCase Cases[] = {
		{ TEXT("Esc cancels for the keyboard"), ECabDevice::Keyboard, EKeys::Escape, EState::List },
		{ TEXT("Esc cancels for the gamepad"), ECabDevice::Gamepad, EKeys::Escape, EState::List },
		{ TEXT("A click cancels for the gamepad"), ECabDevice::Gamepad, EKeys::LeftMouseButton, EState::List },
		{ TEXT("B cancels for the keyboard"), ECabDevice::Keyboard, EKeys::Gamepad_FaceButton_Right, EState::List },
		{ TEXT("Another key does not count for the gamepad"), ECabDevice::Gamepad, EKeys::J, EState::Listening },
		{ TEXT("Another button does not count for the keyboard"), ECabDevice::Keyboard, EKeys::Gamepad_FaceButton_Left, EState::Listening },
	};
	for (const FCase& Case : Cases)
	{
		FCabControlSettings Settings(Controls);
		FCabRemapScreen Screen(Controls, Settings, 0, Case.Shown);
		Screen.Click(FindRow(Screen, ECabRemapRow::Button, { "boost" }));
		Tap(Screen, Case.Key);
		TestTrue(Case.What, Screen.State() == Case.After && !Screen.WantsToClose());
		TestTrue(FString(Case.What) + TEXT(": nothing changed"), Settings.Player(0).Gamepad == Gamepad && Settings.Player(0).Keyboard == Keyboard);
	}

	// A drifting stick and a moving mouse are not answers. The push that is an answer does nothing else until it is let go.
	{
		FCabControlSettings Settings(Controls);
		FCabRemapScreen Screen(Controls, Settings, 0, ECabDevice::Gamepad);
		Screen.Click(FindRow(Screen, ECabRemapRow::Button, { "climb", ECabPart::Up }));
		Screen.Analog(EKeys::Gamepad_LeftX, 0.1f);
		Screen.Analog(EKeys::MouseX, 40.f);
		TestTrue(TEXT("Still listening"), Screen.State() == EState::Listening);
		Screen.Analog(EKeys::Gamepad_LeftY, -0.9f);
		TestTrue(TEXT("The push down is the answer, and clashes"), Screen.State() == EState::Asking && Screen.Focus() == 0);
		Screen.Down(EKeys::Gamepad_LeftStick_Down);
		Screen.Down(EKeys::Gamepad_LeftStick_Down, true);
		TestEqual(TEXT("It does not also move to the second choice"), Screen.Focus(), 0);
		Screen.Up(EKeys::Gamepad_LeftStick_Down);
		Tap(Screen, EKeys::Gamepad_LeftStick_Down);
		TestEqual(TEXT("After letting go it does"), Screen.Focus(), 1);
	}

	// A stick still pushed from moving along the list is not an answer. A mouse must move clearly, and only for looking.
	{
		FCabControlSettings Settings(Controls);
		FCabRemapScreen Screen(Controls, Settings, 0, ECabDevice::Gamepad);
		Screen.Analog(EKeys::Gamepad_LeftY, -0.9f);
		Screen.Click(FindRow(Screen, ECabRemapRow::Button, { "boost" }));
		Screen.Analog(EKeys::Gamepad_LeftY, -0.95f);
		TestTrue(TEXT("Still pushed: still listening"), Screen.State() == EState::Listening);
		Screen.Analog(EKeys::Gamepad_LeftY, 0.f);
		Screen.Analog(EKeys::Gamepad_LeftY, -0.9f);
		TestTrue(TEXT("Pushed again: an answer"), Screen.State() == EState::Asking);

		const FCabSlot LookLeft{ "look", ECabPart::Left };
		CabRemap::Apply(Controls, ECabDevice::Keyboard, Settings.Player(0).Keyboard, LookLeft, { EKeys::J }, false);
		FCabRemapScreen Mouse(Controls, Settings, 0, ECabDevice::Keyboard);
		Mouse.Click(FindRow(Mouse, ECabRemapRow::Button, { "boost" }));
		Mouse.Analog(EKeys::MouseX, -500.f);
		TestTrue(TEXT("The mouse cannot boost"), Mouse.State() == EState::Listening);
		Tap(Mouse, EKeys::Escape);
		Mouse.Click(FindRow(Mouse, ECabRemapRow::Button, LookLeft));
		Mouse.Analog(EKeys::MouseX, -5.f);
		TestTrue(TEXT("A small movement is not an answer"), Mouse.State() == EState::Listening);
		Mouse.Analog(EKeys::MouseX, -80.f);
		TestTrue(TEXT("Looking is back on the mouse"), Settings.Player(0).Keyboard == Keyboard);
	}

	// Pause may be moved, and put back on Esc. What cannot be swapped is explained.
	{
		FCabControlSettings Settings(Controls);
		FCabRemapScreen Screen(Controls, Settings, 0, ECabDevice::Keyboard);
		const int32 Pause = FindRow(Screen, ECabRemapRow::Button, { "pause" });
		Screen.Click(Pause);
		Tap(Screen, EKeys::P);
		TestTrue(TEXT("Pause is on P"), Settings.Player(0).Keyboard.Buttons.FindRef({ "pause" }) == FCabButton{ EKeys::P });
		Screen.Click(Pause);
		Tap(Screen, EKeys::Escape);
		TestTrue(TEXT("Pause is back on Esc"), Settings.Player(0).Keyboard == Keyboard);
		Screen.Click(Pause);
		Tap(Screen, EKeys::H);
		TestTrue(TEXT("Cannot swap: it tells you, in words"), Screen.State() == EState::Telling && !Screen.Message().IsEmpty() && Screen.Choices().Num() == 1);
		Tap(Screen, EKeys::Enter);
		TestTrue(TEXT("And goes back to the list, unchanged"), Screen.State() == EState::List && Settings.Player(0).Keyboard == Keyboard);
	}

	// Every key that the menu uses now flies the cab. The menu still works, so the defaults can be put back.
	FCabControlSettings Settings(Controls);
	FCabPlayerControls& Mine = Settings.Player(0);
	const FCabButton MenuButtons[] = { { EKeys::Gamepad_DPad_Down }, { EKeys::Gamepad_DPad_Up }, { EKeys::Gamepad_FaceButton_Bottom }, { EKeys::Gamepad_FaceButton_Right } };
	const FCabSlot GamepadSlots[] = { { "horn" }, { "city_map" }, { "accessory_1" }, { "accessory_2" } };
	const FCabButton MenuKeys[] = { { EKeys::Down }, { EKeys::Up }, { EKeys::Enter } };
	for (int32 i = 0; i < 4; ++i) { TestTrue(TEXT("Moved"), CabRemap::Apply(Controls, ECabDevice::Gamepad, Mine.Gamepad, GamepadSlots[i], MenuButtons[i], true)); }
	for (int32 i = 0; i < 3; ++i) { TestTrue(TEXT("Moved"), CabRemap::Apply(Controls, ECabDevice::Keyboard, Mine.Keyboard, GamepadSlots[i], MenuKeys[i], true)); }
	for (ECabDevice Device : BothDevices)
	{
		const bool bPad = Device == ECabDevice::Gamepad;
		const FKey UpKey = bPad ? EKeys::Gamepad_DPad_Up : EKeys::Up, DownKey = bPad ? EKeys::Gamepad_DPad_Down : EKeys::Down, Accept = bPad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::Enter;
		FCabRemapScreen Screen(Controls, Settings, 0, Device);
		TestTrue(TEXT("Reset can be reached"), WalkTo(Screen, ECabRemapRow::Reset, {}, UpKey, DownKey));
		Tap(Screen, Accept);
		Tap(Screen, UpKey);
		Tap(Screen, Accept);
		TestTrue(FString::Printf(TEXT("The %s is back to its defaults"), DeviceName(Device)), Mine.For(Device) == FCabLayout::Default(Controls, Device));
	}
	return true;
}

// screens.md: "Text is at least 20 pixels tall at 1280 x 800, so it reads on a Steam Deck." Words come from text.csv.
CAB_INPUT_TEST(FCabInputScreenRowsTest, "Screen.ShowsEverythingAndCanBeRead")
bool FCabInputScreenRowsTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	FCabControlSettings Settings(Controls);
	FCabRemapScreen Screen(Controls, Settings, 0, ECabDevice::Gamepad);
	for (ECabDevice Device : BothDevices)
	{
		TestTrue(TEXT("The device being shown"), Screen.Device() == Device);
		int32 Toggles = 0;
		TSet<FString> Names;
		for (const FCabRemapRow& Row : Screen.Rows())
		{
			TestTrue(FString::Printf(TEXT("A finished name of its own: \"%s\""), *Row.Name), !Row.Name.IsEmpty() && !Row.Name.Contains(TEXT("{")) && !Names.Contains(Row.Name));
			Names.Add(Row.Name);
			Toggles += Row.Kind == ECabRemapRow::Toggle;
			if (Row.Kind == ECabRemapRow::Button) { TestEqual(Row.Name, Row.Value, Controls.ButtonName(Controls.DefaultButton(Device, Row.Slot))); }
		}
		for (const FCabSlot& Slot : Controls.Slots()) { TestEqual(SlotText(Slot) + TEXT(" can be changed if it has a button"), FindRow(Screen, ECabRemapRow::Button, Slot) != INDEX_NONE, Controls.Slots(Device).Contains(Slot)); }
		TestEqual(TEXT("Every hold can be a toggle"), Toggles, Device == ECabDevice::Gamepad ? 6 : 7);
		TestTrue(TEXT("Climbing can be inverted, reset and back are there"), FindRow(Screen, ECabRemapRow::Invert) != INDEX_NONE
			&& FindRow(Screen, ECabRemapRow::Reset) != INDEX_NONE && FindRow(Screen, ECabRemapRow::Back) != INDEX_NONE);
		TestEqual(TEXT("The dead zone is only for sticks"), FindRow(Screen, ECabRemapRow::DeadZone) != INDEX_NONE, Device == ECabDevice::Gamepad);
		TestEqual(TEXT("Flying with the mouse is only for the mouse"), FindRow(Screen, ECabRemapRow::MouseFlies) != INDEX_NONE, Device == ECabDevice::Keyboard);
		if (Device == ECabDevice::Keyboard)
		{
			const FCabLayout& Mine = Settings.Player(0).Keyboard;
			TestTrue(TEXT("It starts with the mouse"), Mine.bMouseFlies);
			WalkTo(Screen, ECabRemapRow::MouseFlies, {}, EKeys::Up, EKeys::Down);
			Tap(Screen, EKeys::Enter);
			TestFalse(TEXT("Keys only"), Mine.bMouseFlies);
			WalkTo(Screen, ECabRemapRow::MouseSpeed, {}, EKeys::Up, EKeys::Down);
			Tap(Screen, EKeys::Right);
			TestEqual(TEXT("One step faster"), Screen.Rows()[Screen.Focus()].Value, FString(TEXT("110%")));
			for (int32 i = 0; i < 100; ++i) { Tap(Screen, EKeys::Right); }
			TestEqual(TEXT("The fastest"), Mine.MouseSpeed, Controls.Tuning().MouseSpeedMost);
			for (int32 i = 0; i < 100; ++i) { Tap(Screen, EKeys::Left); }
			TestEqual(TEXT("The slowest"), Mine.MouseSpeed, Controls.Tuning().MouseSpeedLeast);
		}
		if (Device == ECabDevice::Gamepad)
		{
			// Left and right change a number, and stop at its limits.
			WalkTo(Screen, ECabRemapRow::DeadZone, {}, EKeys::Up, EKeys::Down);
			Tap(Screen, EKeys::Right);
			TestEqual(TEXT("One step more"), Settings.Player(0).Gamepad.DeadZone, 0.09f);
			TestEqual(TEXT("Shown as a percentage"), Screen.Rows()[Screen.Focus()].Value, FString(TEXT("9%")));
			for (int32 i = 0; i < 200; ++i) { Tap(Screen, EKeys::Right); }
			TestEqual(TEXT("The most"), Settings.Player(0).Gamepad.DeadZone, Controls.Tuning().DeadZoneMost);
			for (int32 i = 0; i < 200; ++i) { Tap(Screen, EKeys::Left); }
			TestEqual(TEXT("The least"), Settings.Player(0).Gamepad.DeadZone, 0.f);
			WalkTo(Screen, ECabRemapRow::Toggle, { "go_dark" }, EKeys::Up, EKeys::Down);
			Tap(Screen, EKeys::Enter);
			WalkTo(Screen, ECabRemapRow::Invert, {}, EKeys::Up, EKeys::Down);
			Tap(Screen, EKeys::Enter);
			TestTrue(TEXT("Toggle switches on, and upside down off"), Settings.Player(0).Gamepad.Toggled.Contains("go_dark") && !Settings.Player(0).Gamepad.bInvertClimb);
			TestTrue(TEXT("For this device only"), Settings.Player(0).Keyboard == FCabLayout::Default(Controls, ECabDevice::Keyboard));
			WalkTo(Screen, ECabRemapRow::Device, {}, EKeys::Up, EKeys::Down);
			Tap(Screen, EKeys::Right);
		}
	}

	for (const FIntPoint& Window : { FIntPoint(1280, 800), FIntPoint(1920, 1080), FIntPoint(3840, 2160), FIntPoint(960, 1080) })
	{
		const FCabRemapSizes Sizes = FCabRemapSizes::For(Window);
		const FString What = FString::Printf(TEXT("%d x %d"), Window.X, Window.Y);
		TestTrue(What + TEXT(": the text is 20 pixels at 800, and grows with the window"), Sizes.Text >= 20.f * Window.Y / 800.f - 0.01f);
		TestTrue(What + TEXT(": rows hold their text and fit"), Sizes.Row >= Sizes.Text && Sizes.RowsShown >= 3 && Sizes.RowsShown * Sizes.Row <= Window.Y);
	}
	for (int32 Focus = 0; Focus < 40; ++Focus)
	{
		const int32 First = FCabRemapSizes::FirstRow(Focus, 40, 12);
		TestTrue(TEXT("The chosen row can always be seen"), First >= 0 && First <= 28 && Focus >= First && Focus < First + 12);
	}
	TestEqual(TEXT("A short list does not scroll"), FCabRemapSizes::FirstRow(4, 5, 12), 0);
	return true;
}

// The drawn screen passes keys on, says so, and takes the focus, or a gamepad could not use it.
CAB_INPUT_TEST(FCabInputWidgetTest, "Screen.TheWidgetPassesKeysOn")
bool FCabInputWidgetTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	FCabControlSettings Settings(Controls);
	const TSharedRef<FCabRemapScreen> Screen = MakeShared<FCabRemapScreen>(Controls, Settings, 0, ECabDevice::Gamepad);
	const TSharedRef<SCabRemapScreen> Widget = SNew(SCabRemapScreen, Screen);
	auto Event = [](FKey Key, bool bRepeat = false) { return FKeyEvent(Key, FModifierKeysState(), 0u, bRepeat, 0, 0); };

	TestTrue(TEXT("It can have the focus"), Widget->SupportsKeyboardFocus());
	const int32 Before = Screen->Focus();
	TestTrue(TEXT("The D-pad is used"), Widget->OnKeyDown(FGeometry(), Event(EKeys::Gamepad_DPad_Down)).IsEventHandled());
	Widget->OnKeyUp(FGeometry(), Event(EKeys::Gamepad_DPad_Down));
	TestEqual(TEXT("And moves down"), Screen->Focus(), Before + 1);
	WalkTo(*Screen, ECabRemapRow::Button, { "boost" }, EKeys::Up, EKeys::Down);
	Widget->OnKeyDown(FGeometry(), Event(EKeys::Gamepad_FaceButton_Bottom));
	Widget->OnKeyDown(FGeometry(), Event(EKeys::Gamepad_FaceButton_Bottom, true));
	TestTrue(TEXT("A repeat is passed on as a repeat"), Screen->State() == EState::Listening);
	Widget->OnKeyUp(FGeometry(), Event(EKeys::Gamepad_FaceButton_Bottom));
	Widget->OnAnalogValueChanged(FGeometry(), FAnalogInputEvent(EKeys::Gamepad_RightY, FModifierKeysState(), 0u, false, 0, 0, 0.9f));
	TestTrue(TEXT("A stick can be chosen"), Screen->State() == EState::Asking);
	return true;
}

// A change makes the screen anew in the middle of a frame. If its size is not known at once, that frame is drawn without its
// rows, which the player sees as a flash.
CAB_INPUT_TEST(FCabInputNoFlashTest, "Screen.AChangeIsDrawnWholeAtOnce")
bool FCabInputNoFlashTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	FCabControlSettings Settings(Controls);
	const TSharedRef<FCabRemapScreen> Screen = MakeShared<FCabRemapScreen>(Controls, Settings, 0, ECabDevice::Gamepad);
	const TSharedRef<SCabRemapScreen> Widget = SNew(SCabRemapScreen, Screen);
	const FGeometry Whole = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
	auto Height = [&Widget] { return Widget->GetChildren()->GetChildAt(0)->GetDesiredSize().Y; };
	auto Press = [&Widget](FKey Key)
	{
		const FKeyEvent Event(Key, FModifierKeysState(), 0u, false, 0, 0);
		Widget->OnKeyDown(FGeometry(), Event);
		Widget->OnKeyUp(FGeometry(), Event);
	};

	Widget->Tick(Whole, 0., 0.f);
	const float Opened = Height();
	TestTrue(TEXT("The screen has its rows in its first frame"), Opened > 300.f);
	Press(EKeys::Gamepad_DPad_Down);
	Widget->Tick(Whole, 0., 0.f);
	TestEqual(TEXT("And in the frame after a press"), (float)Height(), Opened);
	return true;
}

// The change reaches Unreal's Enhanced Input. Each player has their own, and Esc is always there.
CAB_INPUT_TEST(FCabInputMappingTest, "Mapping.EnhancedInputHasExactlyTheChosenKeys")
bool FCabInputMappingTest::RunTest(const FString&)
{
	FCabControls Controls;
	if (!Load(*this, Controls)) { return false; }
	const FCabPlayerControls First{ FCabLayout::Default(Controls, ECabDevice::Gamepad), FCabLayout::Default(Controls, ECabDevice::Keyboard) };
	FCabPlayerControls Second = First;
	CabRemap::Apply(Controls, ECabDevice::Keyboard, Second.Keyboard, { "boost" }, { EKeys::ThumbMouseButton }, false);
	CabRemap::Apply(Controls, ECabDevice::Keyboard, Second.Keyboard, { "pause" }, { EKeys::P }, false);

	const UInputMappingContext* Made[2] = {};
	for (int32 Player = 0; Player < 2; ++Player)
	{
		const FCabPlayerControls& Choices = Player == 0 ? First : Second;
		TSet<FKey> Expected = { EKeys::Escape };
		for (ECabDevice Device : BothDevices)
		{
			for (const TPair<FCabSlot, FCabButton>& Pair : Choices.For(Device).Buttons) { Expected.Add(Pair.Value.Key); }
		}
		TMap<FKey, UInputAction*> Actions;
		Made[Player] = CabInputMapping::Make(GetTransientPackage(), Choices, Actions);
		if (!TestNotNull(TEXT("A mapping"), Made[Player])) { return false; }
		TestEqual(TEXT("One mapping for each key"), Made[Player]->GetMappings().Num(), Expected.Num());
		for (const FEnhancedActionKeyMapping& Mapping : Made[Player]->GetMappings())
		{
			TestTrue(Mapping.Key.ToString() + TEXT(" was chosen"), Expected.Contains(Mapping.Key));
			TestTrue(Mapping.Key.ToString() + TEXT(" can be asked for"), Mapping.Action != nullptr && Actions.FindRef(Mapping.Key) == Mapping.Action);
			if (Mapping.Action) { TestEqual(TEXT("It reads a number"), (int32)Mapping.Action->ValueType, (int32)EInputActionValueType::Axis1D); }
		}
	}
	TestTrue(TEXT("Not shared between players"), Made[0] != Made[1]);
	return true;
}

#endif
