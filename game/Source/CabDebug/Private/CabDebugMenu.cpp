#include "CabDebugMenu.h"

namespace
{
	constexpr int32 FastAfter = 20, FastSteps = 10; // Holding left or right. First draft, not tested

	FString First(const FCabDebugValueSpec& Spec)
	{
		if (Spec.Type == ECabDebugType::Choice)
		{
			const TArray<FString> Choices = Spec.Choices();
			return Choices.Num() ? Choices[0] : FString();
		}
		return Spec.Type == ECabDebugType::Whole ? FString::Printf(TEXT("%lld"), (int64)Spec.Start) : FString::SanitizeFloat(Spec.Start, 0);
	}
}

// Every button of the gamepad is used by the game, so the menu opens with two that nobody presses together by accident.
FCabDebugKeys CabDebug::GamepadKeys()
{
	return { { EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick }, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left,
		EKeys::Gamepad_DPad_Right, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right };
}

bool CabDebug::IsChaseKey(const FKey& Key)
{
	return Key == EKeys::F2; // View on the gamepad opens the jobs
}

bool CabDebug::IsStyleKey(const FKey& Key)
{
	return Key == EKeys::F3;
}

FKey CabDebug::PictureKey() { return EKeys::F4; }

FCabDebugKeys CabDebug::KeyboardKeys()
{
	return { { EKeys::F1 }, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::Enter, EKeys::Escape };
}

FCabDebugMenu::FCabDebugMenu(TSharedRef<FCabDebugRegistry> InRegistry, int32 InOwner)
	: Registry(InRegistry), Owner(InOwner), Chosen(InOwner) {}

bool FCabDebugMenu::HandleKey(int32 Player, const FKey& Key, EInputEvent Event)
{
	if (Player != Owner) { return false; }
	if (Event == IE_Released)
	{
		InGame.Remove(Key);
		return InMenu.Remove(Key) > 0;
	}
	if (Event == IE_Repeat)
	{
		if (InMenu.Contains(Key) && bOpen)
		{
			++Repeats;
			// Only moving about repeats. Holding accept must not run something again and again
			for (const FCabDebugKeys& Keys : { CabDebug::GamepadKeys(), CabDebug::KeyboardKeys() })
			{
				if (Key == Keys.Up || Key == Keys.Down || Key == Keys.Left || Key == Keys.Right) { Do(Key); }
			}
		}
		return InMenu.Contains(Key);
	}
	if (Event != IE_Pressed && Event != IE_DoubleClick) { return bOpen; }

	Repeats = 0;
	InGame.Remove(Key);
	for (const FCabDebugKeys& Keys : { CabDebug::GamepadKeys(), CabDebug::KeyboardKeys() })
	{
		bool bAll = Keys.Open.Contains(Key);
		for (const FKey& One : Keys.Open) { bAll &= One == Key || InGame.Contains(One) || InMenu.Contains(One); }
		if (bAll)
		{
			bOpen = !bOpen;
			InMenu.Add(Key);
			return true;
		}
	}
	if (!bOpen)
	{
		InGame.Add(Key);
		return false;
	}
	InMenu.Add(Key);
	Do(Key);
	return true;
}

double FCabDebugMenu::FilterAxis(int32 Player, double Value) const { return bOpen && Player == Owner ? 0 : Value; }

void FCabDebugMenu::LetGo()
{
	InMenu.Reset();
	InGame.Reset();
	Repeats = 0;
}

// Null on the list, and if the command of the page has gone or changed.
const FCabDebugCommand* FCabDebugMenu::PageCommand() const
{
	const FCabDebugCommand* Command = Page.IsNone() ? nullptr : Registry->Find(Page);
	return Command && Command->Run && Command->Values.Num() == Typed.Num() ? Command : nullptr;
}

TArray<FCabDebugRow> FCabDebugMenu::Rows() const
{
	TArray<FCabDebugRow> Out;
	if (const FCabDebugCommand* Command = PageCommand())
	{
		for (int32 i = 0; i < Typed.Num(); ++i) { Out.Add({ ECabDebugRow::Value, Page, i, Registry->Word(Command->Values[i].Word) + TEXT(": ") + Typed[i] }); }
		return Out;
	}
	Out.Add({ ECabDebugRow::Player, NAME_None, INDEX_NONE, FString::Printf(TEXT("%s %d"), *Registry->Word(TEXT("debug.player")), Chosen + 1) });
	for (const FCabDebugCommand& Command : Registry->Commands())
	{
		const FString Name = Registry->Word(Command.Word);
		Out.Add({ ECabDebugRow::Command, Command.Id, INDEX_NONE, Command.Run ? Name : Name + TEXT(": ") + Registry->Word(TEXT("debug.not_built")) });
	}
	return Out;
}

int32 FCabDebugMenu::Selected() const { return FMath::Clamp(Row, 0, Rows().Num() - 1); }

void FCabDebugMenu::Do(const FKey& Key)
{
	auto Is = [&Key](FKey FCabDebugKeys::* Which) { return Key == CabDebug::GamepadKeys().*Which || Key == CabDebug::KeyboardKeys().*Which; };
	if (!Page.IsNone() && !PageCommand())
	{
		// Its system went away while the page was open. This key was meant for the page, so it does nothing else
		Last = FCabDebugResult{ ECabDebugOutcome::UnknownCommand, { Registry->Word(TEXT("debug.unknown")) + TEXT(" ") + Page.ToString() } };
		Page = NAME_None;
		Row = ListRow;
		return;
	}
	Row = Selected();
	const int32 Count = Rows().Num();
	if (Is(&FCabDebugKeys::Up)) { Row = (Row + Count - 1) % Count; }
	else if (Is(&FCabDebugKeys::Down)) { Row = (Row + 1) % Count; }
	else if (Is(&FCabDebugKeys::Left)) { Change(-1); }
	else if (Is(&FCabDebugKeys::Right)) { Change(1); }
	else if (Is(&FCabDebugKeys::Accept)) { Accept(); }
	else if (Is(&FCabDebugKeys::Back))
	{
		if (Page.IsNone()) { bOpen = false; }
		Page = NAME_None;
		Row = ListRow;
	}
	if (Page.IsNone()) { ListRow = Row; }
}

void FCabDebugMenu::Accept()
{
	if (!Page.IsNone())
	{
		const TArray<FString> Values = Typed;
		Last = Registry->Run(Page, Chosen, Values);
		return;
	}
	const FCabDebugRow Here = Rows()[Row];
	const FCabDebugCommand* Command = Registry->Find(Here.Command);
	if (Here.Kind != ECabDebugRow::Command || !Command) { return; }
	if (!Command->Run || Command->Values.IsEmpty())
	{
		Last = Registry->Run(Here.Command, Chosen, {});
		return;
	}
	Typed.Reset();
	for (const FCabDebugValueSpec& Spec : Command->Values) { Typed.Add(First(Spec)); }
	Page = Here.Command;
	ListRow = Row;
	Row = 0;
}

void FCabDebugMenu::Change(int32 Way)
{
	if (const FCabDebugCommand* Command = PageCommand())
	{
		const FCabDebugValueSpec& Spec = Command->Values[Row];
		FString& Value = Typed[Row];
		const int32 Steps = Way * (Repeats > FastAfter ? FastSteps : 1);
		if (Spec.Type == ECabDebugType::Choice)
		{
			const TArray<FString> Choices = Spec.Choices();
			if (Choices.IsEmpty()) { return; }
			const int32 At = Choices.IndexOfByKey(Value);
			// What was chosen may have gone when the data was read again
			Value = Choices[At == INDEX_NONE ? 0 : ((At + Steps) % Choices.Num() + Choices.Num()) % Choices.Num()];
			return;
		}
		const double Next = FMath::Clamp(FCString::Atod(*Value) + Steps * Spec.Step, Spec.Min, Spec.Max);
		Value = Spec.Type == ECabDebugType::Whole ? FString::Printf(TEXT("%lld"), (int64)Next) : FString::SanitizeFloat(Next, 0);
		return;
	}
	const TArray<int32> Players = Registry->Players();
	if (Row != 0 || Players.IsEmpty()) { return; }
	const int32 At = Players.IndexOfByKey(Chosen);
	Chosen = Players[At == INDEX_NONE ? 0 : (At + Way + Players.Num()) % Players.Num()];
}
