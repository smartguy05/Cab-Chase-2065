#include "CabPlayerInput.h"

#include "Algo/AllOf.h"

namespace
{
	const FName Steer = "steer";
	const FName Climb = "climb";
	const FName Look = "look";
	const FName Pause = "pause";
	const ECabDevice Devices[] = { ECabDevice::Gamepad, ECabDevice::Keyboard };

	bool IsStick(const FKey& Key)
	{
		return Key == EKeys::Gamepad_LeftX || Key == EKeys::Gamepad_LeftY || Key == EKeys::Gamepad_RightX || Key == EKeys::Gamepad_RightY;
	}
	const FKey PadKeys[] = { EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right };
	bool IsMouseMovement(const FKey& Key) { return Key == EKeys::MouseX || Key == EKeys::MouseY; }

	FVector2D Direction(ECabPart Part)
	{
		switch (Part)
		{
		case ECabPart::Left: return { -1., 0. };
		case ECabPart::Right: return { 1., 0. };
		case ECabPart::Up: return { 0., 1. };
		case ECabPart::Down: return { 0., -1. };
		default: return { 1., 0. };
		}
	}

	// The slot that shares its button with this one, a tap with a hold. None if this layout keeps them apart.
	const FCabSlot* Partner(const FCabControls& Controls, ECabDevice Device, const FCabLayout& Layout, const FCabSlot& Slot, const FCabButton& Button)
	{
		for (const TPair<FCabSlot, FCabButton>& Other : Layout.Buttons)
		{
			if (Other.Value == Button && !(Other.Key == Slot) && Controls.MayShare(Device, Slot, Other.Key)) { return &Other.Key; }
		}
		return nullptr;
	}

	const FString& How(const FCabAction& Action, ECabDevice Device) { return Device == ECabDevice::Gamepad ? Action.GamepadHow : Action.KeyboardHow; }
}

void FCabPlayerInput::SetChoices(const FCabPlayerControls& InChoices)
{
	ReleaseAll();
	Choices = InChoices;
}

void FCabPlayerInput::Raw(FKey Key, float Value)
{
	if (!FMath::IsFinite(Value)) { Value = 0.f; }
	// Unreal reports a push twice. Only the one that a layout can hold counts
	const FCabButton Button = FCabButton::From(Key, Value < 0.f ? -1.f : 1.f);
	if (!Button.IsValid() || Button.Key != Key) { return; }

	float& Now = Reads.FindOrAdd(Key);
	const float Before = Now;
	Now = IsMouseMovement(Key) ? Now + Value : FMath::Clamp(Value, -1.f, 1.f);
	const float Least = Button.Device() == ECabDevice::Gamepad ? Choices.Gamepad.DeadZone : 0.f;
	if (FMath::Abs(Value) > Least && Now != Before) { Last = Button.Device(); }
}

float FCabPlayerInput::Amount(ECabDevice Device, const FCabButton& Button) const
{
	const float Read = Reads.FindRef(Button.Key);
	if (Button.Way == 0) { return FMath::Abs(Read); }
	const float Push = FMath::Max(0.f, Read * Button.Way);
	const float DeadZone = Choices.For(Device).DeadZone;
	return !IsStick(Button.Key) ? Push : Push <= DeadZone ? 0.f : FMath::Min(1.f, (Push - DeadZone) / (1.f - DeadZone));
}

// What one button does to one action that has no direction. Gives whether the action is on.
bool FCabPlayerInput::Press(FHeld& Held, bool bDown, bool bWasDown, bool bTap, bool bShares, bool bToggle, float Seconds)
{
	const FCabInputTuning& Tuning = Controls->Tuning();
	const bool bPressed = bDown && !bWasDown, bLetGo = !bDown && bWasDown;
	if (!bShares)
	{
		if (bPressed && bToggle) { Held.bToggledOn = !Held.bToggledOn; }
		return bToggle ? Held.bToggledOn : bDown;
	}

	// A tap and a hold on one button. Both go through the same steps here, and each answers for itself.
	bool bTapped = false, bHeldLong = false, bSecondTap = false, bOneTap = false;
	if (bPressed)
	{
		bSecondTap = bToggle && Held.bWaiting;
		Held.bUsed = bSecondTap;
		Held.bWaiting = false;
		Held.Seconds = 0.f;
	}
	else if (bDown && !Held.bUsed)
	{
		Held.Seconds += Seconds;
		bHeldLong = Held.Seconds >= Tuning.HoldSeconds;
		Held.bUsed = bHeldLong;
	}
	else if (bLetGo && !Held.bUsed)
	{
		bTapped = true;
		Held.bWaiting = bToggle;
		Held.Seconds = 0.f;
	}
	else if (!bDown && Held.bWaiting)
	{
		Held.Seconds += Seconds;
		bOneTap = Held.Seconds > Tuning.DoubleTapSeconds;
		Held.bWaiting = !bOneTap;
	}
	if (bTap) { return bToggle ? bSecondTap : bTapped; }
	if (!bToggle) { return bDown && Held.bUsed; }
	if (bHeldLong || bOneTap) { Held.bToggledOn = !Held.bToggledOn; }
	return Held.bToggledOn;
}

// A thumb that slips on the D-pad presses two ways at once, such as the radio and the GPS. Only the one held longest counts.
bool FCabPlayerInput::Settle(FHeld& Held, bool bTapped, int32 Way)
{
	const double Slip = Controls->Tuning().SlipSeconds;
	if (bTapped)
	{
		Held.bPending = true;
		Held.TapFrom = Pad[Way].From;
		Held.TapTo = Pad[Way].To;
	}
	if (!Held.bPending || Clock < Held.TapTo + Slip) { return false; }
	Held.bPending = false;
	const double Mine = Held.TapTo - Held.TapFrom;
	for (int32 i = 0; i < UE_ARRAY_COUNT(Pad); ++i)
	{
		const double To = Pad[i].bDown ? Clock : Pad[i].To, Its = To - Pad[i].From;
		if (i == Way || Pad[i].From > Held.TapTo + Slip || To < Held.TapFrom - Slip) { continue; }
		if (Its > Mine || (Its == Mine && (Pad[i].From < Held.TapFrom || (Pad[i].From == Held.TapFrom && i > Way)))) { return false; }
	}
	return true;
}

void FCabPlayerInput::Tick(float Seconds)
{
	const FCabInputTuning& Tuning = Controls->Tuning();
	Seconds = FMath::IsFinite(Seconds) ? FMath::Max(0.f, Seconds) : 0.f;
	Clock += Seconds;
	for (int32 i = 0; i < UE_ARRAY_COUNT(Pad); ++i)
	{
		const bool bDown = Reads.FindRef(PadKeys[i]) >= (Pad[i].bDown ? Tuning.ReleaseAt : Tuning.PressAt);
		if (bDown != Pad[i].bDown) { (bDown ? Pad[i].From : Pad[i].To) = Clock; }
		Pad[i].bDown = bDown;
	}
	const FCabLayout& WithMouse = Choices.Keyboard;
	Moved = FVector2D(Reads.FindRef(EKeys::MouseX), Reads.FindRef(EKeys::MouseY) * (WithMouse.bInvertClimb ? -1.f : 1.f)) * WithMouse.MouseSpeed;
	for (const FCabAction& Action : Controls->Actions())
	{
		FVector2D Pushed = FVector2D::ZeroVector, Keys = FVector2D::ZeroVector, Mouse = FVector2D::ZeroVector;
		bool bAnyOn = false;
		for (ECabPart Part : Action.Parts)
		{
			const FCabSlot Slot{ Action.Id, Part };
			FVector2D Way = Direction(Part), EventWay = Way;
			bool bOn = false;
			for (ECabDevice Device : Devices)
			{
				const FCabLayout& Layout = Choices.For(Device);
				const FCabButton* Button = Layout.Buttons.Find(Slot);
				if (!Button) { continue; }
				// On a gamepad, upside down is for the stick that points, not for the triggers. The mouse has its own, above
				const bool bFlies = Action.Id == (Device == ECabDevice::Gamepad ? Look : Climb);
				Way = Direction(Part);
				if (bFlies && Layout.bInvertClimb) { Way.Y = -Way.Y; } // Never left and right
				float Now = Amount(Device, *Button);
				if (IsMouseMovement(Button->Key))
				{
					if (!Layout.bMouseFlies) { Mouse += Way * Now * Layout.MouseSpeed; }
					continue;
				}
				// Esc pauses wherever pause has gone, so that the menu can always be reached
				if (Action.Id == Pause && Device == ECabDevice::Keyboard) { Now = FMath::Max(Now, Amount(Device, { EKeys::Escape })); }

				FHeld& Held = Holds[(int32)Device].FindOrAdd(Slot);
				const bool bWasDown = Held.bDown;
				Held.bDown = Now >= (bWasDown ? Tuning.ReleaseAt : Tuning.PressAt);
				const FCabSlot* Shared = Partner(*Controls, Device, Layout, Slot, *Button);
				const bool bTap = Shared && How(Action, Device) == TEXT("Tap");
				const bool bToggle = Layout.Toggled.Contains(bTap ? Shared->Action : Action.Id);
				bool bOnHere = Press(Held, Held.bDown, bWasDown, bTap, Shared != nullptr, bToggle, Seconds);
				const int32 PadWay = bTap && !bToggle ? MakeArrayView(PadKeys).Find(Button->Key) : INDEX_NONE;
				if (PadWay != INDEX_NONE) { bOnHere = Settle(Held, bOnHere, PadWay); }
				if (bOnHere && !bOn) { EventWay = Way; }
				bOn |= bOnHere;

				// A button that does two things, or a toggle, is on or off. The others give as much as they are pushed
				const float Gives = Shared || bToggle ? (bOnHere ? 1.f : 0.f) : Now;
				(Button->Way == 0 ? Keys : Pushed) += Way * Gives;
			}
			SetOn(Slot, bOn, EventWay);
			bAnyOn |= bOn;
		}

		FCabActionState& State = States.FindOrAdd(Action.Id);
		auto Limit = [](const FVector2D& V) { return FVector2D(FMath::Clamp(V.X, -1., 1.), FMath::Clamp(V.Y, -1., 1.)); };
		Keys = Limit(Keys);
		if (Action.Id == Steer)
		{
			// Keys are all or nothing, so they ease in. Letting go, or turning the other way, starts again from the middle
			if (Eased * Keys.X <= 0.) { Eased = 0.; }
			Eased = Tuning.KeyboardEaseSeconds > 0.f ? FMath::FInterpConstantTo(Eased, Keys.X, (double)Seconds, 1. / Tuning.KeyboardEaseSeconds) : Keys.X;
			Keys.X = Eased;
		}
		State.Push = Limit(Pushed + Keys) + Mouse;
		State.Value = State.Push;
		if (Action.Id == Steer) { State.Value.X = ShapeSteering(State.Push.X, Tuning.SteerPower); }
		State.bActive = bAnyOn || (Action.Parts.Num() > 1 && !State.Value.IsZero());
	}
	Reads.Remove(EKeys::MouseX);
	Reads.Remove(EKeys::MouseY);
}

void FCabPlayerInput::SetOn(const FCabSlot& Slot, bool bOn, const FVector2D& Way)
{
	if (bOn && !On.Contains(Slot))
	{
		On.Add(Slot, Way);
		Events.Add({ Slot.Action, true, Way });
	}
	FVector2D Started;
	if (!bOn && On.RemoveAndCopyValue(Slot, Started)) { Events.Add({ Slot.Action, false, Started }); }
}

FCabActionState FCabPlayerInput::Get(FName Action) const { return States.FindRef(Action); }

TArray<FCabInputEvent> FCabPlayerInput::TakeEvents() { return MoveTemp(Events); }

void FCabPlayerInput::ReleaseAll(bool bKeepToggles)
{
	Reads.Reset();
	for (FPadPress& One : Pad) { One = FPadPress(); }
	Eased = 0.;
	Moved = FVector2D::ZeroVector;
	for (TMap<FCabSlot, FHeld>& Device : Holds)
	{
		for (TPair<FCabSlot, FHeld>& Pair : Device)
		{
			const bool bStays = bKeepToggles && Pair.Value.bToggledOn;
			Pair.Value = FHeld();
			Pair.Value.bToggledOn = bStays;
		}
	}
	for (const FCabAction& Action : Controls->Actions())
	{
		bool bStays = false;
		for (ECabPart Part : Action.Parts)
		{
			const FCabSlot Slot{ Action.Id, Part };
			const bool bThis = Holds[0].FindRef(Slot).bToggledOn || Holds[1].FindRef(Slot).bToggledOn;
			if (!bThis) { SetOn(Slot, false, FVector2D::ZeroVector); }
			bStays |= bThis;
		}
		if (!bStays) { States.Remove(Action.Id); }
	}
}

float FCabPlayerInput::ShapeSteering(float Push, float Power)
{
	return FMath::Sign(Push) * FMath::Pow(FMath::Min(1.f, FMath::Abs(Push)), Power);
}

namespace
{
	// As SCabWords reads it. A few keys are signs that mean something there
	FString Marked(const FCabButton& Button, FString Name)
	{
		Name.ReplaceInline(TEXT("&"), TEXT("&amp;"));
		Name.ReplaceInline(TEXT("<"), TEXT("&lt;"));
		Name.ReplaceInline(TEXT(">"), TEXT("&gt;"));
		return FString::Printf(TEXT("<key id=\"%s\">%s</>"), *FCabControls::ButtonWordId(Button).RightChop(4), *Name);
	}
}

FString CabPrompt::Action(const FCabControls& Controls, const FCabPlayerControls& Choices, ECabDevice Device, FName Action, bool bPictures)
{
	auto Named = [&](const FCabButton& Button) { const FString Name = Controls.ButtonName(Button); return bPictures ? Marked(Button, Name) : Name; };
	const FCabAction* Found = Controls.Find(Action);
	if (!Found) { return {}; }
	const FCabLayout& Layout = Choices.For(Device);
	if (!Layout.Buttons.Contains({ Action, Found->Parts[0] })) { return {}; } // Not needed on this device
	const FString Or = TEXT(" ") + Controls.Word(TEXT("controls.or")) + TEXT(" ");
	auto With = [&Controls](const TCHAR* Row, const FString& Buttons) { return Controls.Word(Row) + TEXT(" ") + Buttons; };

	TArray<FCabButton> Buttons;
	for (ECabPart Part : Found->Parts) { Buttons.Add(Layout.Buttons.FindRef({ Action, Part })); }
	if (Buttons.Num() == 1)
	{
		const FString Name = Named(Buttons[0]);
		const FCabSlot* Shared = Partner(Controls, Device, Layout, { Action }, Buttons[0]);
		const FString& Usual = How(*Found, Device);
		const bool bTap = Usual == TEXT("Tap");
		if (Shared && bTap && Layout.Toggled.Contains(Shared->Action)) { return With(TEXT("controls.double_tap"), Name); }
		if (bTap || Layout.Toggled.Contains(Action)) { return With(TEXT("controls.tap"), Name); }
		if (Usual == TEXT("Hold")) { return With(TEXT("controls.hold"), Name); }
		return With(IsStick(Buttons[0].Key) ? TEXT("controls.push") : TEXT("controls.press"), Name);
	}

	// A whole stick or the mouse has one name. Left, right, up, down is the order of the parts
	auto Is = [&Buttons](const FKey& X, const FKey& Y)
	{
		return Buttons.Num() == 4 && Buttons[0] == FCabButton{ X, -1 } && Buttons[1] == FCabButton{ X, 1 } && Buttons[2] == FCabButton{ Y, 1 } && Buttons[3] == FCabButton{ Y, -1 };
	};
	if (Is(EKeys::MouseX, EKeys::MouseY)) { return With(TEXT("controls.move"), Controls.Word(TEXT("key.mouse"))); }
	if (Is(EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY)) { return With(TEXT("controls.move"), Named({ EKeys::Gamepad_LeftThumbstick })); }
	if (Is(EKeys::Gamepad_RightX, EKeys::Gamepad_RightY)) { return With(TEXT("controls.move"), Named({ EKeys::Gamepad_RightThumbstick })); }

	// "Left stick left or right", not "Left stick left or Left stick right"
	auto Group = [](const FCabButton& Button) { return Button.Way ? Button.Key.ToString() : Button.Key.ToString().StartsWith(TEXT("Gamepad_DPad_")) ? FString(TEXT("D-pad")) : FString(); };
	FString Names = Named(Buttons[0]);
	for (int32 i = 1; i < Buttons.Num(); ++i)
	{
		const FString Before = Controls.ButtonName(Buttons[i - 1]);
		FString Name = Named(Buttons[i]);
		int32 Space;
		if (!bPictures && !Group(Buttons[i]).IsEmpty() && Group(Buttons[i]) == Group(Buttons[i - 1]) && Name.FindLastChar(TEXT(' '), Space) && Before.StartsWith(Name.Left(Space + 1)))
		{
			Name.RightChopInline(Space + 1);
		}
		Names += (i == Buttons.Num() - 1 ? Or : FString(TEXT(", "))) + Name;
	}
	const bool bSticks = Algo::AllOf(Buttons, [](const FCabButton& Button) { return IsStick(Button.Key); });
	const bool bMouse = Algo::AllOf(Buttons, [](const FCabButton& Button) { return IsMouseMovement(Button.Key); });
	const FString& Usual = How(*Found, Device);
	const TCHAR* Pressed = Usual == TEXT("Tap") ? TEXT("controls.tap") : Usual == TEXT("Hold") ? TEXT("controls.hold") : TEXT("controls.press");
	return With(bSticks ? TEXT("controls.push") : bMouse ? TEXT("controls.move") : Pressed, Names);
}

FString CabPrompt::Fill(const FString& Text, const FCabControls& Controls, const FCabPlayerControls& Choices, ECabDevice Device, bool bPictures)
{
	FString Made;
	int32 At = 0;
	while (At < Text.Len())
	{
		const int32 Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, At);
		const int32 Close = Open == INDEX_NONE ? INDEX_NONE : Text.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
		if (Close == INDEX_NONE) { break; }
		const FString Name = Text.Mid(Open + 1, Close - Open - 1);
		const FString Words = Name.Len() < NAME_SIZE ? CabPrompt::Action(Controls, Choices, Device, FName(*Name, FNAME_Find), bPictures) : FString();
		Made += Text.Mid(At, Open - At) + (Words.IsEmpty() ? TEXT("{") + Name + TEXT("}") : Words);
		At = Close + 1;
	}
	return Made + Text.Mid(At);
}
