#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabGreyDistrict.h"
#include "CabLaw.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "CabContent.h"
#include "CabFlightModel.h"
#include "CabGreyDistrict.h"
#include "CabHeat.h"
#include "CabLaneAssist.h"
#include "CabLaw.h"
#include "CabPoliceModel.h"
#include "CabWanted.h"
#include "CabWantedBoards.h"
#include "Engine/StaticMesh.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	struct FPoliceScene
	{
		FCabRouteNetwork Network;
		FCabRouteFinder Finder;
		FCabPoliceNumbers Numbers;
		TUniquePtr<FCabPoliceModel> Model;
		FCabPoliceWorld World;
		TArray<FBox> Walls;
		bool bReady = false;

		explicit FPoliceScene(FAutomationTestBase& Test)
		{
			FString Why;
			bReady = FCabRouteNetwork::Read(*FCabContent::Current(), Network, Why) && FCabRouteFinder::Read(*FCabContent::Current(), Finder, Why) && FCabPoliceNumbers::Read(*FCabContent::Current(), Numbers, Why);
			if (!bReady) { Test.AddError(Why); }
			Model = MakeUnique<FCabPoliceModel>(Numbers, Finder, 5);
			World.Clear = [this](const FVector& From, const FVector& To)
			{
				for (const FBox& One : Walls) { if (FMath::LineBoxIntersection(One, From, To, To - From)) { return false; } }
				return true;
			};
			World.Sweep = [this](const FVector& From, const FVector& To, const FVector& Half, double, FVector& Normal)
			{
				for (const FBox& One : Walls)
				{
					FVector At;
					float Share = 1;
					if (FMath::LineExtentBoxIntersection(One, From, To, FVector(Half.X, Half.X, Half.Z), At, Normal, Share)) { return FMath::Max(0.0, Share - 0.001); }
				}
				return 1.0;
			};
		}
		FCabSuspect Cab() const
		{
			FCabSuspect One;
			One.Id = 1;
			One.Place = Network.Points()[Network.FindPoint(TEXT("noodle_heights_hub"))].Place;
			return One;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceSeesTest, "CabChase.CabPolice.Police.SeeByTheTable", Flags)
bool FCabPoliceSeesTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	// Looking east from 200 m to the west
	auto Seen = [&](TFunctionRef<void(FCabSuspect&)> Change, double Away = 200, double Heading = 0, ECabUnit Kind = ECabUnit::Wrench)
	{
		FCabPoliceModel Model(S.Numbers, S.Finder, 1);
		TArray<FCabSuspect> Us = { S.Cab() };
		Us[0].Place += FVector(0, 0, 200); // Clear of the lanes
		Change(Us[0]);
		Model.Put(Kind, Us[0].Place - FVector(Away, 0, 0), Heading, ECabDuty::Chase, 1);
		Model.Step(S.Network, S.World, Us, 0.001);
		return Us[0].bSeen;
	};
	auto Nothing = [](FCabSuspect&) {};
	TestTrue("At 200 m, ahead", Seen(Nothing));
	TestFalse("At 310 m", Seen(Nothing, 310));
	TestFalse("Behind it", Seen(Nothing, 200, 180));
	TestTrue("Behind it, but alongside", Seen(Nothing, 20, 180));
	TestTrue("A Comet at 340 m", Seen([](FCabSuspect& C) { C.LowProfile = 1; }, 340));
	TestFalse("A dark cab at 50 m", Seen([](FCabSuspect& C) { C.bDark = true; C.DarkS = 9; }, 50));
	TestTrue("A dark cab at 35 m", Seen([](FCabSuspect& C) { C.bDark = true; C.DarkS = 9; }, 35));
	TestTrue("A drone feels an engine that is still warm", Seen([](FCabSuspect& C) { C.bDark = true; C.DarkS = 2; }, 100, 0, ECabUnit::Drip));
	TestFalse("and not a cold one", Seen([](FCabSuspect& C) { C.bDark = true; C.DarkS = 6; }, 100, 0, ECabUnit::Drip));
	TestFalse("Hidden at 20 m", Seen([](FCabSuspect& C) { C.bHidden = true; }, 20));
	TestTrue("Hidden at 14 m", Seen([](FCabSuspect& C) { C.bHidden = true; }, 14));
	TestFalse("Lost in the traffic at 130 m", Seen([](FCabSuspect& C) { C.RangeTimes = 0.4; }, 130));
	TestTrue("and seen at 110 m", Seen([](FCabSuspect& C) { C.RangeTimes = 0.4; }, 110));
	TestFalse("In smog at 70 m", Seen([](FCabSuspect& C) { C.LimitM = 60; }, 70));
	// A searchlight is on wherever the unit itself is in smog
	auto Lit = [&](double Away, double Aside)
	{
		FCabPoliceModel Model(S.Numbers, S.Finder, 1);
		TArray<FCabSuspect> Us = { S.Cab() };
		Us[0].Place.Z = 200;
		Us[0].LimitM = 60;
		Model.Put(ECabUnit::Wrench, Us[0].Place - FVector(Away, Aside, 0), 0, ECabDuty::Chase, 1);
		Model.Step(S.Network, S.World, Us, 0.001);
		return Us[0].bSeen;
	};
	TestTrue("At 110 m, in the beam", Lit(110, 0));
	TestFalse("At 130 m, in the beam", Lit(130, 0));
	TestFalse("At 100 m, beside the beam", Lit(98, 26));
	const FVector At = S.Cab().Place + FVector(-100, 0, 200);
	S.Walls.Add(FBox(At - FVector(5, 50, 50), At + FVector(5, 50, 50)));
	TestFalse("Not through a wall", Seen(Nothing));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceChaseTest, "CabChase.CabPolice.Police.ChaseAndCatchWhoeverStops", Flags)
bool FCabPoliceChaseTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Hunt = ECabHunt::Pursuit;
	Us[0].Level = 4;
	S.Model->Put(ECabUnit::Wrench, Us[0].Place + FVector(-280, 0, 0), 0);
	int32 Most[3] = {};
	double BoxedS = 0, Hardest = 0;
	bool bFair = true;
	TSet<int32> Known;
	for (int32 i = 0; i < 30 * 60; ++i)
	{
		S.Model->Step(S.Network, S.World, Us, 1.0 / 30);
		for (int32 k = 0; k < 3; ++k) { Most[k] = FMath::Max(Most[k], S.Model->CountAfter(1, (ECabUnit)k)); }
		BoxedS += Us[0].bBoxed / 30.0;
		for (const FCabPoliceUnit& One : S.Model->Units())
		{
			const double Gap = FVector::Dist(One.Place, Us[0].Place) - (Us[0].SizeM.X + S.Numbers.Kinds[(int32)One.Kind].SizeM.X) / 2;
			if (Gap < 0.5 && FVector::DotProduct(One.Way, Us[0].Place - One.Place) > 0) { Hardest = FMath::Max(Hardest, One.SpeedMs); }
			if (i > 0 && !Known.Contains(One.Id)) { bFair &= FVector::Dist(One.Place, Us[0].Place) > S.Numbers.NoSpawnM - 15; }
			Known.Add(One.Id);
			TestTrue("Nobody flies faster than 5% above its best, or a Wrench than its boost", One.SpeedMs <= FMath::Max(S.Numbers.Kinds[(int32)One.Kind].TopMs * 1.051, One.Kind == ECabUnit::Wrench ? S.Numbers.BoostMs + 0.01 : 0.0));
		}
	}
	AddInfo(FString::Printf(TEXT("%d wrenches, %d snakes, %d drips, boxed in for %.1f s, touched at %.1f m/s"), Most[0], Most[1], Most[2], BoxedS, Hardest));
	TestTrue("Never more than the table says", Most[0] <= 2 && Most[1] <= 2 && Most[2] <= 3);
	TestTrue("Whoever stands still is boxed in", BoxedS > 4);
	TestTrue("Nobody appears close by", bFair);
	TestTrue("They push, and do not ram", Hardest < S.Numbers.PassMs + 6);
	return true;
}

// The developer wanted to give up and was pushed on, 1 January 2027
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceGiveUpTest, "CabChase.CabPolice.Police.LetWhoeverBrakesStop", Flags)
bool FCabPoliceGiveUpTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Hunt = ECabHunt::Pursuit;
	Us[0].Level = 2;
	Us[0].Place += FVector(0, 0, 200); // Clear of the lanes
	Us[0].Velocity = FVector(50, 0, 0);
	S.Model->Put(ECabUnit::Wrench, Us[0].Place + FVector(-40, 0, 0), 0);
	S.Model->Put(ECabUnit::Wrench, Us[0].Place + FVector(-60, 8, 0), 0);
	constexpr double Dt = 1.0 / 30, BrakesMs2 = 14;
	double Closest = 1e9, BoxedS = 0;
	auto Run = [&](double Seconds, bool bBrakes)
	{
		for (double T = 0; T < Seconds; T += Dt)
		{
			if (bBrakes) { Us[0].Velocity.X = FMath::Max(0.0, Us[0].Velocity.X - BrakesMs2 * Dt); }
			Us[0].Place += Us[0].Velocity * Dt;
			S.Model->Step(S.Network, S.World, Us, Dt);
			if (!bBrakes) { continue; }
			TestTrue("Nobody pushes", !S.Model->Units().ContainsByPredicate([&](const FCabPoliceUnit& One) { return One.bAttacking && Us[0].bStops; }));
			for (const FCabPoliceUnit& One : S.Model->Units())
			{
				// Only from behind, and faster than it
				const double Gap = (Us[0].Place - One.Place).X;
				if (Gap > 0 && FMath::Abs(One.Place.Y - Us[0].Place.Y) < 2 && One.Velocity().X > Us[0].Velocity.X + 2) { Closest = FMath::Min(Closest, Gap - 5); }
			}
			BoxedS = Us[0].bBoxed ? BoxedS + Dt : 0;
		}
	};
	Run(5, false);
	TestFalse("It flies on", Us[0].bStops);
	// Nothing is solid here, so it begins with a clear gap to whoever is right behind
	double Front = -1e9;
	for (const FCabPoliceUnit& One : S.Model->Units()) { Front = FMath::Max(Front, One.Place.X); }
	Us[0].Place.X = Front + 16;
	Run(12, true);
	TestTrue("It gives up", Us[0].bStops);
	TestTrue(FString::Printf(TEXT("Nobody runs into its back: %.1f m"), Closest), Closest > -0.5);
	TestTrue(FString::Printf(TEXT("They stop beside it: %.1f s"), BoxedS), BoxedS > 4);
	return true;
}

// It has to follow a cab around corners, and lose one that it cannot see.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPolicePatrolTest, "CabChase.CabPolice.Police.PatrolsWaitBehindACab", Flags)
bool FCabPolicePatrolTest::RunTest(const FString&)
{
	// The developer: a police car ran into me while I was going down a lift
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	for (const double DownMs : { 22.0, 8.0, 0.0 })
	{
		const FCabRouteLine& Lift = *S.Network.Lines().FindByPredicate([](const FCabRouteLine& One) { return One.IsColumn() && One.Path.Places.Last().Z < One.Path.Places[0].Z; });
		FCabPoliceModel Model(S.Numbers, S.Finder, 3);
		TArray<FCabSuspect> Us = { S.Cab() };
		Us[0].Place = Lift.Path.At(Lift.ColumnFromM + 60);
		Us[0].Velocity = FVector(0, 0, -DownMs);
		Model.Put(ECabUnit::Wrench, Us[0].Place + FVector(1, 0, 55), 0);
		FCabPoliceUnit& Patrol = const_cast<FCabPoliceUnit&>(Model.Units()[0]);
		Patrol.Way = FVector(0, 0, -1);
		Patrol.Path.Add(Patrol.Place + FVector(0, 0, 5));
		Patrol.Path.Add(Lift.Path.At(Lift.ColumnToM));
		double Nearest = 1e9;
		for (double T = 0; T < 5; T += 0.02)
		{
			Us[0].Place += Us[0].Velocity * 0.02;
			Model.Step(S.Network, S.World, Us, 0.02);
			Nearest = FMath::Min(Nearest, FVector::Dist(Model.Units()[0].Place, Us[0].Place));
		}
		TestTrue(FString::Printf(TEXT("It keeps its distance at %.0f m/s: %.1f m"), DownMs, Nearest), Nearest > 5.5);
	}
	return true;
}

// The developer dived down a lane that leads up on 1 January 2027, and an officer who came up it flew into them
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceOncomingTest, "CabChase.CabPolice.Police.PatrolsMakeWayForACabThatComesTowardsThem", Flags)
bool FCabPoliceOncomingTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	S.Numbers.Patrols.Reset();
	const FCabRouteLine& Lift = *S.Network.Lines().FindByPredicate([](const FCabRouteLine& One) { return One.IsColumn() && One.Path.Places.Last().Z > One.Path.Places[0].Z && One.ColumnToM - One.ColumnFromM > 700; });
	for (const double Ms : { 10.0, 28.0, 45.0 })
	{
		for (const double Aside : { 0.0, 3.0 })
		{
			FCabPoliceModel Model(S.Numbers, S.Finder, 3);
			TArray<FCabSuspect> Us = { S.Cab() };
			Us[0].Place = Lift.Path.At(Lift.ColumnFromM + 600) + FVector(Aside, 0, 0);
			Us[0].Velocity = FVector(0, 0, -Ms);
			const double From = Lift.ColumnFromM + 200;
			FVector Way;
			Model.Put(ECabUnit::Wrench, Lift.Path.At(From, &Way), 0);
			FCabPoliceUnit& Patrol = const_cast<FCabPoliceUnit&>(Model.Units()[0]);
			Patrol.Way = Way;
			for (double Along = From; Along < Lift.Path.LengthM(); Along += 5) { Patrol.Path.Add(Lift.Path.At(Along)); }
			double Nearest = 1e9;
			for (double T = 0; T < 600 / Ms && T < 30; T += 0.02)
			{
				Us[0].Place += Us[0].Velocity * 0.02;
				Model.Step(S.Network, S.World, Us, 0.02);
				Nearest = FMath::Min(Nearest, FVector::Dist(Model.Units()[0].Place, Us[0].Place));
			}
			TestTrue(FString::Printf(TEXT("A cab that comes at %.0f m/s, %.0f m aside, is missed by %.1f m"), Ms, Aside, Nearest), Nearest > 5.5);
		}
	}
	return true;
}

// Also one that comes from the road, and up as well as down
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceLiftTest, "CabChase.CabPolice.Police.WaitBehindACabInALift", Flags)
bool FCabPoliceLiftTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	S.Numbers.Patrols.Reset();
	for (const bool bUp : { true, false })
	{
		for (const double Ms : { 27.0, 10.0, 2.5, 0.0 })
		{
			for (const double Behind : { 90.0, 120.0, 220.0, 400.0 })
			{
				const double Aside = Behind == 120 ? -9 : 0;
				const FCabRouteLine& Lift = *S.Network.Lines().FindByPredicate([&](const FCabRouteLine& One) { return One.IsColumn() && (One.Path.Places.Last().Z > One.Path.Places[0].Z) == bUp && One.ColumnToM - One.ColumnFromM > 700; });
				FCabPoliceModel Model(S.Numbers, S.Finder, 3);
				TArray<FCabSuspect> Us = { S.Cab() };
				Us[0].Place = Lift.Path.At(Lift.ColumnFromM + 300);
				Us[0].Velocity = FVector(0, 0, bUp ? Ms : -Ms);
				FVector Way;
				const double From = FMath::Max(1.0, Lift.ColumnFromM + 300 - Behind);
				Model.Put(ECabUnit::Wrench, Lift.Path.At(From, &Way), 0);
				FCabPoliceUnit& Patrol = const_cast<FCabPoliceUnit&>(Model.Units()[0]);
				Patrol.Way = Way;
				// Out of the middle too, as it comes out of a bend
				Patrol.Place += FVector(Aside, Aside * 0.4, 0);
				for (double Along = From; Along < Lift.Path.LengthM(); Along += 5) { Patrol.Path.Add(Lift.Path.At(Along)); }
				double Nearest = 1e9, Hardest = 0;
				for (double T = 0; T < 12; T += 0.02)
				{
					Us[0].Place += Us[0].Velocity * 0.02;
					Model.Step(S.Network, S.World, Us, 0.02);
					const double Away = FVector::Dist(Model.Units()[0].Place, Us[0].Place);
					if (Away < Nearest) { Nearest = Away; Hardest = Model.Units()[0].SpeedMs; }
				}
				TestTrue(FString::Printf(TEXT("%s at %.1f m/s, from %.0f m behind: %.1f m, at %.1f m/s"), bUp ? TEXT("Up") : TEXT("Down"), Ms, Behind, Nearest, Hardest), Nearest > 5.5);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceFollowTest, "CabChase.CabPolice.Police.FollowRoundCorners", Flags)
bool FCabPoliceFollowTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	S.Numbers.Patrols.Reset();
	for (TPair<FString, double>& One : S.Numbers.ArrivalS) { One.Value = 1e6; } // Only the one put here
	S.Model = MakeUnique<FCabPoliceModel>(S.Numbers, S.Finder, 5);
	TArray<FCabSuspect> Us = { S.Cab() };
	const FVector Start = Us[0].Place + FVector(0, 0, 200);
	// East for 300 m, then north between two blocks
	S.Walls.Add(FBox(Start + FVector(-400, 15, -200), Start + FVector(285, 600, 200)));
	S.Walls.Add(FBox(Start + FVector(315, -100, -200), Start + FVector(900, 600, 200)));
	Us[0].Hunt = ECabHunt::Pursuit;
	Us[0].Level = 2;
	const int32 Id = S.Model->Put(ECabUnit::Wrench, Start - FVector(60, 0, 0), 0, ECabDuty::Chase, 1);
	double Flown = 0, Furthest = 0;
	for (int32 i = 0; i < 30 * 13; ++i)
	{
		Flown += 45.0 / 30;
		Us[0].Place = Flown < 300 ? Start + FVector(Flown, 0, 0) : Start + FVector(300, Flown - 300, 0);
		Us[0].Velocity = Flown < 300 ? FVector(45, 0, 0) : FVector(0, 45, 0);
		S.Model->Step(S.Network, S.World, Us, 1.0 / 30);
		const FCabPoliceUnit* One = S.Model->Find(Id);
		if (!TestNotNull("It is still there", One)) { return false; }
		Furthest = FMath::Max(Furthest, FVector::Dist(One->Place, Us[0].Place));
		for (const FBox& Wall : S.Walls) { if (Wall.IsInside(One->Place)) { AddError(TEXT("It flew into a wall")); return false; } }
	}
	const double Away = FVector::Dist(S.Model->Find(Id)->Place, Us[0].Place);
	AddInfo(FString::Printf(TEXT("%.0f m behind at the end, %.0f m at most"), Away, Furthest));
	TestTrue("It came around the corner", Away < 90);
	S.Model->Hit(Id, FVector(30, 0, 0));
	TestTrue("One hit is not enough for a Wrench", S.Model->Find(Id)->Duty == ECabDuty::Chase);
	// But being knocked into a building is
	const int32 Other = S.Model->Put(ECabUnit::Wrench, Start + FVector(100, 5, 0), 0, ECabDuty::Chase, 1);
	S.Model->Knock(Other, FVector(0, 45, 0), 0.5);
	for (int32 i = 0; i < 30; ++i) { S.Model->Step(S.Network, S.World, Us, 1.0 / 30); }
	const FCabPoliceUnit* Knocked = S.Model->Find(Other);
	TestTrue("Knocked into a building it is out", Knocked && Knocked->Duty == ECabDuty::Disabled);
	TestTrue("and not inside it", Knocked && !S.Walls[0].IsInside(Knocked->Place));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabMannersTest, "CabChase.CabPolice.Offences.OnlyInTheLane", Flags)
bool FCabMannersTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	FCabWantedNumbers N;
	FString Why;
	if (!S.bReady || !FCabWantedNumbers::Read(*FCabContent::Current(), N, Why)) { AddError(Why); return false; }
	const FCabRouteLine& Line = S.Network.Lines()[S.Network.FindLine(TEXT("MID_NH_L005"))];
	FVector Way;
	const FVector Middle = Line.Path.At(100, &Way), Right = CabLane::Right(Way);
	// Each side of the road has its own height there
	const FVector Mine = Middle + Right * 4 + FVector(0, 0, Line.RiseM(true, 100)), Theirs = Middle - Right * 4 + FVector(0, 0, Line.RiseM(false, 100));
	auto After = [&](const FVector& Place, const FVector& Velocity, double Seconds)
	{
		FCabLaneManners One;
		for (double T = 0; T < Seconds; T += 0.1) { One.Step(S.Network, N, Place, Velocity, 0.1); }
		return One;
	};
	const FVector Lawful = Way * Line.SpeedMs;
	TestFalse("At the limit", After(Mine, Lawful, 3).bSpeeding);
	TestTrue("Half as fast again", After(Mine, Lawful * 1.5, 1).bSpeeding);
	TestFalse("Fast, but only across the lane", After(Mine, Right * Line.SpeedMs * 1.5, 1).bSpeeding);
	TestFalse("On the right side", After(Mine, Lawful, 3).bAgainst);
	TestTrue("On the wrong side", After(Theirs, Lawful, 3).bAgainst);
	TestFalse("Overtaking for a second", After(Theirs, Lawful, 1).bAgainst);
	FCabLaneManners One;
	One.Step(S.Network, N, Mine, Lawful, 0.1);
	int32 Left = 0;
	for (int32 i = 0; i < 50; ++i) { One.Step(S.Network, N, Middle + FVector(0, 0, 70), Lawful, 0.1); Left += One.bLeft; }
	TestEqual("Leaving is one offence", Left, 1);
	TestTrue("Flying outside the lanes is not lawful", One.bRoams && !One.IsLawful() && !One.bInLane);
	TestTrue("In the lane it is, and calm", After(Mine, Lawful, 3).IsOrderly());
	TestFalse("The wrong way is not in the lane", After(Theirs, Lawful, 3).bInLane);
	const FCabLaneManners Hovers = After(Middle + FVector(0, 0, 70), FVector::ZeroVector, 3);
	TestTrue("Hovering outside is allowed, but no calm ride", Hovers.IsLawful() && !Hovers.IsOrderly());
	TestTrue("On the road, flying or waiting", After(Mine, Lawful, 3).bOnRoad && After(Mine, FVector::ZeroVector, 3).bOnRoad && After(Mine, Lawful * 1.5, 3).bOnRoad);
	TestTrue("Not above it, nor the wrong way", !Hovers.bOnRoad && !After(Theirs, Lawful, 3).bOnRoad);
	TestTrue("The Sump has no lanes to stay in", After(FVector(Middle.X, Middle.Y, 100), Lawful, 3).IsOrderly());

	const TArray<FVector> Others = { Mine + Way * 20, Mine - Way * 25 };
	auto Blends = [&](double Share, int32 Count, bool bSeen, double Seconds)
	{
		FCabBlend Cover;
		const FCabLaneManners How = After(Mine, Lawful * Share, 3);
		for (double T = 0; T < Seconds; T += 0.1) { Cover.Step(N, How, Line.SpeedMs * Share, Mine, MakeArrayView(Others.GetData(), Count), bSeen, false, 0.1); }
		return Cover.Works(N);
	};
	TestTrue("With the traffic, at its speed", Blends(1, 2, false, 4));
	TestFalse("Not at once", Blends(1, 2, false, 1));
	TestFalse("Not while they see it", Blends(1, 2, true, 4));
	TestFalse("Not much too fast", Blends(1.6, 2, false, 4));
	TestFalse("Not on an empty road", Blends(1, 0, false, 4));
	return true;
}

// systems-reference.md, Cover.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceTailTest, "CabChase.CabPolice.Police.AnUnmarkedCarFollows", Flags)
bool FCabPoliceTailTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	constexpr double TailsS = 20;
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Place += FVector(0, 0, 200);
	Us[0].Velocity = FVector(20, 0, 0);
	const int32 Id = S.Model->PutTail(Us[0].Place - FVector(130, 0, 0), 0, 1, TailsS);
	auto Run = [&](double Seconds) { for (double T = 0; T < Seconds; T += 1.0 / 30) { Us[0].Place += Us[0].Velocity / 30; S.Model->Step(S.Network, S.World, Us, 1.0 / 30); } };
	S.Model->Tip(1, Us[0].Place);
	Run(12);
	const FCabPoliceUnit* It = S.Model->Find(Id);
	if (!TestTrue("It is still there, though nothing is wrong", It && It->Duty == ECabDuty::Follow && S.Model->IsTailed(1))) { return false; }
	TestTrue(FString::Printf(TEXT("Behind, but not close: %.0f m"), FVector::Dist(It->Place, Us[0].Place)), FVector::Dist(It->Place, Us[0].Place) > 15 && FVector::Dist(It->Place, Us[0].Place) < 80);
	Run(TailsS - 10);
	It = S.Model->Find(Id);
	TestTrue("Then it turns away", !S.Model->IsTailed(1) && (!It || It->Duty == ECabDuty::Leave));
	const int32 Second = S.Model->PutTail(Us[0].Place - FVector(60, 0, 0), 0, 1, TailsS);
	Us[0].Hunt = ECabHunt::Pursuit;
	Us[0].Level = 2;
	Run(2);
	It = S.Model->Find(Second);
	TestTrue("In a chase it is one of them", It && It->Duty == ECabDuty::Chase && It->bPlain && !S.Model->IsTailed(1));
	return true;
}

// systems-reference.md, Freight lifts: one patrol waits at the next doors, also when as many as allowed are after the cab already
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceWaitsTest, "CabChase.CabPolice.Police.OneWaitsAtTheLift", Flags)
bool FCabPoliceWaitsTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.Model) { return false; }
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Place += FVector(0, 0, 200);
	Us[0].Hunt = ECabHunt::Search;
	Us[0].Level = 2;
	Us[0].bHidden = true;
	for (int32 i = 0; i < S.Model->Tuned().Most[1][(int32)ECabUnit::Wrench]; ++i) { S.Model->Put(ECabUnit::Wrench, Us[0].Place + FVector(400, i * 20, 0), 0, ECabDuty::Search, 1); }
	const FVector There = Us[0].Place + FVector(28, 0, 0);
	const int32 Id = S.Model->PutWaiting(There, 180, 1, 8);
	for (double T = 0; T < 5; T += 1.0 / 30) { S.Model->Step(S.Network, S.World, Us, 1.0 / 30); }
	const FCabPoliceUnit* It = S.Model->Find(Id);
	TestTrue("It is still there", It && It->Duty == ECabDuty::Search && FVector::Dist(It->Place, There) < 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceModelsTest, "CabChase.CabPolice.Police.HaveModelsOfTheirSize", Flags)
bool FCabPoliceModelsTest::RunTest(const FString&)
{
	FPoliceScene Scene(*this);
	if (!Scene.bReady) { return false; }
	for (int32 i = 0; i < (int32)ECabUnit::Count; ++i)
	{
		const FCabUnitKind& Kind = Scene.Numbers.Kinds[i];
		for (const bool bDented : { false, true })
		{
			const UStaticMesh* Model = ACabPoliceUnits::ModelOf((ECabUnit)i, bDented);
			if (!TestNotNull(Kind.Id + (bDented ? TEXT(", dented") : TEXT(", whole")), Model)) { continue; }
			// Length, width and height. What it hits is a box of the size in the tuning
			TestTrue(Kind.Id + TEXT(" is as big as what it hits"), (Model->GetBoundingBox().GetSize() / 100 - Kind.SizeM).GetAbsMax() < 0.1);
		}
	}
	return true;
}

// The developer pressed boost once and was rid of them. So the real blocks, one patrol 60 m behind, and a driver who only
// keeps to the lanes and boosts whenever they can. That alone must not be an escape. Boosting and then hiding must be.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceBoostTest, "CabChase.CabPolice.Police.ABoostAloneIsNoEscape", Flags)
bool FCabPoliceBoostTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	const FCabGreyDistrict* District = FCabGreyDistrict::Current();
	FCabHeatNumbers HeatNumbers;
	FCabFlightNumbers Cab;
	FString Why;
	if (!S.bReady || !TestNotNull("The blocks", District) || !FCabHeatNumbers::Read(*FCabContent::Current(), TEXT("standard"), HeatNumbers, Why) || !FCabFlightNumbers::Read(*FCabContent::Current(), TEXT("hackney"), Cab, Why)) { AddError(Why); return false; }
	// The district and the city around it, in squares, or every look would go through all of it
	FString Json;
	TArray<FCabGreyBlock> All;
	if (!FFileHelper::LoadFileToString(Json, *(FCabGreyDistrict::Folder() / TEXT("city.json"))) || !FCabGreyDistrict::ReadCity(Json, All, Why)) { AddError(TEXT("The city was not read. ") + Why); return false; }
	All.Append(District->Blocks);
	constexpr double SquareM = 60;
	auto Square = [](double At) { return FMath::FloorToInt32(At / SquareM); };
	TMap<FIntPoint, TArray<int32>> Squares;
	for (int32 i = 0; i < All.Num(); ++i)
	{
		if (All[i].Kind == "ground" || FVector::Dist2D(All[i].Centre, District->Start) > 2000) { continue; }
		const double R = All[i].Half.Size2D();
		for (int32 X = Square(All[i].Centre.X - R); X <= Square(All[i].Centre.X + R); ++X) { for (int32 Y = Square(All[i].Centre.Y - R); Y <= Square(All[i].Centre.Y + R); ++Y) { Squares.FindOrAdd({ X, Y }).Add(i); } }
	}
	auto Meets = [&](const FVector& From, const FVector& To, const FVector& Half, FVector& Normal)
	{
		double First = 1;
		const FVector Middle = (From + To) / 2;
		const double Reach = FVector::Dist(From, To) / 2 + Half.X;
		const FBox2D Way(FVector2D::Min(FVector2D(From), FVector2D(To)) - Half.Size2D(), FVector2D::Max(FVector2D(From), FVector2D(To)) + Half.Size2D());
		for (int32 X = Square(Way.Min.X); X <= Square(Way.Max.X); ++X) for (int32 Y = Square(Way.Min.Y); Y <= Square(Way.Max.Y); ++Y)
		for (const int32 Which : Squares.FindRef({ X, Y }))
		{
			const FCabGreyBlock& One = All[Which];
			if (FVector::Dist2D(One.Centre, Middle) > Reach + One.Half.Size2D() || FMath::Abs(One.Centre.Z - Middle.Z) > Reach + One.Half.Z) { continue; }
			const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(One.Yaw));
			const FVector A = Turn.UnrotateVector(From - One.Centre), B = Turn.UnrotateVector(To - One.Centre);
			FVector At, Side;
			float Share = 1;
			if (FMath::LineExtentBoxIntersection(FBox(-One.Half, One.Half), A, B, Half, At, Side, Share) && Share < First) { First = Share; Normal = Turn.RotateVector(Side); }
		}
		return First;
	};
	S.World.Clear = [&](const FVector& From, const FVector& To) { FVector Side; return Meets(From, To, FVector::ZeroVector, Side) >= 1; };
	S.World.Sweep = [&](const FVector& From, const FVector& To, const FVector& Half, double, FVector& Normal)
	{
		const double Share = Meets(From, To, FVector(Half.Y, Half.Y, Half.Z), Normal);
		return Share >= 1 ? 1.0 : FMath::Max(0.0, Share - 0.01);
	};
	FBox City(ForceInit);
	for (const FCabGreyBlock& One : District->Blocks) { City += One.Centre; }
	const FVector HalfCab(Cab.SizeM.Y, Cab.SizeM.Y, Cab.SizeM.Z);
	constexpr int32 Tries = 48;
	for (const bool bHides : { false, true })
	{
		int32 Escaped = 0, Caught = 0, Lost = 0;
		double SeenShare = 0;
		FString Each;
		for (int32 w = 0; w < Tries; ++w)
		{
			S.Model = MakeUnique<FCabPoliceModel>(S.Numbers, S.Finder, 5 + w);
			TArray<FCabSuspect> Us = { S.Cab() };
			Us[0].Place = District->Start;
			FCabHeat Heat(HeatNumbers);
			Heat.SetHeat(50);
			double Nose = District->StartHeading, Speed = Cab.TopMs * 0.7, Boost = Cab.BoostSeconds, Climb = 0, Seen = 0, FirstLost = 60, HidS = 0, WantNose = Nose, WantClimb = 0;
			FRandomStream Luck(100 + w);
			S.Model->Put(ECabUnit::Wrench, Us[0].Place - FVector(FMath::Cos(FMath::DegreesToRadians(Nose)), FMath::Sin(FMath::DegreesToRadians(Nose)), 0) * 60, Nose, ECabDuty::Chase, 1);
			bool bBoosts = true, bOut = false, bHiding = false;
			double T = 0;
			for (int32 i = 0; T < 60 && !bOut; ++i, T += 1.0 / 30)
			{
				// Four times a second, the way that is open the furthest and leads away from the police
				if (i % 8 == 0)
				{
					double Best = -1e9;
					for (int32 Side = -120; Side <= 120; Side += 15)
					{
						for (const double Up : { -0.3, 0.0, 0.3 })
						{
							const double Turn = FMath::DegreesToRadians(Nose + Side);
							const FVector Way = FVector(FMath::Cos(Turn), FMath::Sin(Turn), Up).GetSafeNormal();
							FVector Normal;
							const double Open = Meets(Us[0].Place, Us[0].Place + Way * 300, HalfCab, Normal) * 300;
							double Score = FMath::Min(Open, 250.0) - FMath::Abs(Side) * 0.6 + Luck.FRandRange(0, 60);
							for (const FCabPoliceUnit& One : S.Model->Units()) { Score -= FMath::Max(0.0, FVector::DotProduct(Way, (One.Place - Us[0].Place).GetSafeNormal())) * FMath::Max(0.0, 200 - FVector::Dist(One.Place, Us[0].Place)); }
							if (!City.IsInside(Us[0].Place + Way * 150)) { Score -= 200; }
							if (Score > Best) { Best = Score; WantNose = Nose + Side; WantClimb = Up; }
						}
					}
				}
				if (bBoosts && (Boost -= 1.0 / 30) <= 0) { bBoosts = false; }
				if (!bBoosts && (Boost = FMath::Min(Cab.BoostSeconds, Boost + Cab.BoostSeconds / Cab.BoostRefillSeconds / 30)) >= Cab.BoostMinSeconds && HidS == 0) { bBoosts = true; }
				// The one who hides stops in a gap, engine off, 2 seconds after nobody sees it, and stays there until found
				bHiding = bHides && (HidS > 2 || (bHiding && HidS > 0));
				const double Want = bHiding ? 0 : bBoosts ? Cab.BoostTopMs : Cab.TopMs;
				Speed = Speed > Want ? FMath::Max(Want, Speed - (bHiding ? Cab.BrakeMs2 : Cab.BoostFadeMs2) / 30) : FMath::Min(Want, Speed + 1);
				const double Rate = Cab.TurnRate(Speed) / 30;
				Nose += FMath::Clamp(CabFlight::TurnBetween(Nose, WantNose), -Rate, Rate);
				Climb += FMath::Clamp(WantClimb - Climb, -0.03, 0.03);
				const double Turn = FMath::DegreesToRadians(Nose);
				const FVector Move = FVector(FMath::Cos(Turn), FMath::Sin(Turn), Climb).GetSafeNormal() * Speed;
				FVector Normal;
				const double Share = Meets(Us[0].Place, Us[0].Place + Move / 30, HalfCab, Normal);
				Us[0].Place += Move / 30 * FMath::Max(0.0, Share - 0.05);
				if (Share < 1)
				{
					// A crash: slower, and along the wall
					Us[0].Place += Normal * 0.3;
					Speed *= 0.5;
					const FVector Slide = FVector::VectorPlaneProject(Move, Normal) + Normal * 3;
					Nose = FMath::RadiansToDegrees(FMath::Atan2(Slide.Y, Slide.X));
				}
				Us[0].Velocity = Move * Share;
				Us[0].bDark = Us[0].bHidden = bHiding && Speed < 5;
				Us[0].DarkS = Us[0].bDark ? Us[0].DarkS + 1.0 / 30 : 0;
				Us[0].Level = Heat.Level();
				Us[0].Hunt = Heat.Hunt();
				S.Model->Step(S.Network, S.World, Us, 1.0 / 30);
				HidS = Us[0].bSeen ? 0 : HidS + 1.0 / 30;
				Seen += Us[0].bSeen / 30.0;
				FCabHeatStep Step;
				Step.bSeen = Us[0].bSeen;
				Step.bHidden = Us[0].bHidden;
				Step.bBoxed = Us[0].bBoxed;
				Step.Kmh = Speed * 3.6;
				TArray<FName> Events;
				Heat.Step(Step, 1.0 / 30, Events);
				if (Events.Contains("search")) { FirstLost = FMath::Min(FirstLost, T); }
				if (Events.Contains("caught")) { ++Caught; bOut = true; }
				if (Events.Contains("escaped")) { ++Escaped; bOut = true; }
			}
			Lost += FirstLost < 60;
			SeenShare += Seen / T / Tries;
			Each += FString::Printf(TEXT(" %.0f/%.0f"), FirstLost, T);
		}
		UE_LOG(LogTemp, Display, TEXT("%s: %d ways, %d lost, %d escaped, %d caught, seen %.0f%% of the time. Lost/over:%s"), bHides ? TEXT("Boosts, then hides") : TEXT("Only boosts"), Tries, Lost, Escaped, Caught, SeenShare * 100, *Each);
		// This driver knows no hiding places, trees or lanes. With 16 tries among the district's own blocks alone it got away 3 times.
		// In the whole city it is about 6 in 100, before and after the alleys got upright walls (30 December 2026)
		if (bHides) { TestTrue("Boosting and then hiding can work", Escaped >= 1); }
		else { TestTrue("Boosting alone mostly does not", Escaped <= Tries / 2); }
	}
	return true;
}

// cabs-and-garage.md, Bug zapper: drones near by hang still and see nothing, then start again. Cars do not mind.
// city.md, Wanted pictures.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabWantedBoardsTest, "CabChase.CabPolice.Boards.ShowAWantedCab", Flags)
bool FCabWantedBoardsTest::RunTest(const FString&)
{
	const FCabWantedBoardNumbers N = FCabWantedBoardNumbers::Read();
	const FVector Cab(0, 0, 1600), East(1, 0, 0);
	auto At = [&](double X, int32 Level, bool bHas = false, float Seed = 0, int32 State = 0, double Z = 1600) { return N.Wants(FVector(X, 0, Z), Seed, State, Cab, East, Level, bHas); };
	TestFalse("Not at level 2", At(200, 2));
	TestTrue("At level 3, ahead", At(200, 3));
	TestFalse("Too far away", At(450, 3));
	TestFalse("Behind it", At(-200, 3));
	TestTrue("What they have stays, also behind it", At(-700, 3, true) && At(-700, 1, true));
	TestFalse("until it is far away", At(-850, 3, true));
	TestFalse("or nobody wants it", At(-100, 0, true));
	TestFalse("No dead ones", At(200, 5, false, 0, 2));
	int32 Some = 0, Every = 0;
	for (int32 i = 0; i < 1000; ++i) { Some += At(200, 3, false, i / 1000.f); Every += At(200, 4, false, i / 1000.f); }
	TestTrue(FString::Printf(TEXT("About one in three at level 3: %d"), Some), Some > 280 && Some < 380);
	TestEqual("All at level 4", Every, 1000);
	TestFalse("None in the Halo", N.Wants(FVector(200, 0, 3200), 0, 0, FVector(0, 0, 3200), East, 5, false));
	return true;
}

// systems-reference.md, Smog: a trail draws whoever searches, and is no sighting.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceTrailTest, "CabChase.CabPolice.Police.GoToLookAtATrail", Flags)
bool FCabPoliceTrailTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Place += FVector(0, 0, 200);
	Us[0].Level = 1;
	Us[0].Hunt = ECabHunt::Search;
	Us[0].LimitM = 45;
	const FVector Trail = Us[0].Place + FVector(0, 400, 0), From = Trail + FVector(140, 0, 0);
	const int32 Id = S.Model->Put(ECabUnit::Wrench, From, 90, ECabDuty::Search, 1);
	S.Model->Tip(1, From + FVector(300, 0, 0)); // They look the other way
	auto Newest = [&](const FVector& Eye) { return FVector::Dist(Eye, Trail) < 150 ? TOptional<FVector>(Trail) : TOptional<FVector>(); };
	TestEqual("It notices the trail", S.Model->Notice(1, MAX_int32, Newest), 1);
	double Nearest = 1e9, Seen = 0;
	for (double T = 0; T < 12; T += 0.03)
	{
		S.Model->Step(S.Network, S.World, Us, 0.03);
		if (const FCabPoliceUnit* One = S.Model->Find(Id)) { Nearest = FMath::Min(Nearest, FVector::Dist(One->Place, Trail)); }
		Seen += Us[0].bSeen;
	}
	TestTrue(FString::Printf(TEXT("and goes to look there: %.0f m"), Nearest), Nearest < 30);
	TestTrue("without having seen the cab", Seen == 0);
	TestEqual("Nobody else's trouble", S.Model->Notice(2, MAX_int32, Newest), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceZapTest, "CabChase.CabPolice.Police.TheZapperStopsDronesOnly", Flags)
bool FCabPoliceZapTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	const TOptional<FCabGadget> Its = FCabGadget::Read(*FCabContent::Current(), TEXT("bug_zapper"));
	if (!S.bReady || !TestTrue("It has numbers", Its.IsSet())) { return false; }
	const struct { double ReachM, StunS; } Zaps = { Its->Get(TEXT("stun_drones_m")), Its->Get(TEXT("stun_drones_seconds")) };
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Place += FVector(0, 0, 200);
	Us[0].Level = 3;
	Us[0].Hunt = ECabHunt::Pursuit;
	const int32 Drone = S.Model->Put(ECabUnit::Drip, Us[0].Place - FVector(40, 0, 0), 0, ECabDuty::Chase, 1);
	S.Model->Step(S.Network, S.World, Us, 0.03);
	TestTrue("It sees the cab", Us[0].bSeen);
	TestEqual("Too far away", S.Model->Stun(Us[0].Place + FVector(0, 300, 0), Zaps.ReachM, Zaps.StunS), 0);
	TestEqual("One drone", S.Model->Stun(Us[0].Place, Zaps.ReachM, Zaps.StunS), 1);
	const FVector Was = S.Model->Find(Drone)->Place;
	double Blind = 0;
	for (double T = 0; T < Zaps.StunS - 0.5; T += 0.03)
	{
		S.Model->Step(S.Network, S.World, Us, 0.03);
		Blind += S.Model->Find(Drone)->bSees ? 0 : 0.03;
	}
	TestTrue("It saw nothing all that time", Blind > Zaps.StunS - 0.6);
	TestTrue("and hung about where it was", FVector::Dist(S.Model->Find(Drone)->Place, Was) < 25);
	for (double T = 0; T < 1; T += 0.03) { S.Model->Step(S.Network, S.World, Us, 0.03); }
	TestTrue("Then it is back", S.Model->Find(Drone)->bSees);
	FCabPoliceModel Cars(S.Numbers, S.Finder, 1);
	Cars.Put(ECabUnit::Wrench, Us[0].Place - FVector(40, 0, 0), 0, ECabDuty::Chase, 1);
	TestEqual("A police car does not mind", Cars.Stun(Us[0].Place, Zaps.ReachM, Zaps.StunS), 0);
	return true;
}

// systems-reference.md, Fares in numbers.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceHelpTest, "CabChase.CabPolice.Police.PassengersDealWithOne", Flags)
bool FCabPoliceHelpTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	TArray<FCabSuspect> Us = { S.Cab() };
	Us[0].Place += FVector(0, 0, 200);
	Us[0].Level = 2;
	Us[0].Hunt = ECabHunt::Pursuit;
	const FVector Here = Us[0].Place;
	const double Long = Us[0].SizeM.X;
	const int32 Near = S.Model->Put(ECabUnit::Wrench, Here - FVector(20, 0, 0), 0, ECabDuty::Chase, 1);
	const int32 Far = S.Model->Put(ECabUnit::Wrench, Here - FVector(60, 0, 0), 0, ECabDuty::Chase, 1);
	S.Model->Put(ECabUnit::Wrench, Here + FVector(0, 9, 0), 0);
	S.Model->Step(S.Network, S.World, Us, 0.03);
	TestEqual("The nearest that is after them", S.Model->Nearest(1, Here, Long, 500, true), Near);
	TestEqual("Nobody is within reach of a shove", S.Model->Nearest(1, Here, Long, 6, false), 0);

	S.Model->Tempt(Near, Here, FVector(0, 0, 4), 10);
	TestEqual("The next one is another", S.Model->Nearest(1, Here, Long, 500, true), Far);
	double Saw = 0, Least = 1e9;
	for (double T = 0; T < 9.8; T += 0.03)
	{
		S.Model->Step(S.Network, S.World, Us, 0.03);
		const FCabPoliceUnit& One = *S.Model->Find(Near);
		Saw += One.bSees ? 0.03 : 0;
		Least = FMath::Min(Least, FVector::Dist(One.Place, One.Lure));
	}
	TestTrue("It has eyes for the jewel only", Saw == 0);
	TestTrue(FString::Printf(TEXT("and follows it down: %.0f m below, %.0f m from it"), Here.Z - S.Model->Find(Near)->Place.Z, Least), S.Model->Find(Near)->Place.Z < Here.Z - 60 && Least < 20);
	for (double T = 0; T < 1; T += 0.03) { S.Model->Step(S.Network, S.World, Us, 0.03); }
	TestTrue("Then it remembers its work", S.Model->Find(Near)->LureS <= 0 && S.Model->Find(Near)->Duty != ECabDuty::Disabled);

	S.Model->Clear();
	const int32 Beside = S.Model->Put(ECabUnit::Wrench, Here + FVector(0, 8, 0), 0, ECabDuty::Chase, 1);
	S.Model->Step(S.Network, S.World, Us, 0.03);
	TestEqual("This one is", S.Model->Nearest(1, Here, Long, 6, false), Beside);
	S.Model->Shove(Beside, FVector(0, 30, 0));
	for (double T = 0; T < 0.5; T += 0.03) { S.Model->Step(S.Network, S.World, Us, 0.03); }
	for (double T = 0; T < 0.5; T += 0.03) { S.Model->Step(S.Network, S.World, Us, 0.03); }
	TestTrue(FString::Printf(TEXT("Out of the way: %s, still %s"), *(S.Model->Find(Beside)->Place - Here).ToString(), *S.Model->Find(Beside)->Thrown.ToString()), S.Model->Find(Beside)->Place.Y - Here.Y > 14);
	S.Model->Disable(Beside);
	TestTrue("Shot", S.Model->Find(Beside)->Duty == ECabDuty::Disabled);
	TestEqual("and no more use to anybody", S.Model->Nearest(1, Here, Long, 500, false), 0);
	return true;
}

// cabs-and-garage.md, Accessories: smoke hides from behind only, ghost lights fool drones only, and a pulse stops everybody.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceGadgetsTest, "CabChase.CabPolice.Police.AccessoriesWork", Flags)
bool FCabPoliceGadgetsTest::RunTest(const FString&)
{
	FPoliceScene S(*this);
	if (!S.bReady) { return false; }
	auto Sees = [&](ECabUnit Kind, double Behind, TFunctionRef<void(FCabSuspect&)> Change)
	{
		TArray<FCabSuspect> Us = { S.Cab() };
		Us[0].Place += FVector(0, 0, 200);
		Us[0].Hunt = ECabHunt::Pursuit;
		Us[0].Ahead = FVector(1, 0, 0);
		Change(Us[0]);
		FCabPoliceModel Model(S.Numbers, S.Finder, 1);
		Model.Put(Kind, Us[0].Place - FVector(Behind, 0, 0), Behind > 0 ? 0 : 180, ECabDuty::Chase, 1);
		Model.Step(S.Network, S.World, Us, 0.03);
		return Us[0].bSeen;
	};
	auto Nothing = [](FCabSuspect&) {};
	auto Smoke = [](FCabSuspect& One) { One.bSmoke = true; };
	auto Ghost = [](FCabSuspect& One) { One.bLikeOthers = true; };
	TestTrue("A car behind sees the cab", Sees(ECabUnit::Wrench, 40, Nothing));
	TestFalse("but not through smoke", Sees(ECabUnit::Wrench, 40, Smoke));
	TestTrue("One in front does", Sees(ECabUnit::Wrench, -40, Smoke));
	TestTrue("A drone sees it", Sees(ECabUnit::Drip, 40, Nothing));
	TestFalse("but takes it for somebody else", Sees(ECabUnit::Drip, 40, Ghost));
	TestTrue("and a car does not", Sees(ECabUnit::Wrench, 40, Ghost));
	const double Far = S.Numbers.DroneM * S.Numbers.LowProfileTimes(S.Cab().LowProfile) * 1.1;
	TestFalse("Too far for a drone", Sees(ECabUnit::Drip, Far, Nothing));
	TestTrue("but not with a police radio", Sees(ECabUnit::Drip, Far, [](FCabSuspect& One) { One.DroneRangeTimes = 1.25; }));

	FCabPoliceModel Cars(S.Numbers, S.Finder, 1);
	const FVector Here = S.Cab().Place + FVector(0, 0, 200);
	const int32 Car = Cars.Put(ECabUnit::Wrench, Here - FVector(8, 0, 0), 0, ECabDuty::Chase, 1);
	TestEqual("A pulse stops cars too", Cars.Stun(Here, 40, 2, true), 1);
	Cars.Scatter(Here, 12, 16);
	TestTrue("They are thrown away from the cab", Cars.Find(Car)->Thrown.X < -10);

	// Thrown out of a ring, a cab gets further away than they reach
	FCabFlightNumbers Flies;
	FString Why;
	const TOptional<FCabGadget> Cushion = FCabGadget::Read(*FCabContent::Current(), TEXT("ejector_cushion"));
	if (TestTrue("There is a cushion", Cushion.IsSet() && FCabFlightNumbers::Read(*FCabContent::Current(), TEXT("hackney"), Flies, Why)))
	{
		FCabFlightModel Flight(Flies);
		Flight.Throw(Cushion->Get(TEXT("bounce_ms")), Cushion->Get(TEXT("bounce_seconds")));
		Flight.Run({}, 2);
		TestTrue(FString::Printf(TEXT("It gets %.0f m away"), Flight.State.Place.Z), Flight.State.Place.Z > S.Numbers.BoxedM * 2);
	}

	// Uses and waiting, by accessories.csv
	FCabBuild Build = FCabBuild::Stock(TEXT("hackney"));
	Build.Fitted = { TEXT("kickstart_coil"), TEXT("smoke_pot"), TEXT("bug_zapper") };
	TArray<FCabGadget> Mine = FCabGadget::Of(*FCabContent::Current(), Build);
	if (!TestEqual("Only those with a button", Mine.Num(), 2)) { return false; }
	Mine[0].Use();
	TestTrue("One pot is left", Mine[0].IsReady());
	Mine[0].Use();
	TestFalse("None is left", Mine[0].IsReady());
	Mine[1].Use();
	TestFalse("The zapper has to wait", Mine[1].IsReady());
	Mine[1].WaitS = 0;
	TestTrue("and works again", Mine[1].IsReady());
	Build.Fitted = { TEXT("smoke_pot") };
	Mine = FCabGadget::Of(*FCabContent::Current(), Build, Mine);
	TestEqual("Fitting something else does not fill the pots", Mine[0].Used, 2);
	return true;
}

// gameplay-systems.md, Escaping and hiding: trees are cover.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPoliceTreesTest, "CabChase.CabPolice.Police.DoNotSeeThroughTrees", Flags)
bool FCabPoliceTreesTest::RunTest(const FString&)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	ACabGreyTowers* Towers = World->SpawnActor<ACabGreyTowers>();
	Towers->Build(*FCabGreyDistrict::Current());
	const UCabLaw* Law = World->GetSubsystem<UCabLaw>();
	TArray<UInstancedStaticMeshComponent*> Parts;
	Towers->GetComponents(Parts);
	UInstancedStaticMeshComponent** Crowns = Parts.FindByPredicate([](const UInstancedStaticMeshComponent* One) { return One->ComponentHasTag(CabGreyTags::Crown); });
	if (TestTrue("There are trees and police", Law && Crowns))
	{
		int32 Among = 0, Seen = 0, Many = 0, Far = 0;
		for (int32 i = 0; i < (*Crowns)->GetInstanceCount(); i += 53)
		{
			FTransform At;
			(*Crowns)->GetInstanceTransform(i, At, true);
			const FVector In(At.GetLocation().X / 100, -At.GetLocation().Y / 100, At.GetLocation().Z / 100), Above = In + FVector(0, 0, 15);
			++Many;
			Seen += Law->Clear(Above, In) || Law->Clear(In, Above);
			Among += Law->IsInTrees(In);
			Far += Law->IsInTrees(In + FVector(0, 0, 25));
		}
		TestEqual("Seen in a tree", Seen, 0);
		TestTrue(FString::Printf(TEXT("%d of %d trees have another beside them, and %d hide what is far above"), Among, Many, Far), Among > Many / 3 && Far * 20 < Many);
	}
	World->DestroyWorld(false);
	return true;
}

#endif
