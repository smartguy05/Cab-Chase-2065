#pragma once

#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"

// One row to choose, and what it would do.
struct FCabShopRow
{
	FString Name;
	FString State;                 // On the right
	FString About;                 // Below the bars while the row is chosen
	TArray<double> Would;          // The bars with this. Empty if it changes none
	TOptional<FLinearColor> Swatch;
	bool bTurns = false;           // Left and right change it, instead of the page
};

struct FCabShopBar
{
	FString Name;
	double Is = 0;
	double Most = 10;
	bool bPercent = false;
};

// A page beside something on show. docs/gameplay/screens.md, Garage.
struct FCabShopPage
{
	FString Title;
	FString Purse;
	FString Text;
	TArray<FString> Tabs;
	int32 Tab = 0;
	TArray<FCabShopBar> Bars;
	TArray<FCabShopRow> Rows; // At least one
	int32 Focus = 0;
	FString Change;           // How a bar before and after is written, with {old} and {new}
	FString GamepadHelp;
	FString KeyboardHelp;
	bool bTypes = false;      // Letters are typed here, so they turn and change nothing else
};

struct FCabShopChoice
{
	enum class EKind : uint8 { Row, Focus, Turn, Tab, Back, Type };
	EKind Kind = EKind::Back;
	int32 Which = 0; // The row, or the tab
	int32 Way = 0;   // -1 or 1 for a turn. What was typed, or 0 to take a letter away
};

// The rules of such a screen, without drawing anything. Always the same keys, like the pause screen.
class CABINPUT_API FCabShopMenu
{
public:
	FCabShopPage Page;
	void SetPage(const FCabShopPage& New);
	int32 Focus() const { return Focused; }
	void Down(FKey Key, bool bRepeat = false);
	void Up(FKey Key);
	void Type(TCHAR Letter);
	void Axis(FKey Key, double Value);
	void Drag(FVector2D Pixels) { Dragged += Pixels; }
	void Hover(int32 Row) { Go(Row); }
	void Click(int32 Row) { Go(Row); Waiting = FCabShopChoice{ FCabShopChoice::EKind::Row, Row }; }
	void ClickTab(int32 Tab) { ToTab(Tab); }
	void ClickTurn(int32 Row, int32 Way) { Go(Row); Said.Add({ FCabShopChoice::EKind::Turn, Row, Way }); }
	void ReleaseAll() { Held.Reset(); Stick = FVector2D::ZeroVector; }
	bool OnGamepad() const { return bGamepad; }
	void SetGamepad(bool bIs) { bGamepad = bIs; }
	// The next thing that was chosen. A row or Back comes only once every key is up, or the game would take the end of the press as its own.
	TOptional<FCabShopChoice> Next();
	// How the player turns what is on show: the stick from -1 to 1, and the pixels dragged since the last time.
	FVector2D TurnStick() const;
	FVector2D TakeDragged() { const FVector2D Out = Dragged; Dragged = FVector2D::ZeroVector; return Out; }

private:
	int32 Focused = 0;
	bool bGamepad = false;
	TSet<FKey> Held;
	FVector2D Stick = FVector2D::ZeroVector;
	FVector2D Dragged = FVector2D::ZeroVector;
	TArray<FCabShopChoice> Said;
	TOptional<FCabShopChoice> Waiting;

	void Go(int32 Row);
	void ToTab(int32 Tab);
};

class CABINPUT_API SCabShopScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabShopScreen) {}
		SLATE_EVENT(FSimpleDelegate, OnChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, TSharedRef<FCabShopMenu> InMenu);
	void Rebuild(); // After the menu got another page

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyChar(const FGeometry& Geometry, const FCharacterEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& Geometry, const FAnalogInputEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnFocusLost(const FFocusEvent& Event) override { Menu->ReleaseAll(); }

private:
	TSharedPtr<FCabShopMenu> Menu;
	FSimpleDelegate OnChosen;
	TSharedPtr<class SScrollBox> List;
	TArray<TSharedPtr<SWidget>> RowWidgets;

	void After();
	TSharedRef<SWidget> Bar(int32 Index);
	TSharedRef<SWidget> Row(int32 Index);
};
