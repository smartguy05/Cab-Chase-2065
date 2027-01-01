#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabHeat.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FCase
	{
		TUniquePtr<FCabHeat> Heat;
		TArray<FName> Events;
		FCabHeatStep Now;

		explicit FCase(FAutomationTestBase& Test, const TCHAR* Difficulty = TEXT("standard"))
		{
			FCabHeatNumbers Numbers;
			FString Why;
			if (!FCabHeatNumbers::Read(*FCabContent::Current(), Difficulty, Numbers, Why)) { Test.AddError(Why); }
			Heat = MakeUnique<FCabHeat>(Numbers);
			Now.Kmh = 100;
		}
		void Run(double Seconds) { for (int32 i = 0; i < FMath::RoundToInt(Seconds * 60); ++i) { Heat->Step(Now, 1.0 / 60, Events); } }
		bool Had(const char* What) const { return Events.Contains(What); }
	};
}

// systems-reference.md, Heat and ID details, from the first offence to getting away.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabHeatChaseTest, "CabChase.CabPolice.Heat.ChaseSearchAndEscape", Flags)
bool FCabHeatChaseTest::RunTest(const FString&)
{
	FCase C(*this);
	C.Now.bSeen = true;
	C.Heat->Offence("hit_vehicle", 0, 7);
	TestFalse("The same thing within a second is one offence", C.Heat->Offence("hit_vehicle", 0, 7));
	TestEqual("Hitting a vehicle", C.Heat->Heat(), 10.0, 0.01);
	C.Run(2);
	TestEqual("Lawful driving takes off 2 a second", C.Heat->Heat(), 6.0, 0.1);
	C.Heat->SetHeat(45);
	C.Run(0.1);
	TestTrue("40 is a pursuit", C.Heat->Hunt() == ECabHunt::Pursuit && C.Had("pursuit"));
	C.Run(30);
	TestEqual("30 seconds in sight add 10", C.Heat->Heat(), 55.0, 0.1);
	C.Now.bSeen = false;
	C.Run(4.9);
	TestTrue("4.9 seconds out of sight is not enough", C.Heat->Hunt() == ECabHunt::Pursuit);
	C.Run(0.2);
	TestTrue("5 is", C.Heat->Hunt() == ECabHunt::Search);
	TestEqual("Level 2 searches for 30 seconds", C.Heat->SearchAllS(), 30.0, 0.01);
	C.Run(10);
	TestEqual("Heat stands still meanwhile", C.Heat->Heat(), 55.0, 0.1);
	C.Now.bSeen = true;
	C.Run(0.1);
	TestTrue("Seen again, at the same Heat", C.Heat->Hunt() == ECabHunt::Pursuit && C.Heat->Heat() >= 55);
	C.Now.bSeen = false;
	C.Run(5.1);
	C.Now.bHidden = C.Now.bAwaited = true;
	C.Run(40);
	TestTrue("They wait for a lift that they saw it go into", C.Heat->Hunt() == ECabHunt::Search);
	C.Now.bAwaited = false;
	C.Run(14.5);
	TestTrue("Still searching", C.Heat->Hunt() == ECabHunt::Search);
	C.Run(1);
	TestTrue("Hiding halves the time", C.Heat->Hunt() == ECabHunt::None && C.Had("escaped"));
	TestEqual("and all is forgotten", C.Heat->Heat(), 0.0);
	return true;
}

// gameplay-systems.md: whoever flies into the police is chased at once, and after a hard hit by the interceptors too.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabHeatPoliceCrashTest, "CabChase.CabPolice.Heat.HittingThePoliceStartsAChase", Flags)
bool FCabHeatPoliceCrashTest::RunTest(const FString&)
{
	FCase Soft(*this), Hard(*this), Hunted(*this);
	Soft.Now.bSeen = Hard.Now.bSeen = Hunted.Now.bSeen = true;
	Soft.Heat->HitPolice(40, 7);
	Hard.Heat->HitPolice(114, 7);
	Hard.Heat->HitPolice(68, 7); // The same crash
	Soft.Run(0.1);
	Hard.Run(0.1);
	TestTrue("A bump is a pursuit", Soft.Heat->Hunt() == ECabHunt::Pursuit && Soft.Heat->Level() == 2);
	TestTrue("A hard hit goes straight to level 3", Hard.Heat->Hunt() == ECabHunt::Pursuit && Hard.Heat->Level() == 3);
	Hunted.Heat->SetHeat(65);
	Hunted.Run(0.1);
	Hunted.Heat->HitPolice(114, 7);
	TestEqual("In a chase it is one level more", Hunted.Heat->Level(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabHeatIdTest, "CabChase.CabPolice.Heat.FlaggedAndMade", Flags)
bool FCabHeatIdTest::RunTest(const FString&)
{
	FCase C(*this);
	C.Heat->AddId(60);
	TestEqual("Nobody counts ID without a criminal on board", C.Heat->Id(), 0.0);
	C.Heat->bTracksId = true;
	C.Heat->AddId(52);
	C.Run(0.1);
	TestTrue("At 50 they want a look", C.Heat->IsAskedToStop() && C.Had("flagged"));
	C.Now.Kmh = 0;
	C.Run(8.1);
	TestTrue("After 8 seconds they let go", !C.Heat->IsAskedToStop() && C.Had("let_go"));
	TestEqual("but they know more", C.Heat->Id(), 82.0, 0.01);
	C.Now.bSeen = true;
	C.Heat->AddId(20);
	C.Run(0.1);
	TestTrue("At 100 they know who it is", C.Heat->IsMade() && C.Heat->Heat() >= 60 && C.Heat->Hunt() == ECabHunt::Pursuit);
	C.Now.bSeen = false;
	C.Now.bHidden = true;
	C.Run(40);
	TestTrue("They can be shaken off", C.Heat->Hunt() == ECabHunt::None);
	C.Now.bSeen = true;
	C.Run(0.1);
	TestTrue("but not for long, while Made", C.Heat->Hunt() == ECabHunt::Pursuit && C.Heat->Heat() >= 60);
	C.Heat->AddId(-60);
	TestFalse("A respray helps", C.Heat->IsMade());

	FCase Runs(*this);
	Runs.Heat->bTracksId = true;
	Runs.Heat->AddId(55);
	Runs.Run(5.2);
	TestTrue("Not stopping is an offence and a chase", Runs.Had("ran") && Runs.Heat->Heat() >= 19 && Runs.Heat->Hunt() == ECabHunt::Pursuit);

	// The developer was told to pull over in a lift, 1 January 2027
	FCase Lift(*this);
	Lift.Heat->bTracksId = true;
	Lift.Now.Kmh = 200;
	Lift.Now.bCarried = true;
	Lift.Heat->AddId(55);
	Lift.Run(12);
	TestTrue("They wait until it is out", Lift.Heat->IsAskedToStop() && Lift.Heat->CheckWaits() && !Lift.Had("ran"));
	Lift.Now.bCarried = false;
	Lift.Run(4.8);
	TestTrue("Then it has all its time to stop", Lift.Heat->IsAskedToStop() && !Lift.Heat->CheckWaits() && !Lift.Had("ran"));
	Lift.Run(0.4);
	TestTrue("but no more", Lift.Had("ran"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabHeatCaughtTest, "CabChase.CabPolice.Heat.BoxedInForFourSeconds", Flags)
bool FCabHeatCaughtTest::RunTest(const FString&)
{
	FCase C(*this);
	C.Heat->SetHeat(50);
	C.Now = { true, true, false, true, false, 5 };
	C.Run(3.5);
	TestTrue("Not yet", C.Heat->Hunt() == ECabHunt::Pursuit && C.Heat->BoxedShare() > 0.8);
	C.Now.bBoxed = false;
	C.Run(1);
	TestTrue("It empties twice as fast", FMath::IsNearlyEqual(C.Heat->BoxedShare(), 0.375, 0.03));
	C.Now.bBoxed = true;
	C.Run(4);
	TestTrue("Caught", C.Heat->Hunt() == ECabHunt::Caught && C.Had("caught"));
	FCase Easy(*this, TEXT("easy"));
	Easy.Heat->Offence("hit_vehicle");
	TestEqual("Easy counts less", Easy.Heat->Heat(), 7.5, 0.01);
	return true;
}

#endif
