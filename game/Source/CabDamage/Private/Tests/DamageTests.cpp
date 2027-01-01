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

// flight-feel.md, Crashes: the bands, rising evenly inside each, and 25% at the most.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageBandsTest, "CabChase.CabDamage.Crash.CostsWhatTheTableSays", Flags)
bool FCabDamageBandsTest::RunTest(const FString&)
{
	const FCabDamageNumbers N = NumbersOf(*this, TEXT("hackney"));
	TestEqual("29 km/h costs nothing", N.Percent(29), 0.0);
	TestEqual("30 km/h", N.Percent(30), 0.0, 0.001);
	TestEqual("Half way through a band", N.Percent(55), 1.5, 0.001);
	TestEqual("80 km/h", N.Percent(80), 3.0, 0.001);
	TestEqual("150 km/h", N.Percent(150), 12.0, 0.001);
	TestEqual("250 km/h", N.Percent(250), 25.0, 0.001);
	TestEqual("and never more", N.Percent(500), 25.0, 0.001);
	return true;
}

// flight-feel.md: damage × (1.5 − 0.1 × Toughness), so the three cabs of step 2.3 differ. Then the difficulty.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageToughnessTest, "CabChase.CabDamage.Crash.DependsOnTheCab", Flags)
bool FCabDamageToughnessTest::RunTest(const FString&)
{
	for (const TPair<const TCHAR*, double> Cab : { TPair<const TCHAR*, double>(TEXT("hackney"), 12), { TEXT("wasp"), 15.6 }, { TEXT("brick"), 7.2 } })
	{
		FCabDamageModel Model(NumbersOf(*this, Cab.Key));
		TestEqual(FString(Cab.Key) + TEXT(" at 150 km/h"), Model.Crash(150, ECabArea::Front), Cab.Value, 0.001);
		TestEqual("Health goes down by that", Model.Health(), 100 - Cab.Value, 0.001);
	}
	TestEqual("Easy", FCabDamageModel(NumbersOf(*this, TEXT("hackney"), TEXT("easy"))).Crash(150, ECabArea::Front), 8.4, 0.001);
	FCabDamageNumbers None;
	FString Why;
	TestFalse("An unknown cab is refused", FCabDamageNumbers::Read(*FCabContent::Current(), TEXT("tram"), TEXT("standard"), None, Why));
	TestTrue("with the reason", Why.Contains(TEXT("tram")));
	return true;
}

// flight-feel.md: hits within half a second are one crash, at the price of the hardest. The hits are from a cab wedged in a gap.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageSameCrashTest, "CabChase.CabDamage.Crash.IsPaidOnceWhileWedged", Flags)
bool FCabDamageSameCrashTest::RunTest(const FString&)
{
	const FCabDamageNumbers N = NumbersOf(*this, TEXT("hackney"));
	FCabDamageModel Model(N);
	ECabArea Side = ECabArea::Left;
	for (const double Kmh : { 46.0, 46.0, 42.0, 37.0, 34.0, 30.0 })
	{
		Model.Crash(Kmh, Side);
		Side = Side == ECabArea::Left ? ECabArea::Right : ECabArea::Left;
		Model.Pass(1.0 / 60);
	}
	TestEqual("Six rattles cost one crash", Model.Health(), 100 - N.Percent(46) * N.Taken, 0.001);
	Model.Crash(150, ECabArea::Front);
	TestEqual("A harder hit in the same crash makes up the difference", Model.Health(), 100 - N.Percent(150) * N.Taken, 0.001);
	Model.Pass(N.SameCrashS);
	TestFalse("Then the crash is over", Model.IsCrashing());
	TestEqual("and the next one is paid in full", Model.Crash(46, ECabArea::Left), N.Percent(46) * N.Taken, 0.001);
	return true;
}

// gameplay-systems.md, Visible damage: damage shows where the hit landed.
// cabs-and-garage.md, Bubble.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDamageShieldTest, "CabChase.CabDamage.Shield.TakesItsShareAndComesBack", Flags)
bool FCabDamageShieldTest::RunTest(const FString&)
{
	const FCabDamageNumbers N = NumbersOf(*this, TEXT("hackney"));
	FCabDamageModel Bare(N), Model(N);
	TestTrue("No cab has one from the start", !Model.HasShield() && Model.ShieldShare() == 0);
	Model.SetShield(1000, 0.6, 12);
	const double Whole = Bare.Crash(90, ECabArea::Front), Left = Model.Crash(90, ECabArea::Front);
	TestTrue("It hurts", Whole > 0);
	TestEqual("It takes 60%", Left, Whole * 0.4, 0.001);
	TestEqual("and has that much less", Model.ShieldShare(), 1 - Whole * 0.6 / 1000, 0.0001);
	FCabDamageModel Small(N);
	Small.SetShield(1, 0.6, 12);
	TestEqual("When it bursts, the rest is for the cab", Small.Crash(90, ECabArea::Front), Whole - 1, 0.001);
	Small.Pass(11);
	TestEqual("Not back yet", Small.ShieldShare(), 0.0);
	Small.Scrape(0.1, 100, ECabArea::Left);
	Small.Pass(11);
	TestEqual("Another touch, and the time begins again", Small.ShieldShare(), 0.0);
	Small.Pass(1.1);
	TestEqual("Back", Small.ShieldShare(), 1.0);
	return true;
}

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
