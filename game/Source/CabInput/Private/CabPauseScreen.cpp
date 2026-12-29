#include "CabPauseScreen.h"

#include "CabMenuKeys.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void FCabPauseMenu::Down(FKey Key, bool bRepeat)
{
	const ECabMenuKey Does = CabMenuKey(Key);
	if (Does == ECabMenuKey::Up || Does == ECabMenuKey::Down)
	{
		Focused = (Focused + (Does == ECabMenuKey::Down ? 1 : Rows - 1)) % Rows;
		return;
	}
	if (bRepeat) { return; }
	const bool bBack = Does == ECabMenuKey::Back || PauseKeys.Contains(Key);
	if (!bBack && Does != ECabMenuKey::Accept) { return; }
	Held.Add(Key);
	Chosen = bBack ? ECabPauseRow::Resume : (ECabPauseRow)Focused;
}

void FCabPauseMenu::Up(FKey Key) { Held.Remove(Key); }

// Plain, with the engine's own look, until the art guide exists
void SCabPauseScreen::Construct(const FArguments& Args, TSharedRef<FCabPauseMenu> InMenu)
{
	Menu = InMenu;
	OnChosen = Args._OnChosen;
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Chosen(0.95f, 0.65f, 0.1f, 1.f), Dark(0.01f, 0.01f, 0.01f, 1.f);
	const TWeakPtr<SCabPauseScreen> Weak = SharedThis(this);
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 28.f)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 34)).Text(FText::FromString(Args._Title))
		];
	for (int32 i = 0; i < FMath::Min(FCabPauseMenu::Rows, Args._Words.Num()); ++i)
	{
		const TSharedRef<FCabPauseMenu> Mine = InMenu;
		List->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			SNew(SBox).WidthOverride(520.f).HeightOverride(52.f)
			[
				// It never takes the focus, because this widget must keep it
				SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
				.OnClicked_Lambda([Weak, i]
				{
					if (const TSharedPtr<SCabPauseScreen> Self = Weak.Pin())
					{
						Self->Menu->Click(i);
						Self->After();
					}
					return FReply::Handled();
				})
				[
					SNew(SBorder).BorderImage(White).HAlign(HAlign_Center).VAlign(VAlign_Center)
					.BorderBackgroundColor_Lambda([Mine, i, Chosen] { return Mine->Focus() == i ? Chosen : FLinearColor(0.06f, 0.08f, 0.12f, 1.f); })
					[
						SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 20)).Text_Lambda([Word = Args._Words[i]] { return FText::FromString(Word()); })
						.ColorAndOpacity_Lambda([Mine, i, Dark] { return FSlateColor(Mine->Focus() == i ? Dark : FLinearColor::White); })
					]
				]
			]
		];
	}
	ChildSlot[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.7f)).HAlign(HAlign_Center).VAlign(VAlign_Center)[List]];
}

FReply SCabPauseScreen::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Down(Event.GetKey(), Event.IsRepeat());
	return FReply::Handled(); // Everything, so that nothing flies the cab from here
}

FReply SCabPauseScreen::OnKeyUp(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Up(Event.GetKey());
	After();
	return FReply::Handled();
}
