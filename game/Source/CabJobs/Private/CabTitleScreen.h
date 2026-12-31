#pragma once

#include "CabListScreen.h"

// The title screen: the city, the name of the game and a short list. docs/gameplay/screens.md, Title.
struct FCabTitlePage
{
	FString Note; // Above the rows. May be empty
	struct FRow { FString Text; FString Small; TFunction<void()> Do; };
	TArray<FRow> Rows;
	int32 Focus = 0; // The row to begin on
	TFunction<void()> Back; // Unset on the first page
};

class SCabTitleScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabTitleScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&) {}
	void Open(const FCabTitlePage& InPage);
	void LetGo() { if (Menu) { Menu->ReleaseAll(); } }

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override { return FReply::Handled(); }
	virtual void OnFocusLost(const FFocusEvent& Event) override { LetGo(); }

private:
	FCabTitlePage Page;
	TSharedPtr<FCabListMenu> Menu;

	void After();
};
