#include "CabListScreen.h"

#include "CabMenuKeys.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void FCabListMenu::Down(FKey Key, bool bRepeat)
{
	const ECabMenuKey Does = CabMenuKey(Key);
	if (Does == ECabMenuKey::Up || Does == ECabMenuKey::Down)
	{
		Focused = (Focused + (Does == ECabMenuKey::Down ? 1 : Rows - 1)) % Rows;
		return;
	}
	if (bRepeat || (Does != ECabMenuKey::Back && Does != ECabMenuKey::Accept)) { return; }
	Held.Add(Key);
	Chosen = Does == ECabMenuKey::Back ? Back : Focused;
}

// Plain, like the pause screen, until the art guide exists
void SCabListScreen::Construct(const FArguments& Args, TSharedRef<FCabListMenu> InMenu)
{
	Menu = InMenu;
	OnChosen = Args._OnChosen;
	const FCabListPage& Page = Args._Page;
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Chosen(0.95f, 0.65f, 0.1f, 1.f), Dark(0.01f, 0.01f, 0.01f, 1.f), Quiet(0.62f, 0.7f, 0.8f, 1.f);
	const TWeakPtr<SCabListScreen> Weak = SharedThis(this);
	auto Words = [](const FString& Text, int32 Size, const FLinearColor& Colour)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Colour).AutoWrapText(true).Text(FText::FromString(Text));
	};
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[Words(Page.Title, 32, FLinearColor::White)];
	if (!Page.Text.IsEmpty()) { List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[Words(Page.Text, 18, Chosen)]; }
	for (const FString& One : Page.Lines) { List->AddSlot().AutoHeight().Padding(0.f, 6.f)[Words(One, 18, FLinearColor::White)]; }
	for (const TPair<FString, FString>& One : Page.Facts)
	{
		List->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(210.f)[Words(One.Key, 17, Quiet)]]
			+ SHorizontalBox::Slot().FillWidth(1.f)[Words(One.Value, 17, FLinearColor::White)]
		];
	}
	List->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(14.f)];
	for (int32 i = 0; i < Page.Rows.Num(); ++i)
	{
		const TSharedRef<FCabListMenu> Mine = InMenu;
		List->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			SNew(SBox).HeightOverride(48.f)
			[
				// It never takes the focus, because this widget must keep it
				SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
				.OnClicked_Lambda([Weak, i]
				{
					if (const TSharedPtr<SCabListScreen> Self = Weak.Pin())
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
						SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 19)).Text(FText::FromString(Page.Rows[i]))
						.ColorAndOpacity_Lambda([Mine, i, Dark] { return FSlateColor(Mine->Focus() == i ? Dark : FLinearColor::White); })
					]
				]
			]
		];
	}
	ChildSlot
	[
		SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(760.f)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.01f, 0.015f, 0.03f, 0.92f)).Padding(34.f)[List]]
		]
	];
}

// The one who hears of it may close this screen
void SCabListScreen::After()
{
	const TSharedRef<SWidget> Keep = AsShared();
	if (Menu->Choice()) { OnChosen.ExecuteIfBound(); }
}

FReply SCabListScreen::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Down(Event.GetKey(), Event.IsRepeat());
	return FReply::Handled(); // Everything, so that nothing flies the cab from here
}

FReply SCabListScreen::OnKeyUp(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Up(Event.GetKey());
	After();
	return FReply::Handled();
}
