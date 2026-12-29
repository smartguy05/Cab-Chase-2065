#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabJobModel.h"
#include "HAL/PlatformTime.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	// A ride with its journey set by hand, so that nothing depends on dice.
	struct FCase
	{
		FCabJobNumbers Numbers;
		FCabJob Job;
		TUniquePtr<FCabRide> Ride;
		TArray<FString> Events;
		FCabRideStep Now;

		FCase(FAutomationTestBase& Test, const TCHAR* Template)
		{
			const TSharedRef<const FCabContent> Content = FCabContent::Current();
			FString Why;
			FCabRouteFinder Finder;
			FCabRouteNetwork Network;
			if (!FCabJobNumbers::Read(*Content, Numbers, Why) || !FCabRouteFinder::Read(*Content, Finder, Why) || !FCabRouteNetwork::Read(*Content, Network, Why)) { Test.AddError(Why); return; }
			FCabJobBoard Board(Numbers, Finder, 7);
			for (int32 i = 0; i < 60 && !Job.IsSet(); ++i) { Job = Board.ThinkOf(*Content, Network, Template); }
			if (!Test.TestTrue(FString::Printf(TEXT("%s finds a journey"), Template), Job.IsSet())) { return; }
			Again();
		}
		void Again() { Ride = MakeUnique<FCabRide>(Numbers, Job, *FCabContent::Current()); Events.Reset(); Now = FCabRideStep(); }
		void Run(double Seconds)
		{
			for (int32 i = 0; i < FMath::RoundToInt(Seconds * 60); ++i)
			{
				Ride->Step(Now, 1.0 / 60, Events);
				Now.CrashLost = 0;
				Now.bHardDrop = false;
				Now.NearMisses = 0;
			}
		}
		void GoTo(const FCabJobPlace& Place, double Seconds = 1.2) { Now.Place = Place.Place; Run(Seconds); }
		bool Had(const TCHAR* What) const { return Events.Contains(What); }
	};
}

// systems-reference.md, Money and Job rules.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobPayTest, "CabChase.CabJobs.Rules.Pay", Flags)
bool FCabJobPayTest::RunTest(const FString&)
{
	FCase C(*this, TEXT("J03"));
	if (!C.Ride) { return false; }
	TestEqual("The example of the docs: 4 km of getaway in the Glassline", FCabJobBoard::PayFor(C.Numbers, TEXT("getaway"), 4, { TEXT("middles"), TEXT("glassline") }, false), 700.0);
	TestEqual("Never more than 3,000", FCabJobBoard::PayFor(C.Numbers, TEXT("errands"), 90, { TEXT("halo") }, false), 3000.0);
	C.GoTo(C.Job.From, 2.5);
	TestTrue("The soup is on board", C.Ride->IsAboard() && !C.Ride->HasPassenger() && C.Had(TEXT("load,end")));
	C.GoTo(C.Job.To, 2.5);
	TestTrue("Delivered, with not a drop spilled", C.Ride->IsDone() && C.Had(TEXT("deliver,cargo_perfect")));
	int32 Total = 0;
	const double Base = C.Job.Pay;
	C.Ride->Pay(100, 4, Total);
	TestEqual("Clean, quick, unscratched and the whole tip", (double)Total, Base * 1.7, 3.0);
	C.Ride->Pay(80, 4, Total);
	TestEqual("20% of damage costs the bonus and 80 marks", (double)Total, Base * 1.6 - 80, 3.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobRideTest, "CabChase.CabJobs.Rules.EveryTypeCanBeDone", Flags)
bool FCabJobRideTest::RunTest(const FString&)
{
	{
		FCase C(*this, TEXT("J01"));
		if (!C.Ride) { return false; }
		C.Now.Kmh = 60;
		C.GoTo(C.Job.From, 3);
		TestFalse("Nobody jumps into a moving cab", C.Ride->IsAboard());
		C.Now.Kmh = 5;
		C.Run(1.1);
		TestTrue("They get in, and it is hot already", C.Ride->HasPassenger() && C.Had(TEXT("heat")));
		C.Now.bPursuit = C.Now.bHunted = true;
		C.GoTo(C.Job.To, 10);
		TestEqual("10 seconds of being chased", C.Ride->Mood(), 68.0, 0.1);
		TestTrue("Escape first", C.Ride->Step()->Type == "escape");
		C.Now.bPursuit = false;
		C.Run(2);
		TestTrue("A search is not over", C.Ride->Step()->Type == "escape");
		C.Now.bHunted = false;
		C.Now.Place = FVector::ZeroVector;
		C.Run(0.1);
		TestEqual("Escaping cheers them up", C.Ride->Mood(), 78.0, 0.1);
		C.Now.bPursuit = C.Now.bHunted = true;
		C.GoTo(C.Job.To, 3);
		TestTrue("Nobody gets out during a pursuit", !C.Ride->IsOver() && C.Ride->IsWaitingForPolice());
		C.Now.bPursuit = C.Now.bHunted = false;
		C.Run(1.2);
		TestTrue("Done", C.Ride->IsDone());
	}
	{
		FCase C(*this, TEXT("J02"));
		if (!C.Ride) { return false; }
		TestEqual("Three stops", C.Job.Stops.Num(), 3);
		C.GoTo(C.Job.From);
		const FString Shown = C.Ride->Target()->Id;
		C.Ride->NextStop();
		TestTrue("Another stop can be asked for", C.Ride->Target()->Id != Shown);
		for (const int32 Stop : { 2, 0, 1 }) { C.GoTo(C.Job.Stops[Stop], 3.2); }
		TestTrue("In any order", C.Ride->StopsDone() == 3 && C.Had(TEXT("stops,last")) && C.Had(TEXT("stops,each")));
		C.GoTo(C.Job.To);
		TestTrue("Done", C.Ride->IsDone());
	}
	{
		FCase C(*this, TEXT("J04"));
		if (!C.Ride) { return false; }
		C.GoTo(C.Job.From);
		C.Now.Place = FVector::ZeroVector;
		C.Run(C.Job.LimitS + 1);
		TestTrue("A rush is lost when the time is up", C.Ride->Failed() == "too_late" && C.Had(TEXT("drive,half_time")));
	}
	{
		FCase C(*this, TEXT("J05"));
		if (!C.Ride) { return false; }
		C.GoTo(C.Job.From, 0.1);
		C.Run(5);
		TestEqual("Nothing counts without the police", C.Ride->ChaseLeftS(), C.Job.ChaseS, 0.01);
		C.Now.bSeen = C.Now.bHunted = C.Now.bPursuit = true;
		C.Now.HeatLevel = 2;
		C.Run(C.Job.ChaseS + 0.5);
		TestTrue("Seen for long enough", C.Ride->Step() && C.Ride->Step()->Type == "escape");
		C.Now = FCabRideStep();
		C.Run(1.5);
		int32 Total = 0;
		C.Ride->Pay(100, 4, Total);
		TestTrue("Done, for the base pay and an unscratched cab only", C.Ride->IsDone() && Total == FMath::RoundToInt(C.Job.Pay * 1.1));
	}
	{
		FCase C(*this, TEXT("J06"));
		if (!C.Ride) { return false; }
		C.GoTo(C.Job.From);
		C.Now.bMade = true;
		C.Run(0.1);
		TestTrue("A quiet ride fails if they are recognised", C.Ride->Failed() == "made");
		C.Again();
		C.GoTo(C.Job.From);
		C.Now.Place = FVector::ZeroVector;
		C.Now.bHardDrop = true;
		C.Run(0.1);
		TestEqual("Benny hates a drop three times as much", C.Ride->Mood(), 58.0, 0.01);
		for (int32 i = 0; i < 3 && !C.Ride->IsOver(); ++i)
		{
			C.Now.CrashLost = 25;
			C.Run(0.1);
		}
		TestTrue("And gets out in the end", C.Ride->Failed() == "bailed_out" && C.Had(TEXT("drive,mood_low")));
	}
	return true;
}

// side-jobs.md, What gets offered.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobBoardTest, "CabChase.CabJobs.Rules.TheBoardFillsWithoutAHitch", Flags)
bool FCabJobBoardTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabJobNumbers Numbers;
	FCabRouteFinder Finder;
	FCabRouteNetwork Network;
	FString Why;
	if (!FCabJobNumbers::Read(*Content, Numbers, Why) || !FCabRouteFinder::Read(*Content, Finder, Why) || !FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	FCabJobBoard Board(Numbers, Finder, 11);
	double Slowest = 0;
	int32 Tries = 0, Boards = 0;
	TMap<FString, int32> Kinds;
	for (int32 Round = 0; Round < 12; ++Round)
	{
		Board.Clear();
		for (int32 i = 0; i < 120 && !Board.IsFull(); ++i)
		{
			const double From = FPlatformTime::Seconds();
			const FCabJob One = Board.Think(*Content, Network);
			Slowest = FMath::Max(Slowest, FPlatformTime::Seconds() - From);
			++Tries;
			if (!One.IsSet()) { continue; }
			TestTrue("Between 1 and 10 km", One.Km >= 1 && One.Km <= 10);
			++Kinds.FindOrAdd(One.Id);
			Board.Pin(One);
		}
		Boards += Board.IsFull();
		TMap<FString, int32> Types;
		for (const FCabJob& One : Board.Jobs()) { TestTrue("At most two of one type", ++Types.FindOrAdd(One.Type) <= 2); }
	}
	FString Seen;
	for (const TPair<FString, int32>& One : Kinds) { Seen += FString::Printf(TEXT(" %s %d"), *One.Key, One.Value); }
	UE_LOG(LogTemp, Display, TEXT("%d of 12 boards are full after %d tries, slowest %.1f ms:%s"), Boards, Tries, Slowest * 1000, *Seen);
	TArray<FString> Calls;
	while (Calls.Num() < 20)
	{
		const FCabJob One = Board.Think(*Content, Network, true);
		if (!One.IsSet()) { continue; }
		const int32 Last = Calls.FindLast(One.Id);
		TestTrue("Four others are called out before one comes back", Last == INDEX_NONE || Calls.Num() - Last > 4);
		Calls.Add(One.Id);
	}
	TestTrue("Every template comes up", Kinds.Num() == 6);
	TestTrue("Never felt", Slowest < 0.03);
	return true;
}

#endif
