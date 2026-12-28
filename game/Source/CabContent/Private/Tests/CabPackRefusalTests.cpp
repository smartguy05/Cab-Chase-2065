#include "CabPackScratch.h"

#if WITH_DEV_AUTOMATION_TESTS

// Packs that are broken or hostile. Technical plan, "Packs: mods and extra content":
// "Every pack goes through the same checks as our own content. A broken pack is switched off with a plain
// message, and never stops the game from starting." The checks are those of content/check_data.py and
// content/map/check_map.py that matter to a pack.

using EProblem = ECabPackProblem;

// "A pack is a folder with a small pack.json (ID, name, version, author, game version, other packs it needs)."
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackFileTest, "CabChase.CabContent.RefusesABadPackFile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackFileTest::RunTest(const FString&)
{
	struct FCase { const TCHAR* Folder; const TCHAR* Body; EProblem Problem; const TCHAR* ShownName; };
	const FCase Cases[] = {
		{TEXT("none"), nullptr, EProblem::NoPackFile, TEXT("none")},
		{TEXT("cut_off"), TEXT(R"({"id": "cut_off", "name")"), EProblem::BadPackFile, TEXT("cut_off")},
		{TEXT("a_list"), TEXT(R"(["a_list"])"), EProblem::BadPackFile, TEXT("a_list")},
		{TEXT("no_version"), TEXT(R"({"id": "no_version", "name": "A", "author": "B", "game_version": "0.10", "needs": []})"), EProblem::BadPackFile, TEXT("A")},
		{TEXT("odd_needs"), TEXT(R"({"id": "odd_needs", "name": "A", "version": "1", "author": "B", "game_version": "0.10", "needs": "base"})"), EProblem::BadPackFile, TEXT("A")},
		// Its name would be shown on a screen, where < and > can mean a picture or a colour
		{TEXT("marks"), TEXT(R"({"id": "marks", "name": "<b>A", "version": "1", "author": "B", "game_version": "0.10", "needs": []})"), EProblem::BadPackFile, TEXT("marks")},
		{TEXT("capitals"), TEXT(R"({"id": "Capitals", "name": "A", "version": "1", "author": "B", "game_version": "0.10", "needs": []})"), EProblem::BadPackId, TEXT("A")},
		{TEXT("climber"), TEXT(R"({"id": "../climber", "name": "A", "version": "1", "author": "B", "game_version": "0.10", "needs": []})"), EProblem::BadPackId, TEXT("A")},
		{TEXT("not_ours"), TEXT(R"({"id": "game", "name": "A", "version": "1", "author": "B", "game_version": "0.10", "needs": []})"), EProblem::BadPackId, TEXT("A")},
		{TEXT("too_new"), TEXT(R"({"id": "too_new", "name": "A", "version": "1", "author": "B", "game_version": "0.11", "needs": []})"), EProblem::GameVersion, TEXT("A")},
	};
	FCabPackScratch Scratch(TEXT("PackFile"));
	for (const FCase& Case : Cases)
	{
		Scratch.Write(Case.Folder, TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 99}}"));
		if (Case.Body)
		{
			Scratch.Write(Case.Folder, TEXT("pack.json"), Case.Body);
		}
		Scratch.Add(Case.Folder);
	}
	// Two folders with one ID, such as a copy. The first stays
	const TCHAR* Twin = TEXT(R"({"id": "twin", "name": "Twin", "version": "1", "author": "B", "game_version": "0.9", "needs": []})");
	Scratch.Write(TEXT("twin"), TEXT("pack.json"), Twin);
	Scratch.Add(TEXT("twin"));
	Scratch.Write(TEXT("twin_copy"), TEXT("pack.json"), Twin);
	Scratch.Add(TEXT("twin_copy"));

	const TSharedRef<const FCabContent> Content = Scratch.Load();
	TestTrue(TEXT("The game is ready"), Content->IsReady());
	for (const FCase& Case : Cases)
	{
		CabContentTest::IsOff(*this, *Content, Case.Folder, Case.Problem, Case.Body ? TEXT("pack.json") : TEXT(""), TEXT(""), Case.ShownName);
	}
	CabContentTest::IsOn(*this, *Content, TEXT("twin"));
	CabContentTest::IsOff(*this, *Content, TEXT("twin_copy"), EProblem::SamePackId, TEXT("pack.json"), TEXT("twin"), TEXT("Twin"));
	CabContentTest::Same(*this, TEXT("None of them changed anything"), Content->Tuning(TEXT("camera.back_m")), 11);
	return true;
}

// pack.json gives a "game version". A pack for an older game still works, because IDs never change.
// "Files outside its folder": a path from a pack never leads out of it, on Linux or Windows.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackRulesTest, "CabChase.CabContent.ComparesVersionsAndKeepsPathsInside",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackRulesTest::RunTest(const FString&)
{
	struct FVersion { const TCHAR* Pack; const TCHAR* Game; bool bWorks; };
	const FVersion Versions[] = {
		{TEXT("0.10"), TEXT("0.10"), true}, {TEXT("0.9"), TEXT("0.10"), true}, {TEXT("0.10"), TEXT("0.10.1"), true}, {TEXT("0.10.0"), TEXT("0.10"), true},
		{TEXT("0.11"), TEXT("0.10"), false}, {TEXT("1"), TEXT("0.10"), false}, {TEXT("0.10.1"), TEXT("0.10"), false},
		{TEXT(""), TEXT("0.10"), false}, {TEXT("soon"), TEXT("0.10"), false}, {TEXT("0..1"), TEXT("0.10"), false}, {TEXT("-1"), TEXT("0.10"), false},
		{TEXT("99999999999999999999"), TEXT("0.10"), false}, // Too big for a number, so it must not wrap round to a small one
	};
	for (const FVersion& Case : Versions)
	{
		TestEqual(FString::Printf(TEXT("A pack for \"%s\" in game %s"), Case.Pack, Case.Game), FCabPackRules::WorksWith(Case.Pack, Case.Game), Case.bWorks);
	}

	struct FPath { const TCHAR* Path; bool bInside; };
	const FPath Paths[] = {
		{TEXT("tuning.json"), true}, {TEXT("missions/M03.json"), true}, {TEXT("missions/a..b.json"), true},
		{TEXT(""), false}, {TEXT(".."), false}, {TEXT("../other/tuning.json"), false}, {TEXT("missions/../../other.json"), false}, {TEXT("missions/../tuning.json"), false},
		{TEXT("..\\other\\tuning.json"), false}, {TEXT("missions\\M03.json"), false}, {TEXT("/etc/passwd"), false}, {TEXT("C:/Windows/win.ini"), false}, {TEXT("C:win.ini"), false},
		{TEXT("\\\\server\\share"), false}, {TEXT("//server/share"), false}, {TEXT("missions//M03.json"), false}, {TEXT("./tuning.json"), false},
	};
	for (const FPath& Case : Paths)
	{
		TestEqual(FString::Printf(TEXT("\"%s\" stays inside"), Case.Path), FCabPackRules::StaysInside(Case.Path), Case.bInside);
	}
	return true;
}

// "Plain JSON or CSV text", "Text is UTF-8", and a stranger's pack must not hang or crash the game.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackReadTest, "CabChase.CabContent.RefusesFilesItCannotRead",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackReadTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Read"));
	Scratch.WriteBytes(TEXT("empty_file"), TEXT("tuning.json"), {});
	Scratch.WriteBytes(TEXT("not_utf8"), TEXT("cabs.csv"), {'i', 'd', ',', 'n', 'a', 'm', 'e', '\n', 'w', 'a', 's', 'p', ',', 0xFF, 0xC0, '\n'});
	TArray<uint8> Huge; // Whole, good JSON, but one byte too long
	Huge.Init(' ', (int32)FCabPackLimits().MaxFileBytes + 1);
	Huge[0] = '{';
	Huge[1] = '}';
	Scratch.WriteBytes(TEXT("huge_file"), TEXT("tuning.json"), Huge);

	const FString None;
	CabContentTest::AllRefused(*this, Scratch, {
		{TEXT("empty_file"), TEXT("tuning.json"), None, EProblem::BadFile, TEXT("")},
		{TEXT("not_utf8"), TEXT("cabs.csv"), None, EProblem::BadFile, TEXT("")},
		{TEXT("huge_file"), TEXT("tuning.json"), None, EProblem::TooBig, TEXT("")},
		{TEXT("deep"), TEXT("tuning.json"), TEXT("{\"flight\": ") + FString::ChrN(100000, '['), EProblem::TooBig, TEXT("")},
		{TEXT("cut_off"), TEXT("fares.json"), TEXT("{\"fares\": [{\"id\": \"benny\""), EProblem::BadFile, TEXT("")},
		{TEXT("two_in_one"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 12}} {}"), EProblem::BadFile, TEXT("")},
		{TEXT("a_list"), TEXT("tuning.json"), TEXT("[1]"), EProblem::BadFile, TEXT("")},
		{TEXT("open_quote"), TEXT("cabs.csv"), TEXT("id,name\nwasp,\"Wasp\n"), EProblem::BadFile, TEXT("")},
		{TEXT("extra_cell"), TEXT("cabs.csv"), TEXT("id,name\nwasp,Wasp,7\n"), EProblem::BadFile, TEXT("")},
		{TEXT("no_id_column"), TEXT("cabs.csv"), TEXT("name\nWasp\n"), EProblem::BadFile, TEXT("")},
		{TEXT("column_twice"), TEXT("cabs.csv"), TEXT("id,speed,speed\nwasp,6,7\n"), EProblem::BadFile, TEXT("")},
		{TEXT("odd_column"), TEXT("cabs.csv"), TEXT("id,sped\nwasp,6\n"), EProblem::UnknownField, TEXT("")},
	});
	return true;
}

// The same danger from many files instead of one big one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackLimitsTest, "CabChase.CabContent.RefusesTooManyFilesOrBytes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackLimitsTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Limits"));
	Scratch.Options.Limits.MaxFiles = 2;
	Scratch.Options.Limits.MaxAllFiles = 5;
	Scratch.Options.Limits.MaxTotalBytes = 1000;
	const FString Filler = FString::ChrN(990, ' '); // Under the limit by itself, but not with the other file
	for (const TCHAR* Name : {TEXT("many"), TEXT("heavy"), TEXT("crowded"), TEXT("fine")})
	{
		Scratch.Pack(Name);
		Scratch.Write(Name, TEXT("cabs.csv"), TEXT("id,speed\nwasp,6\n"));
	}
	Scratch.Write(TEXT("many"), TEXT("text.csv"), TEXT("id,text\ngoal.M01.pickup,Collect Benny\n"));
	Scratch.Write(TEXT("many"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 12}}"));
	Scratch.Write(TEXT("heavy"), TEXT("tuning.json"), TEXT("{}") + Filler);
	for (int32 At = 0; At < 4; ++At)
	{
		Scratch.Write(TEXT("crowded"), FString::Printf(TEXT("models/%d.glb"), At), TEXT("x"));
	}
	Scratch.Write(TEXT("fine"), TEXT("model.glb"), Filler + Filler); // Not data, so it does not count
	const TSharedRef<const FCabContent> Content = Scratch.Load();

	TestTrue(TEXT("The limits are for packs, not for the game"), Content->IsReady());
	CabContentTest::IsOn(*this, *Content, TEXT("fine"));
	for (const TCHAR* Name : {TEXT("many"), TEXT("heavy"), TEXT("crowded")})
	{
		// Which file is one too many depends on the order they are read in
		if (const FCabPackReport* Pack = CabContentTest::Report(*this, *Content, Name))
		{
			TestFalse(FString(Name) + TEXT(" is off"), Pack->bOn);
			TestEqual(FString(Name) + TEXT(", problem"), (int32)Pack->Problem, (int32)EProblem::TooBig);
		}
	}
	return true;
}

// A pack within every limit must not keep the game from starting. If each line of script looked through every step again,
// the largest pack would take an hour. These are smaller, and the time is generous, so only that kind of mistake is caught.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackSlowTest, "CabChase.CabContent.ALargePackIsCheckedInTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackSlowTest::RunTest(const FString&)
{
	constexpr int32 Many = 10000;
	const TCHAR* Night = TEXT("missions/night.json");
	const TCHAR* Lines = TEXT("script/night.csv");
	FString Steps, Script = TEXT("id,speaker,step,trigger,text,direction\n"), Factions;
	for (int32 At = 0; At < Many; ++At)
	{
		Steps += FString::Printf(TEXT("{\"id\": \"s%d\", \"type\": \"reach\", \"place\": \"last_call\", \"options\": {\"o%d\": \"last_call\"}}, {\"id\": \"d%d\", \"type\": \"dropoff\", \"place\": \"last_call\", \"only_if\": \"o%d\"}, "), At, At, At, At);
		Script += FString::Printf(TEXT("PACK:l%d,nana,s%d,start:if:o%d,Go on.,Dry\n"), At, At, At);
		Factions += FString::Printf(TEXT(", \"f%d\""), At);
	}
	Script += TEXT("PACK:last,nana,nowhere,start,Go on.,Dry\n");
	Steps += TEXT("{\"id\": \"dropoff\", \"type\": \"dropoff\", \"place\": \"bennys_flat\", \"checkpoint\": true}");
	const TCHAR* Columns = TEXT("id,name,speed,acceleration,handling,toughness,low_profile,slots_start,slots_max,price,unlock,repair_per_percent,width_m,height_m,length_m,trait,trait_values\n");
	FString Cabs = Columns;
	for (int32 At = 0; At < Many; ++At)
	{
		Cabs += FString::Printf(TEXT("factions:c%d,Kettle,5,5,5,5,5,2,3,4000,reputation:f%d:40,5,2.0,2.0,4.0,,\n"), At, Many - 1);
	}

	FCabPackScratch Scratch(TEXT("Slow"));
	Scratch.Pack(TEXT("steps"));
	Scratch.Write(TEXT("steps"), TEXT("tuning.json"), TEXT("{\"pay\": {\"missions\": {\"steps:night\": 500}}}"));
	Scratch.Write(TEXT("steps"), Night, FString(TEXT("{\"id\": \"steps:night\", \"title\": \"Night\", \"fare\": \"benny\", \"base_pay\": 500, \"target_time_s\": 200, "))
		+ TEXT("\"start\": {\"place\": \"last_call\", \"heat\": 0, \"id\": 0, \"time_of_day\": \"22:00\", \"weather\": \"clear\"}, \"track_id\": true, \"steps\": [")
		+ Steps + TEXT("], \"fail_if\": [\"busted\"], \"unlocks\": []}"));
	Scratch.Write(TEXT("steps"), Lines, Script.Replace(TEXT("PACK"), TEXT("steps")));
	Scratch.Pack(TEXT("factions"));
	Scratch.Write(TEXT("factions"), TEXT("tuning.json"), TEXT("{\"reputation\": {\"factions\": [\"velvet_table\", \"brass_choir\", \"understory\", \"lowtide\"") + Factions + TEXT("]}}"));
	Scratch.Write(TEXT("factions"), TEXT("cabs.csv"), Cabs);

	const double Began = FPlatformTime::Seconds();
	const TSharedRef<const FCabContent> Content = Scratch.Load();
	const double Took = FPlatformTime::Seconds() - Began;
	AddInfo(FString::Printf(TEXT("Both packs took %.1f seconds"), Took));
	TestTrue(FString::Printf(TEXT("%.1f seconds is soon enough"), Took), Took < 10);
	// Every line but the last is good, so all of them were looked at
	CabContentTest::IsOff(*this, *Content, TEXT("steps"), EProblem::BadReference, Lines, TEXT("steps:last"), TEXT("The steps pack"));
	CabContentTest::IsOn(*this, *Content, TEXT("factions"));
	return true;
}

// "Data only", and only its own data: a link could make the game read any file of the player's.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackLinksTest, "CabChase.CabContent.RefusesLinksOutOfThePack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackLinksTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Links"));
	Scratch.Write(TEXT("outside"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 12}}"));
	Scratch.Write(TEXT("outside"), TEXT("M01.json"), TEXT("{\"id\": \"M01\", \"title\": \"Stolen\"}"));
	const bool bLinks = Scratch.Link(TEXT("outside/tuning.json"), TEXT("link_to_file/tuning.json"))
		&& Scratch.Link(TEXT("outside"), TEXT("link_to_folder/missions"))
		&& Scratch.Link(TEXT("outside/nothing.json"), TEXT("link_to_nothing/tuning.json"));
	if (!bLinks)
	{
		AddWarning(TEXT("Not tested: this test cannot make links on this system"));
		return true;
	}
	CabContentTest::AllRefused(*this, Scratch, {
		{TEXT("link_to_file"), TEXT("tuning.json"), FString(), EProblem::OutsideFolder, TEXT("")},
		{TEXT("link_to_folder"), TEXT("missions"), FString(), EProblem::OutsideFolder, TEXT("")},
		{TEXT("link_to_nothing"), TEXT("tuning.json"), FString(), EProblem::OutsideFolder, TEXT("")},
	});
	return true;
}

// "A change names an existing ID", and new "IDs begin with the pack's ID".
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackIdsTest, "CabChase.CabContent.RefusesBadIds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackIdsTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Ids"));
	CabContentTest::AllRefused(*this, Scratch, {
		{TEXT("misspelled"), TEXT("cabs.csv"), TEXT("id,speed\nwaps,6\n"), EProblem::UnknownId, TEXT("waps")},
		{TEXT("letter_size"), TEXT("cabs.csv"), TEXT("id,speed\nWasp,6\n"), EProblem::UnknownId, TEXT("Wasp")},
		{TEXT("no_prefix"), TEXT("map/places.json"), TEXT(R"({"places": [{"id": "tea_stall", "name": "Tea stall", "kind": "stop", "layer": "middles", "district": "noodle_heights", "x": -600, "y": -500, "floor": 460}]})"), EProblem::UnknownId, TEXT("tea_stall")},
		{TEXT("wrong_prefix"), TEXT("cabs.csv"), TEXT("id,speed\nsomebody:wasp,6\n"), EProblem::UnknownId, TEXT("somebody:wasp")},
		{TEXT("no_such_number"), TEXT("tuning.json"), TEXT(R"({"flight": {"boost": {"secs": 4}}})"), EProblem::UnknownId, TEXT("flight.boost.secs")},
		{TEXT("nothing_after"), TEXT("cabs.csv"), TEXT("id,speed\nnothing_after:,6\n"), EProblem::BadId, TEXT("nothing_after:")},
		{TEXT("climbs_out"), TEXT("cabs.csv"), TEXT("id,speed\nclimbs_out:../../wasp,6\n"), EProblem::BadId, TEXT("climbs_out:../../wasp")},
		{TEXT("wrong_file"), TEXT("missions/M03.json"), TEXT(R"({"id": "M04", "title": "Moved"})"), EProblem::BadId, TEXT("M04")},
		{TEXT("twice"), TEXT("cabs.csv"), TEXT("id,speed\nwasp,6\nbrick,5\nwasp,7\n"), EProblem::RepeatedId, TEXT("wasp")},
		{TEXT("half_a_cab"), TEXT("cabs.csv"), TEXT("id,name\nhalf_a_cab:van,Van\n"), EProblem::MissingField, TEXT("half_a_cab:van")},
	});
	return true;
}

// Technical plan, "Rules": the check "reports missing IDs, broken links between files and numbers out of range".
// Stats are 1 to 10 (cabs and garage doc). The rules for tuning numbers are in CabContent.h.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackValuesTest, "CabChase.CabContent.RefusesWrongTypesAndNumbersOutOfRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackValuesTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("Values"));
	CabContentTest::AllRefused(*this, Scratch, {
		{TEXT("words"), TEXT("tuning.json"), TEXT(R"({"camera": {"back_m": "far"}})"), EProblem::WrongType, TEXT("camera.back_m")},
		{TEXT("nothing"), TEXT("tuning.json"), TEXT(R"({"camera": {"back_m": null}})"), EProblem::WrongType, TEXT("camera.back_m")},
		{TEXT("group"), TEXT("tuning.json"), TEXT(R"({"camera": 5})"), EProblem::WrongType, TEXT("camera")},
		{TEXT("not_yes_or_no"), TEXT("tuning.json"), TEXT(R"({"jobs": {"story_mission_waits": 1}})"), EProblem::WrongType, TEXT("jobs.story_mission_waits")},
		{TEXT("in_a_list"), TEXT("tuning.json"), TEXT(R"({"heat": {"levels": [20, 40, "60", 80, 100]}})"), EProblem::WrongType, TEXT("heat.levels")},
		{TEXT("half_a_point"), TEXT("cabs.csv"), TEXT("id,speed\nwasp,5.5\n"), EProblem::WrongType, TEXT("wasp")},
		{TEXT("title"), TEXT("missions/M03.json"), TEXT(R"({"id": "M03", "title": 3})"), EProblem::WrongType, TEXT("M03")},
		{TEXT("effect"), TEXT("accessories.csv"), TEXT("id,effects\nkickstart_coil,stat_speed:lots\n"), EProblem::WrongType, TEXT("kickstart_coil")},

		{TEXT("no_speed"), TEXT("cabs.csv"), TEXT("id,speed\nwasp,0\n"), EProblem::OutOfRange, TEXT("wasp")},
		{TEXT("too_fast"), TEXT("cabs.csv"), TEXT("id,speed\nwasp,11\n"), EProblem::OutOfRange, TEXT("wasp")},
		{TEXT("no_width"), TEXT("cabs.csv"), TEXT("id,width_m\nwasp,0\n"), EProblem::OutOfRange, TEXT("wasp")},
		{TEXT("pays_you"), TEXT("cabs.csv"), TEXT("id,price\nwasp,-1\n"), EProblem::OutOfRange, TEXT("wasp")},
		{TEXT("slots"), TEXT("cabs.csv"), TEXT("id,slots_start\nwasp,4\n"), EProblem::OutOfRange, TEXT("wasp")},
		{TEXT("trusted"), TEXT("cabs.csv"), TEXT("id,unlock\nwasp,reputation:understory:101\n"), EProblem::OutOfRange, TEXT("wasp")},
		{TEXT("backwards"), TEXT("tuning.json"), TEXT(R"({"flight": {"top_speed_kmh": {"base": -160}}})"), EProblem::OutOfRange, TEXT("flight.top_speed_kmh.base")},
		{TEXT("other_way"), TEXT("tuning.json"), TEXT(R"({"id": {"respray": 60}})"), EProblem::OutOfRange, TEXT("id.respray")},
		{TEXT("no_steps"), TEXT("tuning.json"), TEXT(R"({"flight": {"steps_per_second": 0}})"), EProblem::OutOfRange, TEXT("flight.steps_per_second")},
		{TEXT("no_day"), TEXT("tuning.json"), TEXT(R"({"time": {"day_minutes": 0}})"), EProblem::OutOfRange, TEXT("time.day_minutes")},
		{TEXT("endless"), TEXT("tuning.json"), TEXT(R"({"camera": {"back_m": 1e999}})"), EProblem::OutOfRange, TEXT("camera.back_m")},
		{TEXT("enormous"), TEXT("tuning.json"), TEXT(R"({"camera": {"back_m": 1000001}})"), EProblem::OutOfRange, TEXT("camera.back_m")},
		{TEXT("short_list"), TEXT("tuning.json"), TEXT(R"({"escape": {"search_s": [20, 30]}})"), EProblem::OutOfRange, TEXT("escape.search_s")},
		{TEXT("out_of_town"), TEXT("map/places.json"), TEXT(R"({"places": [{"id": "last_call", "x": 2501}]})"), EProblem::OutOfRange, TEXT("last_call")},
		{TEXT("wrong_layer"), TEXT("map/places.json"), TEXT(R"({"places": [{"id": "last_call", "floor": 601}]})"), EProblem::OutOfRange, TEXT("last_call")},
		{TEXT("short_line"), TEXT("map/routes.json"), TEXT(R"({"lines": [{"id": "HAL_XX_L001", "length_m": 1}]})"), EProblem::OutOfRange, TEXT("HAL_XX_L001")},
	});
	return true;
}

// The same line: "broken links between files". Each of these would leave the game looking for something that is not there.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackReferencesTest, "CabChase.CabContent.RefusesLinksToNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackReferencesTest::RunTest(const FString&)
{
	FCabPackScratch Scratch(TEXT("References"));
	// A new mission that is good, but for its steps
	auto Mission = [&Scratch](const TCHAR* Pack, const TCHAR* Steps)
	{
		Scratch.Write(Pack, TEXT("tuning.json"), FString::Printf(TEXT("{\"pay\": {\"missions\": {\"%s:night\": 500}}}"), Pack));
		return FString::Printf(TEXT("{\"id\": \"%s:night\", \"title\": \"Night\", \"fare\": \"benny\", \"base_pay\": 500, \"target_time_s\": 200, ")
			TEXT("\"start\": {\"place\": \"last_call\", \"heat\": 0, \"id\": 0, \"time_of_day\": \"22:00\", \"weather\": \"clear\"}, \"track_id\": true, ")
			TEXT("\"steps\": [%s], \"fail_if\": [\"busted\"], \"unlocks\": []}"), Pack, Steps);
	};
	const TCHAR* Night = TEXT("missions/night.json");
	const TCHAR* End = TEXT("{\"id\": \"dropoff\", \"type\": \"dropoff\", \"place\": \"bennys_flat\", \"checkpoint\": true}");

	CabContentTest::AllRefused(*this, Scratch, {
		{TEXT("no_place"), Night, Mission(TEXT("no_place"), *(FString(TEXT("{\"id\": \"go\", \"type\": \"reach\", \"place\": \"nowhere\"}, ")) + End)), EProblem::BadReference, TEXT("no_place:night")},
		{TEXT("no_step"), Night, Mission(TEXT("no_step"), *(FString(TEXT("{\"id\": \"go\", \"type\": \"teleport\", \"place\": \"last_call\"}, ")) + End)), EProblem::BadReference, TEXT("no_step:night")},
		{TEXT("no_unit"), Night, Mission(TEXT("no_unit"), *(FString(TEXT("{\"id\": \"go\", \"type\": \"reach\", \"place\": \"last_call\", \"police\": {\"tank\": 1}}, ")) + End)), EProblem::BadReference, TEXT("no_unit:night")},
		{TEXT("no_end"), Night, Mission(TEXT("no_end"), TEXT("{\"id\": \"go\", \"type\": \"reach\", \"place\": \"last_call\", \"checkpoint\": true}")), EProblem::BadMission, TEXT("no_end:night")},

		{TEXT("fare"), TEXT("missions/M01.json"), TEXT(R"({"id": "M01", "fare": "bob"})"), EProblem::BadReference, TEXT("M01")},
		{TEXT("mission"), TEXT("cabs.csv"), TEXT("id,unlock\nwasp,mission:M99\n"), EProblem::BadReference, TEXT("wasp")},
		{TEXT("faction"), TEXT("cabs.csv"), TEXT("id,unlock\nwasp,reputation:pirates:40\n"), EProblem::BadReference, TEXT("wasp")},
		{TEXT("trait"), TEXT("cabs.csv"), TEXT("id,trait\nwasp,time_travel\n"), EProblem::BadReference, TEXT("wasp")}, // Making vehicles doc: a pack cannot add a new trait
		{TEXT("effect"), TEXT("accessories.csv"), TEXT("id,effects\nkickstart_coil,stat_cool:+2\n"), EProblem::BadReference, TEXT("kickstart_coil")},
		{TEXT("mood"), TEXT("fares.json"), TEXT(R"({"fares": [{"id": "benny", "mood_multipliers": {"sneeze": 2}}]})"), EProblem::BadReference, TEXT("benny")},
		{TEXT("job"), TEXT("jobs.json"), TEXT(R"({"templates": [{"id": "J01", "to": ["nowhere"]}]})"), EProblem::BadReference, TEXT("J01")},
		{TEXT("song"), TEXT("radio.json"), TEXT(R"({"stations": [{"id": "halo_classical", "songs": ["mus_halo_test", "mus_halo_02", "mus_halo_03", "mus_halo_04", "mus_halo_05", "mus_nothing"]}]})"), EProblem::BadReference, TEXT("halo_classical")},
		{TEXT("line_end"), TEXT("map/routes.json"), TEXT(R"({"lines": [{"id": "HAL_XX_L001", "to": "nowhere"}]})"), EProblem::BadReference, TEXT("HAL_XX_L001")},
		{TEXT("speaker"), TEXT("script/M01.csv"), TEXT("id,speaker\nM01_NANA_001,bob\n"), EProblem::BadReference, TEXT("M01_NANA_001")},
		{TEXT("step"), TEXT("script/M01.csv"), TEXT("id,step\nM01_NANA_001,nowhere\n"), EProblem::BadReference, TEXT("M01_NANA_001")},
		{TEXT("trigger"), TEXT("script/M01.csv"), TEXT("id,trigger\nM01_NANA_001,whenever\n"), EProblem::BadReference, TEXT("M01_NANA_001")},
	});
	return true;
}

// check_data.py: a line of script is at most 160 characters and a goal 64, because longer ones do not fit the screen.
// Marks would show in subtitles, and could mean something to Unreal's own text.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabPackWordsTest, "CabChase.CabContent.RefusesWordsThatDoNotFitTheScreen",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FCabPackWordsTest::RunTest(const FString&)
{
	const TCHAR* Script = TEXT("script/M01.csv");
	const TCHAR* Line = TEXT("M01_NANA_001");
	const TCHAR* Goal = TEXT("goal.M01.pickup");
	const FString LineIs = TEXT("id,text\nM01_NANA_001,");
	const FString GoalIs = TEXT("id,text\ngoal.M01.pickup,");
	FCabPackScratch Scratch(TEXT("Words"));

	Scratch.Pack(TEXT("just_fits"));
	Scratch.Write(TEXT("just_fits"), Script, TEXT("id,text\nM01_DELL_001,") + FString::ChrN(160, 'a') + TEXT("\n"));
	Scratch.Write(TEXT("just_fits"), TEXT("text.csv"), TEXT("id,text\ngoal.M01.stall,") + FString::ChrN(64, 'a') + TEXT("\n"));
	const TSharedRef<const FCabContent> Fits = Scratch.Load();
	CabContentTest::IsOn(*this, *Fits, TEXT("just_fits"));
	Scratch.Options.PackFolders.Reset();

	CabContentTest::AllRefused(*this, Scratch, {
		{TEXT("long_line"), Script, LineIs + FString::ChrN(161, 'a') + TEXT("\n"), EProblem::BadText, Line},
		{TEXT("long_goal"), TEXT("text.csv"), GoalIs + FString::ChrN(65, 'a') + TEXT("\n"), EProblem::BadText, Goal},
		{TEXT("marks"), Script, LineIs + TEXT("<img src=x>\n"), EProblem::BadText, Line},
		{TEXT("stars"), TEXT("text.csv"), GoalIs + TEXT("*Go*\n"), EProblem::BadText, Goal},
		{TEXT("only_spaces"), Script, LineIs + TEXT("\"   \"\n"), EProblem::BadText, Line},
		{TEXT("blank"), TEXT("text.csv"), GoalIs + TEXT("Find {treasure}\n"), EProblem::BadText, Goal},
		{TEXT("number"), TEXT("text.csv"), GoalIs + TEXT("Pay {=costs.nothing}\n"), EProblem::BadText, Goal},
	});
	return true;
}

#endif
