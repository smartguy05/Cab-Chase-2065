#include "CabShopScreen.h"

#include "CabMenuKeys.h"
#include "CabSignals.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

using EKind = FCabShopChoice::EKind;

void FCabShopMenu::SetPage(const FCabShopPage& New)
{
	Page = New;
	Focused = FMath::Clamp(New.Focus, 0, FMath::Max(0, New.Rows.Num() - 1));
	Waiting.Reset();
	Said.Reset();
}

void FCabShopMenu::Go(int32 Row)
{
	if (Row == Focused || !Page.Rows.IsValidIndex(Row)) { return; }
	Focused = Row;
	Said.Add({ EKind::Focus, Row });
}

void FCabShopMenu::ToTab(int32 Tab)
{
	if (Page.Tabs.IsValidIndex(Tab) && Tab != Page.Tab) { Said.Add({ EKind::Tab, Tab }); }
}

void FCabShopMenu::Down(FKey Key, bool bRepeat)
{
	bGamepad = Key.IsGamepadKey();
	const int32 Rows = FMath::Max(1, Page.Rows.Num()), Tabs = Page.Tabs.Num();
	const ECabMenuKey Does = CabMenuKey(Key);
	if (Page.bTypes && !bGamepad)
	{
		if (Key == EKeys::BackSpace) { Said.Add({ EKind::Type, Focused, 0 }); return; }
		if (Does == ECabMenuKey::None) { return; } // Its letter comes by Type
		// Enter puts it up at once, and does not go from letter to letter
		if (Does == ECabMenuKey::Accept && !bRepeat) { Held.Add(Key); Waiting = FCabShopChoice{ EKind::Row, Rows - 1 }; return; }
	}
	int32 TabWay = Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Q ? -1 : Key == EKeys::Gamepad_RightShoulder || Key == EKeys::E ? 1 : 0;
	if (Does == ECabMenuKey::Up || Does == ECabMenuKey::Down)
	{
		Go((Focused + (Does == ECabMenuKey::Down ? 1 : Rows - 1)) % Rows);
		return;
	}
	if (Does == ECabMenuKey::Left || Does == ECabMenuKey::Right)
	{
		const int32 Way = Does == ECabMenuKey::Right ? 1 : -1;
		if (Page.Rows.IsValidIndex(Focused) && Page.Rows[Focused].bTurns)
		{
			Said.Add({ EKind::Turn, Focused, Way });
			return;
		}
		TabWay = Way;
	}
	if (bRepeat) { return; }
	if (TabWay != 0)
	{
		if (Tabs > 1) { ToTab((Page.Tab + TabWay + Tabs) % Tabs); }
		return;
	}
	Held.Add(Key);
	if (Does == ECabMenuKey::Back) { Waiting = FCabShopChoice{ EKind::Back }; }
	else if (Does == ECabMenuKey::Accept) { Waiting = FCabShopChoice{ EKind::Row, Focused }; }
}

void FCabShopMenu::Up(FKey Key) { Held.Remove(Key); }

void FCabShopMenu::Type(TCHAR Letter)
{
	if (Page.bTypes && FChar::IsPrint(Letter)) { Said.Add({ EKind::Type, Focused, (int32)Letter }); }
}

void FCabShopMenu::Axis(FKey Key, double Value)
{
	constexpr double Loose = 0.2;
	const double Much = FMath::Abs(Value) < Loose ? 0 : (Value - FMath::Sign(Value) * Loose) / (1 - Loose);
	if (Key == EKeys::Gamepad_RightX) { Stick.X = Much; }
	else if (Key == EKeys::Gamepad_RightY) { Stick.Y = Much; }
}

FVector2D FCabShopMenu::TurnStick() const
{
	const double Side = (Held.Contains(EKeys::D) ? 1 : 0) - (Held.Contains(EKeys::A) ? 1 : 0);
	const double Lift = (Held.Contains(EKeys::W) ? 1 : 0) - (Held.Contains(EKeys::S) ? 1 : 0);
	return Stick + FVector2D(Side, Lift);
}

TOptional<FCabShopChoice> FCabShopMenu::Next()
{
	if (!Said.IsEmpty())
	{
		const FCabShopChoice Out = Said[0];
		Said.RemoveAt(0);
		return Out;
	}
	if (!Waiting || !Held.IsEmpty()) { return {}; }
	const TOptional<FCabShopChoice> Out = Waiting;
	Waiting.Reset();
	return Out;
}

// ---- Drawing. Plain, like the other screens, until the art guide exists

namespace
{
	const FLinearColor Amber(0.95f, 0.65f, 0.1f, 1.f), Dark(0.01f, 0.01f, 0.01f, 1.f), Quiet(0.62f, 0.7f, 0.8f, 1.f), Empty(0.05f, 0.07f, 0.1f, 1.f);
	const FLinearColor RowBack(0.06f, 0.08f, 0.12f, 1.f);
	constexpr int32 Cells = 10;

	TSharedRef<STextBlock> Words(const FString& Text, int32 Size, const FLinearColor& Colour)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Colour).AutoWrapText(true).Text(FText::FromString(Text));
	}
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
}

void SCabShopScreen::Construct(const FArguments& Args, TSharedRef<FCabShopMenu> InMenu)
{
	Menu = InMenu;
	OnChosen = Args._OnChosen;
	Rebuild();
}

TSharedRef<SWidget> SCabShopScreen::Bar(int32 Index)
{
	const TSharedRef<FCabShopMenu> Mine = Menu.ToSharedRef();
	const FCabShopBar One = Mine->Page.Bars[Index];
	auto Would = [Mine, One, Index]
	{
		const FCabShopRow* Here = Mine->Page.Rows.IsValidIndex(Mine->Focus()) ? &Mine->Page.Rows[Mine->Focus()] : nullptr;
		return Here && Here->Would.IsValidIndex(Index) ? Here->Would[Index] : One.Is;
	};
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox);
	const int32 Count = One.bPercent ? Cells : FMath::RoundToInt(One.Most);
	for (int32 i = 0; i < Count; ++i)
	{
		const double At = (i + 0.5) / Count * One.Most;
		Line->AddSlot().FillWidth(1.f).Padding(1.5f, 0.f)
		[
			SNew(SBorder).BorderImage(White()).Padding(0.f).BorderBackgroundColor_Lambda([One, Would, At]
			{
				const double Then = Would();
				const bool bIs = At < One.Is, bWill = At < Then;
				return bIs && bWill ? FLinearColor(0.75f, 0.8f, 0.88f, 1.f) : bWill ? CabSignals::Good() : bIs ? CabSignals::Bad() : Empty;
			})[SNew(SBox).HeightOverride(14.f)]
		];
	}
	const FString Change = Mine->Page.Change;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.36f).VAlign(VAlign_Center)[Words(One.Name, 14, Quiet)]
		+ SHorizontalBox::Slot().FillWidth(0.42f).VAlign(VAlign_Center)[Line]
		+ SHorizontalBox::Slot().FillWidth(0.22f).VAlign(VAlign_Center).Padding(10.f, 0.f, 0.f, 0.f)
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14))
			.Text_Lambda([One, Would, Change]
			{
				auto Say = [&One](double Much) { return FString::FromInt(FMath::RoundToInt(Much)) + (One.bPercent ? TEXT("%") : TEXT("")); };
				const double Then = Would();
				return FText::FromString(FMath::IsNearlyEqual(Then, One.Is, 0.5) ? Say(One.Is) : Change.Replace(TEXT("{old}"), *Say(One.Is)).Replace(TEXT("{new}"), *Say(Then)));
			})
			.ColorAndOpacity_Lambda([One, Would] { const double Then = Would(); return FSlateColor(FMath::IsNearlyEqual(Then, One.Is, 0.5) ? FLinearColor::White : Then > One.Is ? CabSignals::Good() : CabSignals::Bad()); })]
		];
}

TSharedRef<SWidget> SCabShopScreen::Row(int32 Index)
{
	const TSharedRef<FCabShopMenu> Mine = Menu.ToSharedRef();
	const FCabShopRow One = Mine->Page.Rows[Index];
	const TWeakPtr<SCabShopScreen> Weak = SharedThis(this);
	auto Ink = [Mine, Index] { return FSlateColor(Mine->Focus() == Index ? Dark : FLinearColor::White); };
	const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 17)).Text(FText::FromString(One.Name)).ColorAndOpacity_Lambda(Ink)];
	if (One.Swatch)
	{
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(SBorder).BorderImage(White()).Padding(2.f).BorderBackgroundColor(FLinearColor::White)
			[SNew(SBorder).BorderImage(White()).Padding(0.f).BorderBackgroundColor(*One.Swatch)[SNew(SBox).WidthOverride(26.f).HeightOverride(18.f)]]
		];
	}
	Line->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 15)).Text(FText::FromString(One.State)).ColorAndOpacity_Lambda(Ink)];
	return SNew(SBox).HeightOverride(42.f)
	[
		// It never takes the focus, because this widget must keep it
		SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
		.OnHovered_Lambda([Weak, Index] { if (const TSharedPtr<SCabShopScreen> Self = Weak.Pin()) { Self->Menu->Hover(Index); Self->After(); } })
		.OnClicked_Lambda([Weak, Index, bTurns = One.bTurns]
		{
			if (const TSharedPtr<SCabShopScreen> Self = Weak.Pin())
			{
				if (bTurns) { Self->Menu->ClickTurn(Index, 1); }
				else { Self->Menu->Click(Index); }
				Self->After();
			}
			return FReply::Handled();
		})
		[
			SNew(SBorder).BorderImage(White()).Padding(FMargin(14.f, 0.f)).VAlign(VAlign_Center)
			.BorderBackgroundColor_Lambda([Mine, Index] { return Mine->Focus() == Index ? Amber : RowBack; })[Line]
		]
	];
}

void SCabShopScreen::Rebuild()
{
	const TSharedRef<FCabShopMenu> Mine = Menu.ToSharedRef();
	const FCabShopPage& Page = Mine->Page;
	const TWeakPtr<SCabShopScreen> Weak = SharedThis(this);
	const TSharedRef<SHorizontalBox> Tabs = SNew(SHorizontalBox);
	for (int32 i = 0; i < Page.Tabs.Num(); ++i)
	{
		const bool bHere = i == Page.Tab;
		Tabs->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
		[
			SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
			.OnClicked_Lambda([Weak, i] { if (const TSharedPtr<SCabShopScreen> Self = Weak.Pin()) { Self->Menu->ClickTab(i); Self->After(); } return FReply::Handled(); })
			[
				SNew(SBorder).BorderImage(White()).Padding(FMargin(10.f, 6.f)).BorderBackgroundColor(bHere ? Amber : RowBack)
				[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ColorAndOpacity(bHere ? Dark : FLinearColor::White).Text(FText::FromString(Page.Tabs[i]))]
			]
		];
	}
	const TSharedRef<SVerticalBox> Bars = SNew(SVerticalBox);
	for (int32 i = 0; i < Page.Bars.Num(); ++i) { Bars->AddSlot().AutoHeight().Padding(0.f, 3.f)[Bar(i)]; }
	SAssignNew(List, SScrollBox).ScrollBarVisibility(EVisibility::Collapsed);
	RowWidgets.Reset();
	for (int32 i = 0; i < Page.Rows.Num(); ++i) { RowWidgets.Add(Row(i)); List->AddSlot().Padding(0.f, 3.f)[RowWidgets.Last().ToSharedRef()]; }
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.36f)
		[
			SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor(0.01f, 0.015f, 0.03f, 0.93f)).Padding(FMargin(28.f, 22.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[Words(Page.Title, 26, FLinearColor::White)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f, 0.f, 10.f)[Words(Page.Purse, 17, Amber)]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)[Tabs]]
				+ SVerticalBox::Slot().AutoHeight()[Bars]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 15)).ColorAndOpacity(FLinearColor::White).AutoWrapText(true)
					.Text_Lambda([Mine] { return Mine->Page.Rows.IsValidIndex(Mine->Focus()) ? FText::FromString(Mine->Page.Rows[Mine->Focus()].About) : FText::GetEmpty(); })
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f)[Words(Page.Text, 17, Amber)]
				+ SVerticalBox::Slot().FillHeight(1.f)[List.ToSharedRef()]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular", 13)).ColorAndOpacity(Quiet).AutoWrapText(true)
					.Text_Lambda([Mine] { return FText::FromString(Mine->OnGamepad() ? Mine->Page.GamepadHelp : Mine->Page.KeyboardHelp); })
				]
			]
		]
		// Nothing here, so that what is on show can be seen
		+ SHorizontalBox::Slot().FillWidth(0.64f)[SNew(SBorder).BorderImage(White()).BorderBackgroundColor(FLinearColor::Transparent).Visibility(EVisibility::HitTestInvisible)]
	];
}

// The one who hears of it may close this screen, or give it another page
void SCabShopScreen::After()
{
	const TSharedRef<SWidget> Keep = AsShared();
	OnChosen.ExecuteIfBound();
	if (List && RowWidgets.IsValidIndex(Menu->Focus())) { List->ScrollDescendantIntoView(RowWidgets[Menu->Focus()], false); }
}

FReply SCabShopScreen::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Down(Event.GetKey(), Event.IsRepeat());
	After();
	return FReply::Handled(); // Everything, so that nothing flies the cab from here
}

FReply SCabShopScreen::OnKeyChar(const FGeometry&, const FCharacterEvent& Event)
{
	Menu->Type(Event.GetCharacter());
	After();
	return FReply::Handled();
}

FReply SCabShopScreen::OnKeyUp(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Up(Event.GetKey());
	After();
	return FReply::Handled();
}

FReply SCabShopScreen::OnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent& Event)
{
	Menu->Axis(Event.GetKey(), Event.GetAnalogValue());
	return FReply::Handled();
}

FReply SCabShopScreen::OnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	Menu->SetGamepad(false);
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SCabShopScreen::OnMouseButtonUp(const FGeometry&, const FPointerEvent&) { return FReply::Handled().ReleaseMouseCapture(); }

FReply SCabShopScreen::OnMouseMove(const FGeometry&, const FPointerEvent& Event)
{
	if (HasMouseCapture()) { Menu->Drag(Event.GetCursorDelta()); }
	return FReply::Handled();
}
