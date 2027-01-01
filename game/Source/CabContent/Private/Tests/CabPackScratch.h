#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabContent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if PLATFORM_LINUX
#include <unistd.h>
#endif

/** A folder of packs made for one test and thrown away after it. Loads them on top of the real content. */
class FCabPackScratch
{
public:
	explicit FCabPackScratch(const TCHAR* TestName)
		: Root(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CabContentTests") / TestName))
	{
		Clear();
		IFileManager::Get().MakeDirectory(*Root, true);
		Options.GameFolder = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("../content"));
		Options.GameVersion = TEXT("0.10");
	}

	~FCabPackScratch() { Clear(); }

	/** Adds a pack after the others, with a good pack.json. Its ID is its folder's name. Needs is a JSON list. */
	void Pack(const FString& Name, const TCHAR* Needs = TEXT("[]"))
	{
		Write(Name, TEXT("pack.json"), FString::Printf(
			TEXT("{\"id\": \"%s\", \"name\": \"The %s pack\", \"version\": \"1.0\", \"author\": \"Somebody\", \"game_version\": \"0.10\", \"needs\": %s}"),
			*Name, *Name, Needs));
		Add(Name);
	}

	void Add(const FString& Name) { Options.PackFolders.Add(Root / Name); }

	void Write(const FString& Pack, const FString& File, const FString& Body)
	{
		FFileHelper::SaveStringToFile(Body, *(Root / Pack / File), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	void WriteBytes(const FString& Pack, const FString& File, const TArray<uint8>& Bytes)
	{
		FFileHelper::SaveArrayToFile(Bytes, *(Root / Pack / File));
	}

	/** Makes a link inside a pack to something in this scratch folder. False if this system has none. */
	bool Link(const FString& Target, const FString& From)
	{
#if PLATFORM_LINUX
		const FString Link = Root / From;
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Link), true);
		if (symlink(TCHAR_TO_UTF8(*(Root / Target)), TCHAR_TO_UTF8(*Link)) == 0)
		{
			Links.Add(Link);
			return true;
		}
#endif
		return false;
	}

	TSharedRef<const FCabContent> Load() const { return FCabContent::Load(Options); }

	FString Root;
	FCabContentOptions Options;

private:
	void Clear()
	{
#if PLATFORM_LINUX
		for (const FString& Link : Links)
		{
			unlink(TCHAR_TO_UTF8(*Link));
		}
#endif
		IFileManager::Get().DeleteDirectory(*Root, false, true);
	}

	TArray<FString> Links;
};

namespace CabContentTest
{
	/** Letter for letter. TestEqual ignores case. */
	inline void Same(FAutomationTestBase& Test, const FString& What, const FString& Got, const FString& Want)
	{
		if (!Got.Equals(Want, ESearchCase::CaseSensitive))
		{
			Test.AddError(FString::Printf(TEXT("%s: got \"%s\", not \"%s\""), *What, *Got, *Want));
		}
	}

	inline void Same(FAutomationTestBase& Test, const FString& What, const TOptional<double>& Got, double Want)
	{
		if (!Got.IsSet())
		{
			Test.AddError(FString::Printf(TEXT("%s: no number, not %g"), *What, Want));
		}
		else if (!FMath::IsNearlyEqual(Got.GetValue(), Want, 1e-9))
		{
			Test.AddError(FString::Printf(TEXT("%s: got %g, not %g"), *What, Got.GetValue(), Want));
		}
	}

	/** A field of an item, as text. Says so if there is no such item. */
	inline void SameField(FAutomationTestBase& Test, const FCabContent& Content, const TCHAR* Table, const TCHAR* Id, const TCHAR* Field, const FString& Want)
	{
		const FString What = FString::Printf(TEXT("%s %s, %s"), Table, Id, Field);
		if (const FCabItem* Item = Content.Find(Table, Id))
		{
			Same(Test, What, Item->Text(Field), Want);
		}
		else
		{
			Test.AddError(What + TEXT(": not found"));
		}
	}

	inline const FCabPackReport* Report(FAutomationTestBase& Test, const FCabContent& Content, const FString& Folder)
	{
		for (const FCabPackReport& Pack : Content.Packs())
		{
			if (Pack.Folder.Equals(Folder, ESearchCase::CaseSensitive))
			{
				return &Pack;
			}
		}
		Test.AddError(Folder + TEXT(": the loader says nothing about this pack"));
		return nullptr;
	}

	inline void IsOn(FAutomationTestBase& Test, const FCabContent& Content, const FString& Folder)
	{
		if (const FCabPackReport* Pack = Report(Test, Content, Folder))
		{
			if (!Pack->bOn || Pack->Problem != ECabPackProblem::None || !Pack->Message.IsEmpty())
			{
				Test.AddError(FString::Printf(TEXT("%s: should be on. Problem %d in %s, %s"), *Folder, (int32)Pack->Problem, *Pack->ProblemFile, *Pack->ProblemId));
			}
		}
	}

	/** The pack is off for this reason, and the player is told in the words of text.csv. */
	inline void IsOff(FAutomationTestBase& Test, const FCabContent& Content, const FString& Folder, ECabPackProblem Problem, const FString& File, const FString& Id, const FString& ShownName)
	{
		const FCabPackReport* Pack = Report(Test, Content, Folder);
		if (!Pack)
		{
			return;
		}
		Test.TestFalse(Folder + TEXT(" is off"), Pack->bOn);
		Test.TestEqual(Folder + TEXT(", problem"), (int32)Pack->Problem, (int32)Problem);
		Same(Test, Folder + TEXT(", file"), Pack->ProblemFile, File);
		Same(Test, Folder + TEXT(", ID"), Pack->ProblemId, Id);
		const FCabPackReport* Other = Content.Packs().FindByPredicate([&Id](const FCabPackReport& One) { return One.Id == Id; });
		const FString Why = Problem == ECabPackProblem::GameVersion ? FString(TEXT("it needs another version of the game. Is yours up to date?"))
			: Problem == ECabPackProblem::MissingNeed ? FString::Printf(TEXT("it needs %s, which isn't here or doesn't work."), Other ? *Other->Name : *Id) : FString(TEXT("part of it is broken. The rest is fine."));
		Same(Test, Folder + TEXT(", message"), Pack->Message, ShownName + TEXT(" was left out, because ") + Why);
	}

	/** A pack with one thing wrong. The pack is named after it. */
	struct FBroken
	{
		const TCHAR* Pack;
		const TCHAR* File;
		FString Body; // Empty if the test has written the file already
		ECabPackProblem Problem;
		const TCHAR* Id;
	};

	/**
	 * Loads all the broken packs together, with a good one after them. Each must be switched off for the
	 * right reason, leave nothing behind, and harm neither the game nor the good one.
	 */
	inline void AllRefused(FAutomationTestBase& Test, FCabPackScratch& Scratch, const TArray<FBroken>& Cases)
	{
		for (const FBroken& Case : Cases)
		{
			Scratch.Pack(Case.Pack);
			if (!Case.Body.IsEmpty())
			{
				Scratch.Write(Case.Pack, Case.File, Case.Body);
			}
		}
		Scratch.Pack(TEXT("good"));
		Scratch.Write(TEXT("good"), TEXT("tuning.json"), TEXT("{\"camera\": {\"back_m\": 13}}"));

		const TSharedRef<const FCabContent> Content = Scratch.Load();
		Test.TestTrue(TEXT("The game is ready"), Content->IsReady());
		for (const FBroken& Case : Cases)
		{
			IsOff(Test, *Content, Case.Pack, Case.Problem, Case.File, Case.Id, FString::Printf(TEXT("The %s pack"), Case.Pack));
		}
		IsOn(Test, *Content, TEXT("good"));
		Same(Test, TEXT("The good pack's number"), Content->Tuning(TEXT("camera.back_m")), 13);
		Test.TestEqual(TEXT("Only the good pack changed something"), Content->Overrides().Num(), 1);
	}
}

#endif
