#include "CabControls.h"

#include "Algo/AnyOf.h"
#include "CabLayout.h"
#include "Dom/JsonObject.h"
#include "Serialization/Csv/CsvParser.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	// Which directions an action has. The game's own code must know this to use them, so they are not in the data.
	TArray<ECabPart> PartsOf(FName Action)
	{
		if (Action == "steer" || Action == "radio" || Action == "tilt") { return { ECabPart::Left, ECabPart::Right }; }
		if (Action == "climb") { return { ECabPart::Up, ECabPart::Down }; }
		if (Action == "look") { return { ECabPart::Left, ECabPart::Right, ECabPart::Up, ECabPart::Down }; }
		return { ECabPart::Whole };
	}

	// A stick looks around by itself, so a gamepad needs no button for this
	bool IsForKeyboardOnly(FName Action) { return Action == "free_look"; }

	// Unreal's second report of a push, and the button that it is
	const TMap<FKey, FCabButton>& SecondNames()
	{
		static const TMap<FKey, FCabButton> Names = {
			{ EKeys::Gamepad_LeftStick_Left, { EKeys::Gamepad_LeftX, -1 } }, { EKeys::Gamepad_LeftStick_Right, { EKeys::Gamepad_LeftX, 1 } },
			{ EKeys::Gamepad_LeftStick_Down, { EKeys::Gamepad_LeftY, -1 } }, { EKeys::Gamepad_LeftStick_Up, { EKeys::Gamepad_LeftY, 1 } },
			{ EKeys::Gamepad_RightStick_Left, { EKeys::Gamepad_RightX, -1 } }, { EKeys::Gamepad_RightStick_Right, { EKeys::Gamepad_RightX, 1 } },
			{ EKeys::Gamepad_RightStick_Down, { EKeys::Gamepad_RightY, -1 } }, { EKeys::Gamepad_RightStick_Up, { EKeys::Gamepad_RightY, 1 } },
			{ EKeys::Gamepad_LeftTrigger, { EKeys::Gamepad_LeftTriggerAxis, 1 } }, { EKeys::Gamepad_RightTrigger, { EKeys::Gamepad_RightTriggerAxis, 1 } },
		};
		return Names;
	}

	bool IsTrigger(const FKey& Key) { return Key == EKeys::Gamepad_LeftTriggerAxis || Key == EKeys::Gamepad_RightTriggerAxis; }

	bool IsTwoWay(const FKey& Key)
	{
		return Key == EKeys::Gamepad_LeftX || Key == EKeys::Gamepad_LeftY || Key == EKeys::Gamepad_RightX || Key == EKeys::Gamepad_RightY
			|| Key == EKeys::MouseX || Key == EKeys::MouseY;
	}

	// The buttons that every gamepad has. Others would work on some computers and not on others.
	bool IsGamepadButton(const FKey& Key)
	{
		static const TSet<FKey> Buttons = {
			EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
			EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick,
			EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right,
			EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right,
		};
		return Buttons.Contains(Key);
	}

	bool IsKeyboardOrMouseButton(const FKey& Key)
	{
		if (Key == EKeys::AnyKey || Key.IsGamepadKey() || Key.IsVirtual() || Key.IsDeprecated() || Key.IsTouch() || Key.IsGesture()
			|| Key.IsAnalog() || !Key.IsBindableToActions())
		{
			return false;
		}
		const FName Kind = Key.GetMenuCategory();
		return Kind == EKeys::NAME_KeyboardCategory || Kind == EKeys::NAME_MouseCategory;
	}

	// Reads the names of buttons as they are written in controls.csv
	struct FNames
	{
		const FCabControls& Controls;
		ECabDevice Device;
		TMap<FString, FCabButton> ByName;

		FNames(const FCabControls& InControls, ECabDevice InDevice) : Controls(InControls), Device(InDevice)
		{
			TArray<FKey> Keys;
			EKeys::GetAllKeys(Keys);
			for (const FKey& Key : Keys)
			{
				for (float Value : { 1.f, -1.f })
				{
					const FCabButton Button = FCabButton::From(Key, Value);
					const FString Name = Button.IsValid() && Button.Device() == Device ? Controls.ButtonName(Button) : FString();
					if (!Name.IsEmpty()) { ByName.Add(Name, Button); }
				}
			}
		}

		// "A or D", "Left stick left or right", "The mouse" and so on. As many as Parts, or none.
		TArray<FCabButton> Read(const FString& Text, const FString& How, const TArray<ECabPart>& Parts) const
		{
			if (Parts.Num() == 4)
			{
				if (How != TEXT("Move") || Text.IsEmpty()) { return {}; }
				if (Device == ECabDevice::Keyboard)
				{
					return Text == Controls.Word(TEXT("key.mouse")) ? Four(EKeys::MouseX, EKeys::MouseY) : TArray<FCabButton>();
				}
				const FCabButton* Stick = ByName.Find(Text);
				return !Stick ? TArray<FCabButton>()
					: Stick->Key == EKeys::Gamepad_LeftThumbstick ? Four(EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY)
					: Stick->Key == EKeys::Gamepad_RightThumbstick ? Four(EKeys::Gamepad_RightX, EKeys::Gamepad_RightY) : TArray<FCabButton>();
			}
			if (How == TEXT("Move")) { return {}; }
			if (Parts.Num() == 1)
			{
				const FCabButton* One = ByName.Find(Text);
				return One ? TArray<FCabButton>{ *One } : TArray<FCabButton>();
			}
			FString A, B;
			if (!Text.Split(TEXT(" ") + Controls.Word(TEXT("controls.or")) + TEXT(" "), &A, &B)) { return {}; }
			const FCabButton* First = ByName.Find(A);
			const FCabButton* Second = ByName.Find(B);
			int32 Space;
			if (!Second && A.FindLastChar(TEXT(' '), Space)) { Second = ByName.Find(A.Left(Space + 1) + B); }
			return First && Second ? TArray<FCabButton>{ *First, *Second } : TArray<FCabButton>();
		}

		static TArray<FCabButton> Four(FKey X, FKey Y) { return { { X, -1 }, { X, 1 }, { Y, 1 }, { Y, -1 } }; }
	};
}

FCabButton FCabButton::From(FKey Key, float Value)
{
	if (const FCabButton* Same = SecondNames().Find(Key)) { return *Same; }
	if (Key == EKeys::MouseWheelAxis) { Key = Value > 0.f ? EKeys::MouseScrollUp : Value < 0.f ? EKeys::MouseScrollDown : EKeys::Invalid; }
	if (IsTrigger(Key)) { return Value > 0.f ? FCabButton{ Key, 1 } : FCabButton(); }
	if (IsTwoWay(Key)) { return Value > 0.f ? FCabButton{ Key, 1 } : Value < 0.f ? FCabButton{ Key, -1 } : FCabButton(); }
	return Key.IsValid() && (IsGamepadButton(Key) || IsKeyboardOrMouseButton(Key)) ? FCabButton{ Key } : FCabButton();
}

FString FCabButton::ToText() const
{
	return Key.ToString() + (Way < 0 ? TEXT("-") : Way > 0 ? TEXT("+") : TEXT(""));
}

bool FCabButton::FromText(const FString& Text, FCabButton& Out)
{
	const int8 Way = Text.EndsWith(TEXT("-")) ? -1 : Text.EndsWith(TEXT("+")) ? 1 : 0;
	const FString Name = Way ? Text.LeftChop(1) : Text;
	if (Name.IsEmpty() || Name.Len() >= NAME_SIZE) { return false; }
	// The same button must come back, so that every button is written in only one way
	const FCabButton Read{ FKey(*Name), Way };
	if (!(From(Read.Key, Way ? (float)Way : 1.f) == Read)) { return false; }
	Out = Read;
	return Out.IsValid();
}

bool FCabInputTuning::Read(const FString& TuningJson, FCabInputTuning& Out, FString& OutProblem)
{
	TSharedPtr<FJsonObject> All;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(TuningJson), All) || !All)
	{
		OutProblem = TEXT("tuning.json is not JSON");
		return false;
	}
	FCabInputTuning T;
	struct FNumber { const TCHAR* Group; const TCHAR* Name; float& Into; };
	const FNumber Numbers[] = {
		{ TEXT("flight"), TEXT("stick_dead_zone"), T.DeadZone }, { TEXT("flight"), TEXT("keyboard_ease_s"), T.KeyboardEaseSeconds },
		{ TEXT("controls"), TEXT("hold_s"), T.HoldSeconds }, { TEXT("controls"), TEXT("double_tap_s"), T.DoubleTapSeconds }, { TEXT("controls"), TEXT("slip_s"), T.SlipSeconds },
		{ TEXT("controls"), TEXT("press_at"), T.PressAt }, { TEXT("controls"), TEXT("release_at"), T.ReleaseAt },
		{ TEXT("controls"), TEXT("dead_zone_most"), T.DeadZoneMost }, { TEXT("controls"), TEXT("dead_zone_step"), T.DeadZoneStep },
		{ TEXT("controls"), TEXT("steer_power"), T.SteerPower }, { TEXT("controls"), TEXT("mouse_push"), T.MousePush },
		{ TEXT("controls"), TEXT("mouse_speed"), T.MouseSpeed }, { TEXT("controls"), TEXT("mouse_speed_least"), T.MouseSpeedLeast },
		{ TEXT("controls"), TEXT("mouse_speed_most"), T.MouseSpeedMost }, { TEXT("controls"), TEXT("mouse_speed_step"), T.MouseSpeedStep },
	};
	for (const FNumber& Number : Numbers)
	{
		const TSharedPtr<FJsonObject>* Group = nullptr;
		const TSharedPtr<FJsonValue> Value = All->TryGetObjectField(Number.Group, Group) ? (*Group)->TryGetField(Number.Name) : nullptr;
		Number.Into = Value && Value->Type == EJson::Number ? (float)Value->AsNumber() : -1.f;
		if (!FMath::IsFinite(Number.Into) || Number.Into < 0.f)
		{
			OutProblem = FString::Printf(TEXT("tuning.json: %s.%s is missing, or is not a number from 0 up"), Number.Group, Number.Name);
			return false;
		}
	}
	const TSharedPtr<FJsonObject>* Choices = nullptr;
	const TSharedPtr<FJsonValue> UpsideDown = All->TryGetObjectField(TEXT("controls"), Choices) ? (*Choices)->TryGetField(TEXT("gamepad_upside_down")) : nullptr;
	if (!UpsideDown || UpsideDown->Type != EJson::Boolean)
	{
		OutProblem = TEXT("tuning.json: controls.gamepad_upside_down is missing, or is not true or false");
		return false;
	}
	T.bGamepadUpsideDown = UpsideDown->AsBool();
	struct FRule { bool bGood; const TCHAR* Problem; };
	const FRule Rules[] = {
		{ T.DeadZoneMost < 1.f, TEXT("controls.dead_zone_most must be below 1") },
		{ T.DeadZone <= T.DeadZoneMost, TEXT("flight.stick_dead_zone must not be above controls.dead_zone_most") },
		{ T.DeadZoneStep > 0.f, TEXT("controls.dead_zone_step must be above 0") },
		{ T.HoldSeconds > 0.f && T.HoldSeconds <= 2.f, TEXT("controls.hold_s must be above 0, and at most 2") },
		{ T.DoubleTapSeconds > 0.f && T.DoubleTapSeconds <= 2.f, TEXT("controls.double_tap_s must be above 0, and at most 2") },
		{ T.SlipSeconds <= 0.5f, TEXT("controls.slip_s must be at most 0.5") },
		{ T.MousePush <= 1000.f, TEXT("controls.mouse_push must be at most 1000") },
		{ T.MouseSpeedLeast > 0.f && T.MouseSpeedMost <= 100.f, TEXT("controls.mouse_speed_least must be above 0, and controls.mouse_speed_most at most 100") },
		{ T.MouseSpeed >= T.MouseSpeedLeast && T.MouseSpeed <= T.MouseSpeedMost, TEXT("controls.mouse_speed must be from mouse_speed_least to mouse_speed_most") },
		{ T.MouseSpeedStep > 0.f, TEXT("controls.mouse_speed_step must be above 0") },
		{ T.PressAt <= 1.f, TEXT("controls.press_at must not be above 1") },
		{ T.ReleaseAt > 0.f && T.ReleaseAt < T.PressAt, TEXT("controls.release_at must be above 0 and below controls.press_at") },
		{ T.SteerPower > 0.f, TEXT("controls.steer_power must be above 0") },
	};
	for (const FRule& Rule : Rules)
	{
		if (!Rule.bGood)
		{
			OutProblem = FString(TEXT("tuning.json: ")) + Rule.Problem;
			return false;
		}
	}
	Out = T;
	return true;
}

bool FCabControls::Read(const FString& ControlsCsv, const TMap<FString, FString>& Words, const FCabInputTuning& Tuning, FCabControls& Out, FString& OutProblem)
{
	FCabControls Made;
	Made.WordList = Words;
	Made.Numbers = Tuning;
	const FNames Names[] = { FNames(Made, ECabDevice::Gamepad), FNames(Made, ECabDevice::Keyboard) };
	auto Bad = [&OutProblem](const FString& Problem)
	{
		OutProblem = TEXT("controls.csv: ") + Problem;
		return false;
	};

	const FString Text = ControlsCsv.StartsWith(TEXT("\xFEFF")) ? ControlsCsv.Mid(1) : ControlsCsv;
	const FCsvParser Parser(Text);
	const FCsvParser::FRows& Rows = Parser.GetRows();
	const TCHAR* Columns[] = { TEXT("id"), TEXT("name"), TEXT("gamepad_how"), TEXT("gamepad"), TEXT("keyboard_how"), TEXT("keyboard") };
	for (int32 i = 0; i < (int32)UE_ARRAY_COUNT(Columns); ++i)
	{
		if (Rows.IsEmpty() || !Rows[0].IsValidIndex(i) || FCString::Strcmp(Rows[0][i], Columns[i]) != 0)
		{
			return Bad(FString::Printf(TEXT("there is no column %s in its place"), Columns[i]));
		}
	}
	for (int32 i = 1; i < Rows.Num(); ++i)
	{
		const TArray<const TCHAR*>& Row = Rows[i];
		const FString Id = Row.IsEmpty() ? FString() : FString(Row[0]);
		if (Id.IsEmpty() && Row.Num() < 2) { continue; } // An empty line
		if (Id.IsEmpty() || Id.Len() >= NAME_SIZE) { return Bad(FString::Printf(TEXT("row %d has no usable ID"), i + 1)); }
		if (Row.Num() < (int32)UE_ARRAY_COUNT(Columns)) { return Bad(Id + TEXT(" has too few columns")); }

		FCabAction Action;
		Action.Id = FName(*Id);
		Action.Name = Row[1];
		Action.GamepadHow = Row[2];
		Action.KeyboardHow = Row[4];
		Action.Parts = PartsOf(Action.Id);
		Action.bCanToggle = Action.KeyboardHow == TEXT("Hold") && Action.Parts.Num() == 1;
		if (Action.Name.IsEmpty()) { return Bad(Id + TEXT(" has no name")); }
		if (Made.Find(Action.Id)) { return Bad(Id + TEXT(" is there twice")); }
		for (ECabDevice Device : { ECabDevice::Gamepad, ECabDevice::Keyboard })
		{
			const FString& How = Device == ECabDevice::Gamepad ? Action.GamepadHow : Action.KeyboardHow;
			const FString Wanted = Row[Device == ECabDevice::Gamepad ? 3 : 5];
			if (Device == ECabDevice::Gamepad && IsForKeyboardOnly(Action.Id) && How == TEXT("None") && Wanted.IsEmpty()) { continue; }
			const TCHAR* Hows[] = { TEXT("Press"), TEXT("Hold"), TEXT("Tap"), TEXT("Push"), TEXT("Move") };
			if (!Algo::AnyOf(Hows, [&How](const TCHAR* One) { return How == One; })) { return Bad(FString::Printf(TEXT("%s has an unknown way to press, \"%s\""), *Id, *How)); }
			const TArray<FCabButton> Buttons = Names[(int32)Device].Read(Wanted, How, Action.Parts);
			if (Buttons.Num() != Action.Parts.Num()) { return Bad(FString::Printf(TEXT("%s cannot be on \"%s\""), *Id, *Wanted)); }
			for (int32 Part = 0; Part < Buttons.Num(); ++Part)
			{
				const FCabSlot Slot{ Action.Id, Action.Parts[Part] };
				if (!CabRemap::Suits(Device, Slot, Buttons[Part])) { return Bad(FString::Printf(TEXT("%s cannot be on \"%s\""), *Id, *Wanted)); }
				Made.Defaults[(int32)Device].Add(Slot, Buttons[Part]);
			}
		}
		Made.ActionList.Add(MoveTemp(Action));
	}
	if (!Made.Find("pause")) { return Bad(TEXT("pause is missing, and nobody could reach the menu without it")); }
	for (ECabDevice Device : { ECabDevice::Gamepad, ECabDevice::Keyboard })
	{
		const TArray<FCabSlot> Slots = Made.Slots(Device);
		for (int32 A = 0; A < Slots.Num(); ++A)
		{
			for (int32 B = A + 1; B < Slots.Num(); ++B)
			{
				if (Made.DefaultButton(Device, Slots[A]) == Made.DefaultButton(Device, Slots[B]) && !Made.MayShare(Device, Slots[A], Slots[B]))
				{
					return Bad(FString::Printf(TEXT("%s and %s are on the same button, \"%s\""), *Slots[A].Action.ToString(), *Slots[B].Action.ToString(),
						*Made.ButtonName(Made.DefaultButton(Device, Slots[A]))));
				}
			}
		}
	}
	Out = MoveTemp(Made);
	return true;
}

const FCabAction* FCabControls::Find(FName Id) const
{
	return ActionList.FindByPredicate([Id](const FCabAction& Action) { return Action.Id == Id; });
}

TArray<FCabSlot> FCabControls::Slots() const
{
	TArray<FCabSlot> All;
	for (const FCabAction& Action : ActionList)
	{
		for (ECabPart Part : Action.Parts) { All.Add({ Action.Id, Part }); }
	}
	return All;
}

TArray<FCabSlot> FCabControls::Slots(ECabDevice Device) const
{
	return Slots().FilterByPredicate([&](const FCabSlot& Slot) { return Defaults[(int32)Device].Contains(Slot); });
}

FCabButton FCabControls::DefaultButton(ECabDevice Device, const FCabSlot& Slot) const
{
	return Defaults[(int32)Device].FindRef(Slot);
}

bool FCabControls::MayShare(ECabDevice Device, const FCabSlot& A, const FCabSlot& B) const
{
	const FCabAction* First = Find(A.Action);
	const FCabAction* Second = Find(B.Action);
	const FCabButton Button = DefaultButton(Device, A);
	if (!First || !Second || First == Second || !Button.IsValid() || !(Button == DefaultButton(Device, B))) { return false; }
	const FString& HowA = Device == ECabDevice::Gamepad ? First->GamepadHow : First->KeyboardHow;
	const FString& HowB = Device == ECabDevice::Gamepad ? Second->GamepadHow : Second->KeyboardHow;
	return (HowA == TEXT("Tap") && HowB == TEXT("Hold")) || (HowA == TEXT("Hold") && HowB == TEXT("Tap"));
}

FString FCabControls::Word(const FString& Id) const
{
	return WordList.FindRef(Id);
}

FString FCabControls::ButtonWordId(const FCabButton& Button)
{
	if (!Button.IsValid()) { return {}; }
	const FString Own = Button.Key.GetDisplayName(false).ToString();
	const bool bFunctionKey = Own.Len() > 1 && Own[0] == TEXT('F') && Own.Mid(1).IsNumeric();
	// From 0xC0 on come letters with accents, which some keyboards have a key for
	if (!Button.Key.IsGamepadKey() && (bFunctionKey || (Own.Len() == 1 && (FChar::IsAlnum(Own[0]) || Own[0] >= 0xC0)))) { return {}; }
	return TEXT("key.") + Button.Key.ToString() + (Button.Way < 0 ? TEXT("_less") : Button.Way > 0 ? TEXT("_more") : TEXT(""));
}

FString FCabControls::ButtonName(const FCabButton& Button) const
{
	const FString Row = ButtonWordId(Button);
	return !Row.IsEmpty() ? Word(Row) : Button.IsValid() ? Button.Key.GetDisplayName(false).ToString() : FString();
}

FString FCabControls::SlotName(const FCabSlot& Slot) const
{
	const FCabAction* Action = Find(Slot.Action);
	const FString Name = Action ? Action->Name : FString();
	const TCHAR* Row = nullptr;
	switch (Slot.Part)
	{
	case ECabPart::Whole: return Name;
	case ECabPart::Left: Row = TEXT("controls.left"); break;
	case ECabPart::Right: Row = TEXT("controls.right"); break;
	case ECabPart::Up: Row = TEXT("controls.up"); break;
	case ECabPart::Down: Row = TEXT("controls.down"); break;
	}
	return Word(Row).Replace(TEXT("{name}"), *Name, ESearchCase::CaseSensitive);
}
