#pragma once

#include "CabDebugMenu.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CabDebugTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	inline FString Content(const TCHAR* File) { return FPaths::ProjectDir() / TEXT("../content") / File; }

	// A stand-in for the rest of the game, for two players, that remembers what was asked of it.
	struct FGame
	{
		TArray<int32> Players = { 0, 1 };
		TArray<TPair<int32, FVector>> Moves;
		FString CannotMove;
		TMap<FString, FCabDebugTuning> Tuning;
		TArray<FCabDebugPack> Packs;
		TArray<FString> ReloadMessages;
		bool bReloads = true;
		int32 Reloads = 0;
		FCabDebugFrames Frames;

		FGame()
		{
			// Two numbers from content/tuning.json. A pack has changed the second.
			Tuning.Add(TEXT("flight.brake_200_to_0_s"), { TEXT("2.5"), TEXT("game"), {} });
			Tuning.Add(TEXT("flight.climb_ms"), { TEXT("31"), TEXT("mypack"), { TEXT("game") } });
			Packs.Add({ TEXT("game"), TEXT("1.0"), ECabDebugPackState::On, {} });
			Packs.Add({ TEXT("mypack"), TEXT("0.3"), ECabDebugPackState::Off, {} });
			Packs.Add({ TEXT("badpack"), TEXT("2.0"), ECabDebugPackState::Broken, { TEXT("tuning.json has no number called flight.wings") } });
		}

		// The menu words come back in angle brackets, so a test can tell which one was used.
		FCabDebugSources Sources()
		{
			FCabDebugSources S;
			S.Word = [](const FString& Id) { return TEXT("<") + Id + TEXT(">"); };
			S.Players = [this] { return Players; };
			// docs/production/technical-plan.md, shared measurements
			S.City = [] { return FBox(FVector(-2500, -2500, 0), FVector(2500, 2500, 3500)); };
			S.MovePawn = [this](int32 Player, const FVector& Metres, FString& Why)
			{
				Why = CannotMove;
				if (!Why.IsEmpty()) { return false; }
				Moves.Emplace(Player, Metres);
				return true;
			};
			S.TuningNames = [this] { TArray<FString> Names; Tuning.GetKeys(Names); return Names; };
			S.Tuning = [this](const FString& Name)
			{
				const FCabDebugTuning* Found = Tuning.Find(Name);
				return Found ? TOptional<FCabDebugTuning>(*Found) : TOptional<FCabDebugTuning>();
			};
			S.Packs = [this] { return Packs; };
			S.Reload = [this](TArray<FString>& Messages) { ++Reloads; Messages = ReloadMessages; return bReloads; };
			S.Layout = [](int32 Player)
			{
				return TArray<FCabDebugBinding>{ { TEXT("Boost"), Player == 1 ? TEXT("Right shoulder") : TEXT("A"), Player == 1 ? TEXT("P") : TEXT("Left Shift") } };
			};
			S.Frames = [this] { return Frames; };
			return S;
		}
	};

	inline FString Text(const FCabDebugResult& Result) { return FString::Join(Result.Lines, TEXT("\n")); }

	inline bool Is(FAutomationTestBase& Test, const FString& What, const FCabDebugResult& Result, ECabDebugOutcome Expected)
	{
		// screens.md: warnings are said in words, so no answer may be silent
		Test.TestTrue(What + TEXT(": something is said"), !Text(Result).TrimStartAndEnd().IsEmpty());
		return Test.TestEqual(What, (int32)Result.Outcome, (int32)Expected);
	}
}

#endif
