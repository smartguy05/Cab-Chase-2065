#include "CabLayout.h"

#include "Algo/AllOf.h"
#include "Algo/AnyOf.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const TCHAR* DeviceField(ECabDevice Device) { return Device == ECabDevice::Gamepad ? TEXT("gamepad") : TEXT("keyboard"); }

	const TCHAR* PartField(ECabPart Part)
	{
		switch (Part)
		{
		case ECabPart::Left: return TEXT(".left");
		case ECabPart::Right: return TEXT(".right");
		case ECabPart::Up: return TEXT(".up");
		case ECabPart::Down: return TEXT(".down");
		default: return TEXT("");
		}
	}

	// "steer.left"
	FString SlotField(const FCabSlot& Slot) { return Slot.Action.ToString() + PartField(Slot.Part); }

	bool Clashes(const FCabControls& Controls, ECabDevice Device, const FCabLayout& Layout, const FCabSlot& Slot, const FCabButton& Button)
	{
		return Algo::AnyOf(Layout.Buttons, [&](const TPair<FCabSlot, FCabButton>& Other)
		{
			return !(Other.Key == Slot) && Other.Value == Button && !Controls.MayShare(Device, Slot, Other.Key);
		});
	}

	// Gives a button to every action that the file did not mention. False if there are not enough.
	bool FillGaps(const FCabControls& Controls, ECabDevice Device, FCabLayout& Layout)
	{
		TArray<FCabSlot> Missing;
		for (const FCabSlot& Slot : Controls.Slots(Device))
		{
			const FCabButton Usual = Controls.DefaultButton(Device, Slot);
			if (Layout.Buttons.Contains(Slot)) { continue; }
			if (Clashes(Controls, Device, Layout, Slot, Usual)) { Missing.Add(Slot); }
			else { Layout.Buttons.Add(Slot, Usual); }
		}
		TArray<FCabButton> Spare;
		for (const FCabSlot& Slot : Controls.Slots(Device)) { Spare.Add(Controls.DefaultButton(Device, Slot)); }
		for (TCHAR Letter = TEXT('A'); Device == ECabDevice::Keyboard && Letter <= TEXT('Z'); ++Letter) { Spare.Add({ FKey(*FString::Chr(Letter)) }); }
		for (const FCabSlot& Slot : Missing)
		{
			const FCabButton* Free = Spare.FindByPredicate([&](const FCabButton& Button)
			{
				return CabRemap::Suits(Device, Slot, Button) && !Clashes(Controls, Device, Layout, Slot, Button);
			});
			if (!Free) { return false; }
			Layout.Buttons.Add(Slot, *Free);
		}
		return true;
	}

	bool ReadLayout(const FCabControls& Controls, ECabDevice Device, const FJsonObject& From, FCabLayout& Out)
	{
		if (const TSharedPtr<FJsonValue> Buttons = From.TryGetField(TEXT("buttons")))
		{
			const TSharedPtr<FJsonObject>* Given = nullptr;
			if (!Buttons->TryGetObject(Given)) { return false; }
			TMap<FCabSlot, FCabButton> Chosen;
			for (const FCabSlot& Slot : Controls.Slots(Device))
			{
				const TSharedPtr<FJsonValue> Value = (*Given)->TryGetField(SlotField(Slot));
				if (!Value) { continue; }
				FCabButton Button;
				if (Value->Type != EJson::String || !FCabButton::FromText(Value->AsString(), Button) || !CabRemap::Suits(Device, Slot, Button)) { return false; }
				Chosen.Add(Slot, Button);
			}
			// New controls may no longer let two actions share a button. The one whose usual button it is keeps it
			Out.Buttons.Reset();
			for (const bool bUsual : { true, false })
			{
				for (const TPair<FCabSlot, FCabButton>& Pair : Chosen)
				{
					if ((Pair.Value == Controls.DefaultButton(Device, Pair.Key)) == bUsual && !Clashes(Controls, Device, Out, Pair.Key, Pair.Value)) { Out.Buttons.Add(Pair.Key, Pair.Value); }
				}
			}
			if (!FillGaps(Controls, Device, Out)) { Out.Buttons = FCabLayout::Default(Controls, Device).Buttons; }
		}
		if (const TSharedPtr<FJsonValue> Toggled = From.TryGetField(TEXT("toggled")))
		{
			const TArray<TSharedPtr<FJsonValue>>* Given = nullptr;
			if (!Toggled->TryGetArray(Given)) { return false; }
			for (const TSharedPtr<FJsonValue>& Value : *Given)
			{
				if (!Value || Value->Type != EJson::String || Value->AsString().Len() >= NAME_SIZE) { return false; }
				const FCabAction* Action = Controls.Find(FName(*Value->AsString()));
				if (Action && Action->bCanToggle) { Out.Toggled.Add(Action->Id); }
			}
		}
		if (const TSharedPtr<FJsonValue> Invert = From.TryGetField(TEXT("invert_climb")))
		{
			if (Invert->Type != EJson::Boolean) { return false; }
			Out.bInvertClimb = Invert->AsBool();
		}
		if (const TSharedPtr<FJsonValue> DeadZone = From.TryGetField(TEXT("dead_zone")))
		{
			Out.DeadZone = DeadZone->Type == EJson::Number ? (float)DeadZone->AsNumber() : -1.f;
			if (!(Out.DeadZone >= 0.f && Out.DeadZone < 1.f)) { return false; }
			Out.DeadZone = FMath::Min(Out.DeadZone, Controls.Tuning().DeadZoneMost);
		}
		if (const TSharedPtr<FJsonValue> Flies = From.TryGetField(TEXT("mouse_flies")))
		{
			if (Flies->Type != EJson::Boolean) { return false; }
			Out.bMouseFlies = Flies->AsBool();
		}
		if (const TSharedPtr<FJsonValue> Speed = From.TryGetField(TEXT("mouse_speed")))
		{
			Out.MouseSpeed = Speed->Type == EJson::Number ? (float)Speed->AsNumber() : -1.f;
			if (!FMath::IsFinite(Out.MouseSpeed) || Out.MouseSpeed <= 0.f) { return false; }
			Out.MouseSpeed = FMath::Clamp(Out.MouseSpeed, Controls.Tuning().MouseSpeedLeast, Controls.Tuning().MouseSpeedMost);
		}
		return Out.IsSound(Controls, Device);
	}

	TSharedRef<FJsonObject> WriteLayout(const FCabLayout& Layout, ECabDevice Device)
	{
		const TSharedRef<FJsonObject> Made = MakeShared<FJsonObject>(), Buttons = MakeShared<FJsonObject>();
		for (const TPair<FCabSlot, FCabButton>& Pair : Layout.Buttons) { Buttons->SetStringField(SlotField(Pair.Key), Pair.Value.ToText()); }
		Made->SetObjectField(TEXT("buttons"), Buttons);
		TArray<TSharedPtr<FJsonValue>> Toggled;
		for (const FName& Action : Layout.Toggled) { Toggled.Add(MakeShared<FJsonValueString>(Action.ToString())); }
		Made->SetArrayField(TEXT("toggled"), Toggled);
		Made->SetBoolField(TEXT("invert_climb"), Layout.bInvertClimb);
		if (Device == ECabDevice::Gamepad) { Made->SetNumberField(TEXT("dead_zone"), Layout.DeadZone); }
		else
		{
			Made->SetBoolField(TEXT("mouse_flies"), Layout.bMouseFlies);
			Made->SetNumberField(TEXT("mouse_speed"), Layout.MouseSpeed);
		}
		return Made;
	}

	FString BesideIt(const FString& Path) { return Path + TEXT(".new"); }
}

bool FCabLayout::operator==(const FCabLayout& Other) const
{
	return Buttons.OrderIndependentCompareEqual(Other.Buttons) && Toggled.Num() == Other.Toggled.Num() && Toggled.Includes(Other.Toggled)
		&& bInvertClimb == Other.bInvertClimb && DeadZone == Other.DeadZone && bMouseFlies == Other.bMouseFlies && MouseSpeed == Other.MouseSpeed;
}

FCabLayout FCabLayout::Default(const FCabControls& Controls, ECabDevice Device)
{
	FCabLayout Layout;
	for (const FCabSlot& Slot : Controls.Slots(Device)) { Layout.Buttons.Add(Slot, Controls.DefaultButton(Device, Slot)); }
	Layout.bInvertClimb = Device == ECabDevice::Gamepad && Controls.Tuning().bGamepadUpsideDown;
	Layout.DeadZone = Controls.Tuning().DeadZone;
	Layout.MouseSpeed = Controls.Tuning().MouseSpeed;
	return Layout;
}

bool FCabLayout::IsSound(const FCabControls& Controls, ECabDevice Device) const
{
	const TArray<FCabSlot> Slots = Controls.Slots(Device);
	return Buttons.Num() == Slots.Num() && Algo::AllOf(Slots, [&](const FCabSlot& Slot)
	{
		const FCabButton* Button = Buttons.Find(Slot);
		return Button && CabRemap::Suits(Device, Slot, *Button) && !Clashes(Controls, Device, *this, Slot, *Button);
	});
}

bool CabRemap::Suits(ECabDevice Device, const FCabSlot& Slot, const FCabButton& Button)
{
	return Button.IsValid() && Button.Device() == Device
		&& FCabButton::From(Button.Key, Button.Way ? (float)Button.Way : 1.f) == Button
		&& (Button.Key != EKeys::Escape || Slot.Action == "pause")
		&& ((Button.Key != EKeys::MouseX && Button.Key != EKeys::MouseY) || Slot.Action == "look");
}

FCabRemapCheck CabRemap::Check(const FCabControls& Controls, ECabDevice Device, const FCabLayout& Layout, const FCabSlot& Slot, const FCabButton& Button)
{
	FCabRemapCheck Result;
	const FCabButton* Now = Layout.Buttons.Find(Slot);
	if (!Now || !Suits(Device, Slot, Button)) { return Result; }
	bool bAllSuit = true;
	for (const TPair<FCabSlot, FCabButton>& Other : Layout.Buttons)
	{
		if (Other.Value == Button && !(Other.Key == Slot) && !Controls.MayShare(Device, Slot, Other.Key)) { Result.Clashes.Add(Other.Key); }
		if (Other.Value == Button) { bAllSuit &= Suits(Device, Other.Key, *Now); }
		if (Other.Value == *Now) { bAllSuit &= Suits(Device, Other.Key, Button); }
	}
	Result.Answer = Result.Clashes.IsEmpty() ? FCabRemapCheck::Free : FCabRemapCheck::Clash;
	Result.bCanSwap = !Result.Clashes.IsEmpty() && bAllSuit;
	return Result;
}

bool CabRemap::Apply(const FCabControls& Controls, ECabDevice Device, FCabLayout& Layout, const FCabSlot& Slot, const FCabButton& Button, bool bSwap)
{
	const FCabRemapCheck Result = Check(Controls, Device, Layout, Slot, Button);
	if (Result.Answer == FCabRemapCheck::Free)
	{
		Layout.Buttons.Add(Slot, Button);
		return true;
	}
	if (Result.Answer == FCabRemapCheck::Refused || !bSwap || !Result.bCanSwap) { return false; }
	const FCabButton Old = Layout.Buttons.FindChecked(Slot);
	for (TPair<FCabSlot, FCabButton>& Pair : Layout.Buttons)
	{
		if (Pair.Value == Button) { Pair.Value = Old; }
		else if (Pair.Value == Old) { Pair.Value = Button; }
	}
	return true;
}

FCabPlayerControls& FCabControlSettings::Player(int32 Index)
{
	FCabPlayerControls* Found = Players.Find(Index);
	return Found ? *Found : Players.Add(Index, { FCabLayout::Default(*Controls, ECabDevice::Gamepad), FCabLayout::Default(*Controls, ECabDevice::Keyboard) });
}

void FCabControlSettings::Reset(int32 PlayerIndex, ECabDevice Device)
{
	Player(PlayerIndex).For(Device) = FCabLayout::Default(*Controls, Device);
}

FString FCabControlSettings::ToText() const
{
	const TSharedRef<FJsonObject> All = MakeShared<FJsonObject>(), Everybody = MakeShared<FJsonObject>();
	for (const TPair<int32, FCabPlayerControls>& Pair : Players)
	{
		const TSharedRef<FJsonObject> One = MakeShared<FJsonObject>();
		for (ECabDevice Device : { ECabDevice::Gamepad, ECabDevice::Keyboard }) { One->SetObjectField(DeviceField(Device), WriteLayout(Pair.Value.For(Device), Device)); }
		Everybody->SetObjectField(FString::FromInt(Pair.Key), One);
	}
	All->SetNumberField(TEXT("version"), 1);
	All->SetObjectField(TEXT("players"), Everybody);
	const TSharedRef<FJsonObject> Set = MakeShared<FJsonObject>();
	for (const TPair<int32, TMap<FName, double>>& Pair : Options)
	{
		const TSharedRef<FJsonObject> One = MakeShared<FJsonObject>();
		for (const TPair<FName, double>& Its : Pair.Value) { One->SetNumberField(Its.Key.ToString(), Its.Value); }
		if (Pair.Value.Num() > 0) { Set->SetObjectField(Pair.Key == Shared ? FString(TEXT("all")) : FString::FromInt(Pair.Key), One); }
	}
	All->SetObjectField(TEXT("options"), Set);
	FString Text;
	FJsonSerializer::Serialize(All, TJsonWriterFactory<>::Create(&Text));
	return Text;
}

bool FCabControlSettings::FromText(const FString& Text, FString& OutMessage)
{
	TMap<int32, FCabPlayerControls> Read;
	TMap<int32, TMap<FName, double>> Set;
	auto ReadAll = [this, &Text, &Read, &Set]()
	{
		TSharedPtr<FJsonObject> All;
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), All) || !All) { return false; }
		const TSharedPtr<FJsonValue> Version = All->TryGetField(TEXT("version"));
		const TSharedPtr<FJsonObject>* Everybody = nullptr;
		if (!Version || Version->Type != EJson::Number || Version->AsNumber() != 1. || !All->TryGetObjectField(TEXT("players"), Everybody)) { return false; }
		for (const auto& Pair : (*Everybody)->Values)
		{
			const FString Name(Pair.Key.ToView());
			const TSharedPtr<FJsonObject>* One = nullptr;
			if (Name.IsEmpty() || Name.Len() > 3 || !Algo::AllOf(Name, [](TCHAR C) { return C >= TEXT('0') && C <= TEXT('9'); })) { return false; }
			if (!Pair.Value || !Pair.Value->TryGetObject(One)) { return false; }
			FCabPlayerControls& Mine = Read.Add(FCString::Atoi(*Name), { FCabLayout::Default(*Controls, ECabDevice::Gamepad), FCabLayout::Default(*Controls, ECabDevice::Keyboard) });
			for (ECabDevice Device : { ECabDevice::Gamepad, ECabDevice::Keyboard })
			{
				const TSharedPtr<FJsonValue> Layout = (*One)->TryGetField(DeviceField(Device));
				const TSharedPtr<FJsonObject>* Fields = nullptr;
				if (Layout && (!Layout->TryGetObject(Fields) || !ReadLayout(*Controls, Device, **Fields, Mine.For(Device)))) { return false; }
			}
		}
		const TSharedPtr<FJsonObject>* Given = nullptr;
		if (!All->TryGetObjectField(TEXT("options"), Given)) { return true; } // From before there were any
		for (const auto& Pair : (*Given)->Values)
		{
			const FString Name(Pair.Key.ToView());
			const TSharedPtr<FJsonObject>* One = nullptr;
			if ((Name != TEXT("all") && !Name.IsNumeric()) || !Pair.Value || !Pair.Value->TryGetObject(One)) { return false; }
			TMap<FName, double>& Mine = Set.Add(Name == TEXT("all") ? Shared : FCString::Atoi(*Name));
			for (const auto& Its : (*One)->Values)
			{
				if (!Its.Value || Its.Value->Type != EJson::Number) { return false; }
				Mine.Add(FName(Its.Key.ToView()), Its.Value->AsNumber());
			}
		}
		return true;
	};
	const bool bRead = ReadAll();
	Players = bRead ? MoveTemp(Read) : TMap<int32, FCabPlayerControls>();
	Options = bRead ? MoveTemp(Set) : TMap<int32, TMap<FName, double>>();
	if (!bRead) { OutMessage = Controls->Word(TEXT("problem.controls")); }
	return bRead;
}

bool FCabControlSettings::Save(const FString& Path, FString& OutMessage) const
{
	const FString New = BesideIt(Path);
	// Load looks for the new file too, in case the game stops between the two steps of Move
	if (FFileHelper::SaveStringToFile(ToText(), *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
		&& IFileManager::Get().Move(*Path, *New, true, false, false, true))
	{
		return true;
	}
	OutMessage = Controls->Word(TEXT("problem.controls_save"));
	return false;
}

bool FCabControlSettings::Load(const FString& Path, FString& OutMessage)
{
	const FString From = IFileManager::Get().FileExists(*Path) ? Path : BesideIt(Path);
	if (!IFileManager::Get().FileExists(*From))
	{
		Players.Reset();
		Options.Reset();
		return true;
	}
	FString Text; // Stays empty if it cannot be read, which FromText takes as damage
	FFileHelper::LoadFileToString(Text, *From);
	return FromText(Text, OutMessage);
}

FString FCabControlSettings::DefaultPath()
{
	const FString Old = FPaths::ProjectSavedDir() / TEXT("Settings/controls.json");
	FString Saves, Script;
	// Beside the saves of the same flight. Tests and films never touch what somebody chose
	if (FParse::Value(FCommandLine::Get(), TEXT("-CabSaves="), Saves)) { return FPaths::ConvertRelativePathToFull(Saves) / TEXT("controls.json"); }
	if (GIsAutomationTesting || IsRunningCommandlet() || FApp::IsUnattended() || FParse::Value(FCommandLine::Get(), TEXT("-CabScript="), Script)) { return Old; }
	// Outside the game's folder, which a new version empties. What was chosen before it moved comes along
	const FString Path = FString(FPlatformProcess::UserSettingsDir()) / TEXT("CabChase2165/controls.json");
	IFileManager& Files = IFileManager::Get();
	if (!Files.FileExists(*Path) && !Files.FileExists(*BesideIt(Path)) && Files.FileExists(*Old)) { Files.Copy(*Path, *Old); }
	return Path;
}
