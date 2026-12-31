#pragma once

#include "InputCoreTypes.h"
#include "Widgets/SCompoundWidget.h"

// What a screen with a list shows: a title, a few words, facts in two columns and rows to choose from.
struct FCabListPage
{
	FString Title;
	FString Text;
	TArray<FString> Lines; // More to read, each by itself
	TArray<TPair<FString, FString>> Facts;
	TArray<FString> Rows; // At least one
	int32 Focus = 0;      // The row to begin on
	// For a row that is set right there, by left and right: its value now. The others are chosen. Fewer than the rows is fine
	TArray<TFunction<FString()>> Values;
	TFunction<void(int32 Row, int32 By, bool bRound)> Change;
	TFunction<FString(int32 Row)> Note; // A few words below about the row in front
	// Something to see beside the list, where there is room. It is told how to ask which row is in front
	TFunction<TSharedRef<SWidget>(TFunction<int32()> Focus)> Aside;
	double AsideWide = 560;
};

// The rules of such a screen, without drawing anything. Always the same keys, like the pause screen.
class CABINPUT_API FCabListMenu
{
public:
	static constexpr int32 Back = -1;
	explicit FCabListMenu(int32 InRows, int32 Focus = 0) : Rows(FMath::Max(1, InRows)), Focused(FMath::Clamp(Focus, 0, Rows - 1)) {}

	// Which rows are set by left and right, and who does it. Accept goes to the next value, and round to the first
	TSet<int32> Sets;
	TFunction<void(int32 Row, int32 By, bool bRound)> Change;

	int32 Focus() const { return Focused; }
	void Down(FKey Key, bool bRepeat = false);
	void Up(FKey Key) { Held.Remove(Key); }
	void Click(int32 Row, int32 By = 0);
	void ReleaseAll() { Held.Reset(); }
	// What was chosen, once every key is up, or the game would take the end of the press as its own.
	TOptional<int32> Choice() const { return Held.IsEmpty() ? Chosen : TOptional<int32>(); }

private:
	int32 Rows;
	int32 Focused;
	TSet<FKey> Held;
	TOptional<int32> Chosen;
};

class CABINPUT_API SCabListScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabListScreen) {}
		SLATE_ARGUMENT(FCabListPage, Page)
		SLATE_EVENT(FSimpleDelegate, OnChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, TSharedRef<FCabListMenu> InMenu);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override { return FReply::Handled(); }
	virtual void OnFocusLost(const FFocusEvent& Event) override { Menu->ReleaseAll(); }

private:
	TSharedPtr<FCabListMenu> Menu;
	FSimpleDelegate OnChosen;

	void After();
};
