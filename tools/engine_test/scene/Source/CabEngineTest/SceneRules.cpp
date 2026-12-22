#include "SceneRules.h"

#include "Dom/JsonObject.h"
#include "Misc/DefaultValueHelper.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace CabTest
{
	namespace
	{
		const TCHAR* const HiddenSeconds = TEXT("-CabRecordFor=");

		// Reads one number after a switch. Leaves Out alone if the switch is not there. Shown is what
		// the user knows the switch as.
		bool ReadNumber(const FString& Line, const TCHAR* Switch, const TCHAR* Shown, double Least, double Most, double& Out, FString& Error)
		{
			FString Text;
			if (!FParse::Value(*Line, Switch, Text))
			{
				return true;
			}
			double Number = 0;
			if (!FDefaultValueHelper::ParseDouble(Text, Number) || !(Number >= Least && Number <= Most))
			{
				Error = FString::Printf(TEXT("%s%s must be a number from %g to %g"), Shown, *Text, Least, Most);
				return false;
			}
			Out = Number;
			return true;
		}

		// Reads one of a few words after a switch, as its place in the list. Leaves Out alone if the
		// switch is not there.
		bool ReadWord(const FString& Line, const TCHAR* Switch, std::initializer_list<const TCHAR*> Words, int32& Out, FString& Error)
		{
			FString Text;
			if (!FParse::Value(*Line, Switch, Text))
			{
				return true;
			}
			int32 Index = 0;
			for (const TCHAR* Word : Words)
			{
				if (Text.Equals(Word, ESearchCase::IgnoreCase))
				{
					Out = Index;
					return true;
				}
				++Index;
			}
			Error = FString::Printf(TEXT("%s%s must be one of: %s"), Switch, *Text, *FString::Join(Words, TEXT(", ")));
			return false;
		}

		// How many groups of outlines there are each way.
		FBlock OutlineGroups(const FSettings& Settings, const FSceneSettings& Scene)
		{
			const FBlock First = BlockAt(FVector(-Settings.CityHalfWidth, -Settings.CityHalfWidth, 0), Settings);
			const int32 Floors = FMath::RoundToInt32(Settings.CityHeight / Settings.BlockSize.Z);
			const int32 Side = Scene.OutlineGroupBlocks;
			return {FMath::DivideAndRoundUp(-2 * First.X, Side), FMath::DivideAndRoundUp(-2 * First.Y, Side), FMath::DivideAndRoundUp(Floors, Side)};
		}
	}

	bool ReadNumbers(const FString& Path, TConstArrayView<FNumberKey> Keys, FString& Error)
	{
		Error.Reset();
		FString Text;
		TSharedPtr<FJsonObject> Json;
		if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json) || !Json)
		{
			Error = FString::Printf(TEXT("Cannot read %s as JSON"), *Path);
			return false;
		}

		for (const FNumberKey& Key : Keys)
		{
			const TSharedPtr<FJsonValue> Value = Json->TryGetField(Key.Name);
			const double Number = Value && Value->Type == EJson::Number ? Value->AsNumber() : NAN;
			if (!(Number >= Key.Least && Number <= Key.Most) || (Key.Whole && Number != FMath::FloorToDouble(Number)))
			{
				Error = FString::Printf(TEXT("%s must be a %snumber from %g to %g"), Key.Name, Key.Whole ? TEXT("whole ") : TEXT(""), Key.Least, Key.Most);
				return false;
			}
			if (Key.Whole)
			{
				*Key.Whole = int32(Number);
			}
			else
			{
				*Key.Number = Number;
			}
		}
		return true;
	}

	bool LoadSceneSettings(const FString& Path, FSceneSettings& Out, FString& Error)
	{
		FSceneSettings S;
		const FNumberKey Keys[] = {
			{TEXT("tower_layers"), nullptr, &S.TowerLayers, 1, 20},
			{TEXT("texture_px"), nullptr, &S.TexturePixels, 256, 4096},
			{TEXT("settle_s"), &S.Settle, nullptr, 0, 60},
			{TEXT("start_timeout_s"), &S.StartTimeout, nullptr, 1, 7200},
			{TEXT("full_blocks_per_frame"), nullptr, &S.FullBlocksPerFrame, 1, 1000},
			{TEXT("simple_blocks_per_frame"), nullptr, &S.SimpleBlocksPerFrame, 1, 10000},
			{TEXT("outline_group_blocks"), nullptr, &S.OutlineGroupBlocks, 1, 100},
			{TEXT("busy_record_s"), &S.BusyRecord, nullptr, 1, 3600},
			{TEXT("split_record_s"), &S.SplitRecord, nullptr, 1, 3600},
			{TEXT("sun_turn_deg_per_s"), &S.SunTurn, nullptr, 0, 10},
		};
		if (!ReadNumbers(Path, Keys, Error))
		{
			return false;
		}
		Out = S;
		return true;
	}

	FString HideSeconds(const FString& CommandLine)
	{
		return CommandLine.Contains(TEXT("-CabTest=")) ? CommandLine.Replace(TEXT("-Seconds="), HiddenSeconds) : CommandLine;
	}

	bool ReadRunOptions(const FString& CommandLine, const FSettings& Settings, const FSceneSettings& Scene, FRunOptions& Out, FString& Error)
	{
		Error.Reset();
		int32 Mode = -1;
		int32 Traffic = 0;
		int32 Quality = 1;
		int32 Effects = 0;
		if (!ReadWord(CommandLine, TEXT("-CabTest="), {TEXT("busy"), TEXT("drop"), TEXT("split")}, Mode, Error)
			|| !ReadWord(CommandLine, TEXT("-Traffic="), {TEXT("desktop"), TEXT("deck")}, Traffic, Error)
			|| !ReadWord(CommandLine, TEXT("-Quality="), {TEXT("low"), TEXT("medium"), TEXT("high")}, Quality, Error)
			|| !ReadWord(CommandLine, TEXT("-Effects="), {TEXT("on"), TEXT("off")}, Effects, Error))
		{
			return false;
		}
		if (Mode < 0)
		{
			Error = TEXT("-CabTest=busy, -CabTest=drop or -CabTest=split is needed");
			return false;
		}

		FRunOptions O;
		O.Mode = EMode(Mode);
		O.Traffic = EMachine(Traffic);
		O.Quality = EQuality(Quality);
		O.bEffects = Effects == 0;
		FParse::Value(*CommandLine, TEXT("ResX="), O.WindowX);
		FParse::Value(*CommandLine, TEXT("ResY="), O.WindowY);

		// After drop_record_s the falling camera stops, so a longer recording would be of a still view.
		const double Longest = O.Mode == EMode::Drop ? Settings.DropRecord : 3600;
		O.Seconds = O.Mode == EMode::Drop ? Settings.DropRecord : O.Mode == EMode::Split ? Scene.SplitRecord : Scene.BusyRecord;
		if (!ReadNumber(HideSeconds(CommandLine), HiddenSeconds, TEXT("-Seconds="), 1, Longest, O.Seconds, Error)
			|| !ReadNumber(CommandLine, TEXT("-ShotAt="), TEXT("-ShotAt="), 0, O.Seconds, O.ShotAt, Error)
			|| !ReadNumber(CommandLine, TEXT("-ShotEvery="), TEXT("-ShotEvery="), 0.1, 3600, O.ShotEvery, Error))
		{
			return false;
		}
		if (O.ShotEvery > 0 && O.ShotAt < 0)
		{
			Error = TEXT("-ShotEvery needs -ShotAt, for the first picture");
			return false;
		}
		Out = O;
		return true;
	}

	int32 AssetFor(const FTower& Tower, const FBlock& Block, const FSettings& Settings, const FSceneSettings& Scene)
	{
		const int32 Floors = FMath::RoundToInt32(Settings.CityHeight / Settings.BlockSize.Z);
		const int32 Layer = FMath::Clamp(Block.Z * Scene.TowerLayers / Floors, 0, Scene.TowerLayers - 1);
		return Layer * Settings.TowerVariants + Tower.Variant;
	}

	int32 OutlineGroupOf(const FBlock& Block, const FSettings& Settings, const FSceneSettings& Scene)
	{
		const FBlock First = BlockAt(FVector(-Settings.CityHalfWidth, -Settings.CityHalfWidth, 0), Settings);
		const FBlock Groups = OutlineGroups(Settings, Scene);
		const int32 Side = Scene.OutlineGroupBlocks;
		return ((Block.X - First.X) / Side * Groups.Y + (Block.Y - First.Y) / Side) * Groups.Z + Block.Z / Side;
	}

	int32 OutlineGroupCount(const FSettings& Settings, const FSceneSettings& Scene)
	{
		const FBlock Groups = OutlineGroups(Settings, Scene);
		return Groups.X * Groups.Y * Groups.Z;
	}

	TArray<FBlock> NearBlocks(const TArray<FViewer>& Viewers, const FSettings& Settings)
	{
		const FVector& Size = Settings.BlockSize;
		const FVector Reach(Settings.FullDetail);
		const FBlock First = BlockAt(FVector(-Settings.CityHalfWidth, -Settings.CityHalfWidth, 0), Settings);
		TArray<FBlock> Near;
		for (const FViewer& Viewer : Viewers)
		{
			// One block more on the low side, because a distance equal to the limit counts.
			const FBlock From = BlockAt(Viewer.Position - Reach, Settings);
			const FBlock To = BlockAt(Viewer.Position + Reach, Settings);
			for (int32 X = FMath::Max(From.X - 1, First.X); X <= FMath::Min(To.X, -First.X - 1); ++X)
			{
				for (int32 Y = FMath::Max(From.Y - 1, First.Y); Y <= FMath::Min(To.Y, -First.Y - 1); ++Y)
				{
					for (int32 Z = FMath::Max(From.Z - 1, 0); Z <= FMath::Min(To.Z, FMath::RoundToInt32(Settings.CityHeight / Size.Z) - 1); ++Z)
					{
						const FVector Low = FVector(X, Y, Z) * Size;
						if (FBox(Low, Low + Size).ComputeSquaredDistanceToPoint(Viewer.Position) <= FMath::Square(Settings.FullDetail))
						{
							Near.AddUnique({X, Y, Z});
						}
					}
				}
			}
		}
		return Near;
	}

	FStartWait::EState FStartWait::Update(double Now, int32 Missing)
	{
		if (Started < 0)
		{
			Started = Now;
		}
		if (Missing > 0)
		{
			ReadySince = -1;
		}
		else if (ReadySince < 0)
		{
			ReadySince = Now;
		}
		if (ReadySince >= 0 && Now - ReadySince >= Settle)
		{
			return EState::Ready;
		}
		return Now - Started > Timeout ? EState::TimedOut : EState::Waiting;
	}

	void FLateBlocks::Update(double Now, const TArray<FBlock>& Missing)
	{
		// A block that has just arrived was late until now.
		for (auto It = Since.CreateIterator(); It; ++It)
		{
			Longest = FMath::Max(Longest, Now - It.Value());
			if (!Missing.Contains(It.Key()))
			{
				It.RemoveCurrent();
			}
		}
		for (const FBlock& Block : Missing)
		{
			if (!Since.Contains(Block))
			{
				Since.Add(Block, Now);
				++Times;
			}
		}
		Frames += Missing.Num() > 0;
		MostAtOnce = FMath::Max(MostAtOnce, Missing.Num());
	}

	FString FLateBlocks::Summary() const
	{
		return FString::Printf(TEXT("CabTest late blocks: a block near a camera was not yet at full detail %d times, in %d frames, at most %d at once, for at most %.3f s"),
			Times, Frames, MostAtOnce, Longest);
	}

	FString FLateBlocks::Summary(const TCHAR* What) const
	{
		return FString::Printf(TEXT("CabTest late %s: a block in sight did not have its %s yet %d times, in %d frames, at most %d at once, for at most %.3f s"),
			What, What, Times, Frames, MostAtOnce, Longest);
	}

	FString WindowProblem(int32 X, int32 Y, const FRunOptions& Options)
	{
		if ((Options.WindowX <= 0 || X == Options.WindowX) && (Options.WindowY <= 0 || Y == Options.WindowY))
		{
			return FString();
		}
		return FString::Printf(TEXT("CabTest warning: the window is %d x %d, but %d x %d was asked for. This recording is not fair. Run it again"), X, Y, Options.WindowX, Options.WindowY);
	}

	FOutcome RecordingOutcome(const FString& Path, int64 FileSize, int32 BlockingLoads)
	{
		if (Path.IsEmpty() || FileSize <= 0)
		{
			return {EExit::RecordingFailed, FString::Printf(TEXT("CabTest error: no recording was written to %s"), *Path)};
		}
		if (BlockingLoads > 0)
		{
			return {EExit::RecordingFailed, FString::Printf(TEXT("CabTest error: the game stopped to load %d times during the recording, so %s is not fair"), BlockingLoads, *Path)};
		}
		return {EExit::Good, FString::Printf(TEXT("CabTest recording: %s"), *Path)};
	}
}
