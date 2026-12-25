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
	FCabState& State = Loaded->State;
	Content->bReady = CabContent::LoadGame(Options.GameFolder, State, Loaded->Model, Content->ProblemList);
	if (!Content->bReady)
	{
		// Nothing to lay a pack over
		return Content;
	}

	const FString Words = Content->Text(TEXT("problem.pack")).Get(FString()); // Before a pack can change them
	CabContent::LoadPacks(Options, Loaded->Model, State, Content->PackList);
	for (FCabPackReport& Pack : Content->PackList)
	{
		if (!Pack.bOn)
		{
			TMap<FString, FString> Values;
			Values.Add(TEXT("name"), Pack.Name);
			Pack.Message = Content->Fill(Words, Values);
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

TSharedRef<const FCabContent> FCabContent::Current()
{
	static const TSharedRef<const FCabContent> Content = []()
	{
		FCabContentOptions Options;
		Options.GameFolder = GameFolder();
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Options.GameVersion, GGameIni);
		// Written by the pack screen, when there is one
		TArray<FString> Order, Off;
		GConfig->GetArray(TEXT("CabContent.Packs"), TEXT("Order"), Order, GGameUserSettingsIni);
		GConfig->GetArray(TEXT("CabContent.Packs"), TEXT("Off"), Off, GGameUserSettingsIni);
		Options.PackFolders = FCabPackRules::FindFolders(PacksFolder(), Order, Off);
		return Load(Options);
	}();
	return Content;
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
