#include "CabRadio.h"

#include "CabContent.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace { constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter; }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRadioDialTest, "CabChase.CabRadio.Dial", Flags)
bool FCabRadioDialTest::RunTest(const FString&)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabRadioDial All, Some;
	FString Problem;
	if (!FCabRadioDial::Read(*Content, [](const FString&) { return true; }, 3, All, Problem)) { AddError(Problem); return false; }
	TestEqual("Ten stations", All.Stations.Num(), 10);
	auto No = [&](const TCHAR* Id) { return All.Stations.IndexOfByPredicate([Id](const FCabRadioStation& One) { return One.Id == Id; }); };
	const int32 Halo = No(TEXT("halo_classical")), Noodle = No(TEXT("noodle_heights_88")), Tramline = No(TEXT("tramline")), Drip = No(TEXT("the_drip"));
	TestEqual("A song of one part of the story waits", All.Stations[Halo].Songs.Num(), 5);
	TestEqual("Clear in the middle", All.Signal(Noodle, 480), 1.0);
	TestEqual("Nothing above", All.Signal(Noodle, 700), 0.0);
	TestTrue("It crackles near the edge", All.Signal(Noodle, 310) > 0 && All.Signal(Noodle, 310) < 1);
	TestTrue("The top and the bottom of the city are no edges", All.Signal(Halo, 1000) == 1 && All.Signal(Drip, 0) == 1);
	for (int32 Floor = 0; Floor <= 1000; Floor += 10)
	{
		int32 Heard = 0;
		for (int32 i = 0; i < All.Stations.Num(); ++i) { Heard += All.Signal(i, Floor) > 0; }
		TestTrue("At least two everywhere", Heard >= 2);
		// Once round comes back to where it began, by way of off, and only past what is heard
		int32 At = FCabRadioDial::Off, Steps = 0;
		do { At = All.Step(At, 1, Floor); ++Steps; TestTrue("Only what is heard", At == FCabRadioDial::Off || All.Signal(At, Floor) > 0); } while (At != FCabRadioDial::Off && Steps < 20);
		TestEqual("Each of them once", Steps, Heard + 1);
		TestEqual("Back is the other way", All.Step(All.Step(FCabRadioDial::Off, 1, Floor), -1, Floor), int32(FCabRadioDial::Off));
	}
	All.Stations[Noodle].bEverywhere = true;
	TestTrue("With its booster one is clear everywhere, and the others are as before", All.Signal(Noodle, 5) == 1 && All.Signal(Noodle, 990) == 1 && All.Signal(Drip, 990) == 0);
	bool bChosen = false;
	for (int32 At = All.Step(FCabRadioDial::Off, 1, 990); At != FCabRadioDial::Off; At = All.Step(At, 1, 990)) { bChosen |= At == Noodle; }
	TestTrue("So it can be chosen there", bChosen);
	double AtS = 0, LaterS = 0;
	const int32 Song = All.SongAt(Tramline, 100, AtS), Later = All.SongAt(Tramline, 100 + All.Stations[Tramline].Length(), LaterS);
	TestTrue("Once through all of its songs it is there again", Song == Later && FMath::IsNearlyEqual(AtS, LaterS, 0.001));
	All.SongAt(Tramline, 101, LaterS);
	TestTrue("It goes on by itself", FMath::IsNearlyEqual(LaterS, AtS + 1, 0.001) || LaterS < 1);
	FCabRadioDial::Read(*Content, [](const FString& Id) { return Id == TEXT("mus_noodle_02"); }, 3, Some, Problem);
	TestTrue("Only stations with a finished song", Some.Stations.Num() == 1 && Some.Stations[0].Songs.Num() == 1);
	TestTrue("With no station there is only off", Some.Step(FCabRadioDial::Off, 1, 900) == FCabRadioDial::Off && Some.Clearest(900) == FCabRadioDial::Off && Some.Clearest(480) == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCabRadioSongTest, "CabChase.CabRadio.SongsCanBePlayed", Flags)
bool FCabRadioSongTest::RunTest(const FString&)
{
	FCabRadioDial Dial;
	FString Problem;
	if (!FCabRadioDial::Read(*FCabContent::Current(), [](const FString& Id) { return IFileManager::Get().FileExists(*UCabRadio::FileOf(Id)); }, 3, Dial, Problem)) { AddError(Problem); return false; }
	TestTrue("There are songs", Dial.Stations.Num() > 0);
	for (const FCabRadioStation& Station : Dial.Stations)
	{
		for (const FCabRadioSong& One : Station.Songs)
		{
			const TSharedPtr<FCabRadioReader> Song = FCabRadioReader::Open(UCabRadio::FileOf(One.Id), 60);
			if (!TestTrue(*FString::Printf(TEXT("%s opens"), *One.Id), Song.IsValid())) { continue; }
			TArray<int16> Second;
			Second.SetNumZeroed(FCabRadioReader::Rate * FCabRadioReader::Channels);
			TestTrue("It goes on after a minute", Song->Read(Second));
			int32 Most = 0;
			for (const int16 It : Second) { Most = FMath::Max(Most, FMath::Abs(int32(It))); }
			TestTrue(*FString::Printf(TEXT("%s can be heard"), *One.Id), Most > 500);
			const TSharedPtr<FCabRadioReader> End = FCabRadioReader::Open(UCabRadio::FileOf(One.Id), One.Seconds + 60);
			TestTrue("It ends", End.IsValid() && !End->Read(Second));
		}
	}
	TestFalse("What is not there does not play", FCabRadioReader::Open(UCabRadio::FileOf(TEXT("nothing")), 0).IsValid());
	return true;
}

#endif
