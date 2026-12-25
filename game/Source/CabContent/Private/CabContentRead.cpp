#include "CabContentParts.h"

#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#if PLATFORM_UNIX
#include <sys/stat.h>
#endif

namespace
{
	bool IsUtf8(const uint8* Byte, int64 Count)
	{
		for (int64 At = 0; At < Count;)
		{
			const uint8 First = Byte[At++];
			if (First < 0x80)
			{
				continue;
			}
			const int32 More = First >= 0xF0 ? 3 : First >= 0xE0 ? 2 : 1;
			if (First < 0xC2 || First > 0xF4 || At + More > Count)
			{
				return false;
			}
			// These rule out characters written too long, halves of a pair, and numbers past the last character
			const uint8 Low = First == 0xE0 ? 0xA0 : First == 0xF0 ? 0x90 : 0x80;
			const uint8 High = First == 0xED ? 0x9F : First == 0xF4 ? 0x8F : 0xBF;
			if (Byte[At] < Low || Byte[At] > High)
			{
				return false;
			}
			for (int32 Next = 1; Next < More; ++Next)
			{
				if ((Byte[At + Next] & 0xC0) != 0x80)
				{
					return false;
				}
			}
			At += More;
		}
		return true;
	}

	bool HasControls(FStringView Text)
	{
		for (const TCHAR Letter : Text)
		{
			if (Letter < 32 && Letter != '\n' && Letter != '\r' && Letter != '\t')
			{
				return true;
			}
		}
		return false;
	}

	/** JSON can write a control character as six ordinary ones, so look again after reading. */
	bool HasControls(const FCabValue& Value)
	{
		if (!Value)
		{
			return true;
		}
		if (Value->Type == EJson::String)
		{
			return HasControls(FStringView(CabContent::AsText(Value)));
		}
		if (Value->Type == EJson::Array)
		{
			return CabContent::AsList(Value).ContainsByPredicate([](const FCabValue& One) { return HasControls(One); });
		}
		if (const FCabObject Object = CabContent::AsObject(Value))
		{
			for (const auto& Field : Object->Values)
			{
				if (HasControls(Field.Key.ToView()) || HasControls(Field.Value))
				{
					return true;
				}
			}
		}
		return false;
	}

	/** Left counts files and folders down, so that a huge folder is not even listed to its end. */
	bool ListInto(const FString& Folder, const FString& Inside, int32 Depth, int32& Left, TArray<FString>& Out, FCabFault& Fault)
	{
		if (Depth < 0)
		{
			return Fault.Set(ECabPackProblem::TooBig, Inside);
		}
		TArray<TPair<FString, bool>> Found;
		FPlatformFileManager::Get().GetPlatformFile().IterateDirectory(*(Folder / Inside), [&Found, &Left](const TCHAR* Path, bool bFolder)
		{
			Found.Emplace(FPaths::GetCleanFilename(Path), bFolder);
			return --Left >= 0;
		});
		if (Left < 0)
		{
			return Fault.Set(ECabPackProblem::TooBig, Inside);
		}
		Found.Sort([](const TPair<FString, bool>& A, const TPair<FString, bool>& B) { return A.Key.Compare(B.Key, ESearchCase::CaseSensitive) < 0; });
		for (const TPair<FString, bool>& One : Found)
		{
			const FString Path = Inside.IsEmpty() ? One.Key : Inside + TEXT("/") + One.Key;
			if (!CabContent::IsRealFile(Folder / Path))
			{
				return Fault.Set(ECabPackProblem::OutsideFolder, Path);
			}
			if (!One.Value)
			{
				Out.Add(Path);
			}
			else if (!ListInto(Folder, Path, Depth - 1, Left, Out, Fault))
			{
				return false;
			}
		}
		return true;
	}

	void CollectInto(const FCabValue& Value, TArrayView<const FString> Path, TArray<FCabValue>& Out)
	{
		if (!Value)
		{
			return;
		}
		if (Path.IsEmpty())
		{
			Out.Add(Value);
		}
		else if (Path[0] == TEXT("[]"))
		{
			for (const FCabValue& One : CabContent::AsList(Value))
			{
				CollectInto(One, Path.RightChop(1), Out);
			}
		}
		else if (const FCabObject Object = CabContent::AsObject(Value))
		{
			if (Path[0] != TEXT("*"))
			{
				CollectInto(CabContent::Get(Object, Path[0]), Path.RightChop(1), Out);
				return;
			}
			for (const auto& Field : Object->Values)
			{
				CollectInto(Field.Value, Path.RightChop(1), Out);
			}
		}
	}
}

bool CabContent::IsRealFile(const FString& Path)
{
#if PLATFORM_UNIX
	// Unreal's own IsSymlink follows the link on Linux, so it never sees one
	struct stat Info;
	return lstat(TCHAR_TO_UTF8(*FPaths::ConvertRelativePathToFull(Path)), &Info) == 0 && (S_ISREG(Info.st_mode) || S_ISDIR(Info.st_mode));
#else
	return FPlatformFileManager::Get().GetPlatformFile().IsSymlink(*Path) != ESymlinkResult::Symlink;
#endif
}

bool CabContent::ListFiles(const FString& Folder, int32 MaxDepth, int32 MaxAll, TArray<FString>& Out, FCabFault& Fault)
{
	return ListInto(Folder, FString(), MaxDepth, MaxAll, Out, Fault);
}

bool CabContent::ReadText(const FString& FullPath, int64 MaxBytes, FString& Out, int64& OutBytes, ECabPackProblem& Problem)
{
	const TUniquePtr<IFileHandle> File(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*FullPath));
	OutBytes = File ? File->Size() : -1;
	Problem = OutBytes > MaxBytes ? ECabPackProblem::TooBig : ECabPackProblem::BadFile;
	if (OutBytes < 0 || OutBytes > MaxBytes || OutBytes > MAX_int32 / 4)
	{
		return false;
	}
	TArray<uint8> Bytes;
	Bytes.SetNumUninitialized((int32)OutBytes);
	if (OutBytes > 0 && !File->Read(Bytes.GetData(), OutBytes))
	{
		return false;
	}
	// Spreadsheets on Windows put this mark at the start
	const int32 Start = Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF ? 3 : 0;
	const int32 Count = Bytes.Num() - Start;
	if (!IsUtf8(Bytes.GetData() + Start, Count))
	{
		return false;
	}
	const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + Start), Count);
	Out = FString::ConstructFromPtrSize(Text.Get(), Text.Length());
	return !HasControls(FStringView(Out));
}

bool CabContent::ReadJson(const FString& Text, int32 MaxDepth, FCabObject& Out, ECabPackProblem& Problem)
{
	// Thousands of brackets inside each other could crash whatever reads them, so count first
	int32 Depth = 0;
	bool bWords = false;
	for (int32 At = 0; At < Text.Len(); ++At)
	{
		const TCHAR Letter = Text[At];
		if (bWords)
		{
			At += Letter == '\\';
			bWords = Letter != '"';
		}
		else if (Letter == '"')
		{
			bWords = true;
		}
		else if (Letter == '{' || Letter == '[')
		{
			if (++Depth > MaxDepth)
			{
				Problem = ECabPackProblem::TooBig;
				return false;
			}
		}
		else if (Letter == '}' || Letter == ']')
		{
			--Depth;
		}
	}
	Problem = ECabPackProblem::BadFile;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	return FJsonSerializer::Deserialize(Reader, Out) && Out && !HasControls(MakeShared<FJsonValueObject>(Out));
}

bool CabContent::ReadCsv(const FString& Text, TArray<FString>& Columns, TArray<TArray<FString>>& Rows)
{
	TArray<FString> Row;
	FString Cell;
	bool bQuoted = false, bAny = false;
	auto EndRow = [&]()
	{
		Row.Add(MoveTemp(Cell));
		Cell.Reset();
		const bool bBlank = !bAny;
		bAny = false;
		if (!bBlank && Columns.IsEmpty())
		{
			Columns = Row;
		}
		else if (!bBlank)
		{
			if (Row.Num() != Columns.Num())
			{
				return false;
			}
			Rows.Add(Row);
		}
		Row.Reset();
		return true;
	};
	for (int32 At = 0; At < Text.Len(); ++At)
	{
		const TCHAR Letter = Text[At];
		if (bQuoted)
		{
			if (Letter != '"')
			{
				Cell.AppendChar(Letter);
			}
			else if (At + 1 < Text.Len() && Text[At + 1] == '"')
			{
				Cell.AppendChar(Letter);
				++At;
			}
			else
			{
				bQuoted = false;
			}
		}
		else if (Letter == '\n' || Letter == '\r')
		{
			At += Letter == '\r' && At + 1 < Text.Len() && Text[At + 1] == '\n';
			if (!EndRow())
			{
				return false;
			}
		}
		else
		{
			bAny = true;
			if (Letter == ',')
			{
				Row.Add(MoveTemp(Cell));
				Cell.Reset();
			}
			else if (Letter == '"' && Cell.IsEmpty())
			{
				bQuoted = true;
			}
			else
			{
				Cell.AppendChar(Letter);
			}
		}
	}
	if (bQuoted || (bAny && !EndRow()))
	{
		return false;
	}
	FCabWords Seen;
	for (const FString& Column : Columns)
	{
		if (Seen.Contains(Column))
		{
			return false;
		}
		Seen.Add(Column);
	}
	return Seen.Contains(TEXT("id"));
}

FCabValue CabContent::Get(const FCabObject& Object, FStringView Key)
{
	if (Object)
	{
		const UE::FSharedString Name(Key);
		for (auto Field = Object->Values.CreateConstKeyIterator(Name); Field; ++Field)
		{
			if (Field.Key().ToView().Equals(Key, ESearchCase::CaseSensitive))
			{
				return Field.Value();
			}
		}
	}
	return nullptr;
}

FCabValue CabContent::Dig(const FCabObject& Object, FStringView Path)
{
	FCabObject Here = Object;
	while (true)
	{
		int32 Dot;
		if (!Path.FindChar('.', Dot))
		{
			return Get(Here, Path);
		}
		Here = AsObject(Get(Here, Path.Left(Dot)));
		Path.RightChopInline(Dot + 1);
	}
}

FCabObject CabContent::AsObject(const FCabValue& Value)
{
	return Value && Value->Type == EJson::Object ? Value->AsObject() : nullptr;
}

const TArray<FCabValue>& CabContent::AsList(const FCabValue& Value)
{
	static const TArray<FCabValue> None;
	return Value && Value->Type == EJson::Array ? Value->AsArray() : None;
}

FString CabContent::AsText(const FCabValue& Value)
{
	return Value && Value->Type == EJson::String ? Value->AsString() : FString();
}

FString CabContent::Write(const FCabValue& Value)
{
	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(TArray<FCabValue>({Value}), Writer);
	return Out.Mid(1, Out.Len() - 2); // Without the brackets of the list
}

bool CabContent::IsPlainNumber(const FString& Text)
{
	int32 At = Text.StartsWith(TEXT("-")) ? 1 : 0;
	const int32 First = At;
	int32 Dot = INDEX_NONE;
	for (; At < Text.Len(); ++At)
	{
		if (Text[At] == '.' && Dot == INDEX_NONE && At > First)
		{
			Dot = At;
		}
		else if (Text[At] < '0' || Text[At] > '9')
		{
			return false;
		}
	}
	return At > First && Dot != At - 1;
}

TArray<FCabValue> CabContent::Collect(const FCabObject& Object, const FString& Path)
{
	TArray<FString> Parts;
	Path.Replace(TEXT("[]"), TEXT(".[]")).ParseIntoArray(Parts, TEXT("."));
	TArray<FCabValue> Out;
	if (Object)
	{
		CollectInto(MakeShared<FJsonValueObject>(Object), Parts, Out);
	}
	return Out;
}
