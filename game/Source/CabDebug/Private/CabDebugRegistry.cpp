#include "CabDebugRegistry.h"

using EOut = ECabDebugOutcome;

namespace
{
	constexpr double TeleportStepM = 10; // First draft, not tested

	// The list in docs/production/technical-plan.md, Testing, and what the game can already show. In the order of the menu.
	const TCHAR* const Plan[] = { TEXT("teleport"), TEXT("set_heat"), TEXT("set_id"), TEXT("show_routes"), TEXT("show_police_sight"), TEXT("set_time"),
		TEXT("add_marks"), TEXT("skip_step"), TEXT("show_tuning"), TEXT("show_packs"), TEXT("reload"), TEXT("show_layout"), TEXT("show_frame_time") };

	FString CommandWord(const FString& Id) { return TEXT("debug.") + Id; }

	bool IsDigit(TCHAR Letter) { return Letter >= '0' && Letter <= '9'; }

	// Digits, with a minus before them if need be, and one point if bPoint.
	bool IsPlain(const FString& Typed, bool bPoint)
	{
		int32 Digits = 0, Points = 0;
		for (int32 i = Typed.StartsWith(TEXT("-")) ? 1 : 0; i < Typed.Len(); ++i)
		{
			if (IsDigit(Typed[i])) { ++Digits; }
			else if (bPoint && Typed[i] == '.') { ++Points; }
			else { return false; }
		}
		return Digits > 0 && Digits <= 18 && Points <= 1; // 18 always fit in 64 bits
	}

	bool Read(const FCabDebugValueSpec& Spec, const FString& Typed, FCabDebugValue& Out)
	{
		if (Spec.Type == ECabDebugType::Choice)
		{
			Out.Choice = Typed;
			return Spec.Choices().ContainsByPredicate([&Typed](const FString& One) { return One.Equals(Typed, ESearchCase::CaseSensitive); });
		}
		if (!IsPlain(Typed, Spec.Type == ECabDebugType::Number)) { return false; }
		Out.Number = FCString::Atod(*Typed);
		Out.Whole = Spec.Type == ECabDebugType::Whole ? FCString::Atoi64(*Typed) : 0;
		return Out.Number >= Spec.Min && Out.Number <= Spec.Max;
	}

	// Why a value makes no sense, or empty.
	FString Fault(const FCabDebugValueSpec& Spec)
	{
		if (Spec.Type == ECabDebugType::Choice) { return Spec.Choices ? FString() : FString(TEXT("a choice needs a list of choices")); }
		if (!FMath::IsFinite(Spec.Min) || !FMath::IsFinite(Spec.Max) || !FMath::IsFinite(Spec.Start) || !FMath::IsFinite(Spec.Step)) { return TEXT("its range, start and step must be ordinary numbers"); }
		if (Spec.Min > Spec.Max) { return TEXT("its range is upside down"); }
		if (Spec.Start < Spec.Min || Spec.Start > Spec.Max) { return TEXT("it starts outside its range"); }
		if (Spec.Step <= 0) { return TEXT("its step must be more than 0"); }
		if (Spec.Type == ECabDebugType::Whole && Spec.Step < 1) { return TEXT("the step of a whole number must be at least 1"); }
		return FString();
	}

	FString Ms(double Value) { return FString::Printf(TEXT("%.1f"), Value); }
}

FString CabDebug::OneLine(const FString& Text)
{
	FString Out = Text;
	for (TCHAR& Letter : Out) { Letter = Letter < 32 || Letter == 127 || Letter == 0x85 || Letter == 0x2028 || Letter == 0x2029 ? TCHAR(' ') : Letter; }
	return Out;
}

TArray<FString> CabDebug::WordIds()
{
	TArray<FString> Out;
	for (const TCHAR* Id : Plan) { Out.Add(CommandWord(Id)); }
	for (const TCHAR* Id : { TEXT("title"), TEXT("player"), TEXT("value.east"), TEXT("value.north"), TEXT("value.up"), TEXT("value.tuning"), TEXT("not_built"), TEXT("unknown"),
		TEXT("no_player"), TEXT("wrong_count"), TEXT("bad_value"), TEXT("done"), TEXT("no_pawn"), TEXT("cannot_move"), TEXT("from"), TEXT("instead_of"), TEXT("no_packs"),
		TEXT("pack.on"), TEXT("pack.off"), TEXT("pack.broken"), TEXT("reloaded"), TEXT("reload_buttons"), TEXT("reload_failed"), TEXT("frame_average"), TEXT("frame_worst"), TEXT("no_frames") })
	{
		Out.Add(CommandWord(Id));
	}
	return Out;
}

FCabDebugRegistry::FCabDebugRegistry(FCabDebugSources InSources) : Sources(MoveTemp(InSources))
{
	for (const TCHAR* Id : Plan)
	{
		FCabDebugCommand& Command = All.AddDefaulted_GetRef();
		Command.Id = Id;
		Command.Word = CommandWord(Id);
		Planned.Add(Id);
	}
	auto Build = [this](const TCHAR* Id, bool bNeedsPlayer, TArray<FCabDebugValueSpec> Values, FCabDebugRun Run)
	{
		FCabDebugCommand Command;
		Command.Id = Id;
		Command.Word = CommandWord(Id);
		Command.bNeedsPlayer = bNeedsPlayer;
		Command.Values = MoveTemp(Values);
		Command.Run = MoveTemp(Run);
		FString Why;
		if (!Add(Command, Why)) { UE_LOG(LogTemp, Error, TEXT("Debug menu: %s: %s"), Id, *Why); }
	};
	// The commands keep a copy of what they need, because a registry can be moved
	const FCabDebugSources From = Sources;
	auto Words = [From](const TCHAR* Id)
	{
		const FString Full = CommandWord(Id), Found = From.Word ? From.Word(Full) : FString();
		return Found.IsEmpty() ? Full : Found;
	};

	if (From.City && From.MovePawn)
	{
		const FBox City = From.City();
		TArray<FCabDebugValueSpec> Place;
		const TCHAR* Names[] = { TEXT("value.east"), TEXT("value.north"), TEXT("value.up") };
		for (int32 i = 0; i < 3; ++i)
		{
			FCabDebugValueSpec& Spec = Place.AddDefaulted_GetRef();
			Spec.Word = CommandWord(Names[i]);
			Spec.Min = City.Min[i];
			Spec.Max = City.Max[i];
			Spec.Start = (Spec.Min + Spec.Max) / 2;
			Spec.Step = TeleportStepM;
		}
		Build(TEXT("teleport"), true, Place, [From, Words](int32 Player, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
		{
			FString Why;
			if (From.MovePawn(Player, FVector(Values[0].Number, Values[1].Number, Values[2].Number), Why)) { return { EOut::Done, { Words(TEXT("done")) } }; }
			const FString Found = From.Word && Why.StartsWith(TEXT("debug.")) ? From.Word(Why) : FString();
			return { EOut::Refused, { Words(TEXT("cannot_move")), Found.IsEmpty() ? Why : Found } };
		});
	}
	if (From.TuningNames && From.Tuning)
	{
		FCabDebugValueSpec Name;
		Name.Word = CommandWord(TEXT("value.tuning"));
		Name.Type = ECabDebugType::Choice;
		Name.Choices = From.TuningNames;
		Build(TEXT("show_tuning"), false, { Name }, [From, Words](int32, const TArray<FCabDebugValue>& Values) -> FCabDebugResult
		{
			const TOptional<FCabDebugTuning> Found = From.Tuning(Values[0].Choice);
			if (!Found) { return { EOut::Refused, { Words(TEXT("bad_value")) + TEXT(" ") + Values[0].Choice } }; }
			FCabDebugResult Out;
			Out.Lines = { Values[0].Choice + TEXT(" = ") + CabDebug::OneLine(Found->Value), Words(TEXT("from")) + TEXT(" ") + Found->Pack };
			if (Found->Overridden.Num()) { Out.Lines.Add(Words(TEXT("instead_of")) + TEXT(" ") + FString::Join(Found->Overridden, TEXT(", "))); }
			return Out;
		});
	}
	if (From.Packs)
	{
		Build(TEXT("show_packs"), false, {}, [From, Words](int32, const TArray<FCabDebugValue>&)
		{
			FCabDebugResult Out;
			for (const FCabDebugPack& Pack : From.Packs())
			{
				const TCHAR* State = Pack.State == ECabDebugPackState::On ? TEXT("pack.on") : Pack.State == ECabDebugPackState::Off ? TEXT("pack.off") : TEXT("pack.broken");
				Out.Lines.Add(CabDebug::OneLine(Pack.Id + TEXT(" ") + Pack.Version) + TEXT(": ") + Words(State));
				for (const FString& Message : Pack.Messages) { Out.Lines.Add(TEXT("    ") + CabDebug::OneLine(Message)); }
			}
			if (Out.Lines.IsEmpty()) { Out.Lines.Add(Words(TEXT("no_packs"))); }
			return Out;
		});
	}
	if (From.Reload)
	{
		Build(TEXT("reload"), false, {}, [From, Words](int32, const TArray<FCabDebugValue>&)
		{
			FCabDebugResult Out;
			TArray<FString> Messages;
			const bool bDone = From.Reload(Messages);
			Out.Outcome = bDone ? EOut::Done : EOut::Refused;
			Out.Lines.Add(Words(bDone ? TEXT("reloaded") : TEXT("reload_failed")));
			if (bDone) { Out.Lines.Add(Words(TEXT("reload_buttons"))); }
			for (const FString& Message : Messages) { Out.Lines.Add(CabDebug::OneLine(Message)); }
			return Out;
		});
	}
	if (From.Layout)
	{
		Build(TEXT("show_layout"), true, {}, [From, Words](int32 Player, const TArray<FCabDebugValue>&)
		{
			FCabDebugResult Out;
			Out.Lines.Add(FString::Printf(TEXT("%s %d"), *Words(TEXT("player")), Player + 1));
			for (const FCabDebugBinding& One : From.Layout(Player)) { Out.Lines.Add(One.Action + TEXT(": ") + One.Gamepad + TEXT(" / ") + One.Keyboard); }
			return Out;
		});
	}
	if (From.Frames)
	{
		Build(TEXT("show_frame_time"), false, {}, [From, Words](int32, const TArray<FCabDebugValue>&) -> FCabDebugResult
		{
			const FCabDebugFrames Frames = From.Frames();
			if (Frames.Count == 0) { return { EOut::Done, { Words(TEXT("no_frames")) } }; }
			return { EOut::Done, { FString::Printf(TEXT("%s %s ms, %s %s ms"), *Words(TEXT("frame_average")), *Ms(Frames.AverageMs), *Words(TEXT("frame_worst")), *Ms(Frames.WorstMs)) } };
		});
	}
}

bool FCabDebugRegistry::Add(const FCabDebugCommand& Command, FString& Why)
{
	Why.Reset();
	if (Command.Id.IsNone())
	{
		Why = TEXT("a command needs an ID");
		return false;
	}
	for (const FCabDebugValueSpec& Spec : Command.Values)
	{
		const FString Wrong = Fault(Spec);
		if (!Wrong.IsEmpty())
		{
			Why = Spec.Word + TEXT(": ") + Wrong;
			return false;
		}
	}
	FCabDebugCommand* Old = All.FindByPredicate([&Command](const FCabDebugCommand& One) { return One.Id == Command.Id; });
	if (Old && Old->Run)
	{
		Why = TEXT("there is already a command called ") + Command.Id.ToString();
		return false;
	}
	if (Old) { *Old = Command; }
	else { All.Add(Command); }
	return true;
}

void FCabDebugRegistry::Remove(FName Id)
{
	const int32 At = All.IndexOfByPredicate([Id](const FCabDebugCommand& One) { return One.Id == Id; });
	if (At == INDEX_NONE) { return; }
	if (!Planned.Contains(Id))
	{
		All.RemoveAt(At);
		return;
	}
	FCabDebugCommand Later;
	Later.Id = Id;
	Later.Word = CommandWord(Id.ToString());
	All[At] = Later;
}

const FCabDebugCommand* FCabDebugRegistry::Find(FName Id) const
{
	return All.FindByPredicate([Id](const FCabDebugCommand& One) { return One.Id == Id; });
}

FCabDebugResult FCabDebugRegistry::Run(FName Id, int32 Player, const TArray<FString>& Typed) const
{
	auto Say = [this](const TCHAR* WordId) { return Word(CommandWord(WordId)); };
	const FCabDebugCommand* Found = Find(Id);
	if (!Found) { return { EOut::UnknownCommand, { Say(TEXT("unknown")) + TEXT(" ") + Id.ToString() } }; }
	const FCabDebugCommand Command = *Found; // It may take itself away while it runs
	if (!Command.Run) { return { EOut::NotBuilt, { Word(Command.Word) + TEXT(": ") + Say(TEXT("not_built")) } }; }
	if (Command.bNeedsPlayer && !Players().Contains(Player)) { return { EOut::BadPlayer, { Say(TEXT("no_player")) } }; }
	if (Typed.Num() != Command.Values.Num()) { return { EOut::WrongCount, { Say(TEXT("wrong_count")) } }; }
	TArray<FCabDebugValue> Values;
	for (int32 i = 0; i < Typed.Num(); ++i)
	{
		const FCabDebugValueSpec& Spec = Command.Values[i];
		if (!Read(Spec, Typed[i], Values.AddDefaulted_GetRef()))
		{
			FString Line = Word(Spec.Word) + TEXT(": ") + Say(TEXT("bad_value")) + TEXT(" ") + CabDebug::OneLine(Typed[i].Left(40));
			if (Spec.Type != ECabDebugType::Choice) { Line += FString::Printf(TEXT(" (%s - %s)"), *FString::SanitizeFloat(Spec.Min, 0), *FString::SanitizeFloat(Spec.Max, 0)); }
			return { EOut::BadValue, { Line } };
		}
	}
	return Command.Run(Player, Values);
}

FString FCabDebugRegistry::Word(const FString& WordId) const
{
	const FString Found = Sources.Word ? Sources.Word(WordId) : FString();
	return Found.IsEmpty() ? WordId : Found;
}

TArray<int32> FCabDebugRegistry::Players() const { return Sources.Players ? Sources.Players() : TArray<int32>(); }
