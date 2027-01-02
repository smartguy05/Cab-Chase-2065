#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabDeeds.h"
#include "CabSaves.h"
#include "Engine/GameInstance.h"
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
	{
		FCabLook Sings = Look;
		Sings.Horn = TEXT("singing");
		TestFalse(TEXT("The horn that sings is not for sale"), CabPaint::Horns(*FCabContent::Current()).Contains(Sings.Horn));
		TestTrue(TEXT("but it can be heard"), CabPaint::Horn(*FCabContent::Current(), Sings.Horn).IsSet());
		TestEqual(TEXT("Patterns for sale"), CabPaint::Patterns(*FCabContent::Current()).Num(), 5);
	}
	{
		FCabProgress Painter = Me;
		Is(TEXT("The second look waits for its rank"), CabGarage::SwapPaint(*Content, Painter), ENo::Locked);
		while (Painter.Rank(*Content) < CabGarage::RankFor(*Content, TEXT("second_paint"))) { Painter.Earn(*Content, 400); }
		const int32 Had = Painter.Marks;
		Is(TEXT("The other look"), CabGarage::SwapPaint(*Content, Painter), ENo::Fine);
		TestTrue("It is as the cab came", Painter.Mine()->Build.Look == FCabLook());
		FCabLook Other;
		Other.Main = TEXT("teal");
		Is(TEXT("Painted"), CabGarage::Repaint(*Content, Painter, Other), ENo::Fine);
		const int32 Paid = Had - Painter.Marks;
		Is(TEXT("and back"), CabGarage::SwapPaint(*Content, Painter), ENo::Fine);
		TestTrue("Both are kept, for nothing", Painter.Mine()->Build.Look == Look && Painter.Mine()->Spare == Other && Had - Painter.Marks == Paid);
	}
	Look.Finish = TEXT("pearlescent");
	Is(TEXT("Pearl is earned"), CabGarage::Repaint(*Content, Me, Look), ENo::Locked);
	{
		// On a copy, as what follows counts marks
		FCabProgress Friend = Me;
		Friend.Carried.Add(TEXT("oriel"));
		Is(TEXT("Once Oriel rode along, pearl is theirs"), CabGarage::Repaint(*Content, Friend, Look), ENo::Fine);
		TestEqual(TEXT("and nothing else is"), CabGarage::EarnedLooks(*Content, Friend).Num(), 1);
		for (const TCHAR* Faction : { TEXT("velvet_table"), TEXT("brass_choir"), TEXT("understory"), TEXT("lowtide") })
		{
			Friend = Me;
			Friend.Reputation.Add(Faction, 79);
			TestEqual(Faction, CabGarage::EarnedLooks(*Content, Friend).Num(), 0);
			Friend.Reputation.Add(Faction, 80);
			const TArray<FString> Gives = CabGarage::EarnedLooks(*Content, Friend);
			TestEqual(*(FString(Faction) + TEXT(" gives a paint, a pattern and a horn")), Gives.Num(), 3);
			for (const TCHAR* Kind : { TEXT("colour."), TEXT("pattern."), TEXT("horn.") }) { TestTrue(*(FString(Faction) + Kind), Gives.ContainsByPredicate([&](const FString& One) { return One.StartsWith(Kind) && Content->Text(One).IsSet(); })); }
			for (const FString& One : Gives)
			{
				if (One.StartsWith(TEXT("horn."))) { TestTrue(One, CabPaint::Horn(*Content, One.RightChop(5)).IsSet()); }
				if (One.StartsWith(TEXT("pattern."))) { TestTrue(One, CabPaint::Pattern(*Content, One.RightChop(8)).IsSet()); }
			}
		}
	}
	{
		FCabProgress Known = Me;
		FCabLook Says = Me.Mine()->Build.Look;
		TestEqual(TEXT("A sign as it came"), CabPaint::SignWords(*Content, FString()), FString(TEXT("LAST CALL")));
		TestEqual(TEXT("What a sign cannot show is left out"), CabPaint::OwnSign(*Content, TEXT("  hé, you there! and more")), FString(TEXT("=H YOU THER")));
		TestTrue(TEXT("Nothing to say"), CabPaint::OwnSign(*Content, TEXT(" é ")).IsEmpty());
		TestEqual(TEXT("A sign that is gone"), CabPaint::SignWords(*Content, TEXT("gone")), FString(TEXT("LAST CALL")));
		Says.Sign = TEXT("for_hire");
		Is(TEXT("Signs wait for rank 3"), CabGarage::Repaint(*Content, Known, Says), ENo::Locked);
		while (Known.Rank(*Content) < 3) { Known.Experience += 100; }
		Is(TEXT("A ready sign"), CabGarage::Repaint(*Content, Known, Says), ENo::Fine);
		Says.Sign = TEXT("=BOO");
		Is(TEXT("Their own"), CabGarage::Repaint(*Content, Known, Says), ENo::Fine);
		TestEqual(TEXT("as they wrote it"), CabPaint::SignWords(*Content, Known.Mine()->Build.Look.Sign), FString(TEXT("BOO")));
		Says.Sign = TEXT("=much too long for a sign");
		Is(TEXT("None that does not fit"), CabGarage::Repaint(*Content, Known, Says), ENo::Locked);
		for (const FCabCab& One : Content->Cabs()) { TestTrue(*(One.Id + TEXT(" has a board")), CabPaint::SignBoard(*Content, One.Id).IsSet()); }
		while (Known.Rank(*Content) < 20) { Known.Experience += 1000; }
		TestEqual(TEXT("Nine looks come with the ranks"), CabGarage::EarnedLooks(*Content, Known).Num(), 9);
	}
	{
		FCabProgress Daring = Me;
		FCabLook Boasts = Me.Mine()->Build.Look;
		Boasts.Trail = TEXT("rainbow");
		TestEqual(TEXT("No trail is for sale"), CabPaint::Trails(*Content).Num(), 0);
		Is(TEXT("A trail is earned"), CabGarage::Repaint(*Content, Daring, Boasts), ENo::Locked);
		Daring.Achievements.Add(TEXT("mind_the_gap"));
		Is(TEXT("with all the gaps"), CabGarage::Repaint(*Content, Daring, Boasts), ENo::Fine);
		const TArray<FString> Gives = CabGarage::EarnedLooks(*Content, Daring);
		TestEqual(TEXT("Three trails"), Gives.Num(), 3);
		for (const FString& One : Gives)
		{
			const TOptional<FCabTrail> Made = CabPaint::Trail(*Content, One.RightChop(6));
			TestTrue(One, Made && Made->Colours.Num() >= 2 && Content->Text(One).IsSet());
		}
	}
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

// exploration-and-progress.md, Experience and driver rank. systems-reference.md, Reputation.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRankTest, "CabChase.CabProgress.RankAndReputationOpenThings", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabRankTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabProgress Me = FCabProgress::New(*Content);
	TestTrue("Everybody begins at 1", Me.Rank(*Content) == 1 && Me.ToNextRank(*Content) == 400);
	TestEqual("The first job is a rank", Me.Earn(*Content, 500), TArray<int32>({ 2 }));
	TestEqual("The next costs 800", Me.ToNextRank(*Content), 700);
	TestEqual("Two at once", Me.Earn(*Content, 2000), TArray<int32>({ 3, 4 }) );
	TestTrue("Rank 4 brings the ghost lights", Me.Accessories.Contains(TEXT("ghost_lights")) && !Me.Accessories.Contains(TEXT("wall_clamp")));
	Me.Marks = 100000;
	TestEqual("No discount yet", CabGarage::SlotCost(*Content, Me), 2500);
	Me.Earn(*Content, 11200 - Me.Experience);
	TestTrue("Rank 8 takes 5% off", Me.Rank(*Content) == 8 && CabGarage::SlotCost(*Content, Me) == 2375);
	Me.Earn(*Content, 75999 - Me.Experience);
	TestTrue("The Niner waits", Me.Rank(*Content) == 19 && CabGarage::BuyCab(*Content, Me, TEXT("niner")) == ENo::Locked);
	Me.Earn(*Content, 1);
	TestTrue("76,000 in total, and it is free", Me.Rank(*Content) == 20 && Me.ToNextRank(*Content) == 0 && CabGarage::BuyCab(*Content, Me, TEXT("niner")) == ENo::Fine && Me.Marks == 100000);
	for (int32 i = 0; i < 8; ++i)
	{
		TestEqual("Not known well enough", (int32)CabGarage::BuyCab(*Content, Me, TEXT("wasp")), (int32)ENo::Locked);
		Me.ChangeReputation(TEXT("understory"), 5);
	}
	TestEqual("Eight jobs for the Understory", (int32)CabGarage::BuyCab(*Content, Me, TEXT("wasp")), (int32)ENo::Fine);
	TestEqual("10% off", Me.Marks, 100000 - 4500);
	Me.ChangeReputation(TEXT("understory"), 500);
	Me.ChangeReputation(TEXT("lowtide"), -3);
	TestTrue("From 0 to 100", Me.Known(TEXT("understory")) == 100 && Me.Known(TEXT("lowtide")) == 0);
	TestEqual("The Comet waits for the story", (int32)CabGarage::BuyCab(*Content, Me, TEXT("comet")), (int32)ENo::Locked);
	Me.Missions.Add(TEXT("M09"));
	TestEqual("Tolliver is beaten", (int32)CabGarage::BuyCab(*Content, Me, TEXT("comet")), (int32)ENo::Fine);
	FCabProgress Old;
	TestTrue("A save from before", FCabProgress::FromText(TEXT("{\"version\":1,\"jobs_done\":3,\"cabs\":[]}"), *Content, Old) == FCabProgress::ERead::Good && Old.Experience == 1500 && Old.Rank(*Content) == 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabDeedsTest, "CabChase.CabProgress.AchievementsAreNoticed", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabDeedsTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabProgress Me = FCabProgress::New(*Content);
	FCabDeeds Deeds;
	FString Why;
	if (!TestTrue("The numbers", FCabDeeds::Read(*Content, Deeds, Why))) { return false; }
	TArray<FString> Earned;
	auto Has = [&](const TCHAR* Id) { return Earned.Contains(Id); };
	FCabDeedStep Now;
	Now.Kmh = 100;
	auto Run = [&](double Seconds) { for (int32 i = 0; i < Seconds * 10; ++i) { Deeds.Step(Now, 0.1, Me, Earned); } };

	Deeds.Begin();
	Now.HeatLevel = 1;
	Run(1);
	Now.HeatLevel = 0;
	Deeds.Done(TEXT("oriel"), 99, 50, Me, Earned);
	TestTrue("Neither calm nor perfect", !Has(TEXT("just_another_cab")) && !Has(TEXT("smooth_operator")) && Me.Carried.Num() == 1);
	Deeds.Begin();
	Run(1);
	Deeds.Done(TEXT("oriel"), 100, 9, Me, Earned);
	TestTrue("Calm, perfect and falling apart", Has(TEXT("just_another_cab")) && Has(TEXT("smooth_operator")) && Has(TEXT("rust_bucket")));

	Deeds.Begin();
	Now.NearMisses = 1;
	Run(2.4);
	TestFalse("24", Has(TEXT("threading_it")));
	Run(0.1);
	TestTrue("25", Has(TEXT("threading_it")));
	Now.NearMisses = 0;
	Now.bMade = true;
	Now.Id = 100;
	Run(1);
	Now.bMade = false;
	Now.Id = 40;
	Run(0.1);
	TestTrue("Nobody knows them any more", Has(TEXT("new_coat")));
	Deeds.Done(FString(), 70, 100, Me, Earned);
	TestEqual("But it was not a clean job", Me.CleanJobs, 0);
	for (int32 i = 0; i < 10; ++i) { TestFalse("Not yet", Has(TEXT("ghost"))); Deeds.Begin(); Deeds.Done(FString(), 70, 100, Me, Earned); }
	TestTrue("Ten in a row", Has(TEXT("ghost")));

	Now.bHunted = true;
	Now.HeatLevel = 5;
	Run(1);
	Now.HeatLevel = 0;
	Now.bHunted = false;
	Now.bEscaped = true;
	Run(0.1);
	TestTrue("From level 5", Has(TEXT("everything_theyve_got")));
	Now.bEscaped = false;

	Now.bAgainst = true;
	Run(20);
	Now.bCrashed = true;
	Run(0.1);
	Now.bCrashed = false;
	Run(29);
	TestFalse("A crash begins it again", Has(TEXT("wrong_way")));
	Run(1.5);
	TestTrue("30 seconds", Has(TEXT("wrong_way")));

	Now.Layer = TEXT("halo");
	Run(1);
	Now.Layer = TEXT("middles");
	Now.Kmh = 0;
	Run(1);
	Now.Kmh = 100;
	Now.Layer = TEXT("sump");
	Run(1);
	TestFalse("They stopped on the way", Has(TEXT("long_way_down")));
	Now.Layer = TEXT("halo");
	Run(1);
	Now.Layer = TEXT("sump");
	Run(1);
	TestTrue("All the way", Has(TEXT("long_way_down")));
	for (const FCabItem* One : Content->All(TEXT("map/districts/districts"))) { TestFalse("Not all", Has(TEXT("local"))); Now.District = One->Id; Run(0.1); }
	TestTrue("All 13", Has(TEXT("local")) && Me.Districts.Num() == 13);

	int32 Murals = 0;
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("set")) != TEXT("murals")) { continue; }
		TestFalse("Not all murals", Has(TEXT("wet_paint")));
		TestTrue("New", Deeds.Find(One->Id, Me, Earned));
		TestFalse("Only once", Deeds.Find(One->Id, Me, Earned));
		++Murals;
	}
	TestTrue("All nine", Has(TEXT("wet_paint")) && Murals == 9 && Deeds.FoundIn(TEXT("murals"), Me) == 9);
	TestFalse("Not a hidden thing", Deeds.Find(TEXT("nana_office"), Me, Earned));
	for (const FString& One : Earned) { TestNotNull(*One, Content->Find(TEXT("achievements"), One)); }
	return true;
}

// screens.md, Starting a new game: three slots that know nothing of each other.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSlotsTest, "CabChase.CabProgress.ThreeSlotsStayApart", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabSlotsTest::RunTest(const FString&)
{
	const FString Folder = FPaths::ProjectSavedDir() / TEXT("SlotTest");
	IFileManager& Files = IFileManager::Get();
	Files.DeleteDirectory(*Folder, false, true);
	UCabSaves* Saves = NewObject<UCabSaves>(NewObject<UGameInstance>(GetTransientPackage()));
	Saves->UseFolder(Folder);
	TestEqual("Nothing to go on with", Saves->Newest(), 0);
	Saves->Use(1, true);
	Saves->Player(0).Marks = 111;
	Saves->Player(0).JobsDone = 4;
	Saves->Save();
	Saves->Use(3, true);
	TestEqual("A new game has no marks", Saves->Player(0).Marks, 0);
	Saves->Player(0).Marks = 333;
	Saves->Save();
	Files.SetTimeStamp(*(Folder / TEXT("slot1.json")), FDateTime::UtcNow() - FTimespan::FromHours(2));
	Files.SetTimeStamp(*(Folder / TEXT("slot1.json.previous")), FDateTime::UtcNow() - FTimespan::FromHours(3));
	TestEqual("The last one played", Saves->Newest(), 3);
	TestTrue("The second is free", Saves->Look(2).State == FCabSaveFile::EFound::Nothing);
	TestEqual("What the first one says", Saves->Look(1).JobsDone, 4);
	Saves->Use(1, false);
	TestEqual("The first is as it was", Saves->Player(0).Marks, 111);
	Saves->Use(1, true);
	TestEqual("Started again", Saves->Look(1).JobsDone, 0);
	TestTrue("What was there is kept aside", Files.FileExists(*(Folder / TEXT("slot1.json.replaced"))));
	FFileHelper::SaveStringToFile(TEXT("nonsense"), *(Folder / TEXT("slot1.json")));
	TestFalse("and does not come back if the new one is damaged", Saves->Look(1).IsGood());
	Files.DeleteDirectory(*Folder, false, true);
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
	Me.ChangeReputation(TEXT("lowtide"), 45);
	Me.Missions = { TEXT("M09") };
	Me.Achievements = { TEXT("ghost") };
	Me.CleanJobs = 3;
	Me.HidesUsed = { TEXT("ledge") };
	Me.Districts = { TEXT("crown_terrace") };
	Me.Carried = { TEXT("benny") };
	Me.Shortcuts = { TEXT("MID_NH_A01") };
	Me.HidesFound = { TEXT("hiding_middles_01") };
	Me.HiddenFound = { TEXT("hidden_sump_20") };
	Me.Garage = TEXT("last_call");
	Me.ParkingFound = { TEXT("parking_-738_-370_1876") };
	Me.Learned = { TEXT("climb") };
	Me.Favour = TEXT("posy");
	Me.Stops = { { TEXT("last_call"), TEXT("The garage"), FVector(-650, -550, 1592) } };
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
	Look.Pattern = TEXT("flames");
	Look.Glow = TEXT("pink");
	Look.Horn = TEXT("duck");
	Me.Achievements.AddUnique(TEXT("mind_the_gap"));
	Look.Trail = TEXT("confetti");
	TestEqual(TEXT("Painted"), (int32)CabGarage::Repaint(*Content, Me, Look), (int32)ENo::Fine);
	Me.Mine()->Spare.Main = TEXT("pink");
	Me.Mine()->Damage = { 1.25, 0, 7.5, 0, 0, 2 };
	TestTrue("Saved", File.Save(Me));
	Is(TEXT("Loaded"), File.Load(*Content, Back), EFound::Good);
	TestEqual("Everything is the same", Back.ToText(), Me.ToText());
	TestEqual(TEXT("and who owes them a favour"), Back.Favour, FString(TEXT("posy")));
	TestTrue(TEXT("The paint too, with the pattern, the glow and the horn"), Back.Mine()->Build.Look == Look);
	TestEqual(TEXT("and the other paint"), Back.Mine()->Spare.Main, FString(TEXT("pink")));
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

// Driver rank 10: where to look for the last five of each set
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabSearchTest, "CabChase.CabProgress.SearchAreas", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCabSearchTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabProgress Me = FCabProgress::New(*Content);
	TArray<const FCabItem*> Dogs, Records;
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("set")) == TEXT("dogs")) { Dogs.Add(One); }
		if (One->Text(TEXT("set")) == TEXT("records")) { Records.Add(One); }
	}
	for (int32 i = 5; i < Dogs.Num(); ++i) { Me.HiddenFound.Add(Dogs[i]->Id); }
	for (int32 i = 1; i < Records.Num(); ++i) { Me.HiddenFound.Add(Records[i]->Id); }
	TestEqual("Nothing before rank 10", CabSearch::Areas(*Content, Me).Num(), 0);
	while (Me.Rank(*Content) < 10) { Me.Earn(*Content, 1000); }
	const TArray<CabSearch::FArea> Five = CabSearch::Areas(*Content, Me);
	TestEqual("The last five, and no records, which the game does not have yet", Five.Num(), 5);
	for (const CabSearch::FArea& One : Five)
	{
		const FCabItem* Its = Content->Find(TEXT("map/places/places"), One.Id);
		const double Off = FVector2D::Distance(FVector2D(One.Centre), FVector2D(Its->Number(TEXT("x")).Get(0), Its->Number(TEXT("y")).Get(0)));
		TestTrue("It is inside, but not in the middle", Off < One.RadiusM * 0.65 && Off > 1);
		TestTrue("The floor is about right", FMath::Abs(One.Floor - Its->Number(TEXT("floor")).Get(0)) <= 10);
	}
	TestTrue("The same each time", CabSearch::Areas(*Content, Me)[0].Centre == Five[0].Centre);
	Me.Hints.Add(Dogs[0]->Id);
	TestEqual("Not where a passenger said more", CabSearch::Areas(*Content, Me).Num(), 4);
	Me.Hints.Reset();
	Me.HiddenFound.Pop();
	Me.HiddenFound.Remove(Dogs[5]->Id);
	TestEqual("Six are too many", CabSearch::Areas(*Content, Me).Num(), 0);
	return true;
}

#endif
