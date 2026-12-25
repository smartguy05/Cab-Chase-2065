#include "CabPack.h"

#include "Algo/AllOf.h"
#include "CabContentParts.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"

using namespace CabContent;

namespace
{
	const FString PackFile = TEXT("pack.json");
	constexpr int32 LongestName = 60;

	/** Text from a stranger that will be shown: a pack's name, version or author. */
	bool IsGoodName(const FString& Name)
	{
		return !Name.TrimStartAndEnd().IsEmpty() && Name.Len() <= LongestName
			&& Algo::AllOf(Name, [](TCHAR Letter) { return Letter >= 32 && Letter != '<' && Letter != '>'; });
	}

	/** Small letters, digits and _, starting with a letter. */
	bool IsGoodPackId(const FString& Id)
	{
		return !Id.IsEmpty() && Id.Len() <= LongestName && Id[0] >= 'a' && Id[0] <= 'z' && !Id.Equals(GameId)
			&& Algo::AllOf(Id, [](TCHAR Letter) { return (Letter >= 'a' && Letter <= 'z') || (Letter >= '0' && Letter <= '9') || Letter == '_'; });
	}

	/** Numbers with dots between them. Nine digits at most, so that none is too big. */
	bool ReadVersion(const FString& Version, TArray<int32>& Out)
	{
		TArray<FString> Parts;
		Version.ParseIntoArray(Parts, TEXT("."), false);
		for (const FString& Part : Parts)
		{
			if (Part.IsEmpty() || Part.Len() > 9 || !Algo::AllOf(Part, [](TCHAR Letter) { return Letter >= '0' && Letter <= '9'; }))
			{
				return false;
			}
			Out.Add(FCString::Atoi(*Part));
		}
		return !Out.IsEmpty();
	}

	struct FPack
	{
		FString Folder; // Full path
		TArray<FString> Needs;
		FCabFault Fault;
		bool bDone = false; // Loaded or refused

		bool IsBad() const { return Fault.Problem != ECabPackProblem::None; }
	};

	struct FLoader
	{
		const FCabContentOptions& Options;
		const FCabModel& Model;
		FCabState& State;
		TArray<FCabPackReport>& Reports;
		TArray<FPack> Packs;
		TCabMap<int32> ById;

		bool ReadPackFile(FPack& Pack, FCabPackReport& Report)
		{
			const FString Path = Pack.Folder / PackFile;
			if (!FPlatformFileManager::Get().GetPlatformFile().FileExists(*Path))
			{
				return Pack.Fault.Set(ECabPackProblem::NoPackFile, FString());
			}
			FString Text;
			int64 Bytes;
			FCabObject Object;
			ECabPackProblem Problem;
			if (!IsRealFile(Path))
			{
				return Pack.Fault.Set(ECabPackProblem::OutsideFolder, PackFile);
			}
			if (!ReadText(Path, Options.Limits.MaxFileBytes, Text, Bytes, Problem) || !ReadJson(Text, Options.Limits.MaxDepth, Object, Problem))
			{
				return Pack.Fault.Set(Problem == ECabPackProblem::TooBig ? Problem : ECabPackProblem::BadPackFile, PackFile);
			}
			const FString Id = AsText(Get(Object, TEXT("id")));
			const FString Name = AsText(Get(Object, TEXT("name")));
			const FString Version = AsText(Get(Object, TEXT("version")));
			const FString Author = AsText(Get(Object, TEXT("author")));
			const FString GameVersion = AsText(Get(Object, TEXT("game_version")));
			const FCabValue Needs = Get(Object, TEXT("needs"));
			Report.Name = IsGoodName(Name) ? Name : Report.Name;
			Report.Version = IsGoodName(Version) ? Version : FString();
			Report.Author = IsGoodName(Author) ? Author : FString();
			bool bWhole = !Id.IsEmpty() && IsGoodName(Name) && IsGoodName(Version) && IsGoodName(Author) && !GameVersion.IsEmpty() && Needs && Needs->Type == EJson::Array;
			for (const FCabValue& Need : AsList(Needs))
			{
				bWhole &= IsGoodPackId(AsText(Need));
				Pack.Needs.Add(AsText(Need));
			}
			if (!bWhole)
			{
				return Pack.Fault.Set(ECabPackProblem::BadPackFile, PackFile);
			}
			if (!IsGoodPackId(Id))
			{
				return Pack.Fault.Set(ECabPackProblem::BadPackId, PackFile);
			}
			if (ById.Contains(Id))
			{
				return Pack.Fault.Set(ECabPackProblem::SamePackId, PackFile, Id);
			}
			Report.Id = Id;
			ById.Add(Id, (int32)(&Pack - Packs.GetData()));
			return FCabPackRules::WorksWith(GameVersion, Options.GameVersion) || Pack.Fault.Set(ECabPackProblem::GameVersion, PackFile);
		}

		/** Whether a pack needs itself, directly or through others. */
		bool Leads(int32 From, int32 To) const
		{
			TArray<int32> Open = {From};
			TSet<int32> Seen;
			while (!Open.IsEmpty())
			{
				const int32 At = Open.Pop();
				if (At == To)
				{
					return true;
				}
				if (Seen.Contains(At))
				{
					continue;
				}
				Seen.Add(At);
				for (const FString& Need : Packs[At].Needs)
				{
					if (const int32* Next = ById.Find(Need))
					{
						Open.Add(*Next);
					}
				}
			}
			return false;
		}

		bool ReadFiles(const FPack& Pack, const FString& Id, FCabPackReport& Report, FCabFault& Fault)
		{
			TArray<FString> Files, Data;
			if (!ListFiles(Pack.Folder, Options.Limits.MaxDepth, Options.Limits.MaxAllFiles, Files, Fault))
			{
				return false;
			}
			for (const FString& File : Files)
			{
				if (IsDataFile(File))
				{
					Data.Add(File);
				}
				else if (!File.Equals(PackFile, ESearchCase::CaseSensitive))
				{
					Report.Ignored.Add(File);
				}
			}
			// Everything is tried on a copy, so that a broken pack leaves nothing behind
			FCabState Trial = State;
			TArray<FCabGiven> Given;
			int64 Total = 0;
			for (int32 At = 0; At < Data.Num(); ++At)
			{
				if (!FCabPackRules::StaysInside(Data[At]))
				{
					return Fault.Set(ECabPackProblem::OutsideFolder, Data[At]);
				}
				FString Text;
				int64 Bytes = 0;
				ECabPackProblem Problem = ECabPackProblem::TooBig;
				if (At >= Options.Limits.MaxFiles
					|| !ReadText(Pack.Folder / Data[At], FMath::Min(Options.Limits.MaxFileBytes, Options.Limits.MaxTotalBytes - Total), Text, Bytes, Problem))
				{
					return Fault.Set(Problem, Data[At]);
				}
				Total += Bytes;
				if (!Merge(Trial, Model, Id, Data[At], Text, Options.Limits.MaxDepth, Given, Fault))
				{
					return false;
				}
			}
			// Only now is everything there that its files may name
			if (!Check(Trial, Model, Given, Fault))
			{
				return false;
			}
			State = MoveTemp(Trial);
			return true;
		}

		/** Loads a pack after the ones it needs. There are no circles left by now. */
		void Load(int32 At)
		{
			FPack& Pack = Packs[At];
			if (Pack.bDone)
			{
				return;
			}
			Pack.bDone = true;
			for (const FString& Need : Pack.Needs)
			{
				const int32* Other = ById.Find(Need);
				if (Other && !Pack.IsBad())
				{
					Load(*Other);
				}
				if (!Pack.IsBad() && (!Other || Packs[*Other].IsBad()))
				{
					Pack.Fault.Set(ECabPackProblem::MissingNeed, PackFile, Need);
				}
			}
			if (!Pack.IsBad())
			{
				ReadFiles(Pack, Reports[At].Id, Reports[At], Pack.Fault);
			}
		}

		void Run()
		{
			for (const FString& Folder : Options.PackFolders)
			{
				FPack& Pack = Packs.AddDefaulted_GetRef();
				Pack.Folder = Folder;
				FPaths::NormalizeDirectoryName(Pack.Folder);
				FCabPackReport& Report = Reports.AddDefaulted_GetRef();
				Report.Folder = FPaths::GetCleanFilename(Pack.Folder);
				Report.Name = Report.Folder.Left(LongestName);
				for (TCHAR& Letter : Report.Name.GetCharArray())
				{
					// Even a folder's name comes from a stranger. The 0 is the end of the text
					Letter = Letter == '<' || Letter == '>' || (Letter > 0 && Letter < 32) ? TCHAR('_') : Letter;
				}
				ReadPackFile(Pack, Report);
			}
			for (int32 At = 0; At < Packs.Num(); ++At)
			{
				const FString* Loop = Packs[At].IsBad() ? nullptr : Packs[At].Needs.FindByPredicate([this, At](const FString& Need)
				{
					const int32* Other = ById.Find(Need);
					return Other && Leads(*Other, At);
				});
				if (Loop)
				{
					Packs[At].Fault.Set(ECabPackProblem::NeedsLoop, PackFile, *Loop);
				}
			}
			for (int32 At = 0; At < Packs.Num(); ++At)
			{
				Load(At);
				Reports[At].bOn = !Packs[At].IsBad();
				Reports[At].Problem = Packs[At].Fault.Problem;
				Reports[At].ProblemFile = Packs[At].Fault.File;
				Reports[At].ProblemId = Packs[At].Fault.Id;
			}
		}
	};
}

bool FCabPackRules::StaysInside(const FString& Path)
{
	// Windows also takes \ between folders, and C: at the start
	if (Path.Contains(TEXT("\\")) || Path.Contains(TEXT(":")))
	{
		return false;
	}
	TArray<FString> Parts;
	Path.ParseIntoArray(Parts, TEXT("/"), false);
	return !Parts.IsEmpty() && Algo::AllOf(Parts, [](const FString& Part) { return !Part.IsEmpty() && Part != TEXT(".") && Part != TEXT(".."); });
}

bool FCabPackRules::WorksWith(const FString& PackVersion, const FString& GameVersion)
{
	TArray<int32> Pack, Game;
	if (!ReadVersion(PackVersion, Pack) || !ReadVersion(GameVersion, Game))
	{
		return false;
	}
	for (int32 At = 0; At < FMath::Max(Pack.Num(), Game.Num()); ++At)
	{
		const int32 Wants = Pack.IsValidIndex(At) ? Pack[At] : 0;
		const int32 Has = Game.IsValidIndex(At) ? Game[At] : 0;
		if (Wants != Has)
		{
			return Wants < Has;
		}
	}
	return true;
}

TArray<FString> FCabPackRules::FindFolders(const FString& PacksFolder, const TArray<FString>& Order, const TArray<FString>& Off)
{
	TArray<FString> Names;
	FPlatformFileManager::Get().GetPlatformFile().IterateDirectory(*PacksFolder, [&Names](const TCHAR* Path, bool bFolder)
	{
		if (bFolder)
		{
			Names.Add(FPaths::GetCleanFilename(Path));
		}
		return true;
	});
	auto PlaceIn = [](const TArray<FString>& List, const FString& Name)
	{
		const int32 At = List.IndexOfByPredicate([&Name](const FString& One) { return One.Equals(Name, ESearchCase::CaseSensitive); });
		return At == INDEX_NONE ? List.Num() : At;
	};
	Names.RemoveAll([&](const FString& Name) { return PlaceIn(Off, Name) < Off.Num(); });
	Names.Sort([&](const FString& A, const FString& B)
	{
		const int32 First = PlaceIn(Order, A), Second = PlaceIn(Order, B);
		return First != Second ? First < Second : A.Compare(B, ESearchCase::CaseSensitive) < 0;
	});
	for (FString& Name : Names)
	{
		Name = FPaths::ConvertRelativePathToFull(PacksFolder / Name);
	}
	return Names;
}

void CabContent::LoadPacks(const FCabContentOptions& Options, const FCabModel& Model, FCabState& State, TArray<FCabPackReport>& Reports)
{
	FLoader Loader{Options, Model, State, Reports};
	Loader.Packs.Reserve(Options.PackFolders.Num()); // Places in it are pointed at
	Loader.Run();
}
