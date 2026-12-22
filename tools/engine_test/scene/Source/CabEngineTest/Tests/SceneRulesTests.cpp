#include "../SceneRules.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dom/JsonObject.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace CabSceneChecks
{
	using namespace CabTest;

	FString SettingsPath() { return FPaths::ProjectConfigDir() / TEXT("scene.json"); }

	struct FLoaded
	{
		FSettings Settings;
		FSceneSettings Scene;
		FString Error;
		bool bGood;

		FLoaded() { bGood = LoadSettings(SettingsPath(), Settings, Error) && LoadSceneSettings(SettingsPath(), Scene, Error); }

		bool Read(const TCHAR* Line, FRunOptions& Out)
		{
			Error.Reset();
			return ReadRunOptions(Line, Settings, Scene, Out, Error);
		}
	};

	TSharedPtr<FJsonObject> ReadJson(const FString& Path)
	{
		FString Text;
		TSharedPtr<FJsonObject> Json;
		if (FFileHelper::LoadFileToString(Text, *Path))
		{
			FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json);
		}
		return Json;
	}

	FString WriteTemporary(const TSharedPtr<FJsonObject>& Json)
	{
		FString Text;
		FJsonSerializer::Serialize(Json.ToSharedRef(), TJsonWriterFactory<>::Create(&Text));
		const FString Path = FPaths::ProjectIntermediateDir() / TEXT("SceneRulesTest.json");
		FFileHelper::SaveStringToFile(Text, *Path);
		return Path;
	}
}

using namespace CabSceneChecks;

#define SCENE_TEST(Class, Name) IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "CabTest.Scene." Name, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

SCENE_TEST(FCabSceneSettingsLoad, "Settings.LoadsTheProjectFile")
bool FCabSceneSettingsLoad::RunTest(const FString&)
{
	const FLoaded L;
	TestTrue(TEXT("loads"), L.bGood);
	TestEqual(TEXT("no error"), L.Error, FString());
	TestEqual(TEXT("textures"), L.Scene.TexturePixels, 2048);
	TestTrue(TEXT("at least 48 tower pieces"), L.Scene.TowerLayers * L.Settings.TowerVariants >= 48);
	return true;
}

SCENE_TEST(FCabSceneSettingsBad, "Settings.BadValuesNameTheKey")
bool FCabSceneSettingsBad::RunTest(const FString&)
{
	const TCHAR* Keys[] = {TEXT("tower_layers"), TEXT("texture_px"), TEXT("settle_s"), TEXT("start_timeout_s"), TEXT("full_blocks_per_frame"),
		TEXT("simple_blocks_per_frame"), TEXT("outline_group_blocks"), TEXT("busy_record_s"), TEXT("split_record_s"), TEXT("sun_turn_deg_per_s")};
	for (const TCHAR* Key : Keys)
	{
		for (int32 Case = 0; Case < 3; ++Case)
		{
			const TSharedPtr<FJsonObject> Json = ReadJson(SettingsPath());
			if (Case == 0) { Json->RemoveField(Key); }
			if (Case == 1) { Json->SetStringField(Key, TEXT("5")); }
			if (Case == 2) { Json->SetNumberField(Key, -1); }
			FSceneSettings Scene;
			FString Error;
			TestFalse(FString::Printf(TEXT("%s case %d fails"), Key, Case), LoadSceneSettings(WriteTemporary(Json), Scene, Error));
			TestTrue(FString::Printf(TEXT("%s case %d is named in: %s"), Key, Case, *Error), Error.Contains(Key));
		}
	}
	return true;
}

SCENE_TEST(FCabSceneOptionsModes, "Options.ReadsEveryMode")
bool FCabSceneOptionsModes::RunTest(const FString&)
{
	FLoaded L;
	FRunOptions O;
	TestTrue(TEXT("busy"), L.Read(TEXT("Game -CabTest=busy"), O));
	TestTrue(TEXT("busy mode"), O.Mode == EMode::Busy);
	TestTrue(TEXT("medium by default"), O.Quality == EQuality::Medium);
	TestTrue(TEXT("desktop by default"), O.Traffic == EMachine::Desktop);
	TestTrue(TEXT("no picture by default"), O.ShotAt < 0);
	TestTrue(TEXT("drop"), L.Read(TEXT("-CabTest=DROP -Quality=low -Traffic=deck -Seconds=12.5 -ShotAt=6"), O));
	TestTrue(TEXT("drop mode"), O.Mode == EMode::Drop);
	TestTrue(TEXT("low"), O.Quality == EQuality::Low);
	TestTrue(TEXT("deck"), O.Traffic == EMachine::SteamDeck);
	TestEqual(TEXT("seconds"), O.Seconds, 12.5);
	TestEqual(TEXT("picture"), O.ShotAt, 6.0);
	TestTrue(TEXT("split"), L.Read(TEXT("-CabTest=split -Quality=high"), O));
	TestTrue(TEXT("split mode"), O.Mode == EMode::Split);
	TestTrue(TEXT("high"), O.Quality == EQuality::High);
	return true;
}

SCENE_TEST(FCabSceneOptionsBad, "Options.WrongValuesFailAndAreNamed")
bool FCabSceneOptionsBad::RunTest(const FString&)
{
	FLoaded L;
	FRunOptions O;
	const struct { const TCHAR* Line; const TCHAR* Named; } Cases[] = {
		{TEXT("-windowed"), TEXT("-CabTest")},
		{TEXT("-CabTest="), TEXT("-CabTest")},
		{TEXT("-CabTest=race"), TEXT("race")},
		{TEXT("-CabTest=busy -Seconds=abc"), TEXT("-Seconds")},
		{TEXT("-CabTest=busy -Seconds=10x"), TEXT("-Seconds")},
		{TEXT("-CabTest=busy -Seconds=0"), TEXT("-Seconds")},
		{TEXT("-CabTest=busy -Seconds=-3"), TEXT("-Seconds")},
		{TEXT("-CabTest=busy -Seconds=nan"), TEXT("-Seconds")},
		{TEXT("-CabTest=busy -Seconds=100000"), TEXT("-Seconds")},
		{TEXT("-CabTest=drop -Seconds=36"), TEXT("-Seconds")},
		{TEXT("-CabTest=busy -Traffic=phone"), TEXT("phone")},
		{TEXT("-CabTest=busy -Quality=ultra"), TEXT("ultra")},
		{TEXT("-CabTest=busy -Seconds=10 -ShotAt=11"), TEXT("-ShotAt")},
		{TEXT("-CabTest=busy -ShotAt=soon"), TEXT("-ShotAt")},
	};
	for (const auto& Case : Cases)
	{
		TestFalse(FString::Printf(TEXT("fails: %s"), Case.Line), L.Read(Case.Line, O));
		TestTrue(FString::Printf(TEXT("%s: %s"), Case.Line, *L.Error), L.Error.Contains(Case.Named));
	}
	TestTrue(TEXT("the whole drop is allowed"), L.Read(TEXT("-CabTest=drop -Seconds=35"), O));
	return true;
}

SCENE_TEST(FCabSceneOptionsHidden, "Options.TheEngineDoesNotSeeSeconds")
bool FCabSceneOptionsHidden::RunTest(const FString&)
{
	FLoaded L;
	for (const TCHAR* Line : {TEXT("-game -CabTest=busy -Seconds=20 -log"), TEXT("-seconds=20 -CabTest=busy"), TEXT("-CabTest=busy -SECONDS=\"20\"")})
	{
		const FString Hidden = HideSeconds(Line);
		// This is how the engine looks for it.
		float Engine = 0;
		FParse::Value(*Hidden, TEXT("SECONDS="), Engine);
		TestEqual(FString::Printf(TEXT("the engine finds nothing in %s"), *Hidden), Engine, 0.f);
		FRunOptions O;
		TestTrue(TEXT("the scene still reads it"), L.Read(*Hidden, O));
		TestEqual(TEXT("the time"), O.Seconds, 20.0);
	}
	TestEqual(TEXT("other command lines are left alone"), HideSeconds(TEXT("-game -Seconds=20")), FString(TEXT("-game -Seconds=20")));
	return true;
}

SCENE_TEST(FCabSceneOptionsLength, "Options.DefaultsAreLongEnoughForTheKit")
bool FCabSceneOptionsLength::RunTest(const FString&)
{
	const TSharedPtr<FJsonObject> Limits = ReadJson(FPaths::ProjectDir() / TEXT("../limits.json"));
	if (!TestTrue(TEXT("limits.json can be read"), Limits.IsValid()))
	{
		return false;
	}
	FLoaded L;
	const struct { const TCHAR* Line; const TCHAR* Check; } Cases[] = {
		{TEXT("-CabTest=busy"), TEXT("busy_scene")},
		{TEXT("-CabTest=busy -Traffic=deck"), TEXT("steam_deck")},
		{TEXT("-CabTest=drop"), TEXT("drop")},
		{TEXT("-CabTest=split"), TEXT("split_screen")},
	};
	for (const auto& Case : Cases)
	{
		FRunOptions O;
		TestTrue(Case.Line, L.Read(Case.Line, O));
		TestTrue(FString::Printf(TEXT("%s is long enough"), Case.Line), O.Seconds >= Limits->GetObjectField(Case.Check)->GetNumberField(TEXT("min_seconds")));
	}
	return true;
}

SCENE_TEST(FCabSceneAssets, "Assets.EachLayerHasItsOwnSet")
bool FCabSceneAssets::RunTest(const FString&)
{
	const FLoaded L;
	TSet<int32> Used;
	for (int32 X = -10; X < 10; ++X)
	{
		for (int32 Y = -10; Y < 10; ++Y)
		{
			for (int32 Z = 0; Z < 20; ++Z)
			{
				for (const FTower& Tower : TowersIn({X, Y, Z}, L.Settings))
				{
					const int32 Asset = AssetFor(Tower, {X, Y, Z}, L.Settings, L.Scene);
					// 20 blocks high in 10 layers of 8 pieces
					if (Asset < Z / 2 * 8 || Asset >= (Z / 2 + 1) * 8)
					{
						AddError(FString::Printf(TEXT("piece %d at height %d"), Asset, Z));
						return false;
					}
					Used.Add(Asset);
				}
			}
		}
	}
	TestEqual(TEXT("every piece is used"), Used.Num(), 80);
	return true;
}

SCENE_TEST(FCabSceneOutlineGroups, "Outlines.GroupsAreSmallCubesOfBlocks")
bool FCabSceneOutlineGroups::RunTest(const FString&)
{
	FLoaded L;
	for (const int32 Side : {1, 2, 3, L.Scene.OutlineGroupBlocks})
	{
		L.Scene.OutlineGroupBlocks = Side;
		const int32 Count = OutlineGroupCount(L.Settings, L.Scene);
		TMap<int32, TArray<FBlock>> Groups;
		for (const FWantedBlock& Wanted : WantedBlocks({FViewer()}, L.Settings))
		{
			Groups.FindOrAdd(OutlineGroupOf(Wanted.Block, L.Settings, L.Scene)).Add(Wanted.Block);
		}
		TestEqual(FString::Printf(TEXT("every group of side %d is used"), Side), Groups.Num(), Count);
		bool bInRange = true;
		bool bSmall = true;
		for (const TPair<int32, TArray<FBlock>>& Group : Groups)
		{
			bInRange &= Group.Key >= 0 && Group.Key < Count;
			for (const FBlock& Block : Group.Value)
			{
				const FBlock& Other = Group.Value[0];
				bSmall &= FMath::Abs(Block.X - Other.X) < Side && FMath::Abs(Block.Y - Other.Y) < Side && FMath::Abs(Block.Z - Other.Z) < Side;
			}
		}
		TestTrue(FString::Printf(TEXT("numbers of side %d are in range"), Side), bInRange);
		TestTrue(FString::Printf(TEXT("groups of side %d are small"), Side), bSmall);
	}
	return true;
}

// Unreal works on every outline in a group again when one of them changes. This flies each mode and
// counts them, so that the loader itself does not decide the frame rate.
SCENE_TEST(FCabSceneOutlineWork, "Outlines.AFlightTouchesFewOfThem")
bool FCabSceneOutlineWork::RunTest(const FString&)
{
	const FLoaded L;
	const TCHAR* Names[] = {TEXT("busy"), TEXT("drop"), TEXT("split")};
	for (int32 Mode = 0; Mode < 3; ++Mode)
	{
		TMap<FBlock, EDetail> Before;
		TMap<int32, int32> InGroup; // Outlines in each group now
		int32 Outlines = 0;
		int64 Total = 0;
		int32 Most = 0;
		constexpr int32 Frames = 1200; // 20 seconds at 60 frames each second
		for (int32 Frame = 0; Frame <= Frames; ++Frame)
		{
			TArray<FViewer> Viewers;
			for (int32 Player = 0; Player < (Mode == 2 ? 2 : 1); ++Player)
			{
				const FCamera Camera = CameraAt(EMode(Mode), Frame / 60.0, Player, L.Settings);
				Viewers.Add({Camera.Position, Camera.Velocity});
			}
			TSet<int32> Touched;
			for (const FWantedBlock& Wanted : WantedBlocks(Viewers, L.Settings))
			{
				EDetail& Shown = Before.FindOrAdd(Wanted.Block, EDetail::Full);
				const int32 Change = (Wanted.Detail == EDetail::Outline) - (Shown == EDetail::Outline);
				Shown = Wanted.Detail;
				if (Change != 0)
				{
					const int32 Group = OutlineGroupOf(Wanted.Block, L.Settings, L.Scene);
					const int32 Pieces = TowersIn(Wanted.Block, L.Settings).Num();
					InGroup.FindOrAdd(Group) += Change * Pieces;
					Outlines += Change * Pieces;
					Touched.Add(Group);
				}
			}
			if (Frame == 0)
			{
				continue; // Everything is new
			}
			int32 Work = 0;
			for (const int32 Group : Touched)
			{
				Work += InGroup[Group];
			}
			Total += Work;
			Most = FMath::Max(Most, Work);
		}
		const double Average = double(Total) / Frames;
		AddInfo(FString::Printf(TEXT("%s: %d outlines, %.0f touched in each frame, at most %d"), Names[Mode], Outlines, Average, Most));
		TestTrue(FString::Printf(TEXT("%s touches %.0f of %d outlines in each frame, under 1 in 100"), Names[Mode], Average, Outlines), Average < Outlines / 100.0);
		TestTrue(FString::Printf(TEXT("%s touches at most %d of %d outlines in one frame, under 1 in 10"), Names[Mode], Most, Outlines), Most < Outlines / 10.0);
	}
	return true;
}

SCENE_TEST(FCabSceneNear, "Late.NearBlocksMatchTheLoadingRules")
bool FCabSceneNear::RunTest(const FString&)
{
	const FLoaded L;
	const TArray<FViewer> Groups[] = {
		{{FVector(500, 0, 1750), FVector(80, 0, 0)}},
		{{FVector(0, 0, 3400), FVector::ZeroVector}},
		{{FVector(-2499, 2499, 1), FVector::ZeroVector}},
		{{FVector(-1000, 0, 1225), FVector::ZeroVector}, {FVector(-700, 0, 1300), FVector::ZeroVector}},
		{{FVector(250, 250, 175), FVector::ZeroVector}},
	};
	for (const TArray<FViewer>& Viewers : Groups)
	{
		TSet<FBlock> Expected;
		for (const FWantedBlock& Wanted : WantedBlocks(Viewers, L.Settings))
		{
			if (Wanted.Detail == EDetail::Full)
			{
				Expected.Add(Wanted.Block);
			}
		}
		const TArray<FBlock> Near = NearBlocks(Viewers, L.Settings);
		TestEqual(TEXT("each once"), TSet<FBlock>(Near).Num(), Near.Num());
		TestTrue(TEXT("some"), Near.Num() > 0);
		TestTrue(TEXT("the same blocks"), TSet<FBlock>(Near).Num() == Expected.Num() && TSet<FBlock>(Near).Includes(Expected));
	}
	// The path ahead does not count, because those towers are still out of range.
	TestEqual(TEXT("falling makes no difference"), NearBlocks({{FVector(0, 0, 2000), FVector(0, 0, -90)}}, L.Settings).Num(),
		NearBlocks({{FVector(0, 0, 2000), FVector::ZeroVector}}, L.Settings).Num());
	return true;
}

SCENE_TEST(FCabSceneLate, "Late.CountsEachTimeABlockIsLate")
bool FCabSceneLate::RunTest(const FString&)
{
	FLateBlocks Late;
	const FBlock A{1, 2, 3};
	const FBlock B{-1, 0, 5};
	TestTrue(TEXT("nothing yet"), Late.Summary().Contains(TEXT("0 times")));
	Late.Update(0.0, {});
	Late.Update(1.0, {A});
	Late.Update(1.5, {A, B});
	Late.Update(2.0, {B});
	Late.Update(2.25, {});
	Late.Update(3.0, {A});
	Late.Update(3.1, {});
	TestEqual(TEXT("times"), Late.Times, 3);
	TestEqual(TEXT("frames"), Late.Frames, 4);
	TestEqual(TEXT("most at once"), Late.MostAtOnce, 2);
	TestEqual(TEXT("longest"), Late.Longest, 1.0, 1e-9);
	TestTrue(TEXT("summary has the count"), Late.Summary().Contains(TEXT("3 times")));
	return true;
}

SCENE_TEST(FCabSceneLateEnd, "Late.ABlockThatNeverArrivesStillHasALength")
bool FCabSceneLateEnd::RunTest(const FString&)
{
	FLateBlocks Late;
	Late.Update(1, {{0, 0, 0}});
	Late.Update(4, {{0, 0, 0}});
	TestEqual(TEXT("longest"), Late.Longest, 3.0, 1e-9);
	TestEqual(TEXT("once"), Late.Times, 1);
	return true;
}

SCENE_TEST(FCabSceneStart, "Start.WaitsUntilEverythingStaysReady")
bool FCabSceneStart::RunTest(const FString&)
{
	using EState = FStartWait::EState;
	FStartWait Wait(5, 100);
	TestTrue(TEXT("missing"), Wait.Update(1000, 3) == EState::Waiting);
	TestTrue(TEXT("just ready"), Wait.Update(1010, 0) == EState::Waiting);
	TestTrue(TEXT("still settling"), Wait.Update(1014, 0) == EState::Waiting);
	TestTrue(TEXT("something new is missing"), Wait.Update(1014.5, 1) == EState::Waiting);
	TestTrue(TEXT("settles again"), Wait.Update(1015, 0) == EState::Waiting);
	TestTrue(TEXT("not yet"), Wait.Update(1019.9, 0) == EState::Waiting);
	TestTrue(TEXT("ready"), Wait.Update(1020, 0) == EState::Ready);
	return true;
}

SCENE_TEST(FCabSceneStartTimeout, "Start.GivesUpInTheEnd")
bool FCabSceneStartTimeout::RunTest(const FString&)
{
	using EState = FStartWait::EState;
	FStartWait Wait(5, 100);
	Wait.Update(50, 1);
	TestTrue(TEXT("not yet"), Wait.Update(149, 1) == EState::Waiting);
	TestTrue(TEXT("too long"), Wait.Update(151, 1) == EState::TimedOut);
	return true;
}

SCENE_TEST(FCabSceneExit, "Exit.OnlyAGoodRecordingGivesZero")
bool FCabSceneExit::RunTest(const FString&)
{
	const FOutcome Good = RecordingOutcome(TEXT("/x/a.csv"), 1000, 0);
	TestTrue(TEXT("good"), Good.Exit == EExit::Good && uint8(Good.Exit) == 0);
	TestEqual(TEXT("the line other tools read"), Good.Line, FString(TEXT("CabTest recording: /x/a.csv")));
	for (const FOutcome& Bad : {RecordingOutcome(TEXT("/x/a.csv"), -1, 0), RecordingOutcome(TEXT("/x/a.csv"), 0, 0), RecordingOutcome(TEXT(""), -1, 0), RecordingOutcome(TEXT("/x/a.csv"), 1000, 2)})
	{
		TestTrue(TEXT("bad"), uint8(Bad.Exit) != 0);
		TestTrue(TEXT("says so"), Bad.Line.StartsWith(TEXT("CabTest error: ")));
	}
	TestTrue(TEXT("blocking loads are counted"), RecordingOutcome(TEXT("/x/a.csv"), 1000, 2).Line.Contains(TEXT("2")));
	return true;
}

#endif
