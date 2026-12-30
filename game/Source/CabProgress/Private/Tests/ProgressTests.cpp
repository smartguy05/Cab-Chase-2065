#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabSaves.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using CabGarage::ENo;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabGarageTest, "CabChase.CabProgress.BuyingFollowsTheRules", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabGarageTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabProgress Me = FCabProgress::New(*Content);
	auto Is = [this](const TCHAR* What, ENo Got, ENo Want) { TestEqual(What, (int32)Got, (int32)Want); };
	Is(TEXT("Nothing is free"), CabGarage::Upgrade(*Content, Me, 0), ENo::Poor);
	Me.Marks = 6000;
	for (int32 i = 0; i < 3; ++i) { Is(TEXT("Engine"), CabGarage::Upgrade(*Content, Me, 0), ENo::Fine); }
	TestEqual("One full track costs 6,000", Me.Marks, 0);
	Is(TEXT("Three tiers and no more"), CabGarage::Upgrade(*Content, Me, 0), ENo::Done);
	Me.Marks = 100000;
	Is(TEXT("The Wasp needs reputation"), CabGarage::BuyCab(*Content, Me, TEXT("wasp")), ENo::Locked);
	Is(TEXT("Not bought"), CabGarage::Drive(Me, TEXT("wasp")), ENo::NotThere);
	for (const TCHAR* Id : { TEXT("bug_zapper"), TEXT("smoke_pot"), TEXT("pulse_horn"), TEXT("kickstart_coil") }) { Is(Id, CabGarage::BuyAccessory(*Content, Me, Id), ENo::Fine); }
	Is(TEXT("No duplicates"), CabGarage::BuyAccessory(*Content, Me, TEXT("bug_zapper")), ENo::Owned);
	Is(TEXT("Rank rewards are not for sale"), CabGarage::BuyAccessory(*Content, Me, TEXT("echo_map")), ENo::Locked);
	TestEqual("Prices", Me.Marks, 100000 - 1500 - 1200 - 2800 - 800);
	Is(TEXT("One"), CabGarage::Fit(*Content, Me, TEXT("bug_zapper")), ENo::Fine);
	Is(TEXT("Two"), CabGarage::Fit(*Content, Me, TEXT("smoke_pot")), ENo::Fine);
	Is(TEXT("Two slots"), CabGarage::Fit(*Content, Me, TEXT("kickstart_coil")), ENo::Full);
	Is(TEXT("A third"), CabGarage::BuySlot(*Content, Me), ENo::Fine);
	Is(TEXT("Not a fourth"), CabGarage::BuySlot(*Content, Me), ENo::Done);
	Is(TEXT("Only two buttons"), CabGarage::Fit(*Content, Me, TEXT("pulse_horn")), ENo::TwoButtons);
	Is(TEXT("One that is always on"), CabGarage::Fit(*Content, Me, TEXT("kickstart_coil")), ENo::Fine);

	FCabLook Look;
	Is(TEXT("Already so"), CabGarage::Repaint(*Content, Me, Look), ENo::Done);
	Look.Main = TEXT("night_blue");
	Look.Finish = TEXT("gloss");
	const int32 Before = Me.Marks;
	Is(TEXT("New paint"), CabGarage::Repaint(*Content, Me, Look), ENo::Fine);
	TestEqual("One price for all of it", Before - Me.Marks, 150);
	Look.Finish = TEXT("pearlescent");
	Is(TEXT("Pearl is earned"), CabGarage::Repaint(*Content, Me, Look), ENo::Locked);
	for (const FString& One : CabPaint::Colours(*Content)) { TestTrue(One, CabPaint::Colour(*Content, One).IsSet() && Content->Text(TEXT("colour.") + One).IsSet()); }
	for (const FString& One : CabPaint::Finishes(*Content)) { TestTrue(One, CabPaint::Finish(*Content, One).IsSet() && Content->Text(TEXT("finish.") + One).IsSet()); }

	FCabBuilt Built;
	FString Why;
	TestTrue("Built", FCabBuilt::Read(*Content, Me.Mine()->Build, Built, Why));
	TestEqual("Speed 5, three tiers, and the coil takes one", Built.Cab.Speed, 7);
	TestEqual("Acceleration 5 and the coil", Built.Cab.Acceleration, 7);
	FCabBuild Comet = FCabBuild::Stock(TEXT("comet"));
	Comet.Fitted = { TEXT("long_burn_tank") };
	TestTrue("Comet", FCabBuilt::Read(*Content, Comet, Built, Why));
	TestEqual("Its extra second comes before the 50%", Built.Changed(TEXT("boost_seconds"), 3), 6.0);

	Me.Mine()->Damage = { 30, 20 };
	Me.Marks = 200;
	Is(TEXT("The Hackney costs 4 for each percent"), CabGarage::Repair(*Content, Me), ENo::Fine);
	TestEqual("All of it", Me.Marks, 0);
	Me.Mine()->Damage = { 60, 20 };
	Is(TEXT("Too poor"), CabGarage::Repair(*Content, Me), ENo::Poor);
	TestTrue("Ozzie patches it to 60", FMath::IsNearlyEqual(Me.Mine()->Health(), 60.0, 1e-6));
	return true;
}

// build-guide.md, step 2.8: quit and reload loses nothing.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSaveTest, "CabChase.CabProgress.QuitAndReloadLosesNothing", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabSaveTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("SaveTest");
	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	const FCabSaveFile File(Folder / TEXT("slot1.json"));
	using EFound = FCabSaveFile::EFound;
	auto Is = [this](const TCHAR* What, EFound Got, EFound Want) { TestEqual(What, (int32)Got, (int32)Want); };

	FCabProgress Me = FCabProgress::New(*Content), Back;
	Is(TEXT("Nothing yet"), File.Load(*Content, Back), EFound::Nothing);
	Me.Marks = 50000;
	Me.Experience = 1234;
	Me.JobsDone = 7;
	Me.PlayedS = 5400;
	CabGarage::Upgrade(*Content, Me, 4);
	CabGarage::BuySlot(*Content, Me);
	CabGarage::BuyAccessory(*Content, Me, TEXT("grip_fins"));
	CabGarage::BuyAccessory(*Content, Me, TEXT("bug_zapper"));
	CabGarage::Fit(*Content, Me, TEXT("grip_fins"));
	FCabLook Look;
	Look.Main = TEXT("teal");
	Look.Second = TEXT("cream");
	Look.Finish = TEXT("rust");
	TestEqual(TEXT("Painted"), (int32)CabGarage::Repaint(*Content, Me, Look), (int32)ENo::Fine);
	Me.Mine()->Damage = { 1.25, 0, 7.5, 0, 0, 2 };
	TestTrue("Saved", File.Save(Me));
	Is(TEXT("Loaded"), File.Load(*Content, Back), EFound::Good);
	TestEqual("Everything is the same", Back.ToText(), Me.ToText());
	TestEqual(TEXT("The paint too"), Back.Mine()->Build.Look.Main + Back.Mine()->Build.Look.Second + Back.Mine()->Build.Look.Finish, Look.Main + Look.Second + Look.Finish);
	TestEqual("The damage too", Back.Mine()->Health(), 100 - 10.75);

	Me.Marks = 77;
	TestTrue("Saved again", File.Save(Me));
	FFileHelper::SaveStringToFile(Me.ToText().Left(60), *File.Path);
	Is(TEXT("Cut short: the one before"), File.Load(*Content, Back), EFound::Previous);
	TestTrue("with its marks", Back.Marks > 77);
	TestTrue("Saving over a damaged one", File.Save(Me));
	FFileHelper::SaveStringToFile(TEXT("nonsense"), *File.Path);
	Is(TEXT("keeps the good copy"), File.Load(*Content, Back), EFound::Previous);
	IFileManager::Get().Move(*File.New(), *File.Before());
	IFileManager::Get().Delete(*File.Path);
	Is(TEXT("Stopped in the middle of saving"), File.Load(*Content, Back), EFound::Good);

	FFileHelper::SaveStringToFile(TEXT("{\"version\": 99, \"cabs\": []}"), *File.Path);
	Is(TEXT("A newer game's"), File.Load(*Content, Back), EFound::TooNew);
	// As from a pack that is gone
	TestTrue("Read", FCabProgress::FromText(TEXT("{\"version\":1,\"driving\":\"extra:barge\",\"marks\":-5,\"later\":{\"a\":1},\"cabs\":[{\"id\":\"extra:barge\",\"aerial\":\"pink\"}]}"), *Content, Back) == FCabProgress::ERead::Good);
	TestEqual("Something to fly", Back.Driving, FString(TEXT("hackney")));
	TestEqual("No debts", Back.Marks, 0);
	const FString Again = Back.ToText();
	for (const TCHAR* Kept : { TEXT("extra:barge"), TEXT("pink"), TEXT("later") }) { TestTrue(Kept, Again.Contains(Kept)); }
	IFileManager::Get().DeleteDirectory(*Folder, false, true);
	return true;
}

#endif
