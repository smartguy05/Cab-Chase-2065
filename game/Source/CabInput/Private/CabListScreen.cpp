#include "CabListScreen.h"

#include "CabMenuKeys.h"
#include "CabWords.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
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
	const bool bSets = Sets.Contains(Focused) && Change;
	if (Does == ECabMenuKey::Left || Does == ECabMenuKey::Right)
	{
		if (bSets) { Change(Focused, Does == ECabMenuKey::Right ? 1 : -1, false); }
		return;
	}
	if (bRepeat || (Does != ECabMenuKey::Back && Does != ECabMenuKey::Accept)) { return; }
	if (Does == ECabMenuKey::Accept && bSets) { Change(Focused, 1, true); return; }
	Held.Add(Key);
	Chosen = Does == ECabMenuKey::Back ? Back : Focused;
}

void FCabListMenu::Click(int32 Row, int32 By)
{
	Focused = Row;
	if (Sets.Contains(Row) && Change) { Change(Row, By ? By : 1, By == 0); }
	else { Chosen = Row; }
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
	for (const FString& One : Page.Lines) { List->AddSlot().AutoHeight().Padding(0.f, 6.f)[SNew(SCabWords).Text(FText::FromString(One)).Size(18).Wide(-1)]; }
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
		const TFunction<FString()> Value = Page.Values.IsValidIndex(i) ? Page.Values[i] : nullptr;
		const auto Ink = [Mine, i, Dark] { return FSlateColor(Mine->Focus() == i ? Dark : FLinearColor::White); };
		TSharedRef<SWidget> Inside = SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 19)).Text(FText::FromString(Page.Rows[i])).ColorAndOpacity_Lambda(Ink);
		if (Value)
		{
			auto Arrow = [&](const TCHAR* Sign, int32 By)
			{
				return SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(FMargin(12.f, 4.f)).VAlign(VAlign_Center)
					.OnClicked_Lambda([Mine, i, By] { Mine->Click(i, By); return FReply::Handled(); })
					[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 19)).Text(FText::FromString(Sign)).ColorAndOpacity_Lambda(Ink)];
			};
			Inside = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(18.f, 0.f)[Inside]
				+ SHorizontalBox::Slot().AutoWidth()[Arrow(TEXT("<"), -1)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(130.f).HAlign(HAlign_Center)
					[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 19)).ColorAndOpacity_Lambda(Ink).Text_Lambda([Value] { return FText::FromString(Value()); })]
				]
				+ SHorizontalBox::Slot().AutoWidth()[Arrow(TEXT(">"), 1)];
		}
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
					SNew(SBorder).BorderImage(White).HAlign(Value ? HAlign_Fill : HAlign_Center).VAlign(VAlign_Center)
					.BorderBackgroundColor_Lambda([Mine, i, Chosen] { return Mine->Focus() == i ? Chosen : FLinearColor(0.06f, 0.08f, 0.12f, 1.f); })
					[
						Inside
					]
				]
			]
		];
	}
	if (Page.Note)
	{
		// Room for two lines, so that nothing jumps when they change
		List->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
		[
			SNew(SBox).HeightOverride(56.f)
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ColorAndOpacity(Quiet).WrapTextAt(680.f)
				.Text_Lambda([InMenu, Note = Page.Note] { return FText::FromString(Note(InMenu->Focus())); })
			]
		];
	}
	constexpr float ListWide = 760;
	TSharedRef<SWidget> Beside = SNullWidget::NullWidget;
	if (Page.Aside)
	{
		// Half a screen has no room for it
		const float Needs = ListWide + Page.AsideWide + 40;
		Beside = SNew(SBox).WidthOverride(Page.AsideWide)
			.Visibility_Lambda([Weak, Needs] { const TSharedPtr<SCabListScreen> Self = Weak.Pin(); return Self && Self->GetTickSpaceGeometry().GetLocalSize().X >= Needs ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[Page.Aside([InMenu] { return InMenu->Focus(); })];
	}
	ChildSlot
	[
		SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.6f)).Padding(0.f)
		[
			// With a large display a long page would end below the picture
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(ListWide)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.01f, 0.015f, 0.03f, 0.92f)).Padding(34.f)[List]]]
			+ SHorizontalBox::Slot().AutoWidth().Padding(12.f, 0.f, 0.f, 0.f)[Beside]]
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
