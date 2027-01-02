#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabBooths.h"
#include "CabBuild.h"
#include "CabContent.h"
#include "../CabFinds.h"
#include "CabHidden.h"
#include "CabJobModel.h"
#include "CabLedges.h"
#include "CabMap.h"
#include "CabRouteNetwork.h"
#include "CabTeacher.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/PackageName.h"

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

// side-jobs.md, Cargo.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobTalkingCargoTest, "CabChase.CabJobs.Rules.CargoThatTalks", Flags)
bool FCabJobTalkingCargoTest::RunTest(const FString&)
{
	FCase C(*this, TEXT("J13"));
	if (!C.Ride) { return false; }
	TestTrue("Nothing talks before it is loaded", C.Ride->BatteryLeftS() < 0);
	C.GoTo(C.Job.From, 1);
	for (int32 i = 0; i < 60 && !C.Ride->IsAboard(); ++i) { C.Run(0.2); }
	if (!TestTrue("It is loaded", C.Ride->IsAboard())) { return false; }
	C.Now.Place += FVector(300, 0, 0);
	double Told = 0;
	for (int32 i = 0; i < 1000; ++i)
	{
		C.Run(0.1);
		Told += C.Ride->IsTelling() ? 0.1 : 0;
	}
	TestEqual("Every 20 seconds", C.Events.FilterByPredicate([](const FString& One) { return One == TEXT("drive,ping"); }).Num(), 4);
	TestTrue(FString::Printf(TEXT("for 2 seconds: %.1f"), Told), FMath::Abs(Told - 8) < 0.5);
	TestTrue("and then never again", C.Had(TEXT("drive,battery_dead")) && C.Ride->BatteryLeftS() == 0);
	return true;
}

// systems-reference.md, Cover.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobCoverTest, "CabChase.CabJobs.Rules.AStraightRideNeedsTheRoad", Flags)
bool FCabJobCoverTest::RunTest(const FString&)
{
	for (const TCHAR* Id : { TEXT("J07"), TEXT("J38"), TEXT("J39"), TEXT("J40") }) { FCase One(*this, Id); TestTrue("It needs cover", One.Job.bCover && One.Job.CoverFromM >= One.Numbers.CoverAroundM); }
	FCase C(*this, TEXT("J06"));
	if (!C.Ride) { return false; }
	const FCabJobNumbers& N = C.Numbers;
	TestFalse("Nobody is aboard yet", C.Ride->HasCover());
	C.Now.bOnRoad = false;
	C.GoTo(C.Job.From, 3);
	TestTrue("At the door nobody can be on the road", C.Ride->HasCover() && C.Ride->Cover() == 1 && C.Ride->Slip() == ECabSlip::None);
	// Half way, far from both doors
	C.Now.Place = FVector(0, 0, 5000);
	C.Now.Kmh = 80;
	C.Run(N.CoverEmptiesS / 2);
	TestEqual("Off the road it goes", C.Ride->Cover(), 0.5, 0.01);
	TestTrue("and says why", C.Ride->Slip() == ECabSlip::OffRoad);
	C.Now.bOnRoad = true;
	C.Now.Kmh = 0;
	C.Run(5);
	TestEqual("Waiting in the lane does nothing", C.Ride->Cover(), 0.5, 0.02);
	C.Now.Kmh = 80;
	C.Run(N.CoverFillsS / 2 + 1);
	TestTrue("On the road it comes back", C.Ride->Cover() == 1 && C.Ride->IsWavedThrough());
	TestEqual("One car follows", C.Events.FilterByPredicate([](const FString& One) { return One == TEXT("tail"); }).Num(), 1);
	C.Now.bSpeeding = C.Now.bTailed = true;
	C.Run(N.CoverEmptiesS / N.TailTimes - 0.5);
	TestTrue("Too fast, twice as quick with somebody watching", C.Ride->Slip() == ECabSlip::Fast && C.Ride->Cover() < 0.15 && !C.Ride->IsWavedThrough() && !C.Had(TEXT("cover_gone")));
	C.Run(0.6);
	TestTrue("Then they know", C.Had(TEXT("cover_gone")) && C.Ride->WasMade() && !C.Ride->IsOver());
	C.Now.bHunted = C.Now.bPursuit = true;
	C.Now.bSpeeding = C.Now.bTailed = C.Now.bOnRoad = false;
	C.Run(10);
	TestTrue("Once, and a chase is no time to look ordinary", C.Ride->Slip() == ECabSlip::Known && C.Events.FilterByPredicate([](const FString& One) { return One == TEXT("cover_gone"); }).Num() == 1);
	C.Now.bHunted = C.Now.bPursuit = false;
	C.Now.bOnRoad = true;
	C.Run(0.1);
	TestEqual("After it, half is back", C.Ride->Cover(), N.CoverAfterChase, 0.01);
	TestTrue("and they are told so", C.Had(TEXT("cover_back")));
	C.Now.bOnRoad = false;
	C.Run(N.CoverSafeS - 1);
	TestTrue("There is time to find the road again", C.Ride->Cover() >= N.CoverAfterChase - 0.01 && C.Ride->Slip() == ECabSlip::OffRoad);
	C.Run(4);
	TestTrue("but not for ever", C.Ride->Cover() < N.CoverAfterChase - 0.1);
	C.Now.bOnRoad = true;
	C.GoTo(C.Job.To, 0.1);
	C.Now.Kmh = 0;
	C.Run(2);
	TestTrue("And the job can still be done", C.Ride->IsDone());
	return true;
}

// systems-reference.md, Favours from the help.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobHelpTest, "CabChase.CabJobs.Rules.PosyPaysHalf", Flags)
bool FCabJobHelpTest::RunTest(const FString&)
{
	FCase C(*this, TEXT("J28"));
	if (!C.Ride) { return false; }
	int32 Total = 0;
	const TArray<FCabPayLine> Lines = C.Ride->Pay(100, 5, Total);
	TestTrue("Half of the base", Lines.Num() > 1 && Lines[0].Words == "base" && Lines[0].Marks == FMath::RoundToInt(C.Job.Pay * 0.5) && C.Job.Offered() == Lines[0].Marks);
	const FCabPayLine* Clean = Lines.FindByPredicate([](const FCabPayLine& One) { return One.Words == "clean"; });
	TestTrue("but all of the bonus", Clean && Clean->Marks == FMath::RoundToInt(C.Job.Pay * C.Numbers.Clean));

	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FString Why;
	FCabRouteFinder Finder;
	FCabRouteNetwork Network;
	if (!FCabRouteFinder::Read(*Content, Finder, Why) || !FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	FCabJobBoard Board(C.Numbers, Finder, 3);
	auto First = [&] { for (int32 i = 0; i < 60; ++i) { if (const FCabJob One = Board.Think(*Content, Network, true); One.IsSet()) { return One.Id; } } return FString(); };
	TestEqual("Posy calls first", First(), FString(TEXT("J28")));
	TestTrue("and then somebody else", First() != TEXT("J28"));
	FCabJobBoard Later(C.Numbers, Finder, 3);
	Later.Carried = { TEXT("posy") };
	int32 Times = 0;
	for (int32 i = 0; i < 5; ++i) { Times += Later.Think(*Content, Network, true).Id == TEXT("J28"); }
	TestTrue("Once she was home, she waits her turn", Times <= 1);
	TestFalse("No gate at the end of the world", Board.Passes(Network, C.Job, { FVector(1e6, 0, 0) }));
	TestTrue("One at the door", Board.Passes(Network, C.Job, { C.Job.Stops[0].Place }));
	return true;
}

// side-jobs.md: Three Addresses changes destination halfway, to another place of its list, and the limit is worked out again.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobTwistTest, "CabChase.CabJobs.Rules.NobodyChangesTheirMind", Flags)
bool FCabJobTwistTest::RunTest(const FString&)
{
	FCase C(*this, TEXT("J26"));
	if (!C.Ride) { return false; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FString Why;
	FCabRouteFinder Finder;
	FCabRouteNetwork Network;
	if (!FCabRouteFinder::Read(*Content, Finder, Why) || !FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	FCabJobBoard Board(C.Numbers, Finder, 3);
	TestTrue("It is known from the start", C.Job.bChangesEnd && C.Job.LimitS > 0);
	C.GoTo(C.Job.From, 3);
	C.Now.Place = (C.Job.From.Place + C.Job.To.Place) / 2;
	C.Run(C.Job.LimitS / 2 + 1);
	TestTrue("Halfway they say so", C.Had(TEXT("drive,half_time")) || C.Had(TEXT("half_time")));
	double Seconds = 0;
	const FCabJobPlace To = Board.ChangedEnd(*Content, Network, C.Ride->Job(), C.Now.Place, Seconds);
	TestTrue("Somewhere else", !To.Id.IsEmpty() && To.Id != C.Job.To.Id && Seconds > 0);
	const double Before = C.Ride->RideS();
	C.Ride->ChangeEnd(To, Seconds);
	TestEqual("The limit counts from here", C.Ride->Job().LimitS, Before + Seconds * C.Job.LimitShare, 0.5);
	TestEqual("The way there is shown", C.Ride->Target()->Id, To.Id);
	TestEqual("Starting again is as it was", C.Ride->Given().To.Id, C.Job.To.Id);
	C.GoTo(To, 3);
	TestTrue("and there they get out", C.Ride->IsDone());
	return true;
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
		TestTrue("Nobody has noticed them, and it is too early to help", C.Ride->IsUnnoticed() && !C.Had(TEXT("tip")));
		C.Run(C.Numbers.TipAfterS - 4);
		TestTrue("Then somebody tells the police", C.Had(TEXT("tip")));
		C.Events.Reset();
		C.Now.bSeen = C.Now.bHunted = C.Now.bPursuit = true;
		C.Now.HeatLevel = 2;
		C.Run(1);
		TestFalse("Now they are after them", C.Ride->IsUnnoticed());
		C.Now.bSeen = C.Now.bPursuit = false;
		C.Run(C.Numbers.TipAfterS + 1);
		TestFalse("A search needs no help", C.Had(TEXT("tip")));
		C.Now.bSeen = C.Now.bPursuit = true;
		C.Run(C.Job.ChaseS + 0.5);
		TestTrue("Seen for long enough", C.Ride->Step() && C.Ride->Step()->Type == "escape");
		C.Now = FCabRideStep();
		C.Run(1.5);
		int32 Total = 0;
		C.Ride->Pay(100, 4, Total);
		TestTrue("Done, for the base pay and an unscratched cab only", C.Ride->IsDone() && Total == FMath::RoundToInt(C.Job.Pay * 1.1));
	}
	{
		FCase C(*this, TEXT("J17"));
		if (!C.Ride) { return false; }
		C.GoTo(C.Job.From);
		C.Now.bMade = true;
		C.Run(0.1);
		TestTrue("A quiet ride fails if they are recognised", C.Ride->Failed() == "made");
	}
	{
		FCase C(*this, TEXT("J06"));
		if (!C.Ride) { return false; }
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

// systems-reference.md, Job rules.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabStopHelpTest, "CabChase.CabJobs.Rules.TheCabHelpsToStop", Flags)
bool FCabStopHelpTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabJobNumbers Numbers;
	FCabFlightNumbers Flight;
	FString Why;
	if (!FCabJobNumbers::Read(*Content, Numbers, Why) || !FCabFlightNumbers::Read(*Content, TEXT("hackney"), Flight, Why)) { AddError(Why); return false; }
	const FVector Place(0, 0, 1600);
	// Heads east along a line that passes it Aside metres away and Below metres down. From further off, a slow cab coasts to a stop before the help begins.
	// Returns when it had hovered for a second
	auto Fly = [&](double Kmh, double Aside, double Below, const FCabFlightInput& Held)
	{
		FCabFlightModel Cab(Flight);
		Cab.State.Place = Place - FVector(Kmh < 100 ? 60 : 100, Aside, Below);
		Cab.State.Speed = Kmh / 3.6;
		double Hovered = 0;
		for (int32 i = 0; i < 60 * 15; ++i)
		{
			FCabFlightInput In = Held;
			CabStopHelp(Numbers, Place, Cab.State, Flight, In);
			Cab.Moved(Cab.State.Place + Cab.Step(In));
			const bool bHere = FVector::Dist(Cab.State.Place, Place) <= Numbers.HoverM && Cab.State.Velocity().Size() * 3.6 < Numbers.BelowKmh;
			Hovered = bHere ? Hovered + Flight.StepS : 0;
			if (Hovered >= 1) { return i * Flight.StepS; }
		}
		return -1.0;
	};
	for (const double Kmh : { 60.0, 110.0, 160.0 })
	{
		for (const double Off : { 0.0, 12.0, 22.0 })
		{
			const double S = Fly(Kmh, Off, Off, FCabFlightInput());
			UE_LOG(LogTemp, Display, TEXT("Let go at %.0f km/h, %.0f m aside and below: hovered for a second after %.1f s"), Kmh, Off, S);
			TestTrue("It stops there by itself", S > 0 && S < 13);
		}
	}
	FCabFlightInput Brakes;
	Brakes.Brake = 1;
	TestTrue("The brake does not back out of the place", Fly(290, 8, 0, Brakes) > 0 || Fly(260, 8, 0, Brakes) > 0);
	FCabFlightInput Pushes;
	Pushes.Accelerate = 1;
	TestTrue("Whoever pushes on flies past", Fly(110, 0, 0, Pushes) < 0);
	return true;
}

// screens.md, Job board.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabJobSortTest, "CabChase.CabJobs.Rules.TheBoardIsSortedAsAsked", Flags)
bool FCabJobSortTest::RunTest(const FString&)
{
	TArray<FCabJob> Jobs;
	auto Add = [&Jobs](int32 Pay, const TCHAR* Faction, double Height)
	{
		FCabJob& One = Jobs.AddDefaulted_GetRef();
		One.Pay = Pay;
		One.Faction = Faction;
		One.From.Place.Z = Height;
	};
	Add(200, TEXT(""), 900);
	Add(500, TEXT("velvet_table"), 300);
	Add(400, TEXT("brass_choir"), 100);
	Add(700, TEXT("velvet_table"), 200);
	TestTrue("Best paid first", FCabJobBoard::Order(Jobs, ECabJobSort::Pay) == TArray<int32>{ 3, 1, 2, 0 });
	TestTrue("By faction, then by pay, and nobody's last", FCabJobBoard::Order(Jobs, ECabJobSort::Faction) == TArray<int32>{ 2, 3, 1, 0 });
	TestTrue("Highest pickup first", FCabJobBoard::Order(Jobs, ECabJobSort::Layer) == TArray<int32>{ 0, 1, 3, 2 });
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
	constexpr int32 Rounds = 24;
	for (int32 Round = 0; Round < Rounds; ++Round)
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
		if (!Board.IsFull()) { continue; }
		// Whoever leaves a job finds it on the board again, once
		const FCabJob Left = Board.Jobs()[1];
		const int32 Many = Board.Jobs().Num();
		Board.Remove(1);
		Board.Return(Left);
		Board.Return(Left);
		TestTrue("A job that was left hangs there again, first", Board.Jobs()[0].Id == Left.Id && Board.Jobs()[0].To.Id == Left.To.Id && Board.Jobs().Num() == Many);
		TMap<FString, int32> Types;
		for (const FCabJob& One : Board.Jobs()) { TestTrue("At most two of one type", ++Types.FindOrAdd(One.Type) <= 2); }
	}
	FString Seen;
	for (const TPair<FString, int32>& One : Kinds) { Seen += FString::Printf(TEXT(" %s %d"), *One.Key, One.Value); }
	UE_LOG(LogTemp, Display, TEXT("%d of %d boards are full after %d tries, slowest %.1f ms:%s"), Boards, Rounds, Tries, Slowest * 1000, *Seen);
	TArray<FString> Calls;
	while (Calls.Num() < 20)
	{
		const FCabJob One = Board.Think(*Content, Network, true);
		if (!One.IsSet()) { continue; }
		const int32 Last = Calls.FindLast(One.Id);
		TestTrue("Four others are called out before one comes back", Last == INDEX_NONE || Calls.Num() - Last > 4);
		Calls.Add(One.Id);
	}
	Board.Took(TEXT("J03"));
	for (int32 i = 0; i < 4;)
	{
		const FCabJob One = Board.Think(*Content, Network, true);
		if (!One.IsSet()) { continue; }
		TestTrue("What was just done is not called out again", One.Id != TEXT("J03"));
		++i;
	}
	TestTrue("Every template comes up, but none that needs reputation", Kinds.Num() == 26 && Kinds.Contains(TEXT("J28")) && !Kinds.Contains(TEXT("J10")));
	Board.Reputation.Add(TEXT("velvet_table"), 20);
	TSet<FString> Better;
	for (int32 i = 0; i < 200; ++i) { Better.Add(Board.Think(*Content, Network, true).Id); }
	TestTrue("With 20 the better ones come too", Better.Contains(TEXT("J10")) && Better.Contains(TEXT("J11")));
	TestTrue("Never felt", Slowest < 0.03);
	// "Old Friends" begins and ends at one door, and for that it never came up
	FString Hard;
	for (const FCabItem* One : Content->All(TEXT("jobs/templates")))
	{
		constexpr int32 Trials = 60;
		int32 Made = 0;
		for (int32 i = 0; i < Trials; ++i) { Made += Board.ThinkOf(*Content, Network, One->Id).IsSet(); }
		TestTrue(FString::Printf(TEXT("%s can be had"), *One->Id), Made > 0);
		if (Made < Trials / 3) { Hard += FString::Printf(TEXT(" %s %d%%"), *One->Id, Made * 100 / Trials); }
	}
	UE_LOG(LogTemp, Display, TEXT("Seldom possible:%s"), *Hard);
	return true;
}

// gameplay-systems.md, City map.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabMapTest, "CabChase.CabJobs.Rules.CityMap", Flags)
bool FCabMapTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabMapNumbers Numbers;
	FCabRouteNetwork Network;
	FString Why;
	if (!FCabMapNumbers::Read(*Content, Numbers, Why) || !FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	const TArray<FCabMapLayer> Layers = { { TEXT("glassline"), TEXT("G"), 2100, 2975, 2450 }, { TEXT("middles"), TEXT("M"), 1225, 2100, 1610 } };
	const TArray<FCabMapPlace> Places = { { TEXT("stop"), TEXT("A stop"), TEXT("middles"), FVector(110, 0, 1600), ECabMapKind::Stop }, { TEXT("garage"), TEXT("The garage"), TEXT("middles"), FVector(100, 0, 1600), ECabMapKind::Garage },
		{ TEXT("far"), TEXT("A job"), TEXT("glassline"), FVector(900, 900, 2450), ECabMapKind::Job, 0 } };
	const FKey Own = EKeys::M;
	FCabMapMenu Menu(Numbers, Network, Layers, Places, FVector(0, 0, 1600), { Own });
	auto Tap = [&](FKey Key) { Menu.Down(Key); TestFalse("Not before the key is up", Menu.Next().IsSet()); Menu.Up(Key); return Menu.Next(); };
	TestEqual("The layer of the cab", Menu.Layer(), 1);
	TestTrue("North is up", Menu.ToPixels(FVector(0, 100, 0)).Y < 0 && Menu.ToPixels(FVector(100, 0, 0)).X > 0);
	TestTrue("There and back", Menu.ToMetres(Menu.ToPixels(FVector(30, 40, 0))).Equals(FVector2D(30, 40), 0.01));
	Menu.Point(Menu.ToPixels(FVector(104, 0, 0)));
	TestTrue("The garage wins over a stop beside it", Menu.Under() && Menu.Under()->Id == TEXT("garage"));
	const FVector2D Kept = Menu.ToMetres(Menu.Pointer());
	Menu.Wheel(2);
	TestTrue("Zooming keeps what is under the mouse", Menu.ToMetres(Menu.Pointer()).Equals(Kept, 0.01));
	Menu.Click(false);
	TOptional<FCabMapChoice> Got = Menu.Next();
	TestTrue("A click goes there", Got && Got->Kind == FCabMapChoice::EKind::Go && Got->Place.Id == TEXT("garage"));
	Got = Tap(Own);
	TestTrue("The button that opened it shuts it", Got && Got->Kind == FCabMapChoice::EKind::Back);
	TestFalse("The next place", Tap(EKeys::Gamepad_DPad_Right).IsSet());
	TestTrue("is the garage, before a job", Menu.Under() && Menu.Under()->Id == TEXT("garage"));
	Tap(EKeys::Gamepad_DPad_Right);
	TestTrue("and then the job, on its own layer", Menu.Layer() == 0 && Menu.Under() && Menu.Under()->Id == TEXT("far"));
	Got = Tap(EKeys::Gamepad_FaceButton_Left);
	TestTrue("X adds it", Got && Got->Kind == FCabMapChoice::EKind::Add && Got->Place.Job == 0);
	// A marker goes to the road beside it
	const FCabRouteLine* Road = Network.Lines().FindByPredicate([](const FCabRouteLine& One) { return One.bOfficial && One.Kind == TEXT("lane") && One.Layer == TEXT("middles") && One.Path.LengthM() > 300; });
	const FVector There = Road->Path.At(Road->Path.LengthM() / 2);
	FCabMapMenu Other(Numbers, Network, Layers, {}, There, {});
	Other.Point(FVector2D(8, 8));
	TestTrue("On a road, at its height", FMath::Abs(Other.Picked().Place.Z - There.Z) < 40 && Network.NearestOfficial(Other.Picked().Place, 200, true).AwayM < 1 && Other.Picked().Kind == ECabMapKind::Marker);

	// The stops, one by one, and then the job again
	using EDo = FCabStops::EDo;
	FCabStops Lead;
	FString Reached;
	TArray<FCabStop> Stops = { { TEXT("a"), TEXT("A"), FVector(100, 0, 0) }, { TEXT("b"), TEXT("B"), FVector(500, 0, 0) } };
	auto At = [&](double X, bool bJob) { Reached.Reset(); return Lead.Step(Stops, FVector(X, 0, 0), bJob, Numbers, Reached); };
	TestTrue("To the first", At(0, true) == EDo::Go && At(50, true) == EDo::Nothing && Stops.Num() == 2);
	TestTrue("then the second", At(95, true) == EDo::Go && Reached == TEXT("A") && Stops.Num() == 1);
	TestTrue("then the job", At(495, true) == EDo::Job && Reached == TEXT("B") && Stops.IsEmpty() && At(495, true) == EDo::Nothing);
	Stops = { { TEXT("a"), TEXT("A"), FVector(100, 0, 0) } };
	TestTrue("Without a job", At(0, false) == EDo::Go);
	TestTrue("the GPS lets go once they are there", At(50, false) == EDo::Nothing && At(95, false) == EDo::Nowhere && Reached == TEXT("A") && At(95, false) == EDo::Nothing);
	Stops = { { TEXT("a"), TEXT("A"), FVector(100, 0, 0) } };
	At(0, false);
	Stops.Reset();
	TestTrue("Clearing them stops the GPS at once", At(0, false) == EDo::Nowhere);

	// Flying through a shortcut finds it, and crossing it does not
	const int32 Way = Network.Lines().IndexOfByPredicate([](const FCabRouteLine& One) { return !One.bOfficial && One.Path.LengthM() > 80; });
	const FCabPath& Path = Network.Lines()[Way].Path;
	FCabShortcuts Ways;
	bool bEarly = false, bFound = false;
	for (double M = 0; M <= Path.LengthM() * 0.3; M += 5) { bEarly |= Ways.Step(Network, Path.At(M), Numbers) == Way; }
	for (double M = 0; M <= Path.LengthM(); M += 5) { bFound |= Ways.Step(Network, Path.At(M), Numbers) == Way; }
	TestTrue("Only after enough of it", !bEarly && bFound);
	return true;
}

// Every dog, cat, sign and booster of the map has a spot in the city, not far from where the map says
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabFindsTest, "CabChase.CabJobs.Finds.EveryOneHasASpot", Flags)
bool FCabFindsTest::RunTest(const FString&)
{
	int32 Asked = 0;
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
	{
		const FString Set = One->Text(TEXT("set"));
		if (One->Text(TEXT("kind")) != TEXT("hidden") || !FCabContent::Current()->Tuning(TEXT("finds.sets.") + Set + TEXT(".reach_m"))) { continue; }
		++Asked;
		const FCabHidden* Its = CabHidden::All().FindByPredicate([&](const FCabHidden& It) { return It.Id == One->Id; });
		const FVector Map(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * 3.5);
		if (TestTrue(One->Id + TEXT(" is there"), Its != nullptr)) { TestTrue(One->Id + TEXT(" is near its place"), FVector::Dist(Its->Place, Map) < 150 && Its->Set == Set); }
		TestTrue(Set + TEXT(" has words for when one is found"), FCabContent::Current()->Text(TEXT("flight.found.") + Set).IsSet());
	}
	TestEqual("All four sets", Asked, 62);
	return true;
}

// docs/gameplay/screens.md, Prompts
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabBoothsTest, "CabChase.CabJobs.Booths.EveryOneStandsSomewhere", Flags)
bool FCabBoothsTest::RunTest(const FString&)
{
	int32 OnMap = 0;
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("kind")) != TEXT("respray_booth")) { continue; }
		++OnMap;
		const FCabLedge* Its = CabLedges::Booths().FindByPredicate([&](const FCabLedge& Booth) { return Booth.Stop == One->Id; });
		if (!TestNotNull(One->Id + TEXT(" stands in the city"), Its)) { continue; }
		const FString Sign = One->Id.Replace(TEXT("respray_booth"), TEXT("booth_sign"));
		TestTrue(One->Id + TEXT(" has its sign"), FPackageName::DoesPackageExist(FString::Printf(TEXT("/Game/City/Pieces/%s/SM_%s"), *Sign, *Sign)));
		TestTrue(One->Id + TEXT(" is near its place"), FVector::Dist(ACabBooths::WayIn(*Its), FVector(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM)) < 60);
	}
	TestEqual("As many as the map has", CabLedges::Booths().Num(), OnMap);
	return OnMap > 0;
}

// Driver rank 12
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabStartsTest, "CabChase.CabJobs.Rules.StartAtAnyPassengerStop", Flags)
bool FCabStartsTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabRouteNetwork Network;
	FString Why;
	if (!FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	FVector Place;
	double Heading;
	int32 Count = 0;
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("kind")) != TEXT("passenger_stop")) { continue; }
		++Count;
		if (!TestTrue(One->Id + TEXT(" has an edge"), CabStarts::At(*Content, One->Id, Place, Heading))) { continue; }
		const FCabLaneSpot Lane = Network.NearestOfficial(Place, 60);
		if (!Lane.IsSet()) { continue; }
		const FCabRouteLine& Line = Network.Lines()[Lane.Line];
		const double Free = Lane.AwayM - Line.WidthM / 2;
		if (Free < 2) { UE_LOG(LogTemp, Display, TEXT("Traffic at %s, %s: %.1f m from the middle of %s, %.1f m wide"), *One->Id, *One->Text(TEXT("name")), Lane.AwayM, *Line.Id, Line.WidthM); }
	}
	TestTrue("All of them", Count > 50);
	TestFalse("Not at a hiding place", CabStarts::At(*Content, TEXT("last_call"), Place, Heading));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTeacherTest, "CabChase.CabJobs.Prompts.OneAtATimeAndNeverAgain", Flags)
bool FCabTeacherTest::RunTest(const FString&)
{
	FCabTeacher Teacher;
	TArray<FString> Learned;
	if (!TestTrue("prompts.json has its rules", Teacher.Read(*FCabContent::Current()))) { return false; }
	const TArray<FString> Both = { TEXT("steer"), TEXT("climb") };
	auto Run = [&](double Seconds, const TArray<FString>& Due, bool bSpeaks = false) { for (int32 i = 0; i < FMath::RoundToInt32(Seconds * 10); ++i) { Teacher.Step(0.1, Due, bSpeaks, Learned); } };
	Run(5, Both, true);
	TestTrue("Not while anybody speaks", Teacher.Showing().IsEmpty());
	Run(1, Both);
	TestEqual("Then the most urgent", Teacher.Showing(), Both[0]);
	Learned.Add(Both[0]);
	Run(0.2, Both);
	TestTrue("It goes as soon as it is done", Teacher.Showing().IsEmpty());
	Run(5, Both);
	TestTrue("A pause", Teacher.Showing().IsEmpty());
	Run(2, Both);
	TestEqual("The next one", Teacher.Showing(), Both[1]);
	Run(12, Both);
	TestTrue("Not for ever", Teacher.Showing().IsEmpty() && !Learned.Contains(Both[1]));
	Run(40, Both);
	TestTrue("Not again so soon", Teacher.Showing().IsEmpty());
	Run(25, Both);
	TestEqual("Once more after a minute", Teacher.Showing(), Both[1]);
	Run(13, Both);
	TestTrue("and then no more", Teacher.Showing().IsEmpty() && Learned.Contains(Both[1]));
	Run(200, Both);
	TestTrue("ever", Teacher.Showing().IsEmpty());

	// What is named beside the prompts is there
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	for (const TCHAR* Page : { TEXT("flying"), TEXT("more_flying"), TEXT("police"), TEXT("work") })
	{
		TestTrue(FString(Page) + TEXT(" has a title"), Content->Text(FString(TEXT("help.")) + Page).IsSet());
		const TSharedPtr<FJsonValue> List = Content->Value(TEXT("prompts"), FString(TEXT("how_to_fly.")) + Page);
		if (!TestTrue(FString(Page) + TEXT(" has prompts"), List && List->Type == EJson::Array && List->AsArray().Num() > 3)) { continue; }
		for (const TSharedPtr<FJsonValue>& One : List->AsArray()) { TestNotNull(*One->AsString(), Content->Find(TEXT("prompts/prompts"), One->AsString())); }
	}
	for (const TCHAR* One : { TEXT("steer"), TEXT("climb"), TEXT("look") }) { TestTrue(FString(One) + TEXT(" has words for the mouse"), Content->Value(TEXT("prompts"), FString(TEXT("with_mouse.")) + One).IsValid()); }
	return true;
}

// gameplay-systems.md, Ordinary passengers.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabOrdinaryTest, "CabChase.CabJobs.Ordinary.EachHasTheirOwnTrouble", Flags)
bool FCabOrdinaryTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabJobNumbers Numbers;
	FString Why;
	FCabRouteFinder Finder;
	FCabRouteNetwork Network;
	if (!FCabJobNumbers::Read(*Content, Numbers, Why) || !FCabRouteFinder::Read(*Content, Finder, Why) || !FCabRouteNetwork::Read(*Content, Network, Why)) { AddError(Why); return false; }
	FCabJobBoard Board(Numbers, Finder, 11);
	const FCabItem* Stop = Content->Find(TEXT("map/places/places"), TEXT("noodle_plaza"));
	if (!TestNotNull("The plaza", Stop)) { return false; }
	const FCabJobPlace From{ TEXT("hail"), TEXT("Here"), TEXT("middles"), FVector(*Stop->Number(TEXT("x")), *Stop->Number(TEXT("y")), *Stop->Number(TEXT("floor")) * 3.5) };
	TMap<FString, FCabJob> Met;
	double Slowest = 0;
	for (int32 i = 0; i < 300 && Met.Num() < 8; ++i)
	{
		const double Began = FPlatformTime::Seconds();
		const FCabJob One = Board.ThinkOrdinary(*Content, Network, From);
		Slowest = FMath::Max(Slowest, FPlatformTime::Seconds() - Began);
		if (!One.IsSet()) { continue; }
		TestTrue(One.Fare + TEXT(" pays 60 to 250"), One.Pay >= 60 && One.Pay <= 250);
		TestFalse(One.Fare + TEXT(" does not go to the Sump"), One.To.Layer == TEXT("sump"));
		Met.Add(One.Fare, One);
	}
	TestEqual("All eight wave, and nobody from the Sump", Met.Num(), 8);
	TestFalse("Nobody waits at the bus stop yet", Met.Contains(TEXT("bus_stop")));
	AddInfo(FString::Printf(TEXT("The slowest took %.1f ms"), Slowest * 1000));
	if (Met.Num() < 8) { return false; }
	auto Begin = [&](const TCHAR* Who, TArray<FString>& Events, FCabRideStep& Seen)
	{
		TUniquePtr<FCabRide> Ride = MakeUnique<FCabRide>(Numbers, Met[Who], *Content);
		Seen = FCabRideStep();
		Seen.Place = From.Place;
		for (int32 i = 0; i < 80; ++i) { Ride->Step(Seen, 1.0 / 60, Events); }
		TestTrue(FString(Who) + TEXT(" gets in"), Ride->IsAboard());
		return Ride;
	};
	auto Fly = [](FCabRide& Ride, FCabRideStep& Seen, double Seconds, TArray<FString>& Events) { for (int32 i = 0; i < Seconds * 20; ++i) { Ride.Step(Seen, 0.05, Events); Seen.CrashLost = 0; Seen.bHardDrop = false; } };
	{
		TArray<FString> Events;
		FCabRideStep Seen;
		TUniquePtr<FCabRide> Ride = Begin(TEXT("nervous_flyer"), Events, Seen);
		for (int32 i = 0; i < 4; ++i) { Seen.bHardDrop = true; Fly(*Ride, Seen, 1, Events); }
		TestTrue("Four hard drops, and the nervous flyer rings the police once", Events.FilterByPredicate([](const FString& One) { return One == TEXT("quirk"); }).Num() == 1);
		TestEqual("With 20 Heat", Ride->HardValue(TEXT("heat")), 20.0);
	}
	{
		TArray<FString> Events;
		FCabRideStep Seen;
		TUniquePtr<FCabRide> Ride = Begin(TEXT("chatterbox"), Events, Seen);
		Seen.Kmh = 100;
		Fly(*Ride, Seen, 40, Events);
		TestFalse("Nothing is told yet", Events.Contains(TEXT("quirk")));
		Fly(*Ride, Seen, 20, Events);
		TestTrue("A happy chatterbox gives something away", Events.Contains(TEXT("quirk")) && Ride->Mood() >= 80);
	}
	{
		TArray<FString> Events;
		FCabRideStep Seen;
		TUniquePtr<FCabRide> Ride = Begin(TEXT("student"), Events, Seen);
		const FCabJob Job = Ride->Job();
		Seen.Kmh = 100;
		Fly(*Ride, Seen, 20, Events);
		TestFalse("The student sleeps", Events.Contains(TEXT("quirk")));
		Seen.Place = FMath::Lerp(Job.From.Place, Job.To.Place, 0.6);
		Fly(*Ride, Seen, 0.2, Events);
		TestTrue("And has forgotten the address when half of the way is done", Events.Contains(TEXT("quirk")));
		Ride->ChangeEnd(From, 60);
		TestEqual("So it goes somewhere else", Ride->Target()->Id, From.Id);
		TestEqual("For very little", Job.Pay, 60);
		Seen.Kmh = 0;
		Seen.Place = From.Place;
		Fly(*Ride, Seen, 3, Events);
		int32 Total = 0;
		const TArray<FCabPayLine> Lines = Ride->Pay(40, 9, Total);
		TestTrue("Paid for the ride and the mood, and never less for a hurt cab", Ride->IsDone() && Lines.Num() == 2 && Total > Job.Pay && Total <= Job.Pay * 1.2 + 1);
	}
	return true;
}

// The developer of their new limousine, 1 January 2027: it should be suspected less, and ride softer
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabLongboatTest, "CabChase.CabJobs.TheLongboatIsComfortable", Flags)
bool FCabLongboatTest::RunTest(const FString&)
{
	FCabBuilt Old, Limo;
	FString Why;
	if (!TestTrue("Both can be built", FCabBuilt::Read(*FCabContent::Current(), FCabBuild::Stock(TEXT("hackney")), Old, Why) && FCabBuilt::Read(*FCabContent::Current(), FCabBuild::Stock(TEXT("longboat")), Limo, Why))) { return false; }
	for (const TCHAR* What : { TEXT("gate_drone_id"), TEXT("police_id"), TEXT("camera_id"), TEXT("passenger_shake"), TEXT("halo_id") }) { TestTrue(What, Limo.Changed(What, 1) < Old.Changed(What, 1)); }
	TestEqual("In the Halo nobody wonders", Limo.Changed(TEXT("halo_id"), 1), 0.0);
	double Mood[2], Hurt[2];
	for (int32 i = 0; i < 2; ++i)
	{
		const FCabBuilt& Cab = i ? Limo : Old;
		FCase C(*this, TEXT("J06"));
		if (!C.Ride) { return false; }
		C.Now.MoodMore = Cab.Changed(TEXT("mood_start"), 0);
		C.Now.ShakeTimes = Cab.Changed(TEXT("passenger_shake"), 1);
		C.GoTo(C.Job.From, 3);
		Mood[i] = C.Ride->Mood();
		C.Now.CrashLost = 10;
		C.Run(0.1);
		C.Now.CrashLost = 0;
		Hurt[i] = Mood[i] - C.Ride->Mood();
	}
	TestTrue(FString::Printf(TEXT("They get in happier: %.0f and %.0f"), Mood[0], Mood[1]), Mood[1] > Mood[0] + 5);
	TestTrue(FString::Printf(TEXT("and a crash costs less: %.1f and %.1f"), Hurt[0], Hurt[1]), Hurt[1] > 0 && Hurt[1] < Hurt[0]);
	return true;
}

// The developer could not take the dog on the nose of the Paper Tiger, 1 January 2027
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabWallBetweenTest, "CabChase.CabJobs.LandmarksHideNothing", Flags)
bool FCabWallBetweenTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	AActor* Landmark = World->SpawnActor<AActor>();
	auto Box = [&](double X, bool bWall)
	{
		UBoxComponent* One = NewObject<UBoxComponent>(Landmark);
		One->SetBoxExtent(FVector(100, 500, 500));
		One->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		One->SetCollisionObjectType(ECC_WorldStatic);
		if (!bWall) { One->SetCollisionEnabled(ECollisionEnabled::QueryOnly); One->SetCollisionResponseToAllChannels(ECR_Ignore); }
		One->SetWorldLocation(CabUnits::ToUnreal(FVector(X, 0, 0)));
		One->RegisterComponent();
	};
	const FVector From(-10, 0, 0), To(10, 0, 0);
	TestFalse("Nothing there", CabWallBetween(*World, From, To, nullptr));
	Box(0, false);
	Box(1, false);
	TestTrue("Whoever looks for a way sees the box round a landmark", World->LineTraceTestByObjectType(CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), ECC_WorldStatic));
	TestFalse("but it hides nothing from a cab", CabWallBetween(*World, From, To, nullptr));
	Box(5, true);
	TestTrue("A wall behind it does", CabWallBetween(*World, From, To, nullptr));
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
