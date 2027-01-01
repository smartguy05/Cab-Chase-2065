#include "CabContentParts.h"

#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"
#include "Misc/Paths.h"

// How packs are laid over our own content. The rules are above FCabContent, in CabContent.h.

using namespace CabContent;

namespace
{
	const TCHAR* CsvFiles[] = {TEXT("cabs"), TEXT("accessories"), TEXT("achievements"), TEXT("controls"), TEXT("text")};
	const TCHAR* JsonFiles[] = {TEXT("tuning"), TEXT("fares"), TEXT("jobs"), TEXT("lessons"), TEXT("records"), TEXT("radio"), TEXT("billboards"), TEXT("gear"),
		TEXT("dell"), TEXT("music"), TEXT("stills"), TEXT("prompts"), TEXT("map/districts"), TEXT("map/routes"), TEXT("map/freight_ways"), TEXT("map/train_ways"), TEXT("map/places")};
	const FString Missions = TEXT("missions");
	const FString Script = TEXT("script");
	constexpr double Largest = 1000000;

	/** Fields at the top of a file that say something about the file, not about the game. */
	bool IsAboutTheFile(FStringView Name) { return Name.Equals(TEXT("version")) || Name.Equals(TEXT("note")); }

	bool Same(FStringView A, FStringView B) { return A.Equals(B, ESearchCase::CaseSensitive); }

	/** mypack:red_cab for the pack mypack. */
	bool HasPrefix(FStringView Id, const FString& Pack) { return Id.StartsWith(Pack + TEXT(":"), ESearchCase::CaseSensitive); }

	bool IsGoodNewId(FStringView Id, const FString& Pack, bool bDots)
	{
		const FStringView Rest = Id.RightChop(Pack.Len() + 1);
		if (Rest.IsEmpty() || Rest.Len() > 100 || Rest[0] == '.')
		{
			return false;
		}
		for (const TCHAR Letter : Rest)
		{
			const bool bWord = (Letter >= 'a' && Letter <= 'z') || (Letter >= 'A' && Letter <= 'Z') || (Letter >= '0' && Letter <= '9') || Letter == '_';
			if (!bWord && !(bDots && Letter == '.'))
			{
				return false;
			}
		}
		return true;
	}

	bool NamesARate(const FString& Path)
	{
		return Path.EndsWith(TEXT("per_second")) || Path.EndsWith(TEXT("every_s")) || Path.EndsWith(TEXT("_minutes"));
	}

	FCabObject Copy(const FCabObject& From)
	{
		const FCabObject To = MakeShared<FJsonObject>();
		To->Values = From->Values;
		return To;
	}

	/** One pack's file being laid over the state. */
	struct FMerger
	{
		FCabState& State;
		const FCabModel& Model;
		const FString& Pack; // Empty while loading our own
		const FString& File;
		FCabFault& Fault;

		bool Bad(ECabPackProblem Problem, const FString& Id) { return Fault.Set(Problem, File, Id); }

		void Record(const FString& Table, const FString& Id, const FString& Field, const FString& Owner, const FCabValue& Old, const FCabValue& New)
		{
			if (Write(Old).Equals(Write(New), ESearchCase::CaseSensitive))
			{
				return;
			}
			const FString Key = Table + TEXT("|") + Id + TEXT("|") + Field;
			const FString* Before = State.SetBy.Find(Key);
			State.Overrides.Add({Table, Id, Field, Before ? *Before : Owner, Pack});
			State.SetBy.Add(Key, Pack);
		}

		/**
		 * Whether a loose value is like the ones the game has in its place. There is one when it is changed, and there are
		 * several when it is new or in a list. Id is the path to report.
		 */
		bool IsLike(TConstArrayView<FCabValue> Ours, const FCabValue& Value, const FString& Path, const FString& Id)
		{
			if (Ours.IsEmpty())
			{
				return HasSaneNumbers(Value) || Bad(ECabPackProblem::OutOfRange, Id);
			}
			const FCabValue* SameType = Ours.FindByPredicate([&Value](const FCabValue& One) { return One->Type == Value->Type; });
			if (!SameType)
			{
				// Only a number may take the place of a null, which means "none"
				const bool bNumberForNone = Value->Type == EJson::Number && Ours[0]->Type == EJson::Null;
				return bNumberForNone ? HasSaneNumbers(Value) || Bad(ECabPackProblem::OutOfRange, Id) : Bad(ECabPackProblem::WrongType, Id);
			}
			switch (Value->Type)
			{
			case EJson::Number:
			{
				double Number = 0, One = 0;
				bool bAnyAbove = false, bAnyBelow = false;
				for (const FCabValue& Each : Ours)
				{
					if (Each->Type == EJson::Number && Each->TryGetNumber(One))
					{
						(One < 0 ? bAnyBelow : bAnyAbove) = true;
					}
				}
				const bool bFine = Value->TryGetNumber(Number) && FMath::IsFinite(Number) && FMath::Abs(Number) <= Largest
					&& (Number >= 0 || bAnyBelow) && (Number <= 0 || bAnyAbove) && (Number != 0 || !NamesARate(Path));
				return bFine || Bad(ECabPackProblem::OutOfRange, Id);
			}
			case EJson::String:
				return !AsText(Value).TrimStartAndEnd().IsEmpty() || AsText(*SameType).IsEmpty() || Bad(ECabPackProblem::BadText, Id);
			case EJson::Array:
				return IsListLike(AsList(*SameType), AsList(Value), Path, Id);
			case EJson::Object:
				return IsWholeLike(Ours, AsObject(Value), Path, Id);
			default:
				return true;
			}
		}

		bool IsListLike(const TArray<FCabValue>& Ours, const TArray<FCabValue>& List, const FString& Path, const FString& Id)
		{
			const bool bNumbers = !Ours.IsEmpty() && (Ours[0]->Type == EJson::Number || Ours[0]->Type == EJson::Array);
			const bool bObjects = !Ours.IsEmpty() && Ours[0]->Type == EJson::Object;
			const bool bKeepsLength = bNumbers || (bObjects && File == TEXT("tuning.json"));
			if (bKeepsLength && List.Num() != Ours.Num())
			{
				return Bad(ECabPackProblem::OutOfRange, Id);
			}
			for (int32 At = 0; At < List.Num(); ++At)
			{
				if (!IsLike(bKeepsLength ? MakeConstArrayView(&Ours[At], 1) : MakeConstArrayView(Ours), List[At], Path, Id))
				{
					return false;
				}
			}
			return true;
		}

		/** A whole new { }: it has every field that all of ours have, and none that the game does not know. */
		bool IsWholeLike(TConstArrayView<FCabValue> Ours, const FCabObject& Value, const FString& Path, const FString& Id)
		{
			TCabMap<TArray<FCabValue>> Known;
			int32 Count = 0;
			for (const FCabValue& One : Ours)
			{
				if (const FCabObject Object = AsObject(One))
				{
					++Count;
					for (const auto& Field : Object->Values)
					{
						Known.FindOrAdd(FString(Field.Key.ToView())).Add(Field.Value);
					}
				}
			}
			for (const TPair<FString, TArray<FCabValue>>& Field : Known)
			{
				if (Field.Value.Num() == Count && !Get(Value, Field.Key))
				{
					return Bad(ECabPackProblem::MissingField, Id);
				}
			}
			for (const auto& Field : Value->Values)
			{
				const FString Name(Field.Key.ToView());
				const TArray<FCabValue>* Like = Known.Find(Name);
				if (!Like && !Known.IsEmpty())
				{
					return Bad(ECabPackProblem::UnknownId, Id);
				}
				if (!IsLike(Like ? MakeConstArrayView(*Like) : TConstArrayView<FCabValue>(), Field.Value, Path + TEXT(".") + Name, Id))
				{
					return false;
				}
			}
			return true;
		}

		static bool HasSaneNumbers(const FCabValue& Value)
		{
			if (Value->Type == EJson::Number)
			{
				double Number = 0;
				return Value->TryGetNumber(Number) && FMath::IsFinite(Number) && FMath::Abs(Number) <= Largest;
			}
			for (const FCabValue& One : AsList(Value))
			{
				if (!HasSaneNumbers(One))
				{
					return false;
				}
			}
			if (const FCabObject Object = AsObject(Value))
			{
				for (const auto& Field : Object->Values)
				{
					if (!HasSaneNumbers(Field.Value))
					{
						return false;
					}
				}
			}
			return true;
		}

		/** Values that belong to no item, found by their path. */
		bool MergeLoose(const FString& Doc, FCabObject& Ours, const FCabObject& Theirs, const FString& Path)
		{
			const FCabObject Merged = Copy(Ours);
			for (const auto& Field : Theirs->Values)
			{
				const FStringView Name = Field.Key.ToView();
				if (Path.IsEmpty() && IsAboutTheFile(Name))
				{
					continue;
				}
				const FString Here = Path.IsEmpty() ? FString(Name) : Path + TEXT(".") + Name;
				const FCabValue Old = Get(Merged, Name);
				if (!Old)
				{
					if (!HasPrefix(Name, Pack))
					{
						return Bad(ECabPackProblem::UnknownId, Here);
					}
					// Unreal's JSON objects ignore case, so two names that differ only in that would become one
					if (!IsGoodNewId(Name, Pack, false) || Merged->HasField(Name))
					{
						return Bad(ECabPackProblem::BadId, Here);
					}
					TArray<FCabValue> Others;
					Ours->Values.GenerateValueArray(Others);
					if (!IsLike(Others, Field.Value, Here, Here))
					{
						return false;
					}
					Merged->SetField(Name, Field.Value);
					State.SetBy.Add(Doc + TEXT("||") + Here, Pack);
					continue;
				}
				FCabObject Group = AsObject(Old);
				if (Group && Field.Value->Type == EJson::Object)
				{
					if (!MergeLoose(Doc, Group, AsObject(Field.Value), Here))
					{
						return false;
					}
					Merged->SetField(Name, MakeShared<FJsonValueObject>(Group));
					continue;
				}
				if (!IsLike(MakeConstArrayView(&Old, 1), Field.Value, Here, Here))
				{
					return false;
				}
				Record(Doc, FString(), Here, GameId, Old, Field.Value);
				Merged->SetField(Name, Field.Value);
			}
			Ours = Merged;
			return true;
		}

		/** A value inside an item, against every value that our own items have in that place. */
		bool FitsShape(const FString& Path, const FCabValue& Value, const FString& Id)
		{
			if (const FCabModel::FShape* Shape = Model.Shapes.Find(Path))
			{
				if (!(Shape->Types & (1u << (uint32)Value->Type)))
				{
					return Bad(ECabPackProblem::WrongType, Id);
				}
				double Number = 0;
				if (Value->Type == EJson::Number && Shape->bNeverNegative && Value->TryGetNumber(Number) && Number < 0)
				{
					return Bad(ECabPackProblem::OutOfRange, Id);
				}
			}
			if (Value->Type == EJson::Number && !HasSaneNumbers(Value))
			{
				return Bad(ECabPackProblem::OutOfRange, Id);
			}
			for (const FCabValue& One : AsList(Value))
			{
				if (!FitsShape(Path + TEXT("[]"), One, Id))
				{
					return false;
				}
			}
			if (const FCabObject Object = AsObject(Value))
			{
				for (const auto& Field : Object->Values)
				{
					if (!FitsShape(Path + TEXT(".") + Field.Key.ToView(), Field.Value, Id))
					{
						return false;
					}
				}
			}
			return true;
		}

		bool MergeFields(const FString& Table, const FString& Id, const FString& Owner, FCabObject& Ours, const FCabObject& Theirs, const FString& Path)
		{
			const FCabObject Merged = Copy(Ours);
			for (const auto& Field : Theirs->Values)
			{
				const FStringView Name = Field.Key.ToView();
				const FString Here = Path.IsEmpty() ? FString(Name) : Path + TEXT(".") + Name;
				const FCabValue Old = Get(Merged, Name);
				FCabObject Group = AsObject(Old);
				if (!Old && Merged->HasField(Name))
				{
					return Bad(ECabPackProblem::UnknownField, Id); // It differs only in case
				}
				if (Group && Field.Value->Type == EJson::Object)
				{
					if (!MergeFields(Table, Id, Owner, Group, AsObject(Field.Value), Here))
					{
						return false;
					}
					Merged->SetField(Name, MakeShared<FJsonValueObject>(Group));
					continue;
				}
				if (Old)
				{
					Record(Table, Id, Here, Owner, Old, Field.Value);
				}
				else
				{
					State.SetBy.Add(Table + TEXT("|") + Id + TEXT("|") + Here, Pack);
				}
				Merged->SetField(Name, Field.Value);
			}
			Ours = Merged;
			return true;
		}

		/** Our own items are added as they are. */
		bool AddOurs(const FString& Table, const FString& Id, const FCabObject& Fields)
		{
			FCabTable& Into = State.Tables.FindOrAdd(Table);
			if (Into.Index.Contains(Id))
			{
				return Bad(ECabPackProblem::RepeatedId, Id);
			}
			Into.Index.Add(Id, Into.Items.Num());
			Into.Items.Add(MakeShared<FCabItem>(FCabItem{Id, File, GameId, Fields}));
			return true;
		}

		bool MergeItem(const FString& Table, const FString& Id, const FCabObject& Fields, FCabWords& Seen, TArray<FCabGiven>& Given)
		{
			FCabTable& Into = State.Tables.FindOrAdd(Table);
			const int32* At = Into.Index.Find(Id);
			if (!At && !HasPrefix(Id, Pack))
			{
				return Bad(ECabPackProblem::UnknownId, Id);
			}
			if (!At && !IsGoodNewId(Id, Pack, true))
			{
				return Bad(ECabPackProblem::BadId, Id);
			}
			// An action does nothing without code for it, and a pack has none
			if (!At && Table == TEXT("controls"))
			{
				return Bad(ECabPackProblem::UnknownId, Id);
			}
			if (Seen.Contains(Id))
			{
				return Bad(ECabPackProblem::RepeatedId, Id);
			}
			Seen.Add(Id);
			const TSharedPtr<const FCabItem> Old = At ? Into.Items[*At] : nullptr;
			if (Old && !Same(Old->File, File))
			{
				return Bad(ECabPackProblem::BadId, Id);
			}
			const TArray<FString>* Columns = Model.Columns.Find(Table);
			for (const auto& Field : Fields->Values)
			{
				const FString Path = Table + TEXT(".") + Field.Key.ToView();
				if (!Columns && !Model.Shapes.Contains(Path) && !Field.Key.ToView().Equals(TEXT("note")))
				{
					return Bad(ECabPackProblem::UnknownField, Id);
				}
				if (!Columns && !FitsShape(Path, Field.Value, Id))
				{
					return false;
				}
			}

			FCabItem New = Old ? *Old : FCabItem{Id, File, Pack, Fields};
			if (Old)
			{
				if (!MergeFields(Table, Id, Old->Pack, New.Fields, Fields, FString()))
				{
					return false;
				}
				Into.Items[*At] = MakeShared<FCabItem>(New);
			}
			else
			{
				for (const FString& Needed : Model.Required.FindRef(Table))
				{
					// A cab may do without a trait. All of ours happen to have one
					if (!Get(Fields, Needed) && !(Table == TEXT("cabs") && Needed == TEXT("trait")))
					{
						return Bad(ECabPackProblem::MissingField, Id);
					}
				}
				if (Columns)
				{
					New.Fields = Copy(Fields);
					for (const FString& Column : *Columns)
					{
						if (!Get(Fields, Column))
						{
							New.Fields->SetStringField(Column, FString());
						}
					}
				}
				Into.Index.Add(Id, Into.Items.Num());
				Into.Items.Add(MakeShared<FCabItem>(New));
			}
			Given.Add({Table, Id, File, Fields, !Old});
			return true;
		}
	};

	struct FPlace
	{
		FString Table; // Or the name of a JSON file
		FString Stem;  // For missions and script
		bool bCsv = false;
	};

	bool FindPlace(const FString& File, FPlace& Out)
	{
		FString Name;
		Out.bCsv = File.EndsWith(TEXT(".csv"), ESearchCase::CaseSensitive);
		if (Out.bCsv)
		{
			Name = File.LeftChop(4);
		}
		else if (File.EndsWith(TEXT(".json"), ESearchCase::CaseSensitive))
		{
			Name = File.LeftChop(5);
		}
		for (const FString& Folder : {Missions, Script})
		{
			if (Name.StartsWith(Folder + TEXT("/"), ESearchCase::CaseSensitive) && Out.bCsv == (Folder == Script))
			{
				Out.Table = Folder;
				Out.Stem = Name.RightChop(Folder.Len() + 1);
				return !Out.Stem.IsEmpty() && !Out.Stem.Contains(TEXT("/"));
			}
		}
		Out.Table = Name;
		auto IsName = [&Name](const TCHAR* One) { return Same(Name, One); };
		return Out.bCsv ? Algo::AnyOf(CsvFiles, IsName) : Algo::AnyOf(JsonFiles, IsName);
	}

	/** Cells as the fields of an item. Empty ones are left out of a pack's. */
	FCabObject RowFields(const TArray<FString>& Columns, const TArray<FString>& Row, bool bEmptyToo)
	{
		const FCabObject Fields = MakeShared<FJsonObject>();
		for (int32 At = 0; At < Columns.Num(); ++At)
		{
			if (bEmptyToo || !Row[At].IsEmpty())
			{
				Fields->SetStringField(Columns[At], Row[At]);
			}
		}
		return Fields;
	}

	void LearnShape(const FString& Path, const FCabValue& Value, FCabModel& Model)
	{
		FCabModel::FShape& Shape = Model.Shapes.FindOrAdd(Path);
		Shape.Types |= 1u << (uint32)Value->Type;
		double Number = 0;
		if (Value->Type == EJson::Number && Value->TryGetNumber(Number) && Number < 0)
		{
			Shape.bNeverNegative = false;
		}
		for (const FCabValue& One : AsList(Value))
		{
			LearnShape(Path + TEXT("[]"), One, Model);
		}
		if (const FCabObject Object = AsObject(Value))
		{
			for (const auto& Field : Object->Values)
			{
				LearnShape(Path + TEXT(".") + Field.Key.ToView(), Field.Value, Model);
			}
		}
	}

	/** Fields that every item of a table has, and that are not empty. */
	TArray<FString> FindRequired(const FCabTable& Table)
	{
		TArray<FString> Out;
		for (const auto& Field : Table.Items[0]->Fields->Values)
		{
			const FString Name(Field.Key.ToView());
			const bool bAll = Algo::AllOf(Table.Items, [&Name](const TSharedPtr<const FCabItem>& Item)
			{
				const FCabValue Value = Get(Item->Fields, Name);
				return Value && (Value->Type != EJson::String || !AsText(Value).IsEmpty());
			});
			if (bAll)
			{
				Out.Add(Name);
			}
		}
		return Out;
	}

	/** A list at the top of one of our files is a table if each thing in it has an ID. */
	bool IsTable(const FCabValue& Value)
	{
		return !AsList(Value).IsEmpty() && Algo::AllOf(AsList(Value), [](const FCabValue& One) { return !AsText(Get(AsObject(One), TEXT("id"))).IsEmpty(); });
	}

	bool ReadOurs(FMerger& Merger, const FPlace& Place, const FString& Text, FCabModel& Model, ECabPackProblem& Problem)
	{
		Problem = ECabPackProblem::BadFile;
		if (Place.bCsv)
		{
			TArray<FString> Columns;
			TArray<TArray<FString>> Rows;
			if (!ReadCsv(Text, Columns, Rows))
			{
				return false;
			}
			Model.Columns.Add(Place.Table, Columns);
			for (const TArray<FString>& Row : Rows)
			{
				const FCabObject Fields = RowFields(Columns, Row, true);
				if (!Merger.AddOurs(Place.Table, AsText(Get(Fields, TEXT("id"))), Fields))
				{
					return false;
				}
			}
			return true;
		}
		FCabObject Object;
		if (!ReadJson(Text, FCabPackLimits().MaxDepth, Object, Problem))
		{
			return false;
		}
		if (Place.Table == Missions)
		{
			return Merger.AddOurs(Missions, AsText(Get(Object, TEXT("id"))), Object);
		}
		const FCabObject Loose = MakeShared<FJsonObject>();
		for (const auto& Field : Object->Values)
		{
			const FStringView Name = Field.Key.ToView();
			if (!IsTable(Field.Value))
			{
				Loose->SetField(Name, Field.Value);
				continue;
			}
			for (const FCabValue& One : AsList(Field.Value))
			{
				if (!Merger.AddOurs(Place.Table + TEXT("/") + Name, AsText(Get(AsObject(One), TEXT("id"))), AsObject(One)))
				{
					return false;
				}
			}
		}
		Merger.State.Docs.Add(Place.Table, Loose);
		return true;
	}
}

const FCabItem* FCabState::Find(const FString& Table, const FString& Id) const
{
	const FCabTable* In = Tables.Find(Table);
	return In ? In->Find(Id) : nullptr;
}

FCabValue FCabState::Value(const FString& File, FStringView Path) const
{
	return Dig(Docs.FindRef(File), Path);
}

bool CabContent::IsDataFile(const FString& File)
{
	FPlace Place;
	return FindPlace(File, Place);
}

bool CabContent::LoadGame(const FString& Folder, FCabState& State, FCabModel& Model, TArray<FString>& Problems)
{
	TArray<FString> Files, Found;
	for (const TCHAR* Name : CsvFiles)
	{
		Files.Add(FString(Name) + TEXT(".csv"));
	}
	for (const TCHAR* Name : JsonFiles)
	{
		Files.Add(FString(Name) + TEXT(".json"));
	}
	FCabFault Fault;
	for (const FString& Inside : {Missions, Script})
	{
		TArray<FString> Names;
		ListFiles(Folder / Inside, 0, MAX_int32, Names, Fault);
		int32 Count = 0;
		for (const FString& Name : Names)
		{
			const FString File = Inside + TEXT("/") + Name;
			if (IsDataFile(File))
			{
				Files.Add(File);
				++Count;
			}
		}
		if (Count == 0)
		{
			Problems.Add(FString::Printf(TEXT("%s/ has no data files"), *Inside));
		}
	}
	for (const FString& File : Files)
	{
		FString Text;
		int64 Bytes;
		FPlace Place;
		FindPlace(File, Place);
		Fault = FCabFault();
		ECabPackProblem Problem = ECabPackProblem::BadFile;
		FMerger Merger{State, Model, GameId, File, Fault};
		if (!ReadText(Folder / File, FCabPackLimits().MaxFileBytes, Text, Bytes, Problem) || !ReadOurs(Merger, Place, Text, Model, Problem))
		{
			Problems.Add(FString::Printf(TEXT("%s is missing or cannot be read%s%s"), *File, Fault.Id.IsEmpty() ? TEXT("") : TEXT(": this ID is there twice: "), *Fault.Id));
		}
	}
	if (!Problems.IsEmpty())
	{
		return false;
	}

	TArray<FCabGiven> Ours;
	for (const TPair<FString, FCabTable>& Table : State.Tables)
	{
		Model.Required.Add(Table.Key, FindRequired(Table.Value));
		for (const TSharedPtr<const FCabItem>& Item : Table.Value.Items)
		{
			Ours.Add({Table.Key, Item->Id, Item->File, Item->Fields, true});
			for (const auto& Field : Item->Fields->Values)
			{
				LearnShape(Table.Key + TEXT(".") + Field.Key.ToView(), Field.Value, Model);
			}
		}
	}
	for (const TPair<FString, FCabObject>& Doc : State.Docs)
	{
		Ours.Add({Doc.Key, FString(), Doc.Key + TEXT(".json"), Doc.Value, false});
	}
	LearnWords(Ours, Model);
	// Our own content goes through the same checks as every pack
	for (const FCabGiven& One : Ours)
	{
		Fault = FCabFault();
		if (!Check(State, Model, {One}, Fault))
		{
			Problems.Add(FString::Printf(TEXT("%s: %s breaks a rule for packs (%d)"), *Fault.File, *Fault.Id, (int32)Fault.Problem));
		}
	}
	return true;
}

bool CabContent::Merge(FCabState& State, const FCabModel& Model, const FString& Pack, const FString& File, const FString& Text, int32 MaxDepth, TArray<FCabGiven>& Given, FCabFault& Fault)
{
	FPlace Place;
	FindPlace(File, Place);
	FMerger Merger{State, Model, Pack, File, Fault};
	FCabWords Seen;
	if (Place.bCsv)
	{
		TArray<FString> Columns;
		TArray<TArray<FString>> Rows;
		if (!ReadCsv(Text, Columns, Rows))
		{
			return Merger.Bad(ECabPackProblem::BadFile, FString());
		}
		const TArray<FString> Known = Model.Columns.FindRef(Place.Table);
		for (const FString& Column : Columns)
		{
			if (!Known.ContainsByPredicate([&Column](const FString& One) { return Same(One, Column); }))
			{
				return Merger.Bad(ECabPackProblem::UnknownField, FString());
			}
		}
		for (const TArray<FString>& Row : Rows)
		{
			const FCabObject Fields = RowFields(Columns, Row, false);
			const FString Id = AsText(Get(Fields, TEXT("id")));
			if (Id.IsEmpty())
			{
				return Merger.Bad(ECabPackProblem::BadFile, FString());
			}
			if (!Merger.MergeItem(Place.Table, Id, Fields, Seen, Given))
			{
				return false;
			}
		}
		return true;
	}

	FCabObject Object;
	ECabPackProblem Problem;
	if (!ReadJson(Text, MaxDepth, Object, Problem))
	{
		return Merger.Bad(Problem, FString());
	}
	if (Place.Table == Missions)
	{
		const FString Id = AsText(Get(Object, TEXT("id")));
		if (Id.IsEmpty())
		{
			return Merger.Bad(ECabPackProblem::MissingField, FString());
		}
		// extra:night_run is in night_run.json, whichever pack it is from
		int32 Colon = INDEX_NONE;
		Id.FindChar(':', Colon);
		const bool bKnown = State.Find(Missions, Id) != nullptr;
		if ((bKnown || HasPrefix(Id, Pack)) && !Same(Id.RightChop(Colon + 1), Place.Stem))
		{
			return Merger.Bad(ECabPackProblem::BadId, Id);
		}
		return Merger.MergeItem(Missions, Id, Object, Seen, Given);
	}

	const FCabObject Loose = MakeShared<FJsonObject>();
	for (const auto& Field : Object->Values)
	{
		const FString Name(Field.Key.ToView());
		const FString Table = Place.Table + TEXT("/") + Name;
		if (!State.Tables.Contains(Table))
		{
			Loose->SetField(Name, Field.Value);
			continue;
		}
		if (Field.Value->Type != EJson::Array)
		{
			return Merger.Bad(ECabPackProblem::WrongType, Name);
		}
		Seen.Reset();
		for (const FCabValue& One : AsList(Field.Value))
		{
			const FString Id = AsText(Get(AsObject(One), TEXT("id")));
			if (Id.IsEmpty())
			{
				return Merger.Bad(AsObject(One) ? ECabPackProblem::MissingField : ECabPackProblem::WrongType, Name);
			}
			if (!Merger.MergeItem(Table, Id, AsObject(One), Seen, Given))
			{
				return false;
			}
		}
	}
	FCabObject& Ours = State.Docs.FindChecked(Place.Table);
	if (!Merger.MergeLoose(Place.Table, Ours, Loose, FString()))
	{
		return false;
	}
	Given.Add({Place.Table, FString(), File, Loose, false});
	return true;
}
