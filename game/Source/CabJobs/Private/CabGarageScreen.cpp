// The garage: the cab on show, and a page beside it for each kind of change. Plain until the art guide exists. docs/gameplay/cabs-and-garage.md. The rules are in CabProgress.
#include "CabChimes.h"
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

	const TCHAR* const StatWords[FCabBuild::Stats] = { TEXT("stat.speed"), TEXT("stat.acceleration"), TEXT("stat.handling"), TEXT("stat.toughness"), TEXT("stat.low_profile") };
	constexpr double MostStat = 10, MostLane = 3;
	// What the bars of the screen show of a cab: its stats, its lane keeper and its health
	TArray<double> BarsOf(const FCabBuild& Build, double Health)
	{
		FCabBuilt Has;
		FString Why;
		if (!FCabBuilt::Read(*FCabContent::Current(), Build, Has, Why)) { return {}; }
		const FCabCab& Cab = Has.Cab;
		return { (double)Cab.Speed, (double)Cab.Acceleration, (double)Cab.Handling, (double)Cab.Toughness, (double)Cab.LowProfile, (double)Has.LaneTier, Health };
	}
	template <typename T> void Step(TArray<T>& All, FString& Now, int32 Way)
	{
		All.Insert(FString(), 0); // As it came
		const int32 At = All.IndexOfByPredicate([&](const FString& One) { return One.Equals(Now); });
		Now = All[(FMath::Max(0, At) + Way + All.Num()) % All.Num()];
	}
	// Those that do nothing yet are not for sale
	bool Works(const FCabItem& Accessory)
	{
		static const TSet<FString> Built = { TEXT("stat_speed"), TEXT("stat_acceleration"), TEXT("stat_handling"), TEXT("boost_seconds"), TEXT("boost_refill_seconds"),
			TEXT("drift_turn_multiplier"), TEXT("drift_speed_cost"), TEXT("passenger_shake"), TEXT("gate_drone_id"), TEXT("stun_drones_m"), TEXT("stun_drones_seconds"), TEXT("lit_seconds"),
			TEXT("id"), TEXT("needs_unseen"), TEXT("block_sight_seconds"), TEXT("heat_if_witnessed"), TEXT("decoy_seconds"), TEXT("cab_rank_hiding"), TEXT("stall_radius_m"), TEXT("stall_seconds"),
			TEXT("break_box"), TEXT("bounce_ms"), TEXT("bounce_seconds"), TEXT("health"), TEXT("boost_refill"), TEXT("fool_drones_seconds"), TEXT("ends_on_boost"), TEXT("show_police"), TEXT("drone_range"), TEXT("dead_zone_effect"), TEXT("clamp"), TEXT("release_seconds"), TEXT("grapple_range_m"), TEXT("miss_speed"), TEXT("show_openings_m"),
			TEXT("shield_health"), TEXT("shield_takes"), TEXT("shield_back_s"), TEXT("shield_seen"), TEXT("shortcuts") };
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

// The pages, in the order of the tabs
namespace { enum ETab { Cabs, Upgrades, Accessories, Paint, Repair, Tabs }; }

FString UCabJobs::LastGarage() { return Owns().Garage; }

void UCabJobs::OpenGarage()
{
	if (!Player() || GarageNear().IsEmpty()) { return; }
	Keep(); // How hurt the cab is right now
	if (Wanted()) { Wanted()->Refill(); }
	const FCabOwned* Mine = Owns().Mine();
	if (!Mine || !FCabContent::Current()->Cab(Mine->Build.Cab)) { return; }
	Shop = FShop();
	Shop.Tab = Mine->Health() < 100 ? Repair : Upgrades;
	Shop.Look = Mine->Build.Look;
	ShowShop();
}

void UCabJobs::LeaveGarage()
{
	Shop = FShop();
	if (Cab()) { Cab()->ShowOff(nullptr); }
	if (Player()) { Player()->CloseShop(); }
}

// The page as things are now. Whatever changes them calls this again.
void UCabJobs::ShowShop()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabOwned& Mine = *Owns().Mine();
	FCabShopPage Page;
	Page.Title = Word(TEXT("garage.title"));
	Page.Purse = MarksOf(Owns().Marks);
	Page.Text = Shop.Said;
	Page.Tabs = { Word(TEXT("garage.cabs")), Word(TEXT("garage.upgrades")), Word(TEXT("garage.accessories")), Word(TEXT("garage.paint")), Word(TEXT("garage.repair")) };
	Page.Tab = Shop.Tab;
	Page.Change = Content->Text(TEXT("garage.change")).Get(FString());
	Page.GamepadHelp = Word(TEXT("garage.help.gamepad"));
	Page.KeyboardHelp = Word(TEXT("garage.help.keyboard"));
	if (Shop.Spells)
	{
		Page.Tabs.Reset();
		Page.bTypes = true;
		Page.Text = Word(TEXT("paint.own.ask"), { { TEXT("count"), FString::FromInt(CabPaint::SignLetters(*Content)) } });
		Page.GamepadHelp = Word(TEXT("paint.own.gamepad"));
		Page.KeyboardHelp = Word(TEXT("paint.own.keyboard"));
	}
	const TArray<double> Has = Shop.Spells ? TArray<double>() : BarsOf(Mine.Build, Mine.Health());
	for (int32 i = 0; i < Has.Num(); ++i)
	{
		Page.Bars.Add(i < FCabBuild::Stats ? FCabShopBar{ Word(StatWords[i]), Has[i], MostStat } : i == FCabBuild::Stats ? FCabShopBar{ Word(TEXT("upgrade.lanes")), Has[i], MostLane }
			: FCabShopBar{ Word(TEXT("garage.health")), Has[i], 100, true });
	}
	Shop.Rows.Reset();
	auto Add = [this, &Page](FCabShopRow Row, TFunction<void()> Do, TOptional<FCabBuild> Show = {}, TFunction<void(int32)> Turn = nullptr)
	{
		Row.bTurns = Turn != nullptr;
		Page.Rows.Add(MoveTemp(Row));
		Shop.Rows.Add({ MoveTemp(Do), MoveTemp(Turn), MoveTemp(Show) });
	};

	if (Shop.Ask)
	{
		const FShop::FAsk& Ask = *Shop.Ask;
		Page.Text = Word(TEXT("garage.buy_ask"), { { TEXT("name"), Ask.Name }, { TEXT("cost"), Number(Ask.Cost) } });
		Add({ Word(TEXT("garage.yes")), MarksOf(Ask.Cost), Ask.About, Ask.Would }, [this]
		{
			const FShop::FAsk Asked = *Shop.Ask;
			Shop.Ask.Reset();
			Shop.Focus = Asked.From;
			const ENo Said = Asked.Buy();
			Changed(Said, Asked.Cost);
		}, Ask.Show);
		Add({ Word(TEXT("garage.no")) }, [this]
		{
			Shop.Focus = Shop.Ask->From;
			Shop.Ask.Reset();
			ShowShop();
		}, Ask.Show);
		Page.Focus = Shop.Focus;
	}
	else if (Shop.Spells)
	{
		AddLetters(Add);
		Page.Focus = Shop.Focus;
	}
	else
	{
		if (Shop.Tab == Cabs) { AddCabs(Add); }
		else if (Shop.Tab == Upgrades) { AddUpgrades(Add); }
		else if (Shop.Tab == Accessories) { AddAccessories(Add); }
		else if (Shop.Tab == Paint) { AddPaint(Add); }
		else { AddRepair(Add); }
		Add({ Word(TEXT("garage.leave")) }, [this] { LeaveGarage(); });
		Page.Focus = Shop.Focus;
	}
	Player()->OpenShop(Page, [this](const FCabShopChoice& Chosen) { ShopChose(Chosen); });
	ShowRow(FMath::Clamp(Page.Focus, 0, Page.Rows.Num() - 1));
}

// What stands on show while a row is chosen: another cab, or their own with the paint they are trying
void UCabJobs::ShowRow(int32 Row)
{
	FCabBuild Is = Owns().Mine()->Build;
	if (Shop.Rows.IsValidIndex(Row) && Shop.Rows[Row].Show) { Is = *Shop.Rows[Row].Show; }
	else if (Shop.Tab == Paint)
	{
		Is.Look = Shop.Look;
		if (Shop.Spells) { Is.Look.Sign = CabPaint::OwnSign(*FCabContent::Current(), *Shop.Spells); }
	}
	Cab()->ShowOff(&Is);
}

void UCabJobs::ShopChose(const FCabShopChoice& Chosen)
{
	using EKind = FCabShopChoice::EKind;
	if (Chosen.Kind == EKind::Focus)
	{
		Shop.Focus = Chosen.Which;
		ShowRow(Chosen.Which);
		return;
	}
	if (Chosen.Kind == EKind::Type)
	{
		if (!Shop.Spells) { return; }
		FString& Written = *Shop.Spells;
		if (Chosen.Way == 0) { Written.LeftChopInline(1); }
		else if (int32 At = 0; Chosen.Way == TEXT(' ') || CabPaint::SignAlphabet(*FCabContent::Current()).FindChar(FChar::ToUpper((TCHAR)Chosen.Way), At))
		{
			if (Written.Len() < CabPaint::SignLetters(*FCabContent::Current())) { Written.AppendChar(FChar::ToUpper((TCHAR)Chosen.Way)); }
		}
		Shop.Focus = FMath::Min(Written.Len(), CabPaint::SignLetters(*FCabContent::Current()) - 1);
		ShowShop();
		return;
	}
	if (Chosen.Kind == EKind::Back && Shop.Spells)
	{
		Shop.Spells.Reset();
		Shop.Focus = Shop.WroteFrom;
		ShowShop();
		return;
	}
	if (Chosen.Kind == EKind::Back)
	{
		if (!Shop.Ask) { LeaveGarage(); return; }
		Shop.Focus = Shop.Ask->From;
		Shop.Ask.Reset();
		ShowShop();
		return;
	}
	if (Chosen.Kind == EKind::Tab)
	{
		Shop.Tab = Chosen.Which;
		Shop.Focus = 0;
		Shop.Ask.Reset();
		Shop.Said.Reset();
		Shop.Look = Owns().Mine()->Build.Look; // Paint that was not bought comes off again
		ShowShop();
		return;
	}
	if (!Shop.Rows.IsValidIndex(Chosen.Which)) { return; }
	const FShop::FRow Row = Shop.Rows[Chosen.Which]; // It may bring other rows
	Shop.Focus = Chosen.Which;
	Shop.Said.Reset();
	if (Chosen.Kind == EKind::Turn) { if (Row.Turn) { Row.Turn(Chosen.Way); } }
	else if (Row.Do) { Row.Do(); }
}

// After something was bought, fitted or mended, or was not
void UCabJobs::Changed(ENo Said, int32 Cost)
{
	if (Said == ENo::Fine) { Rebuild(); }
	if (Said != ENo::Fine || Cost > 0) { CabChimes::Play(this, Said == ENo::Fine ? "spend" : "refuse"); }
	Shop.Look = Owns().Mine()->Build.Look;
	Shop.Said = Refusal(Said, Cost, Owns().Marks);
	ShowShop();
}

void UCabJobs::AskToBuy(FShop::FAsk Ask)
{
	if (Ask.Cost > Owns().Marks)
	{
		Shop.Said = Refusal(ENo::Poor, Ask.Cost, Owns().Marks);
		CabChimes::Play(this, "refuse");
		ShowShop();
		return;
	}
	Ask.From = Shop.Focus;
	Shop.Ask = MoveTemp(Ask);
	Shop.Focus = 0;
	ShowShop();
}

void UCabJobs::AddCabs(const FAddRow& Add)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	static const TSet<FString> Built = { TEXT("just_another_cab"), TEXT("narrow"), TEXT("halo_welcome"), TEXT("long_boost") };
	for (const FCabCab& One : Content->Cabs())
	{
		const FCabOwned* Mine = Owns().Cab(One.Id);
		const FCabBuild Build = Mine ? Mine->Build : FCabBuild::Stock(One.Id);
		const TArray<double> Would = BarsOf(Build, Mine ? Mine->Health() : 100);
		// Nothing is promised that the game does not do yet
		const FString About = !Built.Contains(One.Trait) ? FString() : Word(TEXT("garage.good")) + TEXT(": ") + Word(TEXT("cab.") + One.Id + TEXT(".special"));
		if (Mine)
		{
			const bool bDriving = Owns().Driving.Equals(One.Id);
			Add({ One.Name, Word(bDriving ? TEXT("garage.driving") : TEXT("garage.owned")), About, Would }, [this, Id = One.Id] { Changed(CabGarage::Drive(Owns(), Id), 0); }, Build, nullptr);
			continue;
		}
		if (CabGarage::IsOpen(*Content, Owns(), One.Unlock))
		{
			const int32 Cost = CabGarage::Price(*Content, Owns(), One.Price);
			Add({ One.Name, MarksOf(Cost), About, Would }, [this, Name = One.Name, Id = One.Id, Cost, Build, Would, About]
			{
				AskToBuy({ Name, Cost, About, Would, Build, [this, Id]
				{
					const ENo Said = CabGarage::BuyCab(*FCabContent::Current(), Owns(), Id);
					return Said == ENo::Fine ? CabGarage::Drive(Owns(), Id) : Said;
				} });
			}, Build, nullptr);
			continue;
		}
		FString How, What;
		One.Unlock.Split(TEXT(":"), &How, &What);
		FString Faction = What, At;
		What.Split(TEXT(":"), &Faction, &At);
		const FString Needs = How == TEXT("reputation") ? Word(TEXT("garage.need_reputation"), { { TEXT("faction"), Word(TEXT("faction.") + Faction) }, { TEXT("done"), FString::FromInt(Owns().Known(Faction)) }, { TEXT("total"), At } })
			: How == TEXT("rank") ? Word(TEXT("garage.need_rank"), { { TEXT("rank"), What } }) : Word(TEXT("garage.need_mission"));
		Add({ One.Name, One.Price > 0 ? MarksOf(One.Price) : Word(TEXT("garage.locked")), About.IsEmpty() ? Needs : Needs + TEXT("\n") + About, Would }, [this, Needs] { Shop.Said = Needs; ShowShop(); }, Build, nullptr);
	}
}

void UCabJobs::AddUpgrades(const FAddRow& Add)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabOwned& Mine = *Owns().Mine();
	const FCabCab* Kind = Content->Cab(Mine.Build.Cab);
	for (int32 i = 0; i < FCabBuild::Tracks; ++i)
	{
		const FString Name = Word(FString(TEXT("upgrade.")) + FCabBuild::TrackName(i)), About = i == FCabBuild::LaneKeeper ? Word(TEXT("upgrade.lanes.about")) : FString();
		const int32 Cost = CabGarage::UpgradeCost(*Content, Owns(), i);
		if (Cost < 0)
		{
			Add({ Name, Word(TEXT("garage.most")), About }, nullptr, {}, nullptr);
			continue;
		}
		FCabBuild Then = Mine.Build;
		++Then.Tiers[i];
		const TArray<double> Would = BarsOf(Then, Mine.Health());
		Add({ Name, MarksOf(Cost), About, Would }, [=, this] { AskToBuy({ Name, Cost, About, Would, {}, [this, i] { return CabGarage::Upgrade(*FCabContent::Current(), Owns(), i); } }); }, {}, nullptr);
	}
	const FString Name = Word(TEXT("garage.slot_buy")), About = Word(TEXT("garage.slots"), { { TEXT("done"), FString::FromInt(Mine.Build.Fitted.Num()) }, { TEXT("total"), FString::FromInt(Mine.Build.Slots(*Kind)) } });
	if (Mine.Build.Slots(*Kind) >= Kind->SlotsMax) { Add({ Name, Word(TEXT("garage.most")), About }, nullptr, {}, nullptr); return; }
	const int32 Cost = CabGarage::SlotCost(*Content, Owns());
	Add({ Name, MarksOf(Cost), About }, [=, this] { AskToBuy({ Name, Cost, About, {}, {}, [this] { return CabGarage::BuySlot(*FCabContent::Current(), Owns()); } }); }, {}, nullptr);
}

void UCabJobs::AddAccessories(const FAddRow& Add)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabOwned& Mine = *Owns().Mine();
	const FString Slots = Word(TEXT("garage.slots"), { { TEXT("done"), FString::FromInt(Mine.Build.Fitted.Num()) }, { TEXT("total"), FString::FromInt(Mine.Build.Slots(*Content->Cab(Mine.Build.Cab))) } });
	for (const FCabItem* One : Content->All(TEXT("accessories")))
	{
		const FString Id = One->Id, Name = One->Text(TEXT("name"));
		const bool bMine = Owns().Accessories.Contains(Id), bFitted = Mine.Build.Fitted.Contains(Id);
		if (!Works(*One) || (!bMine && !CabGarage::IsOpen(*Content, Owns(), One->Text(TEXT("unlock"))))) { continue; }
		const FString About = Slots + TEXT("\n") + Word(TEXT("garage.good")) + TEXT(": ") + Word(TEXT("accessory.") + Id + TEXT(".good")) + TEXT("\n") + Word(TEXT("garage.catch")) + TEXT(": ") + Word(TEXT("accessory.") + Id + TEXT(".catch"));
		FCabBuild Then = Mine.Build;
		if (bFitted) { Then.Fitted.Remove(Id); }
		else { Then.Fitted.Add(Id); }
		const TOptional<FCabBuild> OnCab = bFitted ? Mine.Build : Then; // So that it can be seen before it is bought
		const TArray<double> Would = BarsOf(Then, Mine.Health());
		if (bMine)
		{
			Add({ Name, Word(bFitted ? TEXT("garage.fitted") : TEXT("garage.owned")), About, Would }, [this, Id, bFitted]
			{
				Changed(bFitted ? CabGarage::TakeOff(Owns(), Id) : CabGarage::Fit(*FCabContent::Current(), Owns(), Id), 0);
			}, OnCab, nullptr);
			continue;
		}
		const int32 Cost = CabGarage::Price(*Content, Owns(), FMath::RoundToInt(One->Number(TEXT("price")).Get(0)));
		Add({ Name, MarksOf(Cost), About, Would }, [=, this]
		{
			AskToBuy({ Name, Cost, About, Would, {}, [this, Id]
			{
				const TSharedRef<const FCabContent> Content = FCabContent::Current();
				ENo Said = CabGarage::BuyAccessory(*Content, Owns(), Id);
				if (Said != ENo::Fine) { return Said; }
				Said = CabGarage::Fit(*Content, Owns(), Id); // At once, if there is room
				if (Said != ENo::Fine) { Rebuild(); }
				return Said;
			} });
		}, OnCab, nullptr);
	}
}

void UCabJobs::AddPaint(const FAddRow& Add)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FString About = Word(TEXT("garage.paint.about"));
	auto Option = [&](const TCHAR* Label, const TCHAR* Start, FString FCabLook::* Part, TFunction<TArray<FString>()> All)
	{
		const FString& Is = Shop.Look.*Part;
		const FString Called = Is.IsEmpty() ? Word(TEXT("garage.as_it_came")) : Word(Start + Is);
		FCabShopRow Row{ Word(Label), Word(TEXT("garage.option"), { { TEXT("name"), Called } }), About };
		if (FCString::Strcmp(Start, TEXT("colour.")) == 0) { Row.Swatch = CabPaint::Colour(*Content, Is); }
		const TFunction<void(int32)> Turn = [this, Part, All](int32 Way)
		{
			TArray<FString> Names = All();
			Step(Names, Shop.Look.*Part, Way);
			if (Part == &FCabLook::Horn) { CabHorn::Try(this, Shop.Look.Horn); }
			ShowShop();
		};
		Add(MoveTemp(Row), [Turn] { Turn(1); }, {}, Turn);
	};
	auto Open = [this](const FString& From) { return CabGarage::IsOpen(*FCabContent::Current(), Owns(), From); };
	auto Colours = [Open] { return CabPaint::Colours(*FCabContent::Current(), Open); };
	Option(TEXT("paint.base"), TEXT("colour."), &FCabLook::Main, Colours);
	Option(TEXT("paint.second"), TEXT("colour."), &FCabLook::Second, Colours);
	Option(TEXT("paint.finish"), TEXT("finish."), &FCabLook::Finish, [Open] { return CabPaint::Finishes(*FCabContent::Current(), Open); });
	Option(TEXT("paint.pattern"), TEXT("pattern."), &FCabLook::Pattern, [Open] { return CabPaint::Patterns(*FCabContent::Current(), Open); });
	Option(TEXT("paint.glow"), TEXT("colour."), &FCabLook::Glow, Colours);
	Option(TEXT("paint.horn"), TEXT("horn."), &FCabLook::Horn, [Open] { return CabPaint::Horns(*FCabContent::Current(), Open); });
	// Not for sale, so it is no use to anybody who has none
	if (CabPaint::Trails(*Content, Open).Num()) { Option(TEXT("paint.trail"), TEXT("trail."), &FCabLook::Trail, [Open] { return CabPaint::Trails(*FCabContent::Current(), Open); }); }
	// The roof sign, and their own words for it
	if (const FString From = CabPaint::SignsFrom(*Content); CabPaint::Signs(*Content, Open).Num())
	{
		const TFunction<void(int32)> Turn = [this, Open](int32 Way)
		{
			TArray<FString> Names = CabPaint::Signs(*FCabContent::Current(), Open);
			if (CabPaint::IsOwnSign(Shop.Look.Sign)) { Shop.Look.Sign.Reset(); }
			Step(Names, Shop.Look.Sign, Way);
			ShowShop();
		};
		Add({ Word(TEXT("paint.sign")), Word(TEXT("garage.option"), { { TEXT("name"), CabPaint::SignWords(*Content, Shop.Look.Sign) } }), About }, [Turn] { Turn(1); }, {}, Turn);
		Add({ Word(TEXT("paint.own")), FString(), About }, [this]
		{
			Shop.WroteFrom = Shop.Focus;
			Shop.Spells = CabPaint::IsOwnSign(Shop.Look.Sign) ? Shop.Look.Sign.RightChop(1) : FString();
			Shop.Focus = 0;
			ShowShop();
		}, {}, nullptr);
	}
	else
	{
		const FString Needs = Word(TEXT("garage.need_rank"), { { TEXT("rank"), From.RightChop(5) } });
		Add({ Word(TEXT("paint.sign")), Word(TEXT("garage.locked")), Needs }, [this, Needs] { Shop.Said = Needs; ShowShop(); }, {}, nullptr);
	}
	// The other look that this cab keeps
	if (CabGarage::HasReward(*Content, Owns(), TEXT("second_paint")))
	{
		Add({ Word(TEXT("garage.swap")), Word(TEXT("garage.swap_it")), Word(TEXT("garage.swap.about")) }, [this] { Changed(CabGarage::SwapPaint(*FCabContent::Current(), Owns()), 0); }, {}, nullptr);
	}
	else
	{
		const FString Needs = Word(TEXT("garage.need_rank"), { { TEXT("rank"), FString::FromInt(CabGarage::RankFor(*Content, TEXT("second_paint"))) } });
		Add({ Word(TEXT("garage.swap")), Word(TEXT("garage.locked")), Needs }, [this, Needs] { Shop.Said = Needs; ShowShop(); }, {}, nullptr);
	}
	const int32 Cost = CabGarage::RepaintCost(*Content, Owns());
	const bool bNew = !(Shop.Look == Owns().Mine()->Build.Look);
	Add({ bNew ? Word(TEXT("garage.paint_it"), { { TEXT("cost"), Number(Cost) } }) : Word(TEXT("garage.paint")), bNew ? FString() : Word(TEXT("garage.owned")), About }, [this, Cost, bNew]
	{
		if (!bNew) { return; }
		const FCabLook Tried = Shop.Look;
		Changed(CabGarage::Repaint(*FCabContent::Current(), Owns(), Tried), Cost);
		// Too dear, but they may look on
		if (!(Owns().Mine()->Build.Look == Tried)) { Shop.Look = Tried; ShowShop(); }
	}, {}, nullptr);
}

// One row for each letter, for a gamepad. On a keyboard they type it
void UCabJobs::AddLetters(const FAddRow& Add)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const int32 Most = CabPaint::SignLetters(*Content);
	const FString All = TEXT(" ") + CabPaint::SignAlphabet(*Content);
	for (int32 i = 0; i < Most; ++i)
	{
		const FString& Written = *Shop.Spells;
		const FString Is = Written.IsValidIndex(i) && Written[i] != TEXT(' ') ? FString::Chr(Written[i]) : Word(TEXT("paint.letter.none"));
		Add({ Word(TEXT("paint.letter"), { { TEXT("count"), FString::FromInt(i + 1) } }), Word(TEXT("garage.option"), { { TEXT("name"), Is } }) }, [this, i]
		{
			Shop.Focus = i + 1;
			ShowShop();
		}, {}, [this, i, All](int32 Way)
		{
			FString& Line = *Shop.Spells;
			while (Line.Len() <= i) { Line.AppendChar(TEXT(' ')); }
			int32 At = 0;
			All.FindChar(Line[i], At);
			Line[i] = All[(At + Way + All.Len()) % All.Len()];
			Line.TrimEndInline();
			ShowShop();
		});
	}
	Add({ Word(TEXT("paint.letters_done")), CabPaint::SignWords(*Content, CabPaint::OwnSign(*Content, *Shop.Spells)) }, [this]
	{
		Shop.Look.Sign = CabPaint::OwnSign(*FCabContent::Current(), *Shop.Spells);
		Shop.Spells.Reset();
		Shop.Focus = Shop.WroteFrom;
		ShowShop();
	}, {}, nullptr);
}

void UCabJobs::AddRepair(const FAddRow& Add)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabOwned& Mine = *Owns().Mine();
	const int32 Cost = CabGarage::RepairCost(*Content, Mine);
	if (Mine.Health() >= 100)
	{
		Add({ Word(TEXT("garage.repair")), FString(), Word(TEXT("garage.fine")) }, nullptr, {}, nullptr);
		return;
	}
	Add({ Word(TEXT("garage.repair_all"), { { TEXT("cost"), Number(Cost) } }), FString(), FString(), BarsOf(Mine.Build, 100) }, [this, Cost]
	{
		const double Before = Owns().Mine()->Health();
		const ENo Said = CabGarage::Repair(*FCabContent::Current(), Owns());
		const bool bPatched = Said != ENo::Fine && Owns().Mine()->Health() > Before;
		Changed(bPatched ? ENo::Fine : Said, Cost);
		if (bPatched) { Shop.Said = Word(TEXT("garage.repair_free")); ShowShop(); }
	}, {}, nullptr);
}
