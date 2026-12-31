#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "CabControls.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

#define CAB_INPUT_TEST(Class, Name) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(Class, "CabChase.CabInput." Name, EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace CabInputTest
{
	inline FString Content(const TCHAR* Name)
	{
		FString Text;
		FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("../content") / Name));
		return Text;
	}

	inline TMap<FString, FString> Words()
	{
		TMap<FString, FString> Found;
		const FString Text = Content(TEXT("text.csv"));
		const FCsvParser Parser(Text);
		for (const TArray<const TCHAR*>& Row : Parser.GetRows())
		{
			if (Row.Num() > 3) { Found.Add(Row[0], Row[3]); }
		}
		return Found;
	}

	// Round numbers for the tests of behaviour, so that tuning the game does not break them.
	inline FCabInputTuning Numbers()
	{
		FCabInputTuning T;
		T.DeadZone = 0.08f;
		T.KeyboardEaseSeconds = 0.15f;
		T.HoldSeconds = 0.3f;
		T.DoubleTapSeconds = 0.3f;
		T.SlipSeconds = 0.1f;
		T.PressAt = 0.5f;
		T.ReleaseAt = 0.4f;
		T.DeadZoneMost = 0.5f;
		T.DeadZoneStep = 0.01f;
		T.SteerPower = 2.f;
		T.MousePush = 60.f;
		T.MouseSpeed = 1.f;
		T.MouseSpeedLeast = 0.1f;
		T.MouseSpeedMost = 3.f;
		T.MouseSpeedStep = 0.1f;
		T.bGamepadUpsideDown = true;
		return T;
	}

	// The real actions and words. Every test but the ones about reading starts here, and stops if it fails.
	inline bool Load(FAutomationTestBase& Test, FCabControls& Out)
	{
		FString Problem;
		const bool bRead = FCabControls::Read(Content(TEXT("controls.csv")), Words(), Numbers(), Out, Problem);
		return Test.TestTrue(FString::Printf(TEXT("content/controls.csv can be read: %s"), *Problem), bRead);
	}

	inline const TCHAR* DeviceName(ECabDevice Device) { return Device == ECabDevice::Gamepad ? TEXT("gamepad") : TEXT("keyboard"); }
	inline FString SlotText(const FCabSlot& Slot) { return FString::Printf(TEXT("%s/%d"), *Slot.Action.ToString(), (int32)Slot.Part); }

	const ECabDevice BothDevices[] = { ECabDevice::Gamepad, ECabDevice::Keyboard };
}

#endif
