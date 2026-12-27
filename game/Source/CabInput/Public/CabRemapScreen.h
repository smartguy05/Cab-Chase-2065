#pragma once

#include "CabLayout.h"
#include "Widgets/SCompoundWidget.h"

// Rows appear in this order. All but the first and last are for the device being shown:
// the dead zone only for a gamepad, and the mouse only with the keyboard.
enum class ECabRemapRow : uint8 { Device, Button, Toggle, Invert, DeadZone, MouseFlies, MouseSpeed, Reset, Back };

struct FCabRemapRow
{
	ECabRemapRow Kind = ECabRemapRow::Back;
	FCabSlot Slot; // For Button, and the action for Toggle
	FString Name;  // Ready to show
	FString Value; // Such as "Left Shift", "On" or "8%"
};

// The rules of the Remap controls screen, for one player, without drawing anything.
//
// Moving about always uses the same keys, whatever the player has changed, so nobody can lock themselves out:
// arrows, Enter and Esc, or D-pad, left stick, A and B, or a mouse.
class CABINPUT_API FCabRemapScreen
{
public:
	// Listening waits for the new button. Asking has two choices. Telling has one, OK.
	enum class EState : uint8 { List, Listening, Asking, Telling };

	// Both must outlive this.
	FCabRemapScreen(const FCabControls& InControls, FCabControlSettings& InSettings, int32 InPlayer, ECabDevice InDevice)
		: Controls(&InControls), Settings(&InSettings), Player(InPlayer), Shown(InDevice) {}

	// Keys and mouse buttons, as they go down and up. A repeat moves along the list,
	// but never accepts, goes back or becomes the new button.
	// While listening: Esc cancels, except for pause, which takes it. So does Back, or a click, on the other device.
	// After a button is chosen, it does nothing else until it is let go.
	void Down(FKey Key, bool bRepeat = false);
	void Up(FKey Key);
	// Sticks, triggers and mouse movement. Only chooses a button. Moving about uses the keys that Unreal makes from a stick.
	// One that was already pushed when it began to listen does not count until it has been let go.
	void Analog(FKey Key, float Value);
	// A row in the list, or a choice when asking or telling.
	void Click(int32 Index);
	// Changes the value in a row, one step down (-1) or up (1).
	void Step(int32 Index, int32 Way, bool bRepeat = false);
	// Shows a message with OK, such as when the choices could not be saved.
	void Tell(const FString& Message);
	// Forgets what is held, when the keys go to somebody else.
	void ReleaseAll();

	EState State() const { return Now; }
	ECabDevice Device() const { return Shown; }
	TArray<FCabRemapRow> Rows() const;
	int32 Focus() const { return Focused; } // A row, or a choice. "Swap" is choice 0. For reset, 0 is yes, and "no" starts focused
	FString Message() const;                // What it waits for, asks or tells
	TArray<FString> Choices() const;
	bool WantsToClose() const { return bClose; }
	bool IsAnythingHeld() const { return !Held.IsEmpty(); }
	int32 FocusInList() const { return Now == EState::List ? Focused : ListFocus; }
	FString Title() const { return Controls->Word(TEXT("set.remap")); }

	// After every real change, so that it can be saved and used at once.
	TFunction<void()> OnChanged;

private:
	const FCabControls* Controls;
	FCabControlSettings* Settings;
	int32 Player;
	ECabDevice Shown;
	EState Now = EState::List;
	int32 Focused = 0;
	int32 ListFocus = 0;   // To come back to
	FString Said;
	FCabSlot Waiting;      // Listening for this
	FCabButton Wanted;     // Asking about this
	bool bAboutReset = false;
	bool bClose = false;
	TSet<FKey> Held;
	TSet<FKey> Ignored;    // Until they are let go
	TSet<FKey> Pushed;     // Sticks and triggers that were away from rest before listening
	FVector2D MouseMoved = FVector2D::ZeroVector; // Since listening began

	void Go(EState Next, const FString& Message = FString(), int32 Focus = 0);
	void Hear(FKey Key);
	void Choose(const FCabButton& Button);
	void Changed();
};

// Sizes for a window, in its pixels.
struct CABINPUT_API FCabRemapSizes
{
	float Text = 0.f; // Height of the smallest text
	float Row = 0.f;
	int32 RowsShown = 0; // The list scrolls

	static FCabRemapSizes For(FIntPoint Window);
	// The first row to draw, so that the focused one can be seen.
	static int32 FirstRow(int32 Focus, int32 Rows, int32 RowsShown);
};

// Draws it, and passes on keys, sticks and clicks.
class CABINPUT_API SCabRemapScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabRemapScreen) {}
		// Once it is done and every key is up
		SLATE_EVENT(FSimpleDelegate, OnClose)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, TSharedRef<FCabRemapScreen> InScreen);

	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& Geometry, const FAnalogInputEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnFocusLost(const FFocusEvent& Event) override;
	virtual void Tick(const FGeometry& Geometry, const double Time, const float Seconds) override;

private:
	TSharedPtr<FCabRemapScreen> Screen;
	FSimpleDelegate OnClose;
	FIntPoint Window = FIntPoint::ZeroValue;
	bool bDirty = true;

	void After();
	void Draw(float Scale);
};
