#include "CabPackScratch.h"

#if WITH_DEV_AUTOMATION_TESTS

// Our own content, with no packs. Expected values are copied from the files in content/.

// Technical plan, "Data files": the game reads every file listed there. content/README.md, "Rules": text is UTF-8.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabContentEveryFileTest, "CabChase.CabContent.ReadsEveryDataFile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabContentEveryFileTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabPackScratch(TEXT("Own")).Load();
	TestTrue(TEXT("Ready"), Content->IsReady());
	for (const FString& Problem : Content->Problems())
	{
		AddError(Problem);
	}

	struct FCase { const TCHAR* Table; const TCHAR* Id; const TCHAR* Field; const TCHAR* Want; };
	const FCase Cases[] = {
		{TEXT("cabs"), TEXT("plumbers_special"), TEXT("name"), TEXT("Plumber's Special")},
		{TEXT("accessories"), TEXT("kickstart_coil"), TEXT("effects"), TEXT("stat_acceleration:+2; stat_speed:-1")},
		{TEXT("achievements"), TEXT("first_fare"), TEXT("rule"), TEXT("Finish mission 1")},
		{TEXT("controls"), TEXT("assist"), TEXT("name"), TEXT("Ask your passenger, or read a job")}, // A quoted comma
		{TEXT("text"), TEXT("accessory.kickstart_coil.catch"), TEXT("text"), TEXT("Speed \u22121")}, // Not plain ASCII
		{TEXT("script"), TEXT("M01_NANA_001"), TEXT("speaker"), TEXT("nana")},
		{TEXT("script"), TEXT("ANY_TICK_014"), TEXT("text"), TEXT("I shall list that as \"parking\".")}, // Quotes inside quotes
		{TEXT("script"), TEXT("NUM_FLOOR_0010"), TEXT("trigger"), TEXT("floor:10")},
		{TEXT("missions"), TEXT("M01"), TEXT("title"), TEXT("First Fare")},
		{TEXT("missions"), TEXT("M18"), TEXT("id"), TEXT("M18")},
		{TEXT("fares/fares"), TEXT("benny"), TEXT("name"), TEXT("Benny Two-Coats")},
		{TEXT("fares/help"), TEXT("posy"), TEXT("name"), TEXT("Posy")},
		{TEXT("fares/ordinary_passengers"), TEXT("commuter"), TEXT("name"), TEXT("Commuter")},
		{TEXT("jobs/templates"), TEXT("J01"), TEXT("title"), TEXT("Wrong Customer")},
		{TEXT("lessons/lessons"), TEXT("rubbish_chutes"), TEXT("id"), TEXT("rubbish_chutes")},
		{TEXT("records/records"), TEXT("lunchbox"), TEXT("name"), TEXT("A lunchbox")},
		{TEXT("radio/stations"), TEXT("halo_classical"), TEXT("host"), TEXT("perpetua")},
		{TEXT("billboards/billboard_only"), TEXT("krill"), TEXT("name"), TEXT("Krill! Krill! Krill!")},
		{TEXT("dell/looks"), TEXT("dell_1"), TEXT("name"), TEXT("Look 1")},
		{TEXT("music/tracks"), TEXT("mus_ledger_01"), TEXT("name"), TEXT("Opening Bell")},
		{TEXT("stills/sets"), TEXT("S01_hired"), TEXT("id"), TEXT("S01_hired")},
		{TEXT("prompts/prompts"), TEXT("steer"), TEXT("text"), TEXT("{steer} to steer.")},
		{TEXT("map/districts/districts"), TEXT("crown_terrace"), TEXT("name"), TEXT("Crown Terrace")},
		{TEXT("map/routes/points"), TEXT("halo_ring_e"), TEXT("layer"), TEXT("halo")},
		{TEXT("map/routes/lines"), TEXT("HAL_XX_L001"), TEXT("to"), TEXT("halo_junction_1")},
		{TEXT("map/freight_ways/ways"), TEXT("freight_glassline"), TEXT("name"), TEXT("High Freight")},
		{TEXT("map/places/places"), TEXT("last_call"), TEXT("name"), TEXT("Last Call Cabs, and the garage")},
	};
	for (const FCase& Case : Cases)
	{
		CabContentTest::SameField(*this, *Content, Case.Table, Case.Id, Case.Field, Case.Want);
	}

	// Values outside the lists
	const TSharedPtr<FJsonValue> Subtitle = Content->Value(TEXT("fares"), TEXT("subtitle_names.benny"));
	CabContentTest::Same(*this, TEXT("Name in subtitles"), Subtitle ? Subtitle->AsString() : FString(), TEXT("Benny"));
	TestFalse(TEXT("No such value"), Content->Value(TEXT("fares"), TEXT("subtitle_names.somebody_else")).IsValid());

	// game/README.md: this file only helps to make the game
	TestNull(TEXT("The asset list is not game data"), Content->Find(TEXT("assets"), TEXT("song_test")));
	// Technical plan: IDs never change. So a different letter size is a different ID
	TestNull(TEXT("m01 is not M01"), Content->Find(TEXT("missions"), TEXT("m01")));
	TestNull(TEXT("No such table"), Content->Find(TEXT("nothing"), TEXT("M01")));

	const TArray<const FCabItem*> Missions = Content->All(TEXT("missions"));
	if (TestEqual(TEXT("Missions"), Missions.Num(), 18))
	{
		CabContentTest::Same(*this, TEXT("In the order of the files"), Missions[0]->Id + Missions[17]->Id, TEXT("M01M18"));
		CabContentTest::Same(*this, TEXT("Whose it is"), Missions[0]->Pack, TEXT("game"));
		CabContentTest::Same(*this, TEXT("Where it is"), Missions[0]->File, TEXT("missions/M01.json"));
		CabContentTest::Same(*this, TEXT("A number in JSON"), Missions[0]->Number(TEXT("base_pay")), 400);
		TestFalse(TEXT("Words are not a number"), Missions[0]->Number(TEXT("title")).IsSet());
	}
	return true;
}

// Technical plan, principle 1: numbers and words live in data files. Step 2.1 needs these with their types.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabContentTypedTest, "CabChase.CabContent.GivesTuningTextCabsAndControls",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabContentTypedTest::RunTest(const FString&)
{
	using CabContentTest::Same;
	const TSharedRef<const FCabContent> Content = FCabPackScratch(TEXT("Typed")).Load();

	Same(*this, TEXT("Base top speed"), Content->Tuning(TEXT("flight.top_speed_kmh.base")), 160);
	Same(*this, TEXT("Stick dead zone"), Content->Tuning(TEXT("flight.stick_dead_zone")), 0.08);
	Same(*this, TEXT("Lost by a respray"), Content->Tuning(TEXT("id.respray")), -60);
	const TCHAR* NoNumber[] = {TEXT("flight.nothing"), TEXT("flight"), TEXT("Flight.stick_dead_zone"), TEXT("police.units.stopper.hits_to_disable"), TEXT("id.tracked_from"), TEXT("")};
	for (const TCHAR* Path : NoNumber)
	{
		TestFalse(FString::Printf(TEXT("\"%s\" is not a number"), Path), Content->Tuning(Path).IsSet());
	}
	const TOptional<bool> Waits = Content->TuningFlag(TEXT("jobs.story_mission_waits"));
	TestTrue(TEXT("Story missions wait"), Waits.IsSet() && Waits.GetValue());
	TestFalse(TEXT("A number is not yes or no"), Content->TuningFlag(TEXT("camera.back_m")).IsSet());
	TestTrue(TEXT("Heat levels"), Content->TuningList(TEXT("heat.levels")) == TArray<double>({20, 40, 60, 80, 100}));
	TestEqual(TEXT("Words are not a list of numbers"), Content->TuningList(TEXT("reputation.factions")).Num(), 0);

	const TOptional<FString> Goal = Content->Text(TEXT("goal.M01.pickup"));
	Same(*this, TEXT("A goal"), Goal.IsSet() ? Goal.GetValue() : FString(), TEXT("Pick up Benny"));
	TestFalse(TEXT("No such words"), Content->Text(TEXT("goal.M01.nothing")).IsSet());

	// Screens doc, "Words on the screen": blanks are filled in by the game
	TMap<FString, FString> Values;
	Values.Add(TEXT("name"), TEXT("{=costs.repaint}{place}"));
	Values.Add(TEXT("place"), TEXT("here"));
	Same(*this, TEXT("Filled once only, and unknown blanks stay"),
		Content->Fill(TEXT("{name}, {place}, {=costs.repaint}, {=flight.camera_nothing}, {=flight.brake_200_to_0_s}, {boost}"), Values),
		TEXT("{=costs.repaint}{place}, here, 150, {=flight.camera_nothing}, 2.5, {boost}"));

	TestEqual(TEXT("Cabs"), Content->Cabs().Num(), 7);
	if (const FCabCab* Cab = Content->Cab(TEXT("wasp")))
	{
		Same(*this, TEXT("Name"), Cab->Name, TEXT("Wasp"));
		TestTrue(TEXT("Stats"), Cab->Speed == 5 && Cab->Acceleration == 7 && Cab->Handling == 8 && Cab->Toughness == 2 && Cab->LowProfile == 4);
		TestTrue(TEXT("Slots, price and repairs"), Cab->SlotsStart == 2 && Cab->SlotsMax == 3 && Cab->Price == 5000 && Cab->RepairPerPercent == 6);
		TestTrue(TEXT("Size in metres"), Cab->WidthM == 1.5 && Cab->HeightM == 1.6 && Cab->LengthM == 4.4);
		Same(*this, TEXT("Unlock"), Cab->Unlock, TEXT("reputation:understory:40"));
		Same(*this, TEXT("Trait"), Cab->Trait, TEXT("narrow"));
	}
	else
	{
		AddError(TEXT("There is no Wasp"));
	}
	TestNull(TEXT("No such cab"), Content->Cab(TEXT("Wasp")));

	if (TestTrue(TEXT("There are controls"), Content->Controls().Num() > 0))
	{
		const FCabControl& First = Content->Controls()[0];
		Same(*this, TEXT("In the order of the file"), First.Id, TEXT("steer"));
		Same(*this, TEXT("On the gamepad"), First.GamepadHow + TEXT(" ") + First.Gamepad, TEXT("Push Left stick left or right"));
		Same(*this, TEXT("On the keyboard"), First.KeyboardHow + TEXT(" ") + First.Keyboard, TEXT("Press A or D"));
	}
	return true;
}

// game/README.md, "Data files": where the content is. Without it the game says so and does not crash.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabContentFoldersTest, "CabChase.CabContent.FindsItsFolderAndSaysIfItIsEmpty",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabContentFoldersTest::RunTest(const FString&)
{
	TestTrue(TEXT("Our content is there"), FPaths::FileExists(FCabContent::GameFolder() / TEXT("tuning.json")));
	TestFalse(TEXT("There is a place for packs"), FCabContent::PacksFolder().IsEmpty());

	FCabPackScratch Scratch(TEXT("Empty"));
	Scratch.Options.GameFolder = Scratch.Root / TEXT("empty");
	Scratch.Pack(TEXT("some_pack"));
	const TSharedRef<const FCabContent> Content = Scratch.Load();
	TestFalse(TEXT("Not ready"), Content->IsReady());
	TestTrue(TEXT("Says what is wrong"), Content->Problems().Num() > 0);
	TestFalse(TEXT("No numbers"), Content->Tuning(TEXT("camera.back_m")).IsSet());
	return true;
}

#endif
