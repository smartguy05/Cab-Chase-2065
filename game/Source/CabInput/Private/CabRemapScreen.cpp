#include "CabRemapScreen.h"

#include "CabMenuKeys.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FString WithName(const FCabControls& Controls, const TCHAR* Row, const FString& Name)
	{
		return Controls.Word(Row).Replace(TEXT("{name}"), *Name, ESearchCase::CaseSensitive);
	}
}

TArray<FCabRemapRow> FCabRemapScreen::Rows() const
{
	const FCabLayout& Layout = Settings->Player(Player).For(Shown);
	auto Word = [this](const TCHAR* Row) { return Controls->Word(Row); };
	auto OnOrOff = [&Word](bool bOn) { return Word(bOn ? TEXT("set.on") : TEXT("set.off")); };

	TArray<FCabRemapRow> Made;
	Made.Add({ ECabRemapRow::Device, {}, Word(TEXT("set.remap_device")), Word(Shown == ECabDevice::Gamepad ? TEXT("set.remap_gamepad") : TEXT("set.remap_keyboard")) });
	for (const FCabSlot& Slot : Controls->Slots(Shown))
	{
		Made.Add({ ECabRemapRow::Button, Slot, Controls->SlotName(Slot), Controls->ButtonName(Layout.Buttons.FindRef(Slot)) });
	}
	for (const FCabAction& Action : Controls->Actions())
	{
		if (Action.bCanToggle && Layout.Buttons.Contains({ Action.Id }))
		{
			Made.Add({ ECabRemapRow::Toggle, { Action.Id }, WithName(*Controls, TEXT("set.remap_toggle"), Action.Name), OnOrOff(Layout.Toggled.Contains(Action.Id)) });
		}
	}
	Made.Add({ ECabRemapRow::Invert, {}, Word(TEXT("set.invert")), OnOrOff(Layout.bInvertClimb) });
	if (Shown == ECabDevice::Gamepad)
	{
		Made.Add({ ECabRemapRow::DeadZone, {}, Word(TEXT("set.dead_zone")), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Layout.DeadZone * 100.f)) });
	}
	else
	{
		Made.Add({ ECabRemapRow::MouseFlies, {}, Word(TEXT("set.mouse_flies")), OnOrOff(Layout.bMouseFlies) });
		Made.Add({ ECabRemapRow::MouseSpeed, {}, Word(TEXT("set.mouse_speed")), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Layout.MouseSpeed * 100.f)) });
	}
	Made.Add({ ECabRemapRow::Reset, {}, Word(TEXT("set.reset")), {} });
	Made.Add({ ECabRemapRow::Back, {}, Word(TEXT("common.back")), {} });
	return Made;
}

FString FCabRemapScreen::Message() const { return Now == EState::List ? FString() : Said; }

TArray<FString> FCabRemapScreen::Choices() const
{
	switch (Now)
	{
	case EState::Asking:
		return bAboutReset ? TArray<FString>{ Controls->Word(TEXT("common.yes")), Controls->Word(TEXT("common.no")) }
			: TArray<FString>{ Controls->Word(TEXT("set.remap_swap")), Controls->Word(TEXT("common.back")) };
	case EState::Telling:
		return { Controls->Word(TEXT("common.ok")) };
	default:
		return {};
	}
}

void FCabRemapScreen::Tell(const FString& Message)
{
	if (Message.IsEmpty()) { return; }
	Go(EState::Telling, Message, 0);
}

void FCabRemapScreen::Go(EState Next, const FString& Message, int32 Focus)
{
	if (Now == EState::List) { ListFocus = Focused; }
	Now = Next;
	Said = Message;
	MouseMoved = FVector2D::ZeroVector;
	Focused = Next == EState::List ? ListFocus : Focus;
}

void FCabRemapScreen::Changed()
{
	if (OnChanged) { OnChanged(); }
}

void FCabRemapScreen::Down(FKey Key, bool bRepeat)
{
	bRepeat |= Held.Contains(Key);
	Held.Add(Key);
	if (Ignored.Contains(Key)) { return; }

	if (Now == EState::Listening)
	{
		if (!bRepeat) { Hear(Key); }
		return;
	}
	const ECabMenuKey Menu = CabMenuKey(Key);
	const bool bAlong = Menu == ECabMenuKey::Left || Menu == ECabMenuKey::Right;
	const int32 Way = Menu == ECabMenuKey::Up || Menu == ECabMenuKey::Left ? -1 : 1;
	if (Menu == ECabMenuKey::None || (bRepeat && (Menu == ECabMenuKey::Accept || Menu == ECabMenuKey::Back))) { return; }

	if (Now != EState::List)
	{
		if (Menu == ECabMenuKey::Accept) { Click(Focused); }
		else if (Menu == ECabMenuKey::Back) { Go(EState::List); }
		else { Focused = FMath::Clamp(Focused + Way, 0, Choices().Num() - 1); }
	}
	else if (Menu == ECabMenuKey::Accept) { Click(Focused); }
	else if (Menu == ECabMenuKey::Back) { bClose = true; }
	else if (bAlong) { Step(Focused, Way, bRepeat); }
	else
	{
		// Past the end is the other end, but a held key stops there
		const int32 Count = Rows().Num(), Next = Focused + Way;
		Focused = bRepeat ? FMath::Clamp(Next, 0, Count - 1) : (Next + Count) % Count;
	}
}

void FCabRemapScreen::Up(FKey Key)
{
	Held.Remove(Key);
	Ignored.Remove(Key);
}

void FCabRemapScreen::Analog(FKey Key, float Value)
{
	if (Key == EKeys::MouseX || Key == EKeys::MouseY)
	{
		// A mouse is always moving a little, so only looking may ask for it, and only with a clear push
		if (Now != EState::Listening || Shown != ECabDevice::Keyboard || Waiting.Action != "look") { return; }
		double& Moved = Key == EKeys::MouseX ? MouseMoved.X : MouseMoved.Y;
		Moved += Value;
		if (FMath::Abs(Moved) >= Controls->Tuning().MousePush) { Choose(FCabButton::From(Key, Moved)); }
		return;
	}
	const FCabButton Button = FCabButton::From(Key, Value);
	if (FMath::Abs(Value) < Controls->Tuning().ReleaseAt || !Button.IsValid()) { Pushed.Remove(Key); }
	else if (Now != EState::Listening) { Pushed.Add(Key); }
	else if (!Pushed.Contains(Key) && Button.Device() == Shown && FMath::Abs(Value) >= Controls->Tuning().PressAt)
	{
		Pushed.Add(Key);
		// The same push may arrive again as a key that moves along the list
		for (const FKey& Same : { EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftStick_Right, EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down })
		{
			if (FCabButton::From(Same) == Button) { Ignored.Add(Same); }
		}
		Choose(Button);
	}
}

void FCabRemapScreen::ReleaseAll()
{
	Held.Reset();
	Ignored.Reset();
	Pushed.Reset();
}

void FCabRemapScreen::Hear(FKey Key)
{
	const bool bForEsc = Shown == ECabDevice::Keyboard && Waiting.Action == "pause";
	const bool bOtherBack = Shown == ECabDevice::Keyboard ? Key == EKeys::Gamepad_FaceButton_Right : Key == EKeys::LeftMouseButton;
	if ((Key == EKeys::Escape && !bForEsc) || bOtherBack)
	{
		Go(EState::List);
		return;
	}
	const FCabButton Button = FCabButton::From(Key);
	if (Button.IsValid() && Button.Device() == Shown) { Choose(Button); }
}

void FCabRemapScreen::Choose(const FCabButton& Button)
{
	Ignored.Append(Held);

	FCabLayout& Layout = Settings->Player(Player).For(Shown);
	const FCabRemapCheck Result = CabRemap::Check(*Controls, Shown, Layout, Waiting, Button);
	if (Result.Answer == FCabRemapCheck::Free)
	{
		const bool bNew = !(Layout.Buttons.FindRef(Waiting) == Button);
		CabRemap::Apply(*Controls, Shown, Layout, Waiting, Button, false);
		Go(EState::List);
		if (bNew) { Changed(); }
		return;
	}
	if (Result.Answer == FCabRemapCheck::Refused)
	{
		Go(EState::Telling, WithName(*Controls, TEXT("set.remap_refused"), Controls->SlotName(Waiting)), 0);
		return;
	}
	TArray<FString> Names;
	for (const FCabSlot& Slot : Result.Clashes) { Names.Add(Controls->SlotName(Slot)); }
	Wanted = Button;
	bAboutReset = false;
	Go(Result.bCanSwap ? EState::Asking : EState::Telling,
		WithName(*Controls, Result.bCanSwap ? TEXT("set.remap_clash") : TEXT("set.remap_no_swap"), FString::Join(Names, TEXT(", "))), 0);
}

void FCabRemapScreen::Click(int32 Index)
{
	if (Now == EState::Telling && Index == 0) { Go(EState::List); }
	else if (Now == EState::Asking && (Index == 0 || Index == 1))
	{
		FCabLayout& Layout = Settings->Player(Player).For(Shown);
		const FCabLayout Before = Layout;
		if (Index == 0 && bAboutReset) { Settings->Reset(Player, Shown); }
		else if (Index == 0) { CabRemap::Apply(*Controls, Shown, Layout, Waiting, Wanted, true); }
		Go(EState::List);
		if (!(Layout == Before)) { Changed(); }
	}
	else if (Now == EState::List)
	{
		const TArray<FCabRemapRow> All = Rows();
		if (!All.IsValidIndex(Index)) { return; }
		Focused = Index;
		switch (All[Index].Kind)
		{
		case ECabRemapRow::Button:
			Waiting = All[Index].Slot;
			Go(EState::Listening, WithName(*Controls, TEXT("set.remap_press"), All[Index].Name));
			break;
		case ECabRemapRow::Reset:
			bAboutReset = true;
			Go(EState::Asking, Controls->Word(TEXT("set.reset_ask")), 1);
			break;
		case ECabRemapRow::Back:
			bClose = true;
			break;
		default:
			Step(Index, 1);
		}
	}
}

void FCabRemapScreen::Step(int32 Index, int32 Way, bool bRepeat)
{
	const TArray<FCabRemapRow> All = Rows();
	if (Now != EState::List || !All.IsValidIndex(Index)) { return; }
	Focused = Index;
	FCabLayout& Layout = Settings->Player(Player).For(Shown);
	const FCabInputTuning& Tuning = Controls->Tuning();
	const ECabRemapRow Kind = All[Index].Kind;
	if (Kind == ECabRemapRow::DeadZone)
	{
		const float Before = Layout.DeadZone;
		Layout.DeadZone = FMath::Clamp((FMath::RoundToInt(Before / Tuning.DeadZoneStep) + Way) * Tuning.DeadZoneStep, 0.f, Tuning.DeadZoneMost);
		if (Layout.DeadZone != Before) { Changed(); }
		return;
	}
	if (Kind == ECabRemapRow::MouseSpeed)
	{
		const float Before = Layout.MouseSpeed;
		Layout.MouseSpeed = FMath::Clamp((FMath::RoundToInt(Before / Tuning.MouseSpeedStep) + Way) * Tuning.MouseSpeedStep, Tuning.MouseSpeedLeast, Tuning.MouseSpeedMost);
		if (Layout.MouseSpeed != Before) { Changed(); }
		return;
	}
	if (bRepeat) { return; } // Held down, a switch would flicker
	if (Kind == ECabRemapRow::Device)
	{
		Shown = Shown == ECabDevice::Gamepad ? ECabDevice::Keyboard : ECabDevice::Gamepad;
	}
	else if (Kind == ECabRemapRow::Toggle)
	{
		const FName Action = All[Index].Slot.Action;
		if (Layout.Toggled.Remove(Action) == 0) { Layout.Toggled.Add(Action); }
		Changed();
	}
	else if (Kind == ECabRemapRow::Invert)
	{
		Layout.bInvertClimb = !Layout.bInvertClimb;
		Changed();
	}
	else if (Kind == ECabRemapRow::MouseFlies)
	{
		Layout.bMouseFlies = !Layout.bMouseFlies;
		Changed();
	}
}

FCabRemapSizes FCabRemapSizes::For(FIntPoint Window)
{
	// 24 pixels at 1280 x 800, where the least is 20. A narrow window, as in split screen, keeps the size
	FCabRemapSizes Sizes;
	const float Height = FMath::Max(1, Window.Y);
	Sizes.Text = Height * 24.f / 800.f;
	Sizes.Row = Sizes.Text * 1.6f;
	Sizes.RowsShown = FMath::FloorToInt(Height * 0.7f / Sizes.Row);
	return Sizes;
}

int32 FCabRemapSizes::FirstRow(int32 Focus, int32 Rows, int32 RowsShown)
{
	return FMath::Clamp(Focus - RowsShown / 2, 0, FMath::Max(0, Rows - RowsShown));
}

// ---- Drawing. Like the other pages of the pause screen, and plain until the art guide exists

namespace
{
	const FLinearColor Behind(0.f, 0.f, 0.f, 0.6f), Panel(0.01f, 0.015f, 0.03f, 0.92f), Asks(0.02f, 0.03f, 0.05f, 1.f), Plain(0.06f, 0.08f, 0.12f, 1.f), Chosen(0.95f, 0.65f, 0.1f, 1.f), Dark(0.01f, 0.01f, 0.01f, 1.f);
}

void SCabRemapScreen::Construct(const FArguments& Args, TSharedRef<FCabRemapScreen> InScreen)
{
	Screen = InScreen;
	OnClose = Args._OnClose;
	bDirty = true;
	SetCanTick(true);
}

void SCabRemapScreen::Tick(const FGeometry& Geometry, const double Time, const float Seconds)
{
	SCompoundWidget::Tick(Geometry, Time, Seconds);
	const FVector2f Pixels(Geometry.GetAbsoluteSize());
	const FIntPoint Now(FMath::RoundToInt(Pixels.X), FMath::RoundToInt(Pixels.Y));
	if (bDirty || Now != Window)
	{
		Window = Now;
		bDirty = false;
		Draw(Geometry.Scale > 0.f ? Geometry.Scale : 1.f);
	}
}

void SCabRemapScreen::Draw(float Scale)
{
	const FCabRemapSizes Sizes = FCabRemapSizes::For(Window);
	const float Text = Sizes.Text / Scale, Row = Sizes.Row / Scale;
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::CeilToInt(Text * 72.f / 96.f)), Large = FCoreStyle::GetDefaultFontStyle("Bold", FMath::CeilToInt(Text * 1.5f * 72.f / 96.f));
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const TWeakPtr<SCabRemapScreen> Weak = SharedThis(this);
	const bool bList = Screen->State() == FCabRemapScreen::EState::List;

	auto Words = [&Font](const FString& What, bool bChosen)
	{
		return SNew(STextBlock).Font(Font).Text(FText::FromString(What)).ColorAndOpacity(bChosen ? Dark : FLinearColor::White).OverflowPolicy(ETextOverflowPolicy::Ellipsis);
	};
	// A button that never takes the focus, because this widget must keep it
	auto Pressable = [&](const TSharedRef<SWidget>& What, bool bChosen, TFunction<void(FCabRemapScreen&)> Do)
	{
		return SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
			.OnClicked_Lambda([Weak, Do]
			{
				if (const TSharedPtr<SCabRemapScreen> Self = Weak.Pin())
				{
					Do(*Self->Screen);
					Self->After();
				}
				return FReply::Handled();
			})
			[
				SNew(SBorder).BorderImage(White).BorderBackgroundColor(bChosen ? Chosen : Plain).Padding(FMargin(Text * 0.5f, 0.f)).VAlign(VAlign_Center)[What]
			];
	};

	const TArray<FCabRemapRow> Rows = Screen->Rows();
	const int32 Focus = bList ? Screen->Focus() : Screen->FocusInList();
	const int32 First = FCabRemapSizes::FirstRow(Focus, Rows.Num(), Sizes.RowsShown);
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	for (int32 i = First; i < FMath::Min(Rows.Num(), First + Sizes.RowsShown); ++i)
	{
		const FCabRemapRow& One = Rows[i];
		const bool bChosen = i == Focus;
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Fill)
			[
				Pressable(SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.6f).VAlign(VAlign_Center)[Words(One.Name, bChosen)]
					+ SHorizontalBox::Slot().FillWidth(0.4f).VAlign(VAlign_Center)[Words(One.Value, bChosen)],
					bChosen, [i](FCabRemapScreen& Mine) { Mine.Click(i); })
			];
		if (One.Kind == ECabRemapRow::DeadZone)
		{
			// For the mouse. Keys use left and right
			Line->AddSlot().AutoWidth()[Pressable(Words(TEXT("\x2212"), false), false, [i](FCabRemapScreen& Mine) { Mine.Step(i, -1); })];
			Line->AddSlot().AutoWidth()[Pressable(Words(TEXT("+"), false), false, [i](FCabRemapScreen& Mine) { Mine.Step(i, 1); })];
		}
		List->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(Row).Padding(FMargin(0.f, 0.f, 0.f, Row * 0.1f))[Line]];
	}

	// How far down the list this is. Without it nobody saw that there is more below
	const TSharedRef<SVerticalBox> Bar = SNew(SVerticalBox);
	const int32 Below = Rows.Num() - First - Sizes.RowsShown;
	if (First > 0) { Bar->AddSlot().FillHeight(First); }
	Bar->AddSlot().FillHeight(FMath::Min(Rows.Num(), Sizes.RowsShown))[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0.4f, 0.47f, 0.56f, 1.f)).Padding(0.f)];
	if (Below > 0) { Bar->AddSlot().FillHeight(Below); }
	const TSharedRef<SOverlay> All = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(FMath::Min(Text * 40.f, Window.X / Scale * 0.96f))
			[
				SNew(SBorder).BorderImage(White).BorderBackgroundColor(Panel).Padding(Text).Visibility(bList ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Text * 0.6f)[SNew(STextBlock).Font(Large).ColorAndOpacity(FLinearColor::White).Text(FText::FromString(Screen->Title()))]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f)[List]
						+ SHorizontalBox::Slot().AutoWidth().Padding(Text * 0.4f, 0.f, 0.f, Row * 0.1f)[SNew(SBox).WidthOverride(Text * 0.25f).Visibility(Rows.Num() > Sizes.RowsShown ? EVisibility::HitTestInvisible : EVisibility::Collapsed)[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Plain).Padding(0.f)[Bar]]]
					]
				]
			]
		];
	if (!bList)
	{
		const float Wide = FMath::Min(Text * 26.f, Window.X / Scale * 0.9f);
		const TSharedRef<SVerticalBox> Ask = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Text)
			[
				SNew(STextBlock).Font(Font).ColorAndOpacity(FLinearColor::White).WrapTextAt(Wide - Text * 2.f).Text(FText::FromString(Screen->Message()))
			];
		const TArray<FString> Choices = Screen->Choices();
		for (int32 i = 0; i < Choices.Num(); ++i)
		{
			const bool bChosen = i == Screen->Focus();
			Ask->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(Row).Padding(FMargin(0.f, 0.f, 0.f, Row * 0.1f))[Pressable(Words(Choices[i], bChosen), bChosen, [i](FCabRemapScreen& Mine) { Mine.Click(i); })]];
		}
		All->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(Wide)
			[
				SNew(SBorder).BorderImage(White).BorderBackgroundColor(Asks).Padding(Text)[Ask]
			]
		];
	}
	ChildSlot[SNew(SBorder).BorderImage(White).BorderBackgroundColor(Behind).Padding(0.f)[All]];
	// Slate has already measured everything for this frame. Without this the new rows have no height until the next one: a flash
	ChildSlot.GetWidget()->SlatePrepass(Scale);
}

void SCabRemapScreen::After()
{
	bDirty = true;
	// Only once every key is up, or the game would take the end of this press as its own
	if (Screen->WantsToClose() && !Screen->IsAnythingHeld()) { OnClose.ExecuteIfBound(); }
}

bool SCabRemapScreen::SupportsKeyboardFocus() const { return true; }

FReply SCabRemapScreen::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	Screen->Down(Event.GetKey(), Event.IsRepeat());
	After();
	return FReply::Handled(); // Everything, so that nothing flies the cab from here
}

FReply SCabRemapScreen::OnKeyUp(const FGeometry&, const FKeyEvent& Event)
{
	Screen->Up(Event.GetKey());
	After();
	return FReply::Handled();
}

FReply SCabRemapScreen::OnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent& Event)
{
	const FCabRemapScreen::EState Before = Screen->State();
	Screen->Analog(Event.GetKey(), Event.GetAnalogValue());
	if (Screen->State() != Before) { After(); }
	return FReply::Handled();
}

FReply SCabRemapScreen::OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	Screen->Down(Event.GetEffectingButton());
	After();
	return FReply::Handled().CaptureMouse(SharedThis(this));
}

FReply SCabRemapScreen::OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) { return OnMouseButtonDown(Geometry, Event); }

FReply SCabRemapScreen::OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
	Screen->Up(Event.GetEffectingButton());
	After();
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SCabRemapScreen::OnMouseMove(const FGeometry&, const FPointerEvent& Event)
{
	// Up is positive for the game, and negative for Slate
	const FCabRemapScreen::EState Before = Screen->State();
	const FVector2D Moved = Event.GetCursorDelta();
	Screen->Analog(EKeys::MouseX, Moved.X);
	Screen->Analog(EKeys::MouseY, -Moved.Y);
	if (Screen->State() != Before) { After(); }
	return FReply::Handled();
}

FReply SCabRemapScreen::OnMouseWheel(const FGeometry&, const FPointerEvent& Event)
{
	const bool bUp = Event.GetWheelDelta() > 0.f;
	const FKey Key = Screen->State() == FCabRemapScreen::EState::Listening ? (bUp ? EKeys::MouseScrollUp : EKeys::MouseScrollDown) : (bUp ? EKeys::Up : EKeys::Down);
	Screen->Down(Key);
	Screen->Up(Key);
	After();
	return FReply::Handled();
}

void SCabRemapScreen::OnFocusLost(const FFocusEvent&)
{
	Screen->ReleaseAll(); // The ends of these presses will go to somebody else
	After();
}
