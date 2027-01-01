#include "InputTestTools.h"
#include "CabShopScreen.h"

#if WITH_DEV_AUTOMATION_TESTS

using namespace CabInputTest;
using EKind = FCabShopChoice::EKind;

// screens.md, Garage: tabs, left and right on a choice, and the right stick for what is on show.
CAB_INPUT_TEST(FCabInputShopTest, "Shop.KeysChooseTurnAndLeave")
bool FCabInputShopTest::RunTest(const FString&)
{
	FCabShopPage Page;
	Page.Tabs = { TEXT("A"), TEXT("B"), TEXT("C") };
	Page.Rows = { { TEXT("Plain") }, { TEXT("Turns") }, { TEXT("Last") } };
	Page.Rows[1].bTurns = true;
	FCabShopMenu Menu;
	Menu.SetPage(Page);
	auto Is = [&](const TCHAR* What, EKind Kind, int32 Which, int32 Way = 0)
	{
		const TOptional<FCabShopChoice> Got = Menu.Next();
		TestTrue(What, Got && Got->Kind == Kind && Got->Which == Which && Got->Way == Way);
	};
	auto Tap = [&](FKey Key) { Menu.Down(Key); Menu.Up(Key); };
	Menu.Down(EKeys::Gamepad_FaceButton_Bottom);
	TestFalse(TEXT("Nothing until the button is up"), Menu.Next().IsSet());
	Menu.Up(EKeys::Gamepad_FaceButton_Bottom);
	Is(TEXT("Chosen"), EKind::Row, 0);
	Tap(EKeys::Gamepad_DPad_Left);
	Is(TEXT("Left goes to the last page"), EKind::Tab, 2);
	Tap(EKeys::Gamepad_RightShoulder);
	Is(TEXT("The shoulder to the next"), EKind::Tab, 1);
	Tap(EKeys::Gamepad_DPad_Down);
	Is(TEXT("Down"), EKind::Focus, 1);
	Tap(EKeys::Gamepad_DPad_Left);
	Is(TEXT("Left changes a choice"), EKind::Turn, 1, -1);
	Tap(EKeys::E);
	Is(TEXT("Other pages all the same"), EKind::Tab, 1);
	Menu.Axis(EKeys::Gamepad_RightX, 0.1);
	TestTrue(TEXT("A loose stick turns nothing"), Menu.TurnStick().IsZero());
	Menu.Axis(EKeys::Gamepad_RightX, 1);
	TestEqual(TEXT("A full one turns fully"), Menu.TurnStick().X, 1.0);
	Tap(EKeys::Gamepad_FaceButton_Right);
	Is(TEXT("Back"), EKind::Back, 0);
	TestFalse(TEXT("And no more"), Menu.Next().IsSet());

	// Where words are written, the letters do nothing else
	Menu.Type(TEXT('x'));
	TestFalse(TEXT("Nothing is typed elsewhere"), Menu.Next().IsSet());
	Page.bTypes = true;
	Menu.SetPage(Page);
	Tap(EKeys::Q);
	TestFalse(TEXT("Q is only a letter here"), Menu.Next().IsSet());
	Menu.Type(TEXT('q'));
	Is(TEXT("A letter"), EKind::Type, 0, TEXT('q'));
	Tap(EKeys::BackSpace);
	Is(TEXT("One away"), EKind::Type, 0, 0);
	Tap(EKeys::Enter);
	Is(TEXT("Enter puts it up"), EKind::Row, 2);
	Tap(EKeys::Gamepad_FaceButton_Bottom);
	Is(TEXT("The gamepad goes from letter to letter"), EKind::Row, 0);
	return true;
}

#endif
