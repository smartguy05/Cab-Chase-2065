#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabDamageModel.h"

namespace
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FCabDamageNumbers NumbersOf(FAutomationTestBase& Test, const TCHAR* Cab, const TCHAR* Difficulty = TEXT("standard"))
	{
		FCabDamageNumbers Out;
		FString Why;
		if (!FCabDamageNumbers::Read(*FCabContent::Current(), Cab, Difficulty, Out, Why)) { Test.AddError(Why); }
		return Out;
	}
}

// flight-feel.md, Crashes: the bands, rising evenly inside each, and 40% at the most.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageBandsTest, "CabChase.CabDamage.Crash.CostsWhatTheTableSays", Flags)
bool FCabDamageBandsTest::RunTest(const FString&)
{
	const FCabDamageNumbers N = NumbersOf(*this, TEXT("hackney"));
	TestEqual("29 km/h costs nothing", N.Percent(29), 0.0);
	TestEqual("30 km/h", N.Percent(30), 3.0, 0.001);
	TestEqual("Half way through a band", N.Percent(55), 5.5, 0.001);
	TestEqual("80 km/h", N.Percent(80), 8.0, 0.001);
	TestEqual("150 km/h", N.Percent(150), 20.0, 0.001);
	TestEqual("250 km/h", N.Percent(250), 40.0, 0.001);
	TestEqual("and never more", N.Percent(500), 40.0, 0.001);
	return true;
}

// flight-feel.md: damage × (1.5 − 0.1 × Toughness), so the three cabs of step 2.3 differ. Then the difficulty.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageToughnessTest, "CabChase.CabDamage.Crash.DependsOnTheCab", Flags)
bool FCabDamageToughnessTest::RunTest(const FString&)
{
	for (const TPair<const TCHAR*, double> Cab : { TPair<const TCHAR*, double>(TEXT("hackney"), 20), { TEXT("wasp"), 26 }, { TEXT("brick"), 12 } })
	{
		FCabDamageModel Model(NumbersOf(*this, Cab.Key));
		TestEqual(FString(Cab.Key) + TEXT(" at 150 km/h"), Model.Crash(150, ECabArea::Front), Cab.Value, 0.001);
		TestEqual("Health goes down by that", Model.Health(), 100 - Cab.Value, 0.001);
	}
	TestEqual("Easy", FCabDamageModel(NumbersOf(*this, TEXT("hackney"), TEXT("easy"))).Crash(150, ECabArea::Front), 14.0, 0.001);
	FCabDamageNumbers None;
	FString Why;
	TestFalse("An unknown cab is refused", FCabDamageNumbers::Read(*FCabContent::Current(), TEXT("tram"), TEXT("standard"), None, Why));
	TestTrue("with the reason", Why.Contains(TEXT("tram")));
	return true;
}

// gameplay-systems.md, Visible damage: damage shows where the hit landed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageAreaTest, "CabChase.CabDamage.Area.IsWhereTheHitLanded", Flags)
bool FCabDamageAreaTest::RunTest(const FString&)
{
	TestTrue("Ahead", CabDamage::AreaFor(FVector(1, 0.5, 0.2)) == ECabArea::Front);
	TestTrue("Behind", CabDamage::AreaFor(FVector(-1, 0.5, 0.2)) == ECabArea::Rear);
	TestTrue("Right", CabDamage::AreaFor(FVector(0.2, 1, 0)) == ECabArea::Right);
	TestTrue("Left", CabDamage::AreaFor(FVector(0.2, -1, 0)) == ECabArea::Left);
	TestTrue("Above", CabDamage::AreaFor(FVector(0, 0, 1)) == ECabArea::Roof);
	TestTrue("Below", CabDamage::AreaFor(FVector(0, 0, -1)) == ECabArea::Underside);

	FCabDamageModel Model(NumbersOf(*this, TEXT("hackney")));
	Model.Take(30, ECabArea::Left);
	int32 Count = 0;
	Model.ForEachShape([&](FName Shape, double Weight)
	{
		++Count;
		const bool bLeft = Shape.ToString().StartsWith(TEXT("left_"));
		TestEqual(Shape.ToString() + TEXT(" shows only on the side that was hit"), Weight > 0, bLeft);
	});
	TestEqual("As many shapes as the models have", Count, 20);
	return true;
}

// gameplay-systems.md, Visible damage: what each stage does to the cab.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageStageTest, "CabChase.CabDamage.Stage.ChangesTheCab", Flags)
bool FCabDamageStageTest::RunTest(const FString&)
{
	FCabDamageModel Model(NumbersOf(*this, TEXT("hackney")));
	Model.Take(10, ECabArea::Right);
	TestTrue("90% is unscratched", Model.IsUnscratched());
	Model.Take(1, ECabArea::Right);
	TestFalse("89% is not", Model.IsUnscratched());
	Model.Take(40, ECabArea::Right); // 49
	TestEqual("People notice", Model.Stage().LowProfile, -1);
	TestEqual("No pull yet", Model.Pull(), 0.0);
	Model.Take(29, ECabArea::Right); // 20
	TestEqual("and more so", Model.Stage().LowProfile, -2);
	TestTrue("It pulls to the worse side", Model.Pull() > 0);
	TestEqual("The boost is still quick", Model.Stage().BoostRefillTimes, 1.0);
	Model.Take(15, ECabArea::Left); // 5
	TestEqual("The boost comes back at half speed", Model.Stage().BoostRefillTimes, 2.0);
	TestFalse("Not a wreck", Model.IsWrecked());
	TestEqual("Only what is left can be lost", Model.Take(50, ECabArea::Front), 5.0, 0.001);
	TestTrue("A wreck", Model.IsWrecked());
	Model.RepairTo(60);
	TestEqual("Ozzie's patch", Model.Health(), 60.0, 0.001);
	TestEqual("leaves less of every mark", Model.At(ECabArea::Right), 80 * 0.4, 0.001);
	Model.RepairTo(20);
	TestEqual("A repair never makes it worse", Model.Health(), 60.0, 0.001);
	return true;
}

// flight-feel.md, Crashes: a scrape costs 1% a second, and a slow one nothing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageScrapeTest, "CabChase.CabDamage.Scrape.CostsALittle", Flags)
bool FCabDamageScrapeTest::RunTest(const FString&)
{
	FCabDamageModel Model(NumbersOf(*this, TEXT("hackney")));
	for (int32 i = 0; i < 120; ++i) { Model.Scrape(1.0 / 60, 100, ECabArea::Right); }
	TestEqual("Two seconds along a wall", Model.Health(), 98.0, 0.001);
	TestEqual("Nudging a wall slowly", Model.Scrape(1, 10, ECabArea::Right), 0.0);
	return true;
}

#endif
