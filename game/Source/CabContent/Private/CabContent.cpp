#include "CabContent.h"

#include "CabContentParts.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

struct FCabLoaded
{
	FCabState State;
	FCabModel Model;
};

FString FCabItem::Text(FStringView Field) const
{
	FString Out;
	const FCabValue Value = CabContent::Get(Fields, Field);
	if (Value)
	{
		Value->TryGetString(Out);
	}
	return Out;
}

TOptional<double> FCabItem::Number(FStringView Field) const
{
	const FCabValue Value = CabContent::Get(Fields, Field);
	double Out = 0;
	if (Value && Value->Type == EJson::Number && Value->TryGetNumber(Out))
	{
		return Out;
	}
	const FString Words = CabContent::AsText(Value);
	return CabContent::IsPlainNumber(Words) ? FCString::Atod(*Words) : TOptional<double>();
}

TSharedRef<const FCabContent> FCabContent::Load(const FCabContentOptions& Options)
{
	const TSharedRef<FCabContent> Content = MakeShared<FCabContent>();
	const TSharedRef<FCabLoaded> Loaded = MakeShared<FCabLoaded>();
	Content->Loaded = Loaded;
	Content->OffList = Options.OffFolders;
	FCabState& State = Loaded->State;
	Content->bReady = CabContent::LoadGame(Options.GameFolder, State, Loaded->Model, Content->ProblemList);
	if (!Content->bReady)
	{
		// Nothing to lay a pack over
		return Content;
	}

	// Before a pack can change them
	const FString Broken = Content->Text(TEXT("problem.pack")).Get(FString()), Newer = Content->Text(TEXT("problem.pack_game")).Get(FString()), Alone = Content->Text(TEXT("problem.pack_needs")).Get(FString());
	CabContent::LoadPacks(Options, Loaded->Model, State, Content->PackList);
	for (FCabPackReport& Pack : Content->PackList)
	{
		if (!Pack.bOn)
		{
			TMap<FString, FString> Values;
			Values.Add(TEXT("name"), Pack.Name);
			const bool bAlone = Pack.Problem == ECabPackProblem::MissingNeed;
			if (bAlone)
			{
				const FCabPackReport* Other = Content->PackList.FindByPredicate([&Pack](const FCabPackReport& One) { return One.Id == Pack.ProblemId; });
				Values.Add(TEXT("what"), Other ? Other->Name : Pack.ProblemId);
			}
			Pack.Message = Content->Fill(bAlone ? Alone : Pack.Problem == ECabPackProblem::GameVersion ? Newer : Broken, Values);
		}
	}
	Content->OverrideList = State.Overrides;

	for (const FCabItem* Item : Content->All(TEXT("cabs")))
	{
		auto Whole = [Item](const TCHAR* Field) { return (int32)Item->Number(Field).Get(0); };
		FCabCab& Cab = Content->CabList.AddDefaulted_GetRef();
		Cab.Id = Item->Id;
		Cab.Name = Item->Text(TEXT("name"));
		Cab.Speed = Whole(TEXT("speed"));
		Cab.Acceleration = Whole(TEXT("acceleration"));
		Cab.Handling = Whole(TEXT("handling"));
		Cab.Toughness = Whole(TEXT("toughness"));
		Cab.LowProfile = Whole(TEXT("low_profile"));
		Cab.SlotsStart = Whole(TEXT("slots_start"));
		Cab.SlotsMax = Whole(TEXT("slots_max"));
		Cab.Price = Whole(TEXT("price"));
		Cab.Unlock = Item->Text(TEXT("unlock"));
		Cab.RepairPerPercent = Item->Number(TEXT("repair_per_percent")).Get(0);
		Cab.WidthM = Item->Number(TEXT("width_m")).Get(0);
		Cab.HeightM = Item->Number(TEXT("height_m")).Get(0);
		Cab.LengthM = Item->Number(TEXT("length_m")).Get(0);
		Cab.Trait = Item->Text(TEXT("trait"));
		Cab.TraitValues = Item->Text(TEXT("trait_values"));
	}
	for (const FCabItem* Item : Content->All(TEXT("controls")))
	{
		Content->ControlList.Add({Item->Id, Item->Text(TEXT("name")), Item->Text(TEXT("gamepad_how")), Item->Text(TEXT("gamepad")),
			Item->Text(TEXT("keyboard_how")), Item->Text(TEXT("keyboard"))});
	}
	return Content;
}

namespace
{
	TSharedRef<const FCabContent> LoadCurrent()
	{
		FCabContentOptions Options;
		Options.GameFolder = FCabContent::GameFolder();
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Options.GameVersion, GGameIni);
		// Written by the pack screen, when there is one
		TArray<FString> Order, Off;
		GConfig->GetArray(TEXT("CabContent.Packs"), TEXT("Order"), Order, GGameUserSettingsIni);
		GConfig->GetArray(TEXT("CabContent.Packs"), TEXT("Off"), Off, GGameUserSettingsIni);
		Options.PackFolders = FCabPackRules::FindFolders(FCabContent::PacksFolder(), Order, Off);
		for (const FString& Folder : FCabPackRules::FindFolders(FCabContent::PacksFolder(), Order, {}))
		{
			if (!Options.PackFolders.Contains(Folder))
			{
				Options.OffFolders.Add(FPaths::GetCleanFilename(Folder));
			}
		}
		return FCabContent::Load(Options);
	}

	TSharedRef<const FCabContent>& Running()
	{
		static TSharedRef<const FCabContent> Content = LoadCurrent();
		return Content;
	}
}

TSharedRef<const FCabContent> FCabContent::Current()
{
	return Running();
}

bool FCabContent::Reload(TArray<FString>& OutProblems)
{
	TSharedRef<const FCabContent>& Now = Running();
	const TSharedRef<const FCabContent> New = LoadCurrent();
	OutProblems = New->Problems();
	if (New->IsReady())
	{
		Now = New;
	}
	return New->IsReady();
}

FString FCabContent::GameFolder()
{
#if WITH_EDITOR
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content"));
#else
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Data"));
#endif
}

FString FCabContent::PacksFolder()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectUserDir() / TEXT("Packs"));
}

bool FCabContent::IsReady() const { return bReady; }
const TArray<FString>& FCabContent::Problems() const { return ProblemList; }
const TArray<FCabPackReport>& FCabContent::Packs() const { return PackList; }
const TArray<FCabOverride>& FCabContent::Overrides() const { return OverrideList; }
const TArray<FString>& FCabContent::SwitchedOff() const { return OffList; }

const FCabItem* FCabContent::Find(FStringView Table, FStringView Id) const
{
	return Loaded ? Loaded->State.Find(FString(Table), FString(Id)) : nullptr;
}

TArray<const FCabItem*> FCabContent::All(FStringView Table) const
{
	TArray<const FCabItem*> Out;
	if (const FCabTable* In = Loaded ? Loaded->State.Tables.Find(FString(Table)) : nullptr)
	{
		for (const TSharedPtr<const FCabItem>& Item : In->Items)
		{
			Out.Add(Item.Get());
		}
	}
	return Out;
}

TSharedPtr<FJsonValue> FCabContent::Value(FStringView File, FStringView Path) const
{
	return Loaded ? Loaded->State.Value(FString(File), Path) : nullptr;
}

TOptional<double> FCabContent::Tuning(FStringView Path) const
{
	const FCabValue Found = Value(TEXT("tuning"), Path);
	double Out = 0;
	return Found && Found->Type == EJson::Number && Found->TryGetNumber(Out) ? Out : TOptional<double>();
}

TOptional<bool> FCabContent::TuningFlag(FStringView Path) const
{
	const FCabValue Found = Value(TEXT("tuning"), Path);
	bool bOut = false;
	return Found && Found->Type == EJson::Boolean && Found->TryGetBool(bOut) ? bOut : TOptional<bool>();
}

TArray<double> FCabContent::TuningList(FStringView Path) const
{
	TArray<double> Out;
	for (const FCabValue& One : CabContent::AsList(Value(TEXT("tuning"), Path)))
	{
		double Number = 0;
		if (One->Type != EJson::Number || !One->TryGetNumber(Number))
		{
			return TArray<double>();
		}
		Out.Add(Number);
	}
	return Out;
}

TArray<FString> FCabContent::TuningPaths() const
{
	TArray<FString> Out;
	TFunction<void(const FCabObject&, const FString&)> Walk = [&](const FCabObject& Object, const FString& Path)
	{
		for (const auto& Field : Object->Values)
		{
			const FString Name(Field.Key.ToView());
			const FString Here = Path.IsEmpty() ? Name : Path + TEXT(".") + Name;
			if (const FCabObject Group = CabContent::AsObject(Field.Value))
			{
				Walk(Group, Here);
			}
			else if (!Path.IsEmpty() || (Name != TEXT("version") && Name != TEXT("note"))) // About the file, not the game
			{
				Out.Add(Here);
			}
		}
	};
	if (const FCabObject* Doc = Loaded ? Loaded->State.Docs.Find(TEXT("tuning")) : nullptr)
	{
		Walk(*Doc, FString());
	}
	return Out;
}

TOptional<FString> FCabContent::TuningText(FStringView Path) const
{
	const FCabValue Found = Value(TEXT("tuning"), Path);
	return Found && Found->Type != EJson::Object ? CabContent::Write(Found) : TOptional<FString>();
}

FString FCabContent::TuningPack(FStringView Path) const
{
	if (!Value(TEXT("tuning"), Path))
	{
		return FString();
	}
	// A pack that added a whole { } is noted once, for the { }
	FString Part(Path);
	int32 Dot = INDEX_NONE;
	do
	{
		if (const FString* Pack = Loaded->State.SetBy.Find(TEXT("tuning||") + Part))
		{
			return *Pack;
		}
		Part.FindLastChar('.', Dot);
		Part.LeftInline(FMath::Max(0, Dot));
	}
	while (!Part.IsEmpty());
	return CabContent::GameId;
}

TOptional<FString> FCabContent::Text(FStringView Id) const
{
	const FCabItem* Item = Find(TEXT("text"), Id);
	return Item ? Item->Text(TEXT("text")) : TOptional<FString>();
}

FString FCabContent::Fill(const FString& Text, const TMap<FString, FString>& Values) const
{
	FString Out;
	int32 At = 0;
	while (true)
	{
		const int32 Open = Text.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, At);
		const int32 Close = Open == INDEX_NONE ? INDEX_NONE : Text.Find(TEXT("}"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open);
		if (Close == INDEX_NONE)
		{
			return Out + Text.RightChop(At);
		}
		const FString Blank = Text.Mid(Open + 1, Close - Open - 1);
		FString Filled = Text.Mid(Open, Close - Open + 1); // Unknown ones stay
		if (Blank.StartsWith(TEXT("=")))
		{
			if (const TOptional<double> Number = Tuning(FStringView(Blank).RightChop(1)))
			{
				Filled = FString::SanitizeFloat(Number.GetValue(), 0);
			}
		}
		else
		{
			for (const TPair<FString, FString>& One : Values)
			{
				if (One.Key.Equals(Blank, ESearchCase::CaseSensitive))
				{
					Filled = One.Value;
				}
			}
		}
		Out += Text.Mid(At, Open - At) + Filled;
		At = Close + 1;
	}
}

const TArray<FCabCab>& FCabContent::Cabs() const { return CabList; }

const FCabCab* FCabContent::Cab(FStringView Id) const
{
	return CabList.FindByPredicate([Id](const FCabCab& One) { return FStringView(One.Id).Equals(Id, ESearchCase::CaseSensitive); });
}

const TArray<FCabControl>& FCabContent::Controls() const { return ControlList; }
