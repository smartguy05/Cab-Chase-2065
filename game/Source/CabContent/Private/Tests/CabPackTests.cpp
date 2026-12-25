#include "CabPackScratch.h"

#if WITH_DEV_AUTOMATION_TESTS

// Packs that work. The rules are in the technical plan, "Packs: mods and extra content".

namespace
{
	const TCHAR* CabColumns = TEXT("id,name,speed,acceleration,handling,toughness,low_profile,slots_start,slots_max,price,unlock,repair_per_percent,width_m,height_m,length_m,trait,trait_values\n");
}

// Build guide, step 2.1: a small test pack changes a number, and a broken one is refused politely.
// "A broken pack is switched off with a plain message, and never stops the game from starting."
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackSamplesTest, "CabChase.CabContent.SamplePacksWorkAndFail",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackSamplesTest::RunTest(const FString&)
{
	const FString Samples = FPaths::ConvertRelativePathToFull(FPaths::GameSourceDir() / TEXT("CabContent/Private/Tests/Data/Packs"));
	FCabPackScratch Scratch(TEXT("Samples"));
	Scratch.Options.PackFolders = {Samples / TEXT("faster_cabs"), Samples / TEXT("broken_sample")};
	const TSharedRef<const FCabContent> Content = Scratch.Load();

	TestTrue(TEXT("The game is ready"), Content->IsReady());
	CabContentTest::IsOn(*this, *Content, TEXT("faster_cabs"));
	CabContentTest::IsOff(*this, *Content, TEXT("broken_sample"), ECabPackProblem::WrongType, TEXT("tuning.json"), TEXT("flight.top_speed_kmh.per_speed"), TEXT("Broken sample"));
	// The broken one also asks for a base of 900, which is fine by itself. None of a broken pack is used
	CabContentTest::Same(*this, TEXT("Base top speed"), Content->Tuning(TEXT("flight.top_speed_kmh.base")), 200);
	CabContentTest::Same(*this, TEXT("For each point of speed"), Content->Tuning(TEXT("flight.top_speed_kmh.per_speed")), 20);
	if (const FCabPackReport* Pack = CabContentTest::Report(*this, *Content, TEXT("faster_cabs")))
	{
		CabContentTest::Same(*this, TEXT("From pack.json"), Pack->Id + TEXT("|") + Pack->Name + TEXT("|") + Pack->Version + TEXT("|") + Pack->Author, TEXT("faster_cabs|Faster cabs|1.0|Cab Chase 2165"));
	}
	return true;
}

// "A change names an existing ID and gives only what is different."
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackChangeTest, "CabChase.CabContent.AChangeLeavesTheRestAlone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackChangeTest::RunTest(const FString&)
{
	using CabContentTest::Same;
	FCabPackScratch Scratch(TEXT("Change"));
	Scratch.Pack(TEXT("change"));
	// As a spreadsheet on Windows saves it: a mark at the start, and two characters at the end of each line
	Scratch.Write(TEXT("change"), TEXT("cabs.csv"), TEXT("\uFEFFid,price,speed,name\r\nwasp,,6,\"Wasp, \"\"the second\"\"\"\r\n"));
	Scratch.Write(TEXT("change"), TEXT("fares.json"), TEXT("{\"version\": 7, \"note\": \"Mine\", \"fares\": [{\"id\": \"benny\", \"quirk_values\": {\"id_per_hard_drop\": 9}, \"mood_multipliers\": {\"crash\": 2}}]}"));
	Scratch.Write(TEXT("change"), TEXT("tuning.json"), TEXT("{\"heat\": {\"levels\": [10, 30, 50, 70, 90]}, \"flight\": {\"boost\": {\"seconds\": 3.5}}}"));
	Scratch.Write(TEXT("change"), TEXT("text.csv"), TEXT("id,text\ngoal.M01.pickup,Collect Benny\n"));
	const TSharedRef<const FCabContent> Content = Scratch.Load();
	CabContentTest::IsOn(*this, *Content, TEXT("change"));

	if (const FCabCab* Cab = Content->Cab(TEXT("wasp")))
	{
		TestEqual(TEXT("New speed"), Cab->Speed, 6);
		TestEqual(TEXT("An empty cell changes nothing"), Cab->Price, 5000);
		TestEqual(TEXT("A column that was left out"), Cab->Handling, 8);
		Same(*this, TEXT("New name"), Cab->Name, TEXT("Wasp, \"the second\""));
	}
	else
	{
		AddError(TEXT("The Wasp is gone"));
	}
	TestEqual(TEXT("No cab was added"), Content->Cabs().Num(), 7);

	const FCabItem* Benny = Content->Find(TEXT("fares/fares"), TEXT("benny"));
	const TSharedPtr<FJsonObject>* Quirk = nullptr;
	const TSharedPtr<FJsonObject>* Mood = nullptr;
	if (TestTrue(TEXT("Benny is whole"), Benny && Benny->Fields && Benny->Fields->TryGetObjectField(TEXT("quirk_values"), Quirk) && Benny->Fields->TryGetObjectField(TEXT("mood_multipliers"), Mood)))
	{
		double IdPerDrop = 0, PoliceWithin = 0, HardDrop = 0, Crash = 0;
		(*Quirk)->TryGetNumberField(TEXT("id_per_hard_drop"), IdPerDrop);
		(*Quirk)->TryGetNumberField(TEXT("police_within_m"), PoliceWithin);
		(*Mood)->TryGetNumberField(TEXT("hard_drop"), HardDrop);
		(*Mood)->TryGetNumberField(TEXT("crash"), Crash);
		TestTrue(TEXT("Changed, kept, kept, added"), IdPerDrop == 9 && PoliceWithin == 300 && HardDrop == 3 && Crash == 2);
		Same(*this, TEXT("Name"), Benny->Text(TEXT("name")), TEXT("Benny Two-Coats"));
		Same(*this, TEXT("Still ours"), Benny->Pack, TEXT("game"));
	}

	TestTrue(TEXT("A list in tuning is replaced"), Content->TuningList(TEXT("heat.levels")) == TArray<double>({10, 30, 50, 70, 90}));
	Same(*this, TEXT("Boost"), Content->Tuning(TEXT("flight.boost.seconds")), 3.5);
	Same(*this, TEXT("Beside it"), Content->Tuning(TEXT("flight.boost.refill_seconds")), 10);
	CabContentTest::SameField(*this, *Content, TEXT("text"), TEXT("goal.M01.pickup"), TEXT("text"), TEXT("Collect Benny"));
	CabContentTest::SameField(*this, *Content, TEXT("text"), TEXT("goal.M01.pickup"), TEXT("screen"), TEXT("Goals"));
	return true;
}

// "A pack can add or change anything in the data files", and "IDs begin with the pack's ID".
// The pack uses its own new things: the cab is won in its mission, which has its fare and its place.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackAddTest, "CabChase.CabContent.APackAddsNewThings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackAddTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Add"));
	const FString Pack = TEXT("extra");
	Scratch.Pack(Pack);
	Scratch.Write(Pack, TEXT("cabs.csv"), CabColumns + FString(TEXT("extra:kettle,Kettle,5,5,5,5,5,2,3,4000,mission:extra:night_run,5,2.0,2.0,4.0,,\n")));
	Scratch.Write(Pack, TEXT("accessories.csv"), TEXT("id,name,type,effects,uses,recharge_seconds,price,unlock\nextra:lid,Lid,passive,stat_speed:+1; id:-5%,,,300,shop\n"));
	Scratch.Write(Pack, TEXT("fares.json"), TEXT(R"({"subtitle_names": {"extra:mo": "Mo"}, "fares": [{"id": "extra:mo", "name": "Mo", "quirk": "screams_on_hard_drop",
		"quirk_values": {}, "assist": null, "assist_values": {}, "mood_multipliers": {"crash": 2}, "voices": ["extra:mo"], "first_mission": "extra:night_run", "side_jobs": false, "faction": null}]})"));
	Scratch.Write(Pack, TEXT("map/places.json"), TEXT(R"({"places": [{"id": "extra:tea_stall", "name": "Tea stall", "kind": "stop", "layer": "middles", "district": "noodle_heights", "x": -600, "y": -500, "floor": 460}]})"));
	Scratch.Write(Pack, TEXT("missions/night_run.json"), TEXT(R"({"id": "extra:night_run", "title": "Night Run", "fare": "extra:mo", "base_pay": 500, "target_time_s": 200,
		"start": {"place": "last_call", "heat": 0, "id": 0, "time_of_day": "22:00", "weather": "clear"}, "track_id": true,
		"steps": [{"id": "pickup", "type": "pickup", "place": "extra:tea_stall", "checkpoint": true}, {"id": "dropoff", "type": "dropoff", "place": "bennys_flat"}],
		"fail_if": ["busted", "wrecked", "bailed_out"], "unlocks": []})"));
	Scratch.Write(Pack, TEXT("tuning.json"), TEXT(R"({"pay": {"missions": {"extra:night_run": 500}}})"));
	Scratch.Write(Pack, TEXT("script/night_run.csv"), TEXT("id,speaker,step,trigger,text,direction\nextra:night_run_MO_001,extra:mo,pickup,start,\"Evening, driver.\",Tired\n"));
	Scratch.Write(Pack, TEXT("text.csv"), TEXT("id,screen,kind,text,note,milestone\nextra:goal.night_run.pickup,Goals,goal,Pick up Mo,,3\n"));
	Scratch.Write(Pack, TEXT("jobs.json"), TEXT(R"({"templates": [{"id": "extra:late_tea", "title": "Late Tea", "type": "quiet_ride", "fare": "benny", "faction": null, "opens_after": "M02", "from": ["extra:tea_stall"], "to": ["bennys_flat"]}]})"));
	const TSharedRef<const FCabContent> Content = Scratch.Load();
	CabContentTest::IsOn(*this, *Content, Pack);

	struct FCase { const TCHAR* Table; const TCHAR* Id; const TCHAR* Field; const TCHAR* Want; };
	const FCase Cases[] = {
		{TEXT("cabs"), TEXT("extra:kettle"), TEXT("name"), TEXT("Kettle")},
		{TEXT("accessories"), TEXT("extra:lid"), TEXT("name"), TEXT("Lid")},
		{TEXT("fares/fares"), TEXT("extra:mo"), TEXT("name"), TEXT("Mo")},
		{TEXT("map/places/places"), TEXT("extra:tea_stall"), TEXT("name"), TEXT("Tea stall")},
		{TEXT("missions"), TEXT("extra:night_run"), TEXT("title"), TEXT("Night Run")},
		{TEXT("script"), TEXT("extra:night_run_MO_001"), TEXT("text"), TEXT("Evening, driver.")},
		{TEXT("text"), TEXT("extra:goal.night_run.pickup"), TEXT("text"), TEXT("Pick up Mo")},
		{TEXT("jobs/templates"), TEXT("extra:late_tea"), TEXT("title"), TEXT("Late Tea")},
	};
	for (const FCase& Case : Cases)
	{
		CabContentTest::SameField(*this, *Content, Case.Table, Case.Id, Case.Field, Case.Want);
		const FCabItem* Item = Content->Find(Case.Table, Case.Id);
		TestTrue(FString(Case.Id) + TEXT(" is known as the pack's"), Item && Item->Pack == Pack);
	}
	CabContentTest::Same(*this, TEXT("New mission pay"), Content->Tuning(TEXT("pay.missions.extra:night_run")), 500);
	if (TestEqual(TEXT("One more cab"), Content->Cabs().Num(), 8))
	{
		CabContentTest::Same(*this, TEXT("After ours"), Content->Cabs()[7].Id, TEXT("extra:kettle"));
	}
	TestEqual(TEXT("Adding overrides nothing"), Content->Overrides().Num(), 0);
	return true;
}

// "The player sets the order, the last one wins, and the game shows what was overridden."
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackOrderTest, "CabChase.CabContent.TheLastPackWinsAndItIsShown",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackOrderTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Order"));
	const FString Packs[] = {TEXT("one"), TEXT("two")};
	Scratch.Pack(Packs[0]);
	Scratch.Write(Packs[0], TEXT("cabs.csv"), TEXT("id,speed,price\nwasp,6,4500\n"));
	Scratch.Pack(Packs[1]);
	Scratch.Write(Packs[1], TEXT("cabs.csv"), TEXT("id,speed\nwasp,7\n"));
	Scratch.Write(Packs[1], TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 12}}"));

	for (int32 Last : {1, 0})
	{
		Scratch.Options.PackFolders = {Scratch.Root / Packs[1 - Last], Scratch.Root / Packs[Last]};
		const TSharedRef<const FCabContent> Content = Scratch.Load();
		const FString When = Packs[Last] + TEXT(" last, ");
		const FCabCab* Cab = Content->Cab(TEXT("wasp"));
		TestEqual(When + TEXT("speed"), Cab ? Cab->Speed : 0, Last == 1 ? 7 : 6);
		TestEqual(When + TEXT("price, which only one of them changes"), Cab ? Cab->Price : 0, 4500);

		TArray<FString> Got;
		for (const FCabOverride& Change : Content->Overrides())
		{
			Got.Add(FString::Join(TArray<FString>({Change.Table, Change.Id, Change.Field, Change.Loser, Change.Winner}), TEXT("|")));
		}
		TArray<FString> Want = {
			TEXT("cabs|wasp|speed|game|") + Packs[1 - Last],
			TEXT("cabs|wasp|speed|") + Packs[1 - Last] + TEXT("|") + Packs[Last],
			TEXT("cabs|wasp|price|game|one"),
			TEXT("tuning||camera.back_m|game|two"),
		};
		Got.Sort();
		Want.Sort();
		CabContentTest::Same(*this, When + TEXT("overridden"), FString::Join(Got, TEXT("\n")), FString::Join(Want, TEXT("\n")));
	}
	return true;
}

// "The game shows what was overridden", for the debug menu: every number can be listed, with the pack it came from.
// Reading the files again never takes away content that somebody is using.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabTuningPackTest, "CabChase.CabContent.SaysWhichPackSetANumber",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabTuningPackTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("SetBy"));
	Scratch.Pack(TEXT("one"));
	Scratch.Write(TEXT("one"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 11, \"one:extra\": 3}}"));
	Scratch.Pack(TEXT("two"));
	Scratch.Write(TEXT("two"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 12}}"));
	Scratch.Options.OffFolders = {TEXT("three")};
	const TSharedRef<const FCabContent> Content = Scratch.Load();

	const TArray<FString> Paths = Content->TuningPaths();
	struct FCase { const TCHAR* Path; const TCHAR* Value; const TCHAR* Pack; };
	const FCase Cases[] = {
		{TEXT("camera.back_m"), TEXT("12"), TEXT("two")},
		{TEXT("camera.one:extra"), TEXT("3"), TEXT("one")},
		{TEXT("flight.climb_ms"), TEXT("25"), TEXT("game")},
	};
	for (const FCase& Case : Cases)
	{
		TestTrue(FString(Case.Path) + TEXT(" is listed"), Paths.Contains(Case.Path));
		CabContentTest::Same(*this, Case.Path, Content->TuningText(Case.Path).Get(TEXT("nothing")), Case.Value);
		CabContentTest::Same(*this, FString(Case.Path) + TEXT(", pack"), Content->TuningPack(Case.Path), Case.Pack);
	}
	for (const FString& Path : Paths)
	{
		if (!Content->TuningText(Path)) { AddError(Path + TEXT(" is listed, but has no value")); }
	}
	TestFalse(TEXT("The file's version is not a number of the game"), Paths.Contains(TEXT("version")));
	TestFalse(TEXT("No such number"), Content->TuningText(TEXT("camera.wings")).IsSet());
	TestTrue(TEXT("So no pack"), Content->TuningPack(TEXT("camera.wings")).IsEmpty());
	TestTrue(TEXT("What the player switched off"), Content->SwitchedOff() == TArray<FString>{TEXT("three")});

	const TSharedRef<const FCabContent> Old = FCabContent::Current();
	TArray<FString> Problems;
	TestTrue(TEXT("Read again"), FCabContent::Reload(Problems) && Problems.IsEmpty());
	TestTrue(TEXT("The game has new content"), &Old.Get() != &FCabContent::Current().Get() && FCabContent::Current()->IsReady());
	TestTrue(TEXT("The old one still works"), Old->TuningText(TEXT("flight.climb_ms")).IsSet());
	return true;
}

// "The player sets the order." Also which packs are found, and which are switched off by the player.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackFindTest, "CabChase.CabContent.FindsPacksInThePlayersOrder",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackFindTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Find"));
	for (const TCHAR* Name : {TEXT("d"), TEXT("b"), TEXT("a"), TEXT("c")})
	{
		Scratch.Pack(Name);
	}
	Scratch.Write(TEXT("."), TEXT("readme.txt"), TEXT("Not a pack"));

	TArray<FString> Got;
	for (const FString& Folder : FCabPackRules::FindFolders(Scratch.Root, {TEXT("c"), TEXT("gone"), TEXT("a")}, {TEXT("d")}))
	{
		TestTrue(Folder + TEXT(" is a full path"), FPaths::DirectoryExists(Folder));
		Got.Add(FPaths::GetCleanFilename(Folder));
	}
	CabContentTest::Same(*this, TEXT("The player's order, then new ones"), FString::Join(Got, TEXT(" ")), TEXT("c a b"));
	TestEqual(TEXT("No folder, no packs"), FCabPackRules::FindFolders(Scratch.Root / TEXT("nowhere"), {}, {}).Num(), 0);
	return true;
}

// pack.json lists "other packs it needs". One that lacks them cannot work, however long the chain.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackNeedsTest, "CabChase.CabContent.NeededPacksComeFirstOrItIsOff",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackNeedsTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Needs"));
	Scratch.Pack(TEXT("addon"), TEXT("[\"base\"]")); // Before the pack it needs, in the player's order
	Scratch.Write(TEXT("addon"), TEXT("cabs.csv"), TEXT("id,speed\nbase:kettle,6\n"));
	Scratch.Pack(TEXT("base"));
	Scratch.Write(TEXT("base"), TEXT("cabs.csv"), CabColumns + FString(TEXT("base:kettle,Kettle,5,5,5,5,5,2,3,4000,shop,5,2.0,2.0,4.0,,\n")));

	Scratch.Pack(TEXT("lonely"), TEXT("[\"not_here\"]"));
	Scratch.Pack(TEXT("after_lonely"), TEXT("[\"base\", \"lonely\"]"));
	Scratch.Pack(TEXT("broken"));
	Scratch.Write(TEXT("broken"), TEXT("tuning.json"), TEXT("{"));
	Scratch.Pack(TEXT("after_broken"), TEXT("[\"broken\"]"));
	Scratch.Pack(TEXT("self"), TEXT("[\"self\"]"));
	Scratch.Pack(TEXT("loop_a"), TEXT("[\"loop_b\"]"));
	Scratch.Pack(TEXT("loop_b"), TEXT("[\"loop_c\"]"));
	Scratch.Pack(TEXT("loop_c"), TEXT("[\"loop_a\"]"));
	Scratch.Pack(TEXT("after_loop"), TEXT("[\"loop_a\"]"));
	const TSharedRef<const FCabContent> Content = Scratch.Load();

	TestTrue(TEXT("The game is ready"), Content->IsReady());
	CabContentTest::IsOn(*this, *Content, TEXT("base"));
	CabContentTest::IsOn(*this, *Content, TEXT("addon"));
	const FCabCab* Cab = Content->Cab(TEXT("base:kettle"));
	TestEqual(TEXT("The one that needs the other wins"), Cab ? Cab->Speed : 0, 6);

	struct FCase { const TCHAR* Pack; ECabPackProblem Problem; const TCHAR* Id; };
	const FCase Cases[] = {
		{TEXT("lonely"), ECabPackProblem::MissingNeed, TEXT("not_here")},
		{TEXT("after_lonely"), ECabPackProblem::MissingNeed, TEXT("lonely")},
		{TEXT("after_broken"), ECabPackProblem::MissingNeed, TEXT("broken")},
		{TEXT("self"), ECabPackProblem::NeedsLoop, TEXT("self")},
		{TEXT("loop_a"), ECabPackProblem::NeedsLoop, TEXT("loop_b")},
		{TEXT("loop_b"), ECabPackProblem::NeedsLoop, TEXT("loop_c")},
		{TEXT("loop_c"), ECabPackProblem::NeedsLoop, TEXT("loop_a")},
		{TEXT("after_loop"), ECabPackProblem::MissingNeed, TEXT("loop_a")},
	};
	for (const FCase& Case : Cases)
	{
		CabContentTest::IsOff(*this, *Content, Case.Pack, Case.Problem, TEXT("pack.json"), Case.Id, FString::Printf(TEXT("The %s pack"), Case.Pack));
	}
	return true;
}

// "Data only, no code." Other files are left alone. Models in vehicles/ come in stage 3, so they do no harm now.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackIgnoredTest, "CabChase.CabContent.OtherFilesAreNotRead",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackIgnoredTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Ignored"));
	Scratch.Pack(TEXT("odd"));
	Scratch.Write(TEXT("odd"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 11}}"));
	// The last three look like data, but the game has no such files: not in this place, spelling or letter size
	TArray<FString> Others = {TEXT("run.sh"), TEXT("vehicles/car/vehicle.json"), TEXT("vehicles/car/build.py"),
		TEXT("assets.csv"), TEXT("tunning.json"), TEXT("Cabs.csv")};
	for (const FString& File : Others)
	{
		Scratch.Write(TEXT("odd"), File, TEXT("This is { not data"));
	}
	const TSharedRef<const FCabContent> Content = Scratch.Load();
	CabContentTest::IsOn(*this, *Content, TEXT("odd"));
	CabContentTest::Same(*this, TEXT("Its good file works"), Content->Tuning(TEXT("camera.back_m")), 11);
	if (const FCabPackReport* Pack = CabContentTest::Report(*this, *Content, TEXT("odd")))
	{
		TArray<FString> Got = Pack->Ignored;
		Got.Sort();
		Others.Sort();
		CabContentTest::Same(*this, TEXT("The player can see which"), FString::Join(Got, TEXT("\n")), FString::Join(Others, TEXT("\n")));
	}
	return true;
}

#endif
