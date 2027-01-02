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
	TSharedPtr<FJsonObject> KnownItem(const TSharedPtr<FJsonObject>& Save, const TCHAR* List, const FString& Id)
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

int32 FCabProgress::Rank(const FCabContent& Content) const
{
	const int32 Each = FMath::RoundToInt(Content.Tuning(TEXT("experience.rank_cost_per_rank")).Get(MostMarks)), Most = FMath::RoundToInt(Content.Tuning(TEXT("experience.max_rank")).Get(1));
	int32 Is = 1;
	for (int64 Left = Experience; Is < Most && Left >= (int64)Each * Is; ++Is) { Left -= (int64)Each * Is; }
	return Is;
}

int32 FCabProgress::ToNextRank(const FCabContent& Content) const
{
	const int32 Is = Rank(Content), Each = FMath::RoundToInt(Content.Tuning(TEXT("experience.rank_cost_per_rank")).Get(0));
	return Is >= FMath::RoundToInt(Content.Tuning(TEXT("experience.max_rank")).Get(1)) ? 0 : Each * Is * (Is + 1) / 2 - Experience;
}

TArray<int32> FCabProgress::Earn(const FCabContent& Content, int32 More)
{
	TArray<int32> New;
	const int32 Was = Rank(Content);
	Experience = FMath::Clamp(Experience + More, 0, FMath::RoundToInt(MostMarks));
	const int32 Is = Rank(Content);
	for (int32 i = Was + 1; i <= Is; ++i) { New.Add(i); }
	for (const FCabItem* One : Content.All(TEXT("accessories")))
	{
		const FString Unlock = One->Text(TEXT("unlock"));
		if (Unlock.StartsWith(TEXT("rank:")) && CabGarage::IsOpen(Content, *this, Unlock)) { Accessories.AddUnique(One->Id); }
	}
	return New;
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
	const TSharedRef<FJsonObject> Known = MakeShared<FJsonObject>();
	for (const TPair<FString, int32>& One : Reputation) { Known->SetNumberField(One.Key, One.Value); }
	Out->SetObjectField(TEXT("reputation"), Known);
	Out->SetArrayField(TEXT("missions"), Strings(Missions));
	Out->SetArrayField(TEXT("achievements"), Strings(Achievements));
	Out->SetNumberField(TEXT("clean_jobs"), CleanJobs);
	Out->SetArrayField(TEXT("hides_used"), Strings(HidesUsed));
	Out->SetArrayField(TEXT("districts"), Strings(Districts));
	Out->SetArrayField(TEXT("carried"), Strings(Carried));
	Out->SetArrayField(TEXT("shortcuts"), Strings(Shortcuts));
	Out->SetArrayField(TEXT("hides_found"), Strings(HidesFound));
	Out->SetArrayField(TEXT("hidden_found"), Strings(HiddenFound));
	Out->SetArrayField(TEXT("parking_found"), Strings(ParkingFound));
	Out->SetArrayField(TEXT("learned"), Strings(Learned));
	Out->SetArrayField(TEXT("hints"), Strings(Hints));
	Out->SetNumberField(TEXT("photos"), Photos);
	Out->SetStringField(TEXT("favour"), Favour);
	Out->SetStringField(TEXT("garage"), Garage);
	TArray<TSharedPtr<FJsonValue>> Going;
	for (const FCabStop& One : Stops)
	{
		const TSharedRef<FJsonObject> Stop = MakeShared<FJsonObject>();
		Stop->SetStringField(TEXT("id"), One.Id);
		Stop->SetStringField(TEXT("name"), One.Name);
		Stop->SetNumberField(TEXT("x"), FMath::RoundToDouble(One.Place.X));
		Stop->SetNumberField(TEXT("y"), FMath::RoundToDouble(One.Place.Y));
		Stop->SetNumberField(TEXT("z"), FMath::RoundToDouble(One.Place.Z));
		Going.Add(MakeShared<FJsonValueObject>(Stop));
	}
	Out->SetArrayField(TEXT("stops"), Going);
	TArray<TSharedPtr<FJsonValue>> List;
	for (const FCabOwned& One : Cabs)
	{
		const TSharedRef<FJsonObject> Cab = MakeShared<FJsonObject>();
		Cab->Values = KnownItem(Unknown, TEXT("cabs"), One.Build.Cab)->Values;
		const TSharedRef<FJsonObject> Tiers = MakeShared<FJsonObject>();
		for (int32 i = 0; i < FCabBuild::Tracks; ++i) { Tiers->SetNumberField(FCabBuild::TrackName(i), One.Build.Tiers[i]); }
		Cab->SetObjectField(TEXT("upgrades"), Tiers);
		Cab->SetNumberField(TEXT("extra_slots"), One.Build.ExtraSlots);
		Cab->SetArrayField(TEXT("fitted"), Strings(One.Build.Fitted));
		for (const bool bSpare : { false, true })
		{
			const TSharedRef<FJsonObject> Paint = MakeShared<FJsonObject>();
			const FCabLook& Look = bSpare ? One.Spare : One.Build.Look;
			for (const FCabLook::FPart& Part : FCabLook::Parts()) { Paint->SetStringField(Part.Name, Look.*Part.Is); }
			Cab->SetObjectField(bSpare ? TEXT("spare_paint") : TEXT("paint"), Paint);
		}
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
	const TSharedPtr<FJsonObject>* Factions = nullptr;
	if (Save->TryGetObjectField(TEXT("reputation"), Factions)) { for (const auto& One : (*Factions)->Values) { Made.Reputation.Add(FString(One.Key), FMath::RoundToInt(ReadNumber(**Factions, *FString(One.Key), 100))); } }
	Made.Missions = ReadStrings(*Save, TEXT("missions"));
	Made.Achievements = ReadStrings(*Save, TEXT("achievements"));
	Made.CleanJobs = FMath::RoundToInt(ReadNumber(*Save, TEXT("clean_jobs"), MostMarks));
	Made.HidesUsed = ReadStrings(*Save, TEXT("hides_used"));
	Made.Districts = ReadStrings(*Save, TEXT("districts"));
	Made.Carried = ReadStrings(*Save, TEXT("carried"));
	Made.Shortcuts = ReadStrings(*Save, TEXT("shortcuts"));
	Made.HidesFound = ReadStrings(*Save, TEXT("hides_found"));
	Made.HiddenFound = ReadStrings(*Save, TEXT("hidden_found"));
	Made.ParkingFound = ReadStrings(*Save, TEXT("parking_found"));
	Made.Learned = ReadStrings(*Save, TEXT("learned"));
	Made.Hints = ReadStrings(*Save, TEXT("hints"));
	Made.Photos = FMath::RoundToInt(ReadNumber(*Save, TEXT("photos"), 100));
	Save->TryGetStringField(TEXT("favour"), Made.Favour);
	Save->TryGetStringField(TEXT("garage"), Made.Garage);
	if (const FCabItem* Its = Content.Find(TEXT("map/places/places"), Made.Garage); !Its || Its->Text(TEXT("kind")) != TEXT("garage")) { Made.Garage.Reset(); }
	if (!Content.Find(TEXT("fares/help"), Made.Favour)) { Made.Favour.Reset(); }
	const TArray<TSharedPtr<FJsonValue>>* Going = nullptr;
	if (Save->TryGetArrayField(TEXT("stops"), Going))
	{
		for (const TSharedPtr<FJsonValue>& One : *Going)
		{
			const TSharedPtr<FJsonObject>* Stop = nullptr;
			FCabStop Mine;
			if (One->TryGetObject(Stop) && (*Stop)->TryGetStringField(TEXT("id"), Mine.Id) && (*Stop)->TryGetStringField(TEXT("name"), Mine.Name) && (*Stop)->TryGetNumberField(TEXT("x"), Mine.Place.X)
				&& (*Stop)->TryGetNumberField(TEXT("y"), Mine.Place.Y) && (*Stop)->TryGetNumberField(TEXT("z"), Mine.Place.Z) && Mine.Place.GetAbsMax() < 10000) { Made.Stops.Add(Mine); }
		}
	}
	// Nothing that was done before experience counted is lost
	if (Found < 2) { Made.Earn(Content, FMath::RoundToInt(Made.JobsDone * Content.Tuning(TEXT("experience.side_job")).Get(0))); }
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
			for (const FCabLook::FPart& Part : FCabLook::Parts()) { (*Paint)->TryGetStringField(Part.Name, Mine.Build.Look.*Part.Is); }
		}
		if ((*Cab)->TryGetObjectField(TEXT("spare_paint"), Paint))
		{
			for (const FCabLook::FPart& Part : FCabLook::Parts()) { (*Paint)->TryGetStringField(Part.Name, Mine.Spare.*Part.Is); }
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

bool CabGarage::IsOpen(const FCabContent& Content, const FCabProgress& Me, const FString& Unlock)
{
	TArray<FString> Parts;
	Unlock.ParseIntoArray(Parts, TEXT(":"));
	if (Parts.Num() == 1) { return Parts[0] == TEXT("shop") || Parts[0] == TEXT("start"); }
	if (Parts.Num() == 2 && Parts[0] == TEXT("rank")) { return Me.Rank(Content) >= FCString::Atoi(*Parts[1]); }
	if (Parts.Num() == 2 && Parts[0] == TEXT("mission")) { return Me.Missions.Contains(Parts[1]); }
	if (Parts.Num() == 2 && Parts[0] == TEXT("achievement")) { return Me.Achievements.Contains(Parts[1]); }
	if (Parts.Num() == 2 && Parts[0] == TEXT("fare")) { return Me.Carried.Contains(Parts[1]); }
	return Parts.Num() == 3 && Parts[0] == TEXT("reputation") && Me.Known(Parts[1]) >= FCString::Atoi(*Parts[2]);
}

int32 CabGarage::Price(const FCabContent& Content, const FCabProgress& Me, int32 Full)
{
	double Off = 0;
	const int32 Rank = Me.Rank(Content);
	for (int32 i = 1; i <= Rank; ++i)
	{
		const FString Reward = Content.TuningText(FString::Printf(TEXT("rank_rewards.%d"), i)).Get(FString()).TrimQuotes();
		if (Reward.StartsWith(TEXT("discount_"))) { Off = FMath::Max(Off, FCString::Atod(*Reward.RightChop(9))); }
	}
	return FMath::RoundToInt(Full * (1 - Off / 100));
}

int32 CabGarage::UpgradeCost(const FCabContent& Content, const FCabProgress& Me, int32 Track)
{
	const FCabOwned* Mine = Me.Cab(Me.Driving);
	if (!Mine) { return -1; }
	const FCabBuild& Build = Mine->Build;
	const TArray<double> Costs = Content.TuningList(TEXT("costs.upgrade_tiers"));
	const FCabCab* Kind = Content.Cab(Build.Cab);
	if (!Kind || Track < 0 || Track >= FCabBuild::Tracks || !Costs.IsValidIndex(Build.Tiers[Track])) { return -1; }
	// A tier that would take a stat over 10 is money for nothing
	const int32 Stats[] = { Kind->Speed, Kind->Acceleration, Kind->Handling, Kind->Toughness, Kind->LowProfile };
	return Track >= FCabBuild::Stats || Stats[Track] + Build.Tiers[Track] < 10 ? Price(Content, Me, FMath::RoundToInt(Costs[Build.Tiers[Track]])) : -1;
}

ENo CabGarage::Upgrade(const FCabContent& Content, FCabProgress& Me, int32 Track)
{
	FCabOwned* Mine = Me.Mine();
	if (!Mine) { return ENo::NotThere; }
	const int32 Cost = UpgradeCost(Content, Me, Track);
	if (Cost < 0) { return ENo::Done; }
	const ENo Paid = Pay(Me, Cost);
	if (Paid == ENo::Fine) { ++Mine->Build.Tiers[Track]; }
	return Paid;
}

int32 CabGarage::SlotCost(const FCabContent& Content, const FCabProgress& Me) { return Price(Content, Me, FMath::RoundToInt(Content.Tuning(TEXT("costs.extra_slot")).Get(MostMarks))); }

ENo CabGarage::BuySlot(const FCabContent& Content, FCabProgress& Me)
{
	FCabOwned* Mine = Me.Mine();
	const FCabCab* Kind = Mine ? Content.Cab(Mine->Build.Cab) : nullptr;
	if (!Kind) { return ENo::NotThere; }
	if (Mine->Build.Slots(*Kind) >= Kind->SlotsMax) { return ENo::Done; }
	const ENo Paid = Pay(Me, SlotCost(Content, Me));
	if (Paid == ENo::Fine) { ++Mine->Build.ExtraSlots; }
	return Paid;
}

ENo CabGarage::BuyCab(const FCabContent& Content, FCabProgress& Me, const FString& Id)
{
	const FCabCab* Kind = Content.Cab(Id);
	if (!Kind) { return ENo::NotThere; }
	if (Me.Cab(Id)) { return ENo::Owned; }
	if (!IsOpen(Content, Me, Kind->Unlock)) { return ENo::Locked; }
	const ENo Paid = Pay(Me, Price(Content, Me, Kind->Price));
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
	const TOptional<double> Full = Item ? Item->Number(TEXT("price")) : TOptional<double>();
	if (!Full) { return ENo::NotThere; }
	if (Me.Accessories.Contains(Id)) { return ENo::Owned; }
	if (!IsOpen(Content, Me, Item->Text(TEXT("unlock")))) { return ENo::Locked; }
	const ENo Paid = Pay(Me, Price(Content, Me, FMath::RoundToInt(*Full)));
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

int32 CabGarage::RepaintCost(const FCabContent& Content, const FCabProgress& Me) { return Price(Content, Me, FMath::RoundToInt(Content.Tuning(TEXT("costs.repaint")).Get(MostMarks))); }

ENo CabGarage::Repaint(const FCabContent& Content, FCabProgress& Me, const FCabLook& Look)
{
	FCabOwned* Mine = Me.Mine();
	if (!Mine) { return ENo::NotThere; }
	if (Mine->Build.Look == Look) { return ENo::Done; }
	auto Open = [&](const FString& From) { return IsOpen(Content, Me, From); };
	const TArray<FString> Colours = CabPaint::Colours(Content, Open), Finishes = CabPaint::Finishes(Content, Open);
	auto Sold = [](const TArray<FString>& All, const FString& New, const FString& Old) { return New.IsEmpty() || New.Equals(Old) || All.Contains(New); };
	const FCabLook& Old = Mine->Build.Look;
	if (!Sold(Colours, Look.Main, Old.Main) || !Sold(Colours, Look.Second, Old.Second) || !Sold(Finishes, Look.Finish, Old.Finish)
		|| !Sold(CabPaint::Patterns(Content, Open), Look.Pattern, Old.Pattern) || !Sold(Colours, Look.Glow, Old.Glow) || !Sold(CabPaint::Horns(Content, Open), Look.Horn, Old.Horn)
		|| !Sold(CabPaint::Trails(Content, Open), Look.Trail, Old.Trail)) { return ENo::Locked; }
	// Their own words are open with the ready ones
	const TArray<FString> Signs = CabPaint::Signs(Content, Open);
	if (!(CabPaint::IsOwnSign(Look.Sign) ? Look.Sign.Equals(Old.Sign) || (Signs.Num() && CabPaint::OwnSign(Content, Look.Sign.RightChop(1)).Equals(Look.Sign)) : Sold(Signs, Look.Sign, Old.Sign))) { return ENo::Locked; }
	const ENo Paid = Pay(Me, RepaintCost(Content, Me));
	if (Paid == ENo::Fine) { Mine->Build.Look = Look; }
	return Paid;
}

int32 CabGarage::RankFor(const FCabContent& Content, const FString& Reward)
{
	constexpr int32 MostRank = 99;
	for (int32 i = 1; i <= MostRank; ++i)
	{
		if (Content.TuningText(FString::Printf(TEXT("rank_rewards.%d"), i)).Get(FString()).TrimQuotes() == Reward) { return i; }
	}
	return 0;
}

bool CabGarage::HasReward(const FCabContent& Content, const FCabProgress& Me, const FString& Reward)
{
	const int32 Rank = RankFor(Content, Reward);
	return Rank > 0 && Me.Rank(Content) >= Rank;
}

ENo CabGarage::SwapPaint(const FCabContent& Content, FCabProgress& Me)
{
	FCabOwned* Mine = Me.Mine();
	if (!Mine) { return ENo::NotThere; }
	if (!HasReward(Content, Me, TEXT("second_paint"))) { return ENo::Locked; }
	Swap(Mine->Build.Look, Mine->Spare);
	return ENo::Fine;
}

TArray<CabSearch::FArea> CabSearch::Areas(const FCabContent& Content, const FCabProgress& Me)
{
	TArray<FArea> All;
	if (!CabGarage::HasReward(Content, Me, TEXT("search_areas"))) { return All; }
	auto G = [&](const TCHAR* Name) { return Content.Tuning(FString(TEXT("map.search.")) + Name).Get(0); };
	const double RadiusM = G(TEXT("radius_m")), Shift = G(TEXT("shift")), Floors = FMath::Max(1.0, G(TEXT("floors")));
	const TArray<const FCabItem*> Places = Content.All(TEXT("map/places/places"));
	TMap<FString, int32> Left;
	auto Missing = [&](const FCabItem& One) { return !One.Text(TEXT("set")).IsEmpty() && !Me.HiddenFound.Contains(One.Id); };
	for (const FCabItem* One : Places) { if (Missing(*One)) { ++Left.FindOrAdd(One->Text(TEXT("set"))); } }
	for (const FCabItem* One : Places)
	{
		// A set that the game does not have yet has no name. What a passenger told them about is on the map already
		const FString Set = One->Text(TEXT("set"));
		if (!Missing(*One) || Left.FindRef(Set) > G(TEXT("last")) || Me.Hints.Contains(One->Id) || !Content.Text(TEXT("progress.") + Set)) { continue; }
		// Always the same, so that nobody finds the middle by opening the map again
		const FRandomStream Random(static_cast<int32>(FCrc::StrCrc32(*One->Id)));
		const double Way = Random.FRand() * UE_DOUBLE_TWO_PI, Off = FMath::Sqrt(Random.FRand()) * Shift * RadiusM, Floor = One->Number(TEXT("floor")).Get(0);
		All.Add({ One->Id, Set, One->Text(TEXT("layer")), FVector(One->Number(TEXT("x")).Get(0) + FMath::Cos(Way) * Off, One->Number(TEXT("y")).Get(0) + FMath::Sin(Way) * Off, 0), RadiusM, FMath::RoundToInt32(FMath::RoundToDouble(Floor / Floors) * Floors) });
	}
	return All;
}

TArray<FString> CabGarage::EarnedLooks(const FCabContent& Content, const FCabProgress& Me)
{
	auto Open = [&](const FString& From) { return IsOpen(Content, Me, From); };
	TArray<FString> Out;
	for (const TPair<FString, TArray<FString>>& Kind : TArray<TPair<FString, TArray<FString>>>{ TPair<FString, TArray<FString>>(TEXT("colour."), CabPaint::Colours(Content, Open)), TPair<FString, TArray<FString>>(TEXT("finish."), CabPaint::Finishes(Content, Open)),
		TPair<FString, TArray<FString>>(TEXT("pattern."), CabPaint::Patterns(Content, Open)), TPair<FString, TArray<FString>>(TEXT("horn."), CabPaint::Horns(Content, Open)),
		TPair<FString, TArray<FString>>(TEXT("trail."), CabPaint::Trails(Content, Open)) })
	{
		for (const FString& One : Kind.Value) { if (!CabPaint::From(Content, One).IsEmpty()) { Out.Add(Kind.Key + One); } }
	}
	return Out;
}
