#include "TestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/FileHelper.h"
#include "Serialization/Csv/CsvParser.h"

using EOut = ECabDebugOutcome;

namespace CabDebugTest
{
	// Heat runs from 0 to 100 (gameplay-systems.md, "What raises Heat"; heat.levels in tuning.json).
	static FCabDebugCommand Heat(TArray<int64>& Set)
	{
		FCabDebugCommand C;
		C.Id = TEXT("set_heat");
		C.Word = TEXT("debug.set_heat");
		FCabDebugValueSpec& V = C.Values.AddDefaulted_GetRef();
		V.Word = TEXT("debug.value.heat");
		V.Type = ECabDebugType::Whole;
		V.Max = 100;
		C.Run = [&Set](int32, const TArray<FCabDebugValue>& Values)
		{
			Set.Add(Values[0].Whole);
			return FCabDebugResult{ EOut::Done, { TEXT("Heat set") } };
		};
		return C;
	}
}
using namespace CabDebugTest;

// technical-plan.md, Testing: the debug menu's list. A command without its system does nothing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugPlanTest, "CabChase.CabDebug.Registry.HasEveryCommandInThePlan", Flags)
bool FCabDebugPlanTest::RunTest(const FString&)
{
	const TCHAR* Later[] = { TEXT("set_heat"), TEXT("set_id"), TEXT("show_routes"), TEXT("show_police_sight"), TEXT("set_time"), TEXT("add_marks"), TEXT("skip_step") };
	const TCHAR* Now[] = { TEXT("teleport"), TEXT("show_tuning"), TEXT("show_packs"), TEXT("reload"), TEXT("show_layout"), TEXT("show_frame_time") };

	FGame Game;
	FCabDebugRegistry Registry(Game.Sources());
	for (const TCHAR* Id : Later)
	{
		TestNotNull(Id, Registry.Find(Id));
		const FCabDebugResult Result = Registry.Run(Id, 0, { TEXT("50") });
		Is(*this, Id, Result, EOut::NotBuilt);
		TestTrue(FString(Id) + TEXT(" says it is not built yet"), Text(Result).Contains(TEXT("<debug.not_built>")));
	}
	for (const TCHAR* Id : Now)
	{
		const FCabDebugCommand* Command = Registry.Find(Id);
		TestTrue(FString(Id) + TEXT(" works"), Command && Command->Run);
	}
	TestEqual("Nothing else is listed", Registry.Commands().Num(), (int32)(UE_ARRAY_COUNT(Later) + UE_ARRAY_COUNT(Now)));

	// The game may give the menu nothing at all, such as when the data did not load.
	FCabDebugRegistry Empty{ FCabDebugSources() };
	for (const TCHAR* Id : Now) { Is(*this, FString(Id) + TEXT(" without its system"), Empty.Run(Id, 0, {}), EOut::NotBuilt); }
	TestEqual("Without words the ID is shown", Empty.Word(TEXT("debug.teleport")), FString(TEXT("debug.teleport")));
	Is(*this, "A name nobody knows", Registry.Run(TEXT("give_wings"), 0, {}), EOut::UnknownCommand);
	return true;
}

// The task of step 2.1: later systems add their commands to the registry.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugAddTest, "CabChase.CabDebug.Registry.LaterSystemsAddTheirCommands", Flags)
bool FCabDebugAddTest::RunTest(const FString&)
{
	FGame Game;
	FCabDebugRegistry Registry(Game.Sources());
	TArray<int64> Set;
	FString Why;
	auto Place = [&Registry] { return Registry.Commands().IndexOfByPredicate([](const FCabDebugCommand& C) { return C.Id == TEXT("set_heat"); }); };
	const int32 Before = Place(), Count = Registry.Commands().Num();

	TestTrue("The real command takes the place of the planned one", Registry.Add(Heat(Set), Why));
	TestTrue("It stays where it was", Before != INDEX_NONE && Place() == Before);
	TestEqual("It is not listed twice", Registry.Commands().Num(), Count);
	Is(*this, "It runs", Registry.Run(TEXT("set_heat"), 0, { TEXT("60") }), EOut::Done);
	TestTrue("With the value", Set == TArray<int64>{ 60 });

	TestFalse("A second one is refused", Registry.Add(Heat(Set), Why));
	TestFalse("And says why", Why.IsEmpty());

	Registry.Remove(TEXT("set_heat"));
	Is(*this, "Its system is gone", Registry.Run(TEXT("set_heat"), 0, { TEXT("60") }), EOut::NotBuilt);

	FCabDebugCommand New = Heat(Set);
	New.Id = TEXT("wash_cab");
	TestTrue("A command that was not planned", Registry.Add(New, Why));
	Registry.Remove(TEXT("wash_cab"));
	Is(*this, "Disappears when removed", Registry.Run(TEXT("wash_cab"), 0, { TEXT("60") }), EOut::UnknownCommand);

	// A command may take itself away while it runs, as when reloading restarts its system.
	FCabDebugCommand Leaves;
	Leaves.Id = TEXT("leave");
	Leaves.Word = TEXT("debug.leave");
	const FString Goodbye = TEXT("A goodbye long enough to live on the heap");
	Leaves.Run = [&Registry, Goodbye](int32, const TArray<FCabDebugValue>&)
	{
		Registry.Remove(TEXT("leave"));
		return FCabDebugResult{ EOut::Done, { Goodbye } };
	};
	TestTrue("A command that leaves", Registry.Add(Leaves, Why));
	TestEqual("It still finishes", Text(Registry.Run(TEXT("leave"), 0, {})), Goodbye);
	return true;
}

// The same task: values are typed and range-checked. A range that makes no sense is caught at once.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugBadCommandTest, "CabChase.CabDebug.Registry.RefusesCommandsThatMakeNoSense", Flags)
bool FCabDebugBadCommandTest::RunTest(const FString&)
{
	FGame Game;
	FCabDebugRegistry Registry(Game.Sources());
	TArray<int64> Set;
	const double NaN = std::numeric_limits<double>::quiet_NaN(), Endless = std::numeric_limits<double>::infinity();
	const TPair<const TCHAR*, TFunction<void(FCabDebugCommand&)>> Cases[] = {
		{ TEXT("No ID"), [](FCabDebugCommand& C) { C.Id = NAME_None; } },
		{ TEXT("Upside-down range"), [](FCabDebugCommand& C) { C.Values[0].Min = 101; C.Values[0].Start = 101; } },
		{ TEXT("Range is not a number"), [NaN](FCabDebugCommand& C) { C.Values[0].Max = NaN; } },
		{ TEXT("Endless range"), [Endless](FCabDebugCommand& C) { C.Values[0].Max = Endless; } },
		{ TEXT("Starts outside its range"), [](FCabDebugCommand& C) { C.Values[0].Start = 101; } },
		{ TEXT("Step of zero"), [](FCabDebugCommand& C) { C.Values[0].Step = 0; } },
		{ TEXT("Step backwards"), [](FCabDebugCommand& C) { C.Values[0].Step = -1; } },
		{ TEXT("Choice without choices"), [](FCabDebugCommand& C) { C.Values[0].Type = ECabDebugType::Choice; } },
	};
	for (const auto& Case : Cases)
	{
		FCabDebugCommand Command = Heat(Set);
		Case.Value(Command);
		FString Why;
		TestFalse(Case.Key, Registry.Add(Command, Why));
		TestFalse(FString(Case.Key) + TEXT(": says why"), Why.IsEmpty());
	}
	Is(*this, "The planned command is still there", Registry.Run(TEXT("set_heat"), 0, {}), EOut::NotBuilt);
	return true;
}

// The same task: typed and range-checked values, and a player to act on.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugValuesTest, "CabChase.CabDebug.Registry.ChecksValuesAndPlayer", Flags)
bool FCabDebugValuesTest::RunTest(const FString&)
{
	FGame Game;
	FCabDebugRegistry Registry(Game.Sources());
	TArray<FCabDebugValue> Got;
	TArray<int32> For;
	auto Add = [&](const TCHAR* Id, FCabDebugValueSpec Spec, bool bNeedsPlayer = true)
	{
		FCabDebugCommand C;
		C.Id = Id;
		C.Word = Spec.Word = TEXT("debug.test");
		C.bNeedsPlayer = bNeedsPlayer;
		C.Values = { Spec };
		C.Run = [&](int32 Player, const TArray<FCabDebugValue>& Values)
		{
			For.Add(Player);
			Got.Append(Values);
			return FCabDebugResult{ EOut::Done, { TEXT("Done") } };
		};
		FString Why;
		TestTrue(FString(TEXT("Added ")) + Id + Why, Registry.Add(C, Why));
	};
	FCabDebugValueSpec Whole, Number, Choice;
	Whole.Type = ECabDebugType::Whole;
	Whole.Max = 100;
	Number.Min = -1.5;
	Number.Max = 2.5;
	Choice.Type = ECabDebugType::Choice;
	Choice.Choices = [] { return TArray<FString>{ TEXT("on"), TEXT("off") }; };
	Add(TEXT("whole"), Whole);
	Add(TEXT("number"), Number);
	Add(TEXT("choice"), Choice);
	Add(TEXT("anyone"), Whole, false);

	struct FCase { const TCHAR* Id; FString Typed; bool bGood; double Value = 0; };
	const FCase Cases[] = {
		{ TEXT("whole"), TEXT("0"), true, 0 },
		{ TEXT("whole"), TEXT("100"), true, 100 },
		{ TEXT("whole"), TEXT("-1"), false },
		{ TEXT("whole"), TEXT("101"), false },
		{ TEXT("whole"), TEXT("3.5"), false },
		{ TEXT("whole"), TEXT(""), false },
		{ TEXT("whole"), TEXT(" "), false },
		{ TEXT("whole"), TEXT("ten"), false },
		{ TEXT("whole"), TEXT("12abc"), false },
		{ TEXT("whole"), TEXT("0x10"), false },
		{ TEXT("whole"), TEXT("18446744073709551620"), false }, // Would wrap round to 4
		{ TEXT("whole"), FString::ChrN(100000, TEXT('9')), false },
		{ TEXT("number"), TEXT("-1.5"), true, -1.5 },
		{ TEXT("number"), TEXT("2.5"), true, 2.5 },
		{ TEXT("number"), TEXT("0.25"), true, 0.25 },
		{ TEXT("number"), TEXT("2.51"), false },
		{ TEXT("number"), TEXT("1,5"), false },
		{ TEXT("number"), TEXT("1.5.2"), false },
		{ TEXT("number"), TEXT("nan"), false },
		{ TEXT("number"), TEXT("inf"), false },
		{ TEXT("number"), TEXT("-inf"), false },
		{ TEXT("number"), TEXT("1e999"), false },
		{ TEXT("choice"), TEXT("off"), true },
		{ TEXT("choice"), TEXT("maybe"), false },
		{ TEXT("choice"), TEXT(""), false },
	};
	for (const FCase& Case : Cases)
	{
		Got.Reset();
		const FString What = FString::Printf(TEXT("%s \"%s\""), Case.Id, *Case.Typed.Left(24));
		Is(*this, What, Registry.Run(Case.Id, 0, { Case.Typed }), Case.bGood ? EOut::Done : EOut::BadValue);
		if (TestEqual(What + TEXT(": times run"), Got.Num(), Case.bGood ? 1 : 0) && Case.bGood)
		{
			const FString Id = Case.Id;
			if (Id == TEXT("whole")) { TestEqual(What, (double)Got[0].Whole, Case.Value); }
			if (Id == TEXT("number")) { TestEqual(What, Got[0].Number, Case.Value); }
			if (Id == TEXT("choice")) { TestEqual(What, Got[0].Choice, Case.Typed); }
		}
	}

	Got.Reset();
	For.Reset();
	Is(*this, "No value", Registry.Run(TEXT("whole"), 0, {}), EOut::WrongCount);
	Is(*this, "Two values", Registry.Run(TEXT("whole"), 0, { TEXT("1"), TEXT("2") }), EOut::WrongCount);
	Is(*this, "A third player of two", Registry.Run(TEXT("whole"), 2, { TEXT("1") }), EOut::BadPlayer);
	Is(*this, "No player", Registry.Run(TEXT("whole"), INDEX_NONE, { TEXT("1") }), EOut::BadPlayer);
	TestEqual("None of those ran", For.Num(), 0);
	Is(*this, "The second player", Registry.Run(TEXT("whole"), 1, { TEXT("1") }), EOut::Done);
	Is(*this, "A command for nobody in particular", Registry.Run(TEXT("anyone"), INDEX_NONE, { TEXT("1") }), EOut::Done);
	TestTrue("Each command got its own player", For == TArray<int32>{ 1, INDEX_NONE });
	return true;
}

// CLAUDE.md: numbers and text come from content/, never hard-coded.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugWordsTest, "CabChase.CabDebug.Registry.ItsWordsAreInContent", Flags)
bool FCabDebugWordsTest::RunTest(const FString&)
{
	FString File;
	if (!TestTrue("text.csv can be read", FFileHelper::LoadFileToString(File, *Content(TEXT("text.csv"))))) { return false; }
	const FCsvParser Csv(File);
	const FCsvParser::FRows& Rows = Csv.GetRows();
	int32 IdAt = INDEX_NONE, TextAt = INDEX_NONE;
	for (int32 i = 0; Rows.Num() && i < Rows[0].Num(); ++i)
	{
		if (FString(Rows[0][i]) == TEXT("id")) { IdAt = i; }
		if (FString(Rows[0][i]) == TEXT("text")) { TextAt = i; }
	}
	if (!TestTrue("It has IDs and text", IdAt != INDEX_NONE && TextAt != INDEX_NONE)) { return false; }
	TMap<FString, FString> Words;
	for (const auto& Line : Rows)
	{
		if (Line.IsValidIndex(IdAt) && Line.IsValidIndex(TextAt)) { Words.Add(Line[IdAt], Line[TextAt]); }
	}

	const TArray<FString> Ids = CabDebug::WordIds();
	TestTrue("The menu uses words", Ids.Num() > 0);
	for (const FString& Id : Ids)
	{
		const FString* Found = Words.Find(Id);
		TestTrue(Id + TEXT(" has text"), Found && !Found->TrimStartAndEnd().IsEmpty());
	}
	const FString* NotBuilt = Words.Find(TEXT("debug.not_built"));
	TestTrue("The words for a missing system", NotBuilt && NotBuilt->Equals(TEXT("not built yet"), ESearchCase::IgnoreCase));

	FGame Game;
	const FCabDebugRegistry Registry(Game.Sources());
	for (const FCabDebugCommand& Command : Registry.Commands())
	{
		TestTrue(Command.Id.ToString() + TEXT(" is in the list of words"), Ids.Contains(Command.Word));
		for (const FCabDebugValueSpec& Value : Command.Values) { TestTrue(Value.Word + TEXT(" is in the list of words"), Ids.Contains(Value.Word)); }
	}
	return true;
}

#endif
