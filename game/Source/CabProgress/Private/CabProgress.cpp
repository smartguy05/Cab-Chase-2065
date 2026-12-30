#include "CabProgress.h"

#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	const TCHAR* const FirstCab = TEXT("hackney");
	constexpr int32 MostTier = 3, MostActive = 2;
	constexpr double MostMarks = 1e9;

	// The object with this ID in a list of the save as it was read, or a new one
	TSharedPtr<FJsonObject> Known(const TSharedPtr<FJsonObject>& Save, const TCHAR* List, const FString& Id)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Save && Save->TryGetArrayField(List, Values))
		{
			for (const TSharedPtr<FJsonValue>& One : *Values)
			{
				const TSharedPtr<FJsonObject>* Object = nullptr;
				if (One->TryGetObject(Object) && (*Object)->GetStringField(TEXT("id")).Equals(Id)) { return *Object; }
			}
		}
		const TSharedPtr<FJsonObject> Made = MakeShared<FJsonObject>();
		Made->SetStringField(TEXT("id"), Id);
		return Made;
	}
	TArray<TSharedPtr<FJsonValue>> Strings(const TArray<FString>& From)
	{
		TArray<TSharedPtr<FJsonValue>> Out;
		for (const FString& One : From) { Out.Add(MakeShared<FJsonValueString>(One)); }
		return Out;
	}
	TArray<FString> ReadStrings(const FJsonObject& From, const TCHAR* Field)
	{
		TArray<FString> Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (From.TryGetArrayField(Field, Values))
		{
			for (const TSharedPtr<FJsonValue>& One : *Values)
			{
				FString Text;
				if (One->TryGetString(Text) && !Text.IsEmpty()) { Out.AddUnique(Text); }
			}
		}
		return Out;
	}
	double ReadNumber(const FJsonObject& From, const TCHAR* Field, double Most)
	{
		double Found = 0;
		return From.TryGetNumberField(Field, Found) && FMath::IsFinite(Found) ? FMath::Clamp(Found, 0.0, Most) : 0;
	}
}

FCabProgress FCabProgress::New(const FCabContent& Content)
{
	FCabProgress Made;
	Made.Driving = FirstCab;
	Made.Cabs.Add({ FCabBuild::Stock(FirstCab), {} });
	return Made;
}

FString FCabProgress::ToText() const
{
	const TSharedRef<FJsonObject> Out = MakeShared<FJsonObject>();
	if (Unknown) { Out->Values = Unknown->Values; }
	Out->SetNumberField(TEXT("version"), Version);
	Out->SetNumberField(TEXT("marks"), Marks);
	Out->SetNumberField(TEXT("experience"), Experience);
	Out->SetNumberField(TEXT("jobs_done"), JobsDone);
	Out->SetNumberField(TEXT("played_s"), FMath::RoundToDouble(PlayedS));
	Out->SetStringField(TEXT("driving"), Driving);
	Out->SetArrayField(TEXT("accessories"), Strings(Accessories));
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FCabOwned& One : Cabs)
	{
		const TSharedRef<FJsonObject> Cab = MakeShared<FJsonObject>();
		Cab->Values = Known(Unknown, TEXT("cabs"), One.Build.Cab)->Values;
		const TSharedRef<FJsonObject> Tiers = MakeShared<FJsonObject>();
		for (int32 i = 0; i < FCabBuild::Tracks; ++i) { Tiers->SetNumberField(FCabBuild::TrackName(i), One.Build.Tiers[i]); }
		Cab->SetObjectField(TEXT("upgrades"), Tiers);
		Cab->SetNumberField(TEXT("extra_slots"), One.Build.ExtraSlots);
		Cab->SetArrayField(TEXT("fitted"), Strings(One.Build.Fitted));
		const TSharedRef<FJsonObject> Paint = MakeShared<FJsonObject>();
		Paint->SetStringField(TEXT("main"), One.Build.Look.Main);
		Paint->SetStringField(TEXT("second"), One.Build.Look.Second);
		Paint->SetStringField(TEXT("finish"), One.Build.Look.Finish);
		Cab->SetObjectField(TEXT("paint"), Paint);
		TArray<TSharedPtr<FJsonValue>> Damage;
		for (const double Lost : One.Damage) { Damage.Add(MakeShared<FJsonValueNumber>(FMath::RoundToDouble(Lost * 100) / 100)); }
		Cab->SetArrayField(TEXT("damage"), Damage);
		List.Add(MakeShared<FJsonValueObject>(Cab));
	}
	Out->SetArrayField(TEXT("cabs"), List);
	FString Text;
	FJsonSerializer::Serialize(Out, TJsonWriterFactory<>::Create(&Text));
	return Text;
}

FCabProgress::ERead FCabProgress::FromText(const FString& Text, const FCabContent& Content, FCabProgress& Out)
{
	TSharedPtr<FJsonObject> Save;
	double Found = 0;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Save) || !Save || !Save->TryGetNumberField(TEXT("version"), Found) || Found < 1) { return ERead::Damaged; }
	if (Found > Version) { return ERead::TooNew; }
	FCabProgress Made;
	Made.Unknown = Save;
	Made.Marks = FMath::RoundToInt(ReadNumber(*Save, TEXT("marks"), MostMarks));
	Made.Experience = FMath::RoundToInt(ReadNumber(*Save, TEXT("experience"), MostMarks));
	Made.JobsDone = FMath::RoundToInt(ReadNumber(*Save, TEXT("jobs_done"), MostMarks));
	Made.PlayedS = ReadNumber(*Save, TEXT("played_s"), 1e12);
	Made.Accessories = ReadStrings(*Save, TEXT("accessories"));
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (!Save->TryGetArrayField(TEXT("cabs"), List)) { return ERead::Damaged; }
	for (const TSharedPtr<FJsonValue>& One : *List)
	{
		const TSharedPtr<FJsonObject>* Cab = nullptr;
		FString Id;
		if (!One->TryGetObject(Cab) || !(*Cab)->TryGetStringField(TEXT("id"), Id) || Id.IsEmpty() || Made.Cab(Id)) { continue; }
		FCabOwned Mine;
		Mine.Build.Cab = Id;
		const TSharedPtr<FJsonObject>* Tiers = nullptr;
		if ((*Cab)->TryGetObjectField(TEXT("upgrades"), Tiers))
		{
			for (int32 i = 0; i < FCabBuild::Tracks; ++i) { Mine.Build.Tiers[i] = FMath::RoundToInt(ReadNumber(**Tiers, FCabBuild::TrackName(i), MostTier)); }
		}
		Mine.Build.ExtraSlots = FMath::RoundToInt(ReadNumber(**Cab, TEXT("extra_slots"), 10));
		Mine.Build.Fitted = ReadStrings(**Cab, TEXT("fitted"));
		const TSharedPtr<FJsonObject>* Paint = nullptr;
		if ((*Cab)->TryGetObjectField(TEXT("paint"), Paint))
		{
			(*Paint)->TryGetStringField(TEXT("main"), Mine.Build.Look.Main);
			(*Paint)->TryGetStringField(TEXT("second"), Mine.Build.Look.Second);
			(*Paint)->TryGetStringField(TEXT("finish"), Mine.Build.Look.Finish);
		}
		const TArray<TSharedPtr<FJsonValue>>* Damage = nullptr;
		if ((*Cab)->TryGetArrayField(TEXT("damage"), Damage))
		{
			for (const TSharedPtr<FJsonValue>& Lost : *Damage) { double Percent = 0; Mine.Damage.Add(Lost->TryGetNumber(Percent) ? FMath::Clamp(Percent, 0.0, 100.0) : 0); }
		}
		Made.Cabs.Add(Mine);
	}
	Save->TryGetStringField(TEXT("driving"), Made.Driving);
	// Always something to fly, also when the pack with their cab is gone. That cab stays in the save
	if (!Made.Cab(FirstCab)) { Made.Cabs.Add({ FCabBuild::Stock(FirstCab), {} }); }
	if (!Made.Mine() || !Content.Cab(Made.Driving)) { Made.Driving = FirstCab; }
	Out = MoveTemp(Made);
	return ERead::Good;
}

// ---- The garage

namespace
{
	using CabGarage::ENo;

	ENo Pay(FCabProgress& Me, int32 Cost)
	{
		if (Cost > Me.Marks) { return ENo::Poor; }
		Me.Marks -= Cost;
		return ENo::Fine;
	}
	bool IsActive(const FCabContent& Content, const FString& Id)
	{
		const FCabItem* Item = Content.Find(TEXT("accessories"), Id);
		return Item && Item->Text(TEXT("type")) == TEXT("active");
	}
}

bool CabGarage::IsOpen(const FString& Unlock) { return Unlock == TEXT("shop") || Unlock == TEXT("start"); }

int32 CabGarage::UpgradeCost(const FCabContent& Content, const FCabBuild& Build, int32 Track)
{
	const TArray<double> Costs = Content.TuningList(TEXT("costs.upgrade_tiers"));
	const FCabCab* Kind = Content.Cab(Build.Cab);
	if (!Kind || Track < 0 || Track >= FCabBuild::Tracks || !Costs.IsValidIndex(Build.Tiers[Track])) { return -1; }
	// A tier that would take a stat over 10 is money for nothing
	const int32 Stats[] = { Kind->Speed, Kind->Acceleration, Kind->Handling, Kind->Toughness, Kind->LowProfile };
	return Track >= FCabBuild::Stats || Stats[Track] + Build.Tiers[Track] < 10 ? FMath::RoundToInt(Costs[Build.Tiers[Track]]) : -1;
}

ENo CabGarage::Upgrade(const FCabContent& Content, FCabProgress& Me, int32 Track)
{
	FCabOwned* Mine = Me.Mine();
	if (!Mine) { return ENo::NotThere; }
	const int32 Cost = UpgradeCost(Content, Mine->Build, Track);
	if (Cost < 0) { return ENo::Done; }
	const ENo Paid = Pay(Me, Cost);
	if (Paid == ENo::Fine) { ++Mine->Build.Tiers[Track]; }
	return Paid;
}

int32 CabGarage::SlotCost(const FCabContent& Content) { return FMath::RoundToInt(Content.Tuning(TEXT("costs.extra_slot")).Get(MostMarks)); }

ENo CabGarage::BuySlot(const FCabContent& Content, FCabProgress& Me)
{
	FCabOwned* Mine = Me.Mine();
	const FCabCab* Kind = Mine ? Content.Cab(Mine->Build.Cab) : nullptr;
	if (!Kind) { return ENo::NotThere; }
	if (Mine->Build.Slots(*Kind) >= Kind->SlotsMax) { return ENo::Done; }
	const ENo Paid = Pay(Me, SlotCost(Content));
	if (Paid == ENo::Fine) { ++Mine->Build.ExtraSlots; }
	return Paid;
}

ENo CabGarage::BuyCab(const FCabContent& Content, FCabProgress& Me, const FString& Id)
{
	const FCabCab* Kind = Content.Cab(Id);
	if (!Kind) { return ENo::NotThere; }
	if (Me.Cab(Id)) { return ENo::Owned; }
	if (!IsOpen(Kind->Unlock)) { return ENo::Locked; }
	const ENo Paid = Pay(Me, Kind->Price);
	if (Paid == ENo::Fine) { Me.Cabs.Add({ FCabBuild::Stock(Id), {} }); }
	return Paid;
}

ENo CabGarage::Drive(FCabProgress& Me, const FString& Id)
{
	if (!Me.Cab(Id)) { return ENo::NotThere; }
	Me.Driving = Id;
	return ENo::Fine;
}

ENo CabGarage::BuyAccessory(const FCabContent& Content, FCabProgress& Me, const FString& Id)
{
	const FCabItem* Item = Content.Find(TEXT("accessories"), Id);
	const TOptional<double> Price = Item ? Item->Number(TEXT("price")) : TOptional<double>();
	if (!Price) { return ENo::NotThere; }
	if (Me.Accessories.Contains(Id)) { return ENo::Owned; }
	if (!IsOpen(Item->Text(TEXT("unlock")))) { return ENo::Locked; }
	const ENo Paid = Pay(Me, FMath::RoundToInt(*Price));
	if (Paid == ENo::Fine) { Me.Accessories.Add(Id); }
	return Paid;
}

ENo CabGarage::Fit(const FCabContent& Content, FCabProgress& Me, const FString& Id)
{
	FCabOwned* Mine = Me.Mine();
	const FCabCab* Kind = Mine ? Content.Cab(Mine->Build.Cab) : nullptr;
	if (!Kind || !Content.Find(TEXT("accessories"), Id) || !Me.Accessories.Contains(Id)) { return ENo::NotThere; }
	if (Mine->Build.Fitted.Contains(Id)) { return ENo::Done; }
	// What no longer exists takes no room
	int32 Used = 0, Active = 0;
	for (const FString& One : Mine->Build.Fitted)
	{
		Used += Content.Find(TEXT("accessories"), One) != nullptr;
		Active += IsActive(Content, One);
	}
	if (Used >= Mine->Build.Slots(*Kind)) { return ENo::Full; }
	if (IsActive(Content, Id) && Active >= MostActive) { return ENo::TwoButtons; }
	Mine->Build.Fitted.Add(Id);
	return ENo::Fine;
}

ENo CabGarage::TakeOff(FCabProgress& Me, const FString& Id)
{
	FCabOwned* Mine = Me.Mine();
	return Mine && Mine->Build.Fitted.Remove(Id) > 0 ? ENo::Fine : ENo::NotThere;
}

int32 CabGarage::RepairCost(const FCabContent& Content, const FCabOwned& Cab)
{
	const FCabCab* Kind = Content.Cab(Cab.Build.Cab);
	return Kind ? FMath::RoundToInt((100 - Cab.Health()) * Kind->RepairPerPercent) : 0;
}

ENo CabGarage::Repair(const FCabContent& Content, FCabProgress& Me)
{
	FCabOwned* Mine = Me.Mine();
	if (!Mine) { return ENo::NotThere; }
	if (Mine->Health() >= 100) { return ENo::Done; }
	const ENo Paid = Pay(Me, RepairCost(Content, *Mine));
	if (Paid == ENo::Fine) { Mine->Damage.Reset(); return ENo::Fine; }
	// Never stuck: Ozzie patches it for nothing, but not all of it
	const double PatchedTo = Content.Tuning(TEXT("costs.free_patch_to_health")).Get(0);
	if (Mine->Health() < PatchedTo)
	{
		const double Share = (100 - PatchedTo) / (100 - Mine->Health());
		for (double& Lost : Mine->Damage) { Lost *= Share; }
	}
	return ENo::Poor;
}

int32 CabGarage::RepaintCost(const FCabContent& Content) { return FMath::RoundToInt(Content.Tuning(TEXT("costs.repaint")).Get(MostMarks)); }

ENo CabGarage::Repaint(const FCabContent& Content, FCabProgress& Me, const FCabLook& Look)
{
	FCabOwned* Mine = Me.Mine();
	if (!Mine) { return ENo::NotThere; }
	if (Mine->Build.Look == Look) { return ENo::Done; }
	const TArray<FString> Colours = CabPaint::Colours(Content), Finishes = CabPaint::Finishes(Content);
	auto Sold = [](const TArray<FString>& All, const FString& New, const FString& Old) { return New.IsEmpty() || New.Equals(Old) || All.Contains(New); };
	const FCabLook& Old = Mine->Build.Look;
	if (!Sold(Colours, Look.Main, Old.Main) || !Sold(Colours, Look.Second, Old.Second) || !Sold(Finishes, Look.Finish, Old.Finish)) { return ENo::Locked; }
	const ENo Paid = Pay(Me, RepaintCost(Content));
	if (Paid == ENo::Fine) { Mine->Build.Look = Look; }
	return Paid;
}
