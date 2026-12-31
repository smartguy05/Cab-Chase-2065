#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "CabRumble.h"
#include "Misc/AutomationTest.h"

// docs/gameplay/flight-feel.md, Controller
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRumbleTest, "CabChase.CabFlight.Rumble.TellsWhereItHit", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FCabRumbleTest::RunTest(const FString&)
{
	FCabRumble Rumble;
	if (!TestTrue("The numbers are there", Rumble.Read(*FCabContent::Current()))) { return false; }
	TestTrue("Nothing happens, nothing is felt", Rumble.Step(0.016).IsZero());
	Rumble.Tap("crash", 1, -1);
	const FVector2D Left = Rumble.Step(0.016);
	Rumble.Stop();
	Rumble.Tap("crash", 1, 1);
	const FVector2D Right = Rumble.Step(0.016);
	TestTrue("A hit on the left is felt more on the left, and one on the right on the right", Left.X > Left.Y && Right.Y > Right.X);
	const FVector2D Later = Rumble.Step(0.1), Last = Rumble.Step(1);
	TestTrue("It fades", Later.Y < Right.Y && Last.Y < Later.Y + 0.001);
	TestTrue("and ends", Rumble.Step(0.016).IsZero());
	Rumble.Hold("boost");
	TestFalse("A boost hums", Rumble.Step(0.016).IsZero());
	TestTrue("only while it lasts", Rumble.Step(0.016).IsZero());
	for (int32 i = 0; i < 50; ++i) { Rumble.Tap("crash"); }
	TestTrue("Many at once are no stronger than the motors", Rumble.Step(0.016).GetMax() <= 1);
	return true;
}

#endif
