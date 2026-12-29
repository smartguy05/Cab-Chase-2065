#pragma once

#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"

enum class ECabPauseRow : uint8 { Resume, Controls, Cab, Quit };

// The rules of the pause screen, for the player who paused, without drawing anything. Always the same keys, like the Remap controls screen.
class CABINPUT_API FCabPauseMenu
{
public:
	// PauseKeys are this player's own pause buttons. They close it again.
	explicit FCabPauseMenu(TSet<FKey> InPauseKeys) : PauseKeys(MoveTemp(InPauseKeys)) {}

	static constexpr int32 Rows = 4;
	int32 Focus() const { return Focused; }
	void Down(FKey Key, bool bRepeat = false);
	void Up(FKey Key);
	void Click(int32 Row) { Focused = Row; Chosen = (ECabPauseRow)Row; }
	void ReleaseAll() { Held.Reset(); }
	void Again() { Chosen.Reset(); } // The screen stays open after this choice
	// What was chosen, once every key is up, or the game would take the end of the press as its own.
	TOptional<ECabPauseRow> Choice() const { return Held.IsEmpty() ? Chosen : TOptional<ECabPauseRow>(); }

private:
	TSet<FKey> PauseKeys;
	TSet<FKey> Held;
	int32 Focused = 0;
	TOptional<ECabPauseRow> Chosen;
};

class CABINPUT_API SCabPauseScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabPauseScreen) {}
		SLATE_ARGUMENT(FString, Title)
		SLATE_ARGUMENT(TArray<TFunction<FString()>>, Words) // One for each row
		SLATE_EVENT(FSimpleDelegate, OnChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, TSharedRef<FCabPauseMenu> InMenu);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override { return FReply::Handled(); }
	virtual void OnFocusLost(const FFocusEvent& Event) override { Menu->ReleaseAll(); }

private:
	TSharedPtr<FCabPauseMenu> Menu;
	FSimpleDelegate OnChosen;

	void After() { if (Menu->Choice()) { OnChosen.ExecuteIfBound(); } }
};
