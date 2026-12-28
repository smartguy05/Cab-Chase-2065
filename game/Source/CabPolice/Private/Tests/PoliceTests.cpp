#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabLaneAssist.h"
#include "CabLaw.h"
#include "CabPoliceModel.h"
#include "CabWanted.h"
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
	TestFalse("In smog at 70 m", Seen([](FCabSuspect& C) { C.LimitM = 60; }, 70));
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
			TestTrue("Nobody flies faster than 5% above its best", One.SpeedMs <= S.Numbers.Kinds[(int32)One.Kind].TopMs * 1.051);
		}
	}
	AddInfo(FString::Printf(TEXT("%d wrenches, %d snakes, %d drips, boxed in for %.1f s, touched at %.1f m/s"), Most[0], Most[1], Most[2], BoxedS, Hardest));
	TestTrue("Never more than the table says", Most[0] <= 2 && Most[1] <= 2 && Most[2] <= 3);
	TestTrue("Whoever stands still is boxed in", BoxedS > 4);
	TestTrue("Nobody appears close by", bFair);
	TestTrue("They push, and do not ram", Hardest < S.Numbers.PassMs + 6);
	return true;
}

// It has to follow a cab around corners, and lose one that it cannot see.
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
	auto After = [&](const FVector& Place, const FVector& Velocity, double Seconds)
	{
		FCabLaneManners One;
		for (double T = 0; T < Seconds; T += 0.1) { One.Step(S.Network, N, Place, Velocity, 0.1); }
		return One;
	};
	const FVector Lawful = Way * Line.SpeedMs;
	TestFalse("At the limit", After(Middle + Right * 4, Lawful, 3).bSpeeding);
	TestTrue("Half as fast again", After(Middle + Right * 4, Lawful * 1.5, 1).bSpeeding);
	TestFalse("Fast, but only across the lane", After(Middle, Right * Line.SpeedMs * 1.5, 1).bSpeeding);
	TestFalse("On the right side", After(Middle + Right * 4, Lawful, 3).bAgainst);
	TestTrue("On the wrong side", After(Middle - Right * 4, Lawful, 3).bAgainst);
	TestFalse("Overtaking for a second", After(Middle - Right * 4, Lawful, 1).bAgainst);
	FCabLaneManners One;
	One.Step(S.Network, N, Middle, Lawful, 0.1);
	int32 Left = 0;
	for (int32 i = 0; i < 50; ++i) { One.Step(S.Network, N, Middle + FVector(0, 0, 70), Lawful, 0.1); Left += One.bLeft; }
	TestEqual("Leaving is one offence", Left, 1);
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

#endif
