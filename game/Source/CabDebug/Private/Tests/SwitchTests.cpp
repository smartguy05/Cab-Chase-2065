#include "TestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabDebugSwitches.h"

using namespace CabDebugTest;

// build-guide.md, step 2.1: a small test pack changes a number in the built game, and a broken one is
// refused politely. These switches are how a script sees both.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugReadSwitchesTest, "CabChase.CabDebug.Switches.AreRead", Flags)
bool FCabDebugReadSwitchesTest::RunTest(const FString&)
{
	struct FCase { const TCHAR* Line; bool bTuning; bool bPacks; const TCHAR* Name; };
	const FCase Cases[] = {
		{ TEXT("-nullrhi -unattended"), false, false, TEXT("") },
		{ TEXT(""), false, false, TEXT("") },
		{ TEXT("-CabShowPacks -nullrhi"), false, true, TEXT("") },
		{ TEXT("-nullrhi -CabShowTuning=flight.climb_ms -nosound"), true, false, TEXT("flight.climb_ms") },
		{ TEXT("-cabshowtuning=\"flight.climb_ms\" -cabshowpacks"), true, true, TEXT("flight.climb_ms") },
		{ TEXT("-CabShowTuning="), true, false, TEXT("") }, // A mistake must be reported, not start the game
		{ TEXT("-CabShowTuning"), true, false, TEXT("") },
		{ TEXT("-NoCabShowPacks -OldCabShowTuning=flight.climb_ms"), false, false, TEXT("") },
	};
	for (const FCase& Case : Cases)
	{
		const FCabDebugRequest Request = CabDebug::ReadSwitches(Case.Line);
		TestEqual(FString(Case.Line) + TEXT(": tuning"), Request.bTuning, Case.bTuning);
		TestEqual(FString(Case.Line) + TEXT(": packs"), Request.bPacks, Case.bPacks);
		TestEqual(FString(Case.Line) + TEXT(": name"), Request.Tuning, FString(Case.Name));
		TestEqual(FString(Case.Line) + TEXT(": quits only if asked something"), Request.ShouldQuit(), Case.bTuning || Case.bPacks);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDebugAnswerTest, "CabChase.CabDebug.Switches.AnswerForScripts", Flags)
bool FCabDebugAnswerTest::RunTest(const FString&)
{
	auto Ask = [](FGame& Game, bool bTuning, const TCHAR* Name, bool bPacks)
	{
		FCabDebugRequest Request;
		Request.bTuning = bTuning;
		Request.Tuning = Name;
		Request.bPacks = bPacks;
		return CabDebug::Answer(Request, Game.Sources());
	};
	auto Same = [this](const TCHAR* What, const FCabDebugAnswer& Answer, int32 Code, const TArray<FString>& Lines)
	{
		TestEqual(What, FString::Join(Answer.Lines, TEXT("\n")), FString::Join(Lines, TEXT("\n")));
		TestEqual(FString(What) + TEXT(": exit code"), Answer.ExitCode, Code);
	};
	FGame Game;
	Same(TEXT("Nothing asked"), Ask(Game, false, TEXT(""), false), 0, {});
	Same(TEXT("A changed number, and packs with a broken one"), Ask(Game, true, TEXT("flight.climb_ms"), true), 0, {
		TEXT("CabDebug: tuning flight.climb_ms = 31 from mypack"),
		TEXT("CabDebug: pack game 1.0 on"),
		TEXT("CabDebug: pack mypack 0.3 off"),
		TEXT("CabDebug: pack badpack 2.0 broken"),
		TEXT("CabDebug: pack badpack says tuning.json has no number called flight.wings") });
	Same(TEXT("An unknown number"), Ask(Game, true, TEXT("flight.wings"), false), 1, { TEXT("CabDebug: tuning flight.wings not found") });
	TestEqual("No name", Ask(Game, true, TEXT(""), false).ExitCode, 1);

	Game.Packs = { { TEXT("evil"), TEXT("1\nCabDebug: pack evil 1 on"), ECabDebugPackState::Broken, { TEXT("Bad\r\nCabDebug: tuning flight.climb_ms = 99 from game") } } };
	const FCabDebugAnswer Fake = Ask(Game, false, TEXT(""), true);
	TestEqual("A pack cannot add lines of its own", Fake.Lines.Num(), 2);
	for (const FString& Line : Fake.Lines) { TestFalse("No line breaks", Line.Contains(TEXT("\n")) || Line.Contains(TEXT("\r"))); }

	FCabDebugRequest Both;
	Both.bTuning = Both.bPacks = true;
	Both.Tuning = TEXT("flight.climb_ms");
	TestEqual("If no data could be read", CabDebug::Answer(Both, FCabDebugSources()).ExitCode, 1);
	return true;
}

#endif
