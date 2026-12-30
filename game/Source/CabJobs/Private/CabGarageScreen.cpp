// The garage, as plain lists until the art guide exists. docs/gameplay/cabs-and-garage.md. The rules are in CabProgress.
#include "CabCity.h"
#include "CabHeat.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabListScreen.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabProgress.h"
#include "CabUnits.h"
#include "CabWanted.h"

using CabGarage::ENo;

namespace
{
	FString Word(const FString& Id, const TMap<FString, FString>& Values = {})
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		return Content->Fill(Content->Text(Id).Get(Id), Values);
	}
	FString Number(int32 Count) { return FText::AsNumber(Count).ToString(); }
	FString MarksOf(int32 Count) { return Word(TEXT("common.marks"), { { TEXT("count"), Number(Count) } }); }
	FString Row(const FString& Name, const FString& State) { return Word(TEXT("garage.row"), { { TEXT("name"), Name }, { TEXT("state"), State } }); }

	const TCHAR* const StatWords[FCabBuild::Stats] = { TEXT("stat.speed"), TEXT("stat.acceleration"), TEXT("stat.handling"), TEXT("stat.toughness"), TEXT("stat.low_profile") };
	void Stats(const FCabCab& Cab, int32 (&Out)[FCabBuild::Stats])
	{
		const int32 All[] = { Cab.Speed, Cab.Acceleration, Cab.Handling, Cab.Toughness, Cab.LowProfile };
		for (int32 i = 0; i < FCabBuild::Stats; ++i) { Out[i] = All[i]; }
	}
	// The stats now, and what they would be with a change
	void AddStats(FCabListPage& Page, const FCabBuild& Now, const FCabBuild* Then = nullptr)
	{
		FCabBuilt Has, Gets;
		FString Why;
		if (!FCabBuilt::Read(*FCabContent::Current(), Now, Has, Why) || !FCabBuilt::Read(*FCabContent::Current(), Then ? *Then : Now, Gets, Why)) { return; }
		int32 Old[FCabBuild::Stats], New[FCabBuild::Stats];
		Stats(Has.Cab, Old);
		Stats(Gets.Cab, New);
		auto Fact = [&Page](const FString& Name, int32 Is, int32 Would)
		{
			Page.Facts.Add({ Name, Is == Would ? FString::FromInt(Is) : Word(TEXT("garage.change"), { { TEXT("old"), FString::FromInt(Is) }, { TEXT("new"), FString::FromInt(Would) } }) });
		};
		for (int32 i = 0; i < FCabBuild::Stats; ++i) { Fact(Word(StatWords[i]), Old[i], New[i]); }
		Fact(Word(TEXT("upgrade.lanes")), Has.LaneTier, Gets.LaneTier);
		if (Has.LaneTier != Gets.LaneTier) { Page.Text += TEXT("\n") + Word(TEXT("upgrade.lanes.about")); }
	}
	// Those that do nothing yet are not for sale
	bool Works(const FCabItem& Accessory)
	{
		static const TSet<FString> Built = { TEXT("stat_speed"), TEXT("stat_acceleration"), TEXT("stat_handling"), TEXT("boost_seconds"), TEXT("boost_refill_seconds"),
			TEXT("drift_turn_multiplier"), TEXT("drift_speed_cost"), TEXT("passenger_shake"), TEXT("gate_drone_id"), TEXT("stun_drones_m"), TEXT("stun_drones_seconds"), TEXT("lit_seconds") };
		TArray<FString> Effects;
		Accessory.Text(TEXT("effects")).ParseIntoArray(Effects, TEXT(";"));
		return !Effects.ContainsByPredicate([](const FString& One)
		{
			FString Name, Value;
			return !One.TrimStartAndEnd().Split(TEXT(":"), &Name, &Value) || !Built.Contains(Name);
		});
	}
	FString Refusal(ENo Why, int32 Cost, int32 Marks)
	{
		switch (Why)
		{
		case ENo::Poor: return Word(TEXT("garage.poor"), { { TEXT("cost"), Number(Cost - Marks) } });
		case ENo::Full: return Word(TEXT("garage.full"));
		case ENo::TwoButtons: return Word(TEXT("garage.two_buttons"));
		default: return FString();
		}
	}
}

FString UCabJobs::GarageNear() const
{
	const UCabCity* City = UCabCity::Of(this);
	if (!bReady || Now || !City || !City->IsOpen() || !Cab() || !Cab()->Flight() || (Cab()->Damage() && Cab()->Damage()->IsWrecked())) { return FString(); }
	if (Wanted() && Wanted()->Heat() && Wanted()->Heat()->Hunt() != ECabHunt::None) { return FString(); }
	const FCabFlightState& State = Cab()->Flight()->State;
	if (State.Velocity().Size() * 3.6 > Numbers.BelowKmh) { return FString(); }
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("kind")) != TEXT("garage")) { continue; }
		const FVector Place(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		if (FVector::Dist(Place, State.Place) <= Numbers.HoverM) { return One->Id; }
	}
	return FString();
}

void UCabJobs::Rebuild()
{
	FCabOwned* Mine = Owns().Mine();
	if (FCabDamageModel* Hurt = Cab()->Damage()) { Hurt->RepairTo(100); }
	Load();
	Keep();
	UE_LOG(LogCabJobs, Log, TEXT("Garage: driving the %s, health %.0f, fitted %s, %d marks"), *Mine->Build.Cab, Mine->Health(), *FString::Join(Mine->Build.Fitted, TEXT(" and ")), Owns().Marks);
}

void UCabJobs::OpenGarage(const FString& Text, int32 Focus)
{
	ACabPlayerController* Me = Player();
	if (!Me || GarageNear().IsEmpty()) { return; }
	Keep(); // How hurt the cab is right now
	const FCabOwned* Mine = Owns().Mine();
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabCab* Kind = Mine ? Content->Cab(Mine->Build.Cab) : nullptr;
	if (!Kind) { return; }
	FCabListPage Page;
	Page.Title = Word(TEXT("garage.title"));
	Page.Text = Text;
	Page.Focus = Focus;
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	Page.Facts.Add({ Word(TEXT("garage.cab")), Kind->Name });
	Page.Facts.Add({ Word(TEXT("garage.health")), FString::FromInt(FMath::RoundToInt(Mine->Health())) + TEXT("%") });
	AddStats(Page, Mine->Build);
	const int32 Mend = CabGarage::RepairCost(*Content, *Mine);
	Page.Rows = { Word(TEXT("garage.leave")), Mend > 0 ? Word(TEXT("garage.repair_all"), { { TEXT("cost"), Number(Mend) } }) : Word(TEXT("garage.repair")),
		Word(TEXT("garage.upgrades")), Word(TEXT("garage.accessories")), Word(TEXT("garage.cabs")) };
	Me->OpenList(Page, [this](int32 Row)
	{
		if (Row == 1)
		{
			const TSharedRef<const FCabContent> Content = FCabContent::Current();
			const double Before = Owns().Mine()->Health();
			const ENo Said = CabGarage::Repair(*Content, Owns());
			const double After = Owns().Mine()->Health();
			if (After > Before) { Rebuild(); }
			const FString Reply = Said == ENo::Done ? Word(TEXT("garage.fine")) : Said == ENo::Fine ? FString()
				: After > Before ? Word(TEXT("garage.repair_free")) : Refusal(Said, CabGarage::RepairCost(*Content, *Owns().Mine()), Owns().Marks);
			OpenGarage(Reply, 1);
		}
		else if (Row == 2) { OpenUpgrades(); }
		else if (Row == 3) { OpenAccessories(); }
		else if (Row == 4) { OpenCabs(); }
		else { Close(); }
	});
}

void UCabJobs::AskToBuy(const FString& Name, int32 Cost, const FCabBuild& Then, TFunction<ENo()> Buy, TFunction<void(const FString&)> Back)
{
	FCabListPage Page;
	Page.Title = Name;
	Page.Text = Word(TEXT("garage.buy_ask"), { { TEXT("name"), Name }, { TEXT("cost"), Number(Cost) } });
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	AddStats(Page, Owns().Mine()->Build, &Then);
	Page.Rows = { Word(TEXT("garage.yes")), Word(TEXT("garage.no")) };
	Player()->OpenList(Page, [this, Cost, Buy = MoveTemp(Buy), Back = MoveTemp(Back)](int32 Row)
	{
		if (Row != 0) { Back(FString()); return; }
		const ENo Said = Buy();
		if (Said == ENo::Fine) { Rebuild(); }
		Back(Refusal(Said, Cost, Owns().Marks));
	});
}

void UCabJobs::OpenUpgrades(const FString& Text, int32 Focus)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabBuild& Build = Owns().Mine()->Build;
	const FCabCab* Kind = Content->Cab(Build.Cab);
	FCabListPage Page;
	Page.Title = Word(TEXT("garage.upgrades"));
	Page.Text = Text;
	Page.Focus = Focus;
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	AddStats(Page, Build);
	for (int32 i = 0; i < FCabBuild::Tracks; ++i)
	{
		const int32 Cost = CabGarage::UpgradeCost(*Content, Build, i);
		Page.Rows.Add(Row(Word(FString(TEXT("upgrade.")) + FCabBuild::TrackName(i)), Cost < 0 ? Word(TEXT("garage.most")) : MarksOf(Cost)));
	}
	const bool bRoom = Build.Slots(*Kind) < Kind->SlotsMax;
	Page.Rows.Add(Row(Word(TEXT("garage.slot_buy")), bRoom ? MarksOf(CabGarage::SlotCost(*Content)) : Word(TEXT("garage.most"))));
	Page.Rows.Add(Word(TEXT("common.back")));
	Player()->OpenList(Page, [this](int32 Row)
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		const TFunction<void(const FString&)> Back = [this, Row](const FString& Said) { OpenUpgrades(Said, Row); };
		FCabBuild Then = Owns().Mine()->Build;
		if (Row >= 0 && Row < FCabBuild::Tracks)
		{
			const int32 Cost = CabGarage::UpgradeCost(*Content, Then, Row);
			if (Cost < 0) { Back(FString()); return; }
			++Then.Tiers[Row];
			AskToBuy(Word(FString(TEXT("upgrade.")) + FCabBuild::TrackName(Row)), Cost, Then, [this, Row] { return CabGarage::Upgrade(*FCabContent::Current(), Owns(), Row); }, Back);
		}
		else if (Row == FCabBuild::Tracks)
		{
			const FCabCab* Kind = Content->Cab(Then.Cab);
			if (Then.Slots(*Kind) >= Kind->SlotsMax) { Back(FString()); return; }
			AskToBuy(Word(TEXT("garage.slot_buy")), CabGarage::SlotCost(*Content), Then, [this] { return CabGarage::BuySlot(*FCabContent::Current(), Owns()); }, Back);
		}
		else { OpenGarage(FString(), 2); }
	});
}

void UCabJobs::OpenAccessories(const FString& Text, int32 Focus)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabBuild& Build = Owns().Mine()->Build;
	FCabListPage Page;
	Page.Title = Word(TEXT("garage.accessories"));
	Page.Text = Text;
	Page.Focus = Focus;
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	Page.Facts.Add({ Word(TEXT("garage.accessories")), Word(TEXT("garage.slots"), { { TEXT("done"), FString::FromInt(Build.Fitted.Num()) }, { TEXT("total"), FString::FromInt(Build.Slots(*Content->Cab(Build.Cab))) } }) });
	TArray<FString> Ids;
	for (const FCabItem* One : Content->All(TEXT("accessories")))
	{
		const bool bMine = Owns().Accessories.Contains(One->Id);
		if (!bMine && (!Works(*One) || !CabGarage::IsOpen(One->Text(TEXT("unlock"))))) { continue; }
		Ids.Add(One->Id);
		Page.Rows.Add(Row(One->Text(TEXT("name")), Build.Fitted.Contains(One->Id) ? Word(TEXT("garage.fitted")) : bMine ? Word(TEXT("garage.owned")) : MarksOf(FMath::RoundToInt(One->Number(TEXT("price")).Get(0)))));
	}
	Page.Rows.Add(Word(TEXT("common.back")));
	Player()->OpenList(Page, [this, Ids](int32 Row)
	{
		if (Ids.IsValidIndex(Row)) { OpenAccessory(Ids[Row], Row); }
		else { OpenGarage(FString(), 3); }
	});
}

void UCabJobs::OpenAccessory(const FString& Id, int32 From)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabItem* Item = Content->Find(TEXT("accessories"), Id);
	const FCabBuild& Build = Owns().Mine()->Build;
	const bool bMine = Owns().Accessories.Contains(Id), bFitted = Build.Fitted.Contains(Id);
	const int32 Cost = FMath::RoundToInt(Item->Number(TEXT("price")).Get(0));
	FCabBuild Then = Build;
	if (bFitted) { Then.Fitted.Remove(Id); }
	else { Then.Fitted.Add(Id); }
	FCabListPage Page;
	Page.Title = Item->Text(TEXT("name"));
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	Page.Facts.Add({ Word(TEXT("garage.good")), Word(TEXT("accessory.") + Id + TEXT(".good")) });
	Page.Facts.Add({ Word(TEXT("garage.catch")), Word(TEXT("accessory.") + Id + TEXT(".catch")) });
	AddStats(Page, Build, &Then);
	Page.Rows = { bFitted ? Word(TEXT("garage.remove")) : bMine ? Word(TEXT("garage.fit")) : Word(TEXT("garage.buy"), { { TEXT("cost"), Number(Cost) } }), Word(TEXT("common.back")) };
	Player()->OpenList(Page, [this, Id, From, bMine, bFitted, Cost](int32 Row)
	{
		if (Row != 0) { OpenAccessories(FString(), From); return; }
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		ENo Said = bFitted ? CabGarage::TakeOff(Owns(), Id) : bMine ? CabGarage::Fit(*Content, Owns(), Id) : CabGarage::BuyAccessory(*Content, Owns(), Id);
		// What was just bought goes on at once if there is room
		if (!bMine && Said == ENo::Fine) { Said = CabGarage::Fit(*Content, Owns(), Id); }
		Rebuild();
		OpenAccessories(Refusal(Said, Cost, Owns().Marks), From);
	});
}

void UCabJobs::OpenCabs(const FString& Text, int32 Focus)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabListPage Page;
	Page.Title = Word(TEXT("garage.cabs"));
	Page.Text = Text;
	Page.Focus = Focus;
	Page.Facts.Add({ Word(TEXT("job.purse")), MarksOf(Owns().Marks) });
	TArray<FString> Ids;
	for (const FCabCab& One : Content->Cabs())
	{
		Ids.Add(One.Id);
		const bool bDriving = Owns().Driving.Equals(One.Id);
		Page.Rows.Add(Row(One.Name, bDriving ? Word(TEXT("garage.driving")) : Owns().Cab(One.Id) ? Word(TEXT("garage.owned")) : One.Price > 0 ? MarksOf(One.Price) : Word(TEXT("garage.locked"))));
	}
	Page.Rows.Add(Word(TEXT("common.back")));
	Player()->OpenList(Page, [this, Ids](int32 Row)
	{
		if (!Ids.IsValidIndex(Row)) { OpenGarage(FString(), 4); return; }
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		const FCabCab* Kind = Content->Cab(Ids[Row]);
		if (Owns().Cab(Kind->Id))
		{
			CabGarage::Drive(Owns(), Kind->Id);
			Rebuild();
			OpenCabs(FString(), Row);
			return;
		}
		if (!CabGarage::IsOpen(Kind->Unlock))
		{
			FString How, What;
			Kind->Unlock.Split(TEXT(":"), &How, &What);
			FString Faction = What, At;
			What.Split(TEXT(":"), &Faction, &At);
			OpenCabs(How == TEXT("reputation") ? Word(TEXT("garage.need_reputation"), { { TEXT("faction"), Word(TEXT("faction.") + Faction) } })
				: How == TEXT("rank") ? Word(TEXT("garage.need_rank"), { { TEXT("rank"), What } }) : Word(TEXT("garage.need_mission")), Row);
			return;
		}
		AskToBuy(Kind->Name, Kind->Price, FCabBuild::Stock(Kind->Id), [this, Id = Kind->Id]
		{
			const ENo Said = CabGarage::BuyCab(*FCabContent::Current(), Owns(), Id);
			return Said == ENo::Fine ? CabGarage::Drive(Owns(), Id) : Said;
		}, [this, Row](const FString& Said) { OpenCabs(Said, Row); });
	});
}
