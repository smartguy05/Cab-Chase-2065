#include "CabJobModel.h"

#include "CabContent.h"
#include "CabUnits.h"

namespace
{
	TArray<FString> Words(const FCabItem& Item, const TCHAR* Field)
	{
		TArray<FString> Out;
		if (Item.Fields) { Item.Fields->TryGetStringArrayField(Field, Out); }
		return Out;
	}

	bool PlaceOf(const FCabContent& Content, const FString& Id, FCabJobPlace& Out)
	{
		for (const TCHAR* Table : { TEXT("map/places/places"), TEXT("map/routes/points") })
		{
			const FCabItem* Item = Content.Find(Table, Id);
			if (!Item) { continue; }
			const TOptional<double> X = Item->Number(TEXT("x")), Y = Item->Number(TEXT("y")), Floor = Item->Number(TEXT("floor"));
			if (!X || !Y || !Floor) { return false; }
			Out = { Id, Item->Text(TEXT("name")), Item->Text(TEXT("layer")), FVector(*X, *Y, *Floor * CabUnits::FloorM) };
			return true;
		}
		return false;
	}

	// stops:middles is every passenger stop of that layer.
	TArray<FString> Pool(const FCabContent& Content, const TArray<FString>& Names)
	{
		TArray<FString> Out;
		for (const FString& One : Names)
		{
			FString Layer;
			if (!One.Split(TEXT("stops:"), nullptr, &Layer)) { Out.Add(One); continue; }
			for (const FCabItem* Place : Content.All(TEXT("map/places/places")))
			{
				if (Place->Text(TEXT("kind")) == TEXT("passenger_stop") && Place->Text(TEXT("layer")) == Layer) { Out.Add(Place->Id); }
			}
		}
		return Out;
	}
}

bool FCabJobNumbers::Read(const FCabContent& Content, FCabJobNumbers& Out, FString& OutProblem)
{
	FCabJobNumbers T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	auto Pair = [&](const TCHAR* Path, double& A, double& B)
	{
		const TArray<double> Found = Content.TuningList(Path);
		if (Found.Num() != 2) { Missing.Add(Path); return; }
		A = Found[0];
		B = Found[1];
	};
	T.HoverM = G(TEXT("jobs.hover_m"));
	T.BelowKmh = G(TEXT("jobs.below_kmh"));
	T.HoldS = G(TEXT("jobs.hold_s"));
	T.BoardOffers = G(TEXT("jobs.board_offers"));
	T.SameType = G(TEXT("jobs.same_type_on_board"));
	T.SameFare = G(TEXT("jobs.same_fare_on_board"));
	T.NoRepeat = G(TEXT("jobs.no_repeat_for_jobs"));
	T.DecoyLevel = G(TEXT("jobs.chase_level_for_decoy"));
	T.RefreshS = G(TEXT("jobs.refresh_min")) * 60;
	T.OfferWaitS = G(TEXT("jobs.offer_wait_s"));
	T.TargetExtra = G(TEXT("jobs.target_time_extra"));
	Pair(TEXT("jobs.journey_km"), T.NearestKm, T.FurthestKm);
	Pair(TEXT("jobs.radio_offer_every_s"), T.CallFromS, T.CallToS);
	T.TrialMissions = G(TEXT("jobs.trial.missions"));
	T.TrialFirstS = G(TEXT("jobs.trial.first_offer_s"));
	T.TrialNextS = G(TEXT("jobs.trial.next_offer_s"));
	T.MoodStart = G(TEXT("mood.start"));
	T.MoodWarnAt = G(TEXT("mood.warn_at"));
	T.CrashPer = G(TEXT("mood.crash_per_percent"));
	T.CrashLeast = G(TEXT("mood.crash_min"));
	T.HardDrop = G(TEXT("mood.hard_drop"));
	T.ChasedPerS = G(TEXT("mood.chased_per_10s")) / 10;
	T.NearMiss = G(TEXT("mood.near_miss"));
	T.Smooth = G(TEXT("mood.smooth_per_10s"));
	T.Escape = G(TEXT("mood.escape"));
	T.OnTime = G(TEXT("mood.on_time"));
	T.CargoStart = G(TEXT("cargo.start"));
	T.CargoCrashPer = G(TEXT("cargo.crash_per_percent"));
	T.CargoCrashLeast = G(TEXT("cargo.crash_min"));
	T.CargoHardDrop = G(TEXT("cargo.hard_drop"));
	T.CargoLowAt = G(TEXT("cargo.low_at"));
	T.CargoPerfectAt = G(TEXT("cargo.perfect_at"));
	T.Clean = G(TEXT("pay.clean"));
	T.Quick = G(TEXT("pay.quick"));
	T.Unscratched = G(TEXT("pay.unscratched"));
	T.UnscratchedUnder = G(TEXT("pay.unscratched_under_damage"));
	T.MostTip = G(TEXT("pay.max_tip"));
	T.Base = G(TEXT("pay.job_base"));
	T.PerKm = G(TEXT("pay.per_km"));
	T.MostBase = G(TEXT("pay.max_base"));
	T.Better = G(TEXT("jobs.better_job_pay"));
	T.FinePerLevel = G(TEXT("costs.fine_per_heat_level"));
	T.FineMostShare = G(TEXT("costs.fine_max_share"));
	T.PatchedTo = G(TEXT("costs.free_patch_to_health"));
	T.TipAfterS = G(TEXT("jobs.decoy_help.tip_after_s"));
	T.TipHeat = G(TEXT("jobs.decoy_help.tip_heat"));
	T.BeforeCameraM = G(TEXT("jobs.decoy_help.before_camera_m"));
	T.CoverEmptiesS = FMath::Max(0.1, G(TEXT("jobs.cover.empties_s")));
	T.CoverFillsS = FMath::Max(0.1, G(TEXT("jobs.cover.fills_s")));
	T.CoverWavedFrom = G(TEXT("jobs.cover.waved_through_from"));
	T.CoverAfterChase = G(TEXT("jobs.cover.after_chase"));
	T.CoverSafeS = G(TEXT("jobs.cover.safe_after_chase_s"));
	T.CoverHeat = G(TEXT("jobs.cover.heat"));
	T.CoverAroundM = G(TEXT("jobs.cover.around_place_m"));
	T.TailAfterS = G(TEXT("jobs.cover.tail.after_s"));
	T.TailStaysS = G(TEXT("jobs.cover.tail.stays_s"));
	T.TailStartsM = G(TEXT("jobs.cover.tail.starts_m"));
	T.TailTimes = G(TEXT("jobs.cover.tail.empties_times"));
	T.HotFromM = G(TEXT("jobs.hot_from_m"));
	T.StopFromM = G(TEXT("jobs.stop_help.from_m"));
	T.StopBrake = G(TEXT("jobs.stop_help.brake_share"));
	T.StopDrawMs = G(TEXT("jobs.stop_help.draw_ms"));
	T.ArriveM = G(TEXT("jobs.near_m"));
	T.Experience = G(TEXT("experience.side_job"));
	Pair(TEXT("pay.ordinary"), T.OrdinaryLeast, T.OrdinaryMost);
	T.HailFromM = G(TEXT("jobs.hail.from_m"));
	T.HailWithinM = G(TEXT("jobs.hail.within_m"));
	T.HailUpM = G(TEXT("jobs.hail.up_m"));
	T.HailGoneM = G(TEXT("jobs.hail.gone_m"));
	T.HailStaysS = G(TEXT("jobs.hail.stays_s"));
	T.HailQuirkS = G(TEXT("jobs.hail.quirk_after_s"));
	Pair(TEXT("jobs.hail.every_s"), T.HailFromS, T.HailToS);
	for (const TCHAR* Layer : { TEXT("halo"), TEXT("glassline"), TEXT("middles"), TEXT("shade"), TEXT("sump") }) { T.LayerBonus.Add(Layer, G(*(FString(TEXT("pay.layer_bonus.")) + Layer))); }
	for (const TCHAR* Type : { TEXT("getaway"), TEXT("quiet_ride"), TEXT("straight_ride"), TEXT("errands"), TEXT("package"), TEXT("rush"), TEXT("decoy") }) { T.TypeTimes.Add(Type, G(*(FString(TEXT("pay.job_types.")) + Type))); }
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

double FCabJobBoard::PayFor(const FCabJobNumbers& Numbers, const FString& Type, double Km, const TArray<FString>& Layers, bool bBetter)
{
	double Bonus = 0;
	for (const FString& One : Layers) { Bonus = FMath::Max(Bonus, Numbers.LayerBonus.FindRef(One)); }
	const double Whole = (Numbers.Base + Numbers.PerKm * Km + Bonus) * Numbers.TypeTimes.FindRef(Type) * (bBetter ? Numbers.Better : 1);
	return FMath::Min(Numbers.MostBase, FMath::RoundToDouble(Whole / 10) * 10);
}

namespace
{
	// The favours that do something already
	const TSet<FString> Built = { TEXT("show_cover") };
	FString KindOf(const FCabContent& Content, const FString& Who)
	{
		const TSharedPtr<FJsonValue> Kind = Content.Value(TEXT("tuning"), TEXT("help.favours.") + Who + TEXT(".kind"));
		return Kind && Kind->Type == EJson::String ? Kind->AsString() : FString();
	}
}

bool FCabJobBoard::Passes(const FCabRouteNetwork& Network, const FCabJob& Job, const TArray<FVector>& Places) const
{
	constexpr double NearM = 40;
	TArray<FVector> Way = { Job.From.Place };
	for (const FCabJobPlace& One : Job.Stops) { Way.Add(One.Place); }
	if (Job.HasEnd()) { Way.Add(Job.To.Place); }
	for (int32 i = 1; i < Way.Num(); ++i)
	{
		const FCabRoute Route = Finder.Find(Network, Way[i - 1], {}, Way[i]);
		if (!Route.IsSet()) { continue; }
		for (const FVector& One : Places)
		{
			double At = 0;
			if (Route.Path.Nearest(One, At) < NearM) { return true; }
		}
	}
	return false;
}

bool FCabJobBoard::CanUse(const FCabContent& Content, const FCabItem& Template, int32 Missions, const TMap<FString, int32>& Reputation)
{
	const FString Fare = Template.Text(TEXT("fare"));
	return FCString::Atoi(*Template.Text(TEXT("opens_after")).RightChop(1)) <= Missions && Reputation.FindRef(Template.Text(TEXT("faction"))) >= Template.Number(TEXT("min_reputation")).Get(0)
		&& (Fare.IsEmpty() || Content.Find(TEXT("fares/fares"), Fare) || (Content.Find(TEXT("fares/help"), Fare) && Built.Contains(KindOf(Content, Fare))));
}

FCabJob FCabJobBoard::Think(const FCabContent& Content, const FCabRouteNetwork& Network, bool bForRadio)
{
	TArray<FString>& Before = bForRadio ? Called : Recent;
	TArray<FString> Can;
	TMap<FString, int32> Types, Fares;
	for (const FCabJob& One : Pinned)
	{
		++Types.FindOrAdd(One.Type);
		if (!One.Fare.IsEmpty()) { ++Fares.FindOrAdd(One.Fare); }
	}
	TArray<const FCabItem*> All;
	for (const FCabItem* One : Content.All(TEXT("jobs/templates"))) { if (CanUse(Content, *One, Numbers.TrialMissions, Reputation)) { All.Add(One); } }
	// With few templates, the rules about repeating would leave the board nearly empty. Then the oldest may come back first
	for (int32 Kept = FMath::Min(Numbers.NoRepeat, All.Num() - 1); Can.IsEmpty() && Kept >= 0; --Kept)
	{
		for (const FCabItem* One : All)
		{
			const int32 Last = Before.FindLast(One->Id);
			if (Last != INDEX_NONE && Before.Num() - Last <= Kept) { continue; }
			const FString Fare = One->Text(TEXT("fare"));
			if (!bForRadio && (Types.FindRef(One->Text(TEXT("type"))) >= Numbers.SameType || (!Fare.IsEmpty() && Fares.FindRef(Fare) >= Numbers.SameFare))) { continue; }
			Can.Add(One->Id);
		}
	}
	if (Can.IsEmpty()) { return FCabJob(); }
	if (bForRadio)
	{
		// side-jobs.md, What gets offered: Posy gets her lift home before anybody else calls
		for (const FCabItem* One : All)
		{
			bool bFirst = false;
			One->Fields->TryGetBoolField(TEXT("first_offer"), bFirst);
			if (bFirst && !Before.Contains(One->Id) && !Carried.Contains(One->Text(TEXT("fare")))) { Can = { One->Id }; break; }
		}
	}
	FCabJob Made = ThinkOf(Content, Network, Can[Dice.RandHelper(Can.Num())]);
	if (Made.IsSet())
	{
		Before.Add(Made.Id);
		if (Before.Num() > 20) { Before.RemoveAt(0); }
	}
	return Made;
}

FCabJob FCabJobBoard::ThinkOf(const FCabContent& Content, const FCabRouteNetwork& Network, const FString& TemplateId)
{
	const FCabItem* Template = Content.Find(TEXT("jobs/templates"), TemplateId);
	if (!Template) { return FCabJob(); }
	FCabJob Job;
	Job.Title = Template->Text(TEXT("title"));
	Job.Type = Template->Text(TEXT("type"));
	Job.Fare = Template->Text(TEXT("fare"));
	Job.Cargo = Template->Text(TEXT("cargo"));
	Job.Faction = Template->Text(TEXT("faction"));
	Job.Heat = Template->Number(TEXT("heat")).Get(0);
	Job.ChaseS = Template->Number(TEXT("chase_s")).Get(0);
	auto Pick = [&](const TArray<FString>& From) { return From.IsEmpty() ? FString() : From[Dice.RandHelper(From.Num())]; };

	FString From = Pick(Pool(Content, Words(*Template, TEXT("from")))), To = Pick(Pool(Content, Words(*Template, TEXT("to"))));
	const TArray<TSharedPtr<FJsonValue>>* Journeys = nullptr;
	if (Template->Fields->TryGetArrayField(TEXT("journeys"), Journeys) && Journeys->Num())
	{
		const TArray<TSharedPtr<FJsonValue>>& One = (*Journeys)[Dice.RandHelper(Journeys->Num())]->AsArray();
		if (One.Num() != 2) { return FCabJob(); }
		From = One[0]->AsString();
		To = One[1]->AsString();
	}
	// Marguerite calls on old friends and goes home again. Without a stop between, that is no journey
	if ((From == To && Template->Number(TEXT("stop_count")).Get(0) < 1) || !PlaceOf(Content, From, Job.From) || (!To.IsEmpty() && !PlaceOf(Content, To, Job.To))) { return FCabJob(); }

	TArray<FString> Stops = Pool(Content, Words(*Template, TEXT("stops")));
	Stops.Remove(From);
	Stops.Remove(To);
	const int32 StopCount = Template->Number(TEXT("stop_count")).Get(0);
	if (Stops.Num() < StopCount) { return FCabJob(); }
	// Stops that lie so that the whole round is not too long. By road it is about twice as long as through the air
	constexpr double ByRoad = 2.1;
	for (int32 Try = 0; StopCount > 0 && Try < 30; ++Try)
	{
		TArray<FString> Left = Stops;
		Job.Stops.Reset();
		FVector Here = Job.From.Place;
		double LongM = 0;
		for (int32 i = 0; i < StopCount; ++i)
		{
			const FString One = Pick(Left);
			Left.Remove(One);
			FCabJobPlace& At = Job.Stops.AddDefaulted_GetRef();
			if (!PlaceOf(Content, One, At)) { return FCabJob(); }
			LongM += FVector::Dist(Here, At.Place);
			Here = At.Place;
		}
		if (Job.HasEnd()) { LongM += FVector::Dist(Here, Job.To.Place); }
		if (LongM * ByRoad < Numbers.FurthestKm * 1000) { break; }
	}

	TArray<FString> Layers = { Job.From.Layer };
	if (const TOptional<double> Km = Template->Number(TEXT("pay_km"))) { Job.Km = *Km; }
	else
	{
		if (!Job.HasEnd()) { return FCabJob(); }
		FVector Here = Job.From.Place;
		TArray<FCabJobPlace> Way = Job.Stops;
		Way.Add(Job.To);
		for (const FCabJobPlace& One : Way)
		{
			const FCabRoute Route = Finder.Find(Network, Here, {}, One.Place);
			if (!Route.IsSet()) { return FCabJob(); }
			Job.Km += Route.Path.LengthM() / 1000;
			Job.OfficialS += Route.Seconds();
			Layers.Add(One.Layer);
			Here = One.Place;
		}
		if (Job.Km < Numbers.NearestKm || Job.Km > Numbers.FurthestKm) { return FCabJob(); }
	}
	Job.Pay = PayFor(Numbers, Job.Type, Job.Km, Layers, Template->Number(TEXT("min_reputation")).Get(0) > 0);
	if (Content.Find(TEXT("fares/help"), Job.Fare)) { Job.BaseShare = Content.Tuning(TEXT("help.base_share")).Get(1); }

	const TSharedPtr<FJsonObject>* Twist = nullptr;
	if (Template->Fields->TryGetObjectField(TEXT("twist"), Twist))
	{
		(*Twist)->TryGetBoolField(TEXT("change_destination"), Job.bChangesEnd);
		double Chance = 0;
		if ((*Twist)->TryGetNumberField(TEXT("chance"), Chance) && Dice.FRand() < Chance) { Job.TwistHeat = (*Twist)->GetNumberField(TEXT("set_heat")); }
	}

	const TSharedPtr<FJsonValue> Type = Content.Value(TEXT("jobs"), TEXT("types.") + Job.Type);
	const TSharedPtr<FJsonObject>* Rules = nullptr;
	if (!Type || !Type->TryGetObject(Rules)) { return FCabJob(); }
	TArray<FString> Fails;
	(*Rules)->TryGetStringArrayField(TEXT("fail_if"), Fails);
	for (const FString& One : Fails) { Job.FailIf.Add(*One); }
	(*Rules)->TryGetBoolField(TEXT("cover"), Job.bCover);
	if (Job.bCover)
	{
		// As far as the road is from the door, and a little more
		auto Room = [&](const FVector& Place) { const FCabLaneSpot Spot = Network.NearestOfficial(Place); return Numbers.CoverAroundM + (Spot.IsSet() ? Spot.AwayM : 0); };
		Job.CoverFromM = Room(Job.From.Place);
		Job.CoverToM = Room(Job.To.Place);
	}
	double StopsS = 0;
	for (const TSharedPtr<FJsonValue>& Value : (*Rules)->GetArrayField(TEXT("steps")))
	{
		const TSharedPtr<FJsonObject> One = Value->AsObject();
		FCabJobStep& Step = Job.Steps.AddDefaulted_GetRef();
		Step.Id = *One->GetStringField(TEXT("id"));
		Step.Type = *One->GetStringField(TEXT("type"));
		FString Place;
		One->TryGetStringField(TEXT("place"), Place);
		Step.bAtStart = Place == TEXT("$from");
		Step.bSetsHeat = One->HasField(TEXT("set_heat"));
		if (!One->TryGetNumberField(TEXT("hold_s"), Step.HoldS)) { Step.HoldS = -1; }
		if (Step.Type == "visit_all") { StopsS = FMath::Max(Step.HoldS, 0.0) * Job.Stops.Num(); }
	}
	Job.TargetS = Job.OfficialS * (1 + Numbers.TargetExtra) + StopsS;
	if (const TOptional<double> Share = Template->Number(TEXT("limit_share"))) { Job.LimitShare = *Share; Job.LimitS = Job.TargetS = Job.OfficialS * *Share; }
	Job.Id = TemplateId;
	return Job;
}

FCabJob FCabJobBoard::ThinkOrdinary(const FCabContent& Content, const FCabRouteNetwork& Network, const FCabJobPlace& From)
{
	TArray<const FCabItem*> Can;
	const TArray<const FCabItem*> All = Content.All(TEXT("fares/ordinary_passengers"));
	for (int32 Kept = FMath::Max(0, All.Num() / 2); Can.IsEmpty() && Kept >= 0; --Kept)
	{
		for (const FCabItem* One : All)
		{
			const int32 Last = Met.FindLast(One->Id);
			if (FCString::Atoi(*One->Text(TEXT("opens_after")).RightChop(1)) > Numbers.TrialMissions || !Words(*One, TEXT("waits_at")).IsEmpty() || (Last != INDEX_NONE && Met.Num() - Last <= Kept)) { continue; }
			Can.Add(One);
		}
	}
	FCabJob Job;
	if (Can.IsEmpty()) { return Job; }
	const FCabItem& Who = *Can[Dice.RandHelper(Can.Num())];
	Job.bOrdinary = true;
	Job.Type = TEXT("ordinary");
	Job.Fare = Who.Id;
	Job.Title = Who.Text(TEXT("name"));
	Job.From = From;
	Job.To = OtherEnd(Content, Network, Job, From.Place, Job.OfficialS, Job.Km);
	if (!Job.HasEnd()) { return FCabJob(); }
	const TSharedPtr<FJsonObject>* Its = nullptr;
	bool bTimed = false, bCheap = false;
	if (Who.Fields->TryGetObjectField(TEXT("values"), Its))
	{
		(*Its)->TryGetBoolField(TEXT("expects_target_time"), bTimed);
		(*Its)->TryGetBoolField(TEXT("pays_least"), bCheap);
	}
	if (bTimed) { Job.TargetS = Job.OfficialS * (1 + Numbers.TargetExtra); }
	const double Far = FMath::Clamp((Job.Km - Numbers.NearestKm) / FMath::Max(0.1, Numbers.FurthestKm - Numbers.NearestKm), 0.0, 1.0);
	Job.Pay = bCheap ? Numbers.OrdinaryLeast : FMath::RoundToInt(FMath::Lerp(Numbers.OrdinaryLeast, Numbers.OrdinaryMost, Far) / 5) * 5;
	auto Step = [&](FName Id, FName Type, bool bAtStart) { FCabJobStep& One = Job.Steps.AddDefaulted_GetRef(); One.Id = Id; One.Type = Type; One.bAtStart = bAtStart; };
	Step("pickup", "pickup", true);
	Step("drive", "reach", false);
	Step("dropoff", "dropoff", false);
	Job.FailIf = { "busted", "wrecked", "bailed_out" };
	Job.Id = TEXT("ordinary");
	Met.Add(Who.Id);
	if (Met.Num() > 20) { Met.RemoveAt(0); }
	return Job;
}

TArray<int32> FCabJobBoard::Order(const TArray<FCabJob>& Jobs, ECabJobSort By)
{
	TArray<int32> Out;
	for (int32 i = 0; i < Jobs.Num(); ++i) { Out.Add(i); }
	Out.StableSort([&Jobs, By](int32 Left, int32 Right)
	{
		const FCabJob& A = Jobs[Left];
		const FCabJob& B = Jobs[Right];
		if (By == ECabJobSort::Faction && A.Faction != B.Faction)
		{
			return A.Faction.IsEmpty() || B.Faction.IsEmpty() ? B.Faction.IsEmpty() : A.Faction < B.Faction;
		}
		if (By == ECabJobSort::Layer && A.From.Place.Z != B.From.Place.Z) { return A.From.Place.Z > B.From.Place.Z; }
		return A.Offered() > B.Offered();
	});
	return Out;
}

FCabJobPlace FCabJobBoard::OtherEnd(const FCabContent& Content, const FCabRouteNetwork& Network, const FCabJob& Job, const FVector& Here, double& OutSeconds, double& OutKm)
{
	// Nobody respectable goes to the Sump
	TArray<FString> Ends = Pool(Content, { TEXT("stops:middles"), TEXT("stops:glassline"), TEXT("stops:shade"), TEXT("stops:halo") });
	FCabJobPlace To;
	Ends.Remove(Job.From.Id);
	Ends.Remove(Job.To.Id);
	// Those that are too far away even in a straight line need no search
	Ends.RemoveAll([&](const FString& One) { FCabJobPlace At; return !PlaceOf(Content, One, At) || FVector::Dist(At.Place, Here) > Numbers.FurthestKm * 700 || FVector::Dist(At.Place, Here) < Numbers.NearestKm * 500; });
	if (Ends.IsEmpty() || !PlaceOf(Content, Ends[Dice.RandHelper(Ends.Num())], To)) { return FCabJobPlace(); }
	const FCabRoute Route = Finder.Find(Network, Here, {}, To.Place);
	const double Km = Route.IsSet() ? Route.Path.LengthM() / 1000 : 0;
	if (Km < Numbers.NearestKm || Km > Numbers.FurthestKm) { return FCabJobPlace(); }
	OutSeconds = Route.Seconds();
	OutKm = Km;
	return To;
}

FCabJobPlace FCabJobBoard::ChangedEnd(const FCabContent& Content, const FCabRouteNetwork& Network, const FCabJob& Job, const FVector& Here, double& OutSeconds)
{
	const FCabItem* Template = Content.Find(TEXT("jobs/templates"), Job.Id);
	const TArray<TSharedPtr<FJsonValue>>* Journeys = nullptr;
	TArray<FCabJobPlace> Ends;
	if (!Template || !Template->Fields->TryGetArrayField(TEXT("journeys"), Journeys)) { return FCabJobPlace(); }
	for (const TSharedPtr<FJsonValue>& One : *Journeys)
	{
		FCabJobPlace At;
		const TArray<TSharedPtr<FJsonValue>>& Both = One->AsArray();
		if (Both.Num() == 2 && Both[1]->AsString() != Job.To.Id && PlaceOf(Content, Both[1]->AsString(), At)) { Ends.Add(At); }
	}
	while (Ends.Num())
	{
		const int32 i = Dice.RandHelper(Ends.Num());
		const FCabJobPlace To = Ends[i];
		Ends.RemoveAt(i);
		// Almost there already is no change, unless there is nothing else
		if (Ends.Num() && FVector::Dist(To.Place, Here) < Numbers.NearestKm * 500) { continue; }
		const FCabRoute Route = Finder.Find(Network, Here, {}, To.Place);
		if (!Route.IsSet()) { continue; }
		OutSeconds = Route.Seconds();
		return To;
	}
	return FCabJobPlace();
}

FCabRide::FCabRide(const FCabJobNumbers& InNumbers, const FCabJob& InJob, const FCabContent& Content) : Numbers(InNumbers), First(InJob), Mine(InJob)
{
	MoodFrom = MoodNow = IsCargo() ? Numbers.CargoStart : Numbers.MoodStart;
	const FCabItem* Fare = Content.Find(Mine.bOrdinary ? TEXT("fares/ordinary_passengers") : TEXT("fares/fares"), Mine.Fare);
	if (!Fare) { Fare = Content.Find(TEXT("fares/help"), Mine.Fare); }
	if (Fare)
	{
		const TSharedPtr<FJsonObject>* Its = nullptr;
		if (Mine.bOrdinary)
		{
			Hard = Fare->Text(TEXT("complication"));
			if (Fare->Fields->TryGetObjectField(TEXT("values"), Its)) { for (const auto& One : (*Its)->Values) { if (One.Value->Type == EJson::Number) { HardValues.Add(FString(One.Key), One.Value->AsNumber()); } } }
		}
		if (Fare->Fields->TryGetObjectField(TEXT("mood_multipliers"), Its)) { for (const auto& One : (*Its)->Values) { Times.Add(FString(One.Key), One.Value->AsNumber()); } }
	}
	if (IsCargo())
	{
		auto G = [&](const TCHAR* What)
		{
			const TSharedPtr<FJsonValue> Found = Content.Value(TEXT("jobs"), TEXT("cargo.") + Mine.Cargo + TEXT(".") + What);
			return Found ? Found->AsNumber() : 1.0;
		};
		CargoCrash = G(TEXT("crash"));
		CargoDrop = G(TEXT("hard_drop"));
		if (Content.Value(TEXT("jobs"), TEXT("cargo.") + Mine.Cargo + TEXT(".ping")))
		{
			PingEveryS = G(TEXT("ping.every_s"));
			PingForS = G(TEXT("ping.shows_for_s"));
			BatteryS = G(TEXT("ping.battery_s"));
		}
	}
}

const FCabJobPlace* FCabRide::Target() const
{
	const FCabJobStep* Now = Step();
	if (!Now) { return Mine.Steps.Num() && !IsOver() ? &Mine.From : nullptr; }
	if (Now->Type == "escape" || Now->Type == "survive") { return nullptr; }
	if (Now->Type == "visit_all") { return Mine.Stops.IsValidIndex(Next) ? &Mine.Stops[Next] : nullptr; }
	return Now->bAtStart ? &Mine.From : &Mine.To;
}

void FCabRide::NextStop()
{
	for (int32 i = 1; i <= Mine.Stops.Num(); ++i)
	{
		const int32 One = (Next + i) % Mine.Stops.Num();
		if (!Done.Contains(One)) { Next = One; return; }
	}
}

void FCabRide::ChangeEnd(const FCabJobPlace& To, double MoreS)
{
	Mine.To = To;
	if (Mine.LimitS > 0) { Mine.LimitS = Mine.TargetS = Clock + MoreS * Mine.LimitShare; }
	else if (Mine.TargetS > 0) { Mine.TargetS = Clock + MoreS * (1 + Numbers.TargetExtra); }
}

// systems-reference.md, Ordinary passengers. When what makes them hard shows, once in a ride.
bool FCabRide::ShowsQuirk(const FCabRideStep& Seen) const
{
	const bool bLater = Clock > Numbers.HailQuirkS;
	const bool bFlies = Seen.Kmh > Numbers.BelowKmh * 2;
	if (Hard == TEXT("calls_police")) { return MoodNow < HardValue(TEXT("below_mood")); }
	if (Hard == TEXT("gives_hint")) { return MoodNow >= HardValue(TEXT("at_mood")); }
	if (Hard == TEXT("quotes_route")) { return bLater && bFlies && !Seen.bOrderly; }
	if (Hard == TEXT("always_witness")) { return Seen.CrashLost > 0 || (bLater && bFlies && !Seen.bOrderly); }
	if (Hard == TEXT("ruined_by_bumps")) { return bLater && MoodNow > MoodFrom; }
	if (Hard == TEXT("forgets_address")) { return bLater && FVector::Dist(Seen.Place, Mine.To.Place) < FVector::Dist(Mine.From.Place, Mine.To.Place) / 2; }
	return bLater && Hard != TEXT("none");
}

double FCabRide::HoldShare() const
{
	const FCabJobStep* Now = Step();
	return Now ? FMath::Clamp(HeldS / FMath::Max(0.01, Now->HoldS >= 0 ? Now->HoldS : Numbers.HoldS), 0.0, 1.0) : 0;
}

void FCabRide::Fail(FName Reason) { if (!IsOver() && Mine.FailIf.Contains(Reason)) { Why = Reason; } }

void FCabRide::Begin(int32 Index, TArray<FString>& Events)
{
	At = Index;
	HeldS = StepS = UnnoticedS = 0;
	bWaiting = false;
	bUnnoticed = Mine.Steps.IsValidIndex(At) && Mine.Steps[At].Type == "survive";
	if (!Mine.Steps.IsValidIndex(At))
	{
		bDone = true;
		return;
	}
	Events.Add(Mine.Steps[At].Id.ToString().ToLower() + TEXT(",start"));
}

void FCabRide::Finish(TArray<FString>& Events)
{
	const FCabJobStep Was = Mine.Steps[At];
	Events.Add(Was.Id.ToString().ToLower() + TEXT(",end"));
	if (Was.bSetsHeat && Mine.Heat > 0) { Events.Add(TEXT("heat")); }
	Begin(At + 1, Events);
}

void FCabRide::Feel(const TCHAR* What, double Amount)
{
	if (!bAboard) { return; }
	if (!IsCargo())
	{
		const double* Own = Times.Find(What);
		Amount *= Own ? *Own : 1;
	}
	MoodNow = FMath::Clamp(MoodNow + Amount, 0.0, 100.0);
}

TOptional<FVector> FCabRide::StopPlace(const FVector& Where) const
{
	const FCabJobStep* Is = Step();
	if (!Is || !Target()) { return {}; }
	auto Stops = [](const FCabJobStep& One) { return One.Type == "pickup" || One.Type == "load" || One.Type == "dropoff" || One.Type == "deliver"; };
	if (Stops(*Is) || (Is->Type == "reach" && Mine.Steps.IsValidIndex(At + 1) && Stops(Mine.Steps[At + 1]))) { return Target()->Place; }
	if (Is->Type != "visit_all") { return {}; }
	FVector Best = Target()->Place;
	for (int32 i = 0; i < Mine.Stops.Num(); ++i)
	{
		if (!Done.Contains(i) && FVector::Dist(Mine.Stops[i].Place, Where) < FVector::Dist(Best, Where)) { Best = Mine.Stops[i].Place; }
	}
	return Best;
}

void CabStopHelp(const FCabJobNumbers& Numbers, const FVector& Place, const FCabFlightState& State, const FCabFlightNumbers& Flight, FCabFlightInput& Input)
{
	constexpr double PushedFrom = 0.1, ClimbsFrom = 0.3, DrawPerM = 1.5, LeastMs = 0.1;
	const FVector To = Place - State.Place;
	const double Away = To.Size();
	if (Away > Numbers.StopFromM || Input.Accelerate > PushedFrom || Input.bBoost || Input.bHardDrop || Input.bDark) { return; }
	const bool bNear = Away <= Numbers.ArriveM;
	const FVector Flat(To.X, To.Y, 0), Going = State.Velocity() * FVector(1, 1, 0);
	const bool bCloser = FVector::DotProduct(Flat, Going) > 0;
	if (!bNear && !bCloser) { return; }
	// Near it, only the way across counts, or the cab would fly past below it. The rest is drawn
	const double Left = !bNear ? Away : bCloser ? Flat.Size() : 0;
	const double Most = FMath::Max(LeastMs, FMath::Sqrt(2 * Flight.BrakeMs2 * Numbers.StopBrake * Left));
	Input.MostTurnMs = Input.MostTurnMs > 0 ? FMath::Min(Input.MostTurnMs, Most) : Most;
	Input.bRolls |= bCloser; // Or it would stop short of the place
	if (!bNear) { return; }
	Input.Draw = To.GetClampedToMaxSize(Numbers.StopDrawMs / DrawPerM) * DrawPerM;
	if (FMath::Abs(Input.Climb) > ClimbsFrom) { Input.Draw.Z = 0; }
	// Whoever keeps braking wants to stop here, not to back out again
	if (Away <= Numbers.HoverM && State.Speed < 1) { Input.Brake = 0; }
}

// systems-reference.md, Cover.
void FCabRide::Hide(const FCabRideStep& Seen, double Seconds, TArray<FString>& Events)
{
	if (!HasCover()) { return; }
	if (bKnown) { KnownS += Seconds; }
	if (Seen.bHunted)
	{
		Slips = bKnown ? ECabSlip::Known : ECabSlip::Chased;
		return;
	}
	// The police need a moment to begin
	constexpr double BeginS = 3;
	if (bKnown && !bWasHunted && KnownS < BeginS) { return; }
	SafeS = FMath::Max(0.0, SafeS - Seconds);
	if (bKnown || bWasHunted)
	{
		// Time to find the road again, or the next chase begins at once
		CoverNow = FMath::Max(CoverNow, Numbers.CoverAfterChase);
		SafeS = Numbers.CoverSafeS;
		Events.Add(TEXT("cover_back"));
	}
	bKnown = false;
	KnownS = 0;
	const bool bAtDoor = FVector::Dist(Seen.Place, Mine.From.Place) < Mine.CoverFromM || FVector::Dist(Seen.Place, Mine.To.Place) < Mine.CoverToM;
	Slips = bAtDoor ? ECabSlip::None : Seen.bSpeeding ? ECabSlip::Fast : !Seen.bOnRoad ? ECabSlip::OffRoad : ECabSlip::None;
	if (Slips != ECabSlip::None) { CoverNow -= (SafeS > 0 ? 0 : Seconds) / Numbers.CoverEmptiesS * (Seen.bTailed ? Numbers.TailTimes : 1); }
	// Standing still is no flying
	else if (Seen.bOnRoad && !Seen.bSpeeding && Seen.Kmh > Numbers.BelowKmh * 2) { CoverNow += Seconds / Numbers.CoverFillsS; }
	CoverNow = FMath::Clamp(CoverNow, 0.0, 1.0);
	if (!bTail && !bAtDoor && Clock >= Numbers.TailAfterS)
	{
		bTail = true;
		Events.Add(TEXT("tail"));
	}
	if (CoverNow > 0) { return; }
	bKnown = bMade = true;
	Slips = ECabSlip::Known;
	Events.Add(TEXT("cover_gone"));
}

bool FCabRide::Hovers(const FCabRideStep& Seen, const FVector& Where, double Seconds, double Need)
{
	const bool bHere = FVector::Dist(Seen.Place, Where) <= Numbers.HoverM && Seen.Kmh < Numbers.BelowKmh;
	HeldS = bHere ? HeldS + Seconds : 0;
	return HeldS >= Need;
}

void FCabRide::Step(const FCabRideStep& Seen, double Seconds, TArray<FString>& Events)
{
	if (IsOver()) { return; }
	if (At < 0) { Begin(0, Events); }
	StepS += Seconds;
	const FString Now = Mine.Steps[At].Id.ToString().ToLower();

	if (bAboard)
	{
		Clock += Seconds;
		if (BatteryLeftS() > 0)
		{
			const bool bWas = IsTelling();
			TalkedS += Seconds;
			if (TalkedS >= BatteryS) { Events.Add(TEXT("drive,battery_dead")); }
			else if (!bWas && IsTelling()) { Events.Add(TEXT("drive,ping")); }
		}
		if (Seen.CrashLost > 0)
		{
			if (IsCargo()) { Feel(TEXT("crash"), FMath::Min(Numbers.CargoCrashPer * Seen.CrashLost, Numbers.CargoCrashLeast) * CargoCrash * Seen.ShakeTimes); }
			else { Feel(TEXT("crash"), FMath::Min(Numbers.CrashPer * Seen.CrashLost, Numbers.CrashLeast) * Seen.ShakeTimes); }
			Events.Add(Now + TEXT(",crash"));
		}
		if (Seen.bHardDrop) { Feel(TEXT("hard_drop"), (IsCargo() ? Numbers.CargoHardDrop * CargoDrop : Numbers.HardDrop) * Seen.ShakeTimes); }
		if (!IsCargo())
		{
			if (Seen.bPursuit) { Feel(TEXT("chased"), Numbers.ChasedPerS * Seconds); }
			if (Seen.NearMisses > 0) { Feel(TEXT("near_miss"), Numbers.NearMiss * Seen.NearMisses); }
			if (bWasHunted && !Seen.bHunted) { Feel(TEXT("escape"), Numbers.Escape); }
			// Standing still is no flying
			const bool bSmooth = Seen.bOrderly && !Seen.bHunted && Seen.CrashLost <= 0 && !Seen.bHardDrop;
			SmoothS = !bSmooth ? 0 : SmoothS + (Seen.Kmh > Numbers.BelowKmh * 2 ? Seconds : 0);
			if (SmoothS >= 10)
			{
				SmoothS -= 10;
				Feel(TEXT("smooth"), Numbers.Smooth);
			}
		}
		Hide(Seen, Seconds, Events);
		bMade |= Seen.bMade;
		if (bMade) { Fail("made"); }
		const double Low = IsCargo() ? Numbers.CargoLowAt : Numbers.MoodWarnAt;
		if (!bWarned && MoodNow <= Low)
		{
			bWarned = true;
			Events.Add(Now + (IsCargo() ? TEXT(",cargo_low") : TEXT(",mood_low")));
		}
		if (Mine.bOrdinary && !bQuirked && Mine.Steps[At].Id != "dropoff" && ShowsQuirk(Seen))
		{
			bQuirked = true;
			Events.Add(TEXT("quirk"));
		}
		if (MoodNow <= 0) { Fail(IsCargo() ? "cargo_lost" : "bailed_out"); }
		if (Mine.LimitS > 0)
		{
			if (!bHalf && Clock >= Mine.LimitS / 2)
			{
				bHalf = true;
				Events.Add(Now + TEXT(",half_time"));
			}
			if (Clock > Mine.LimitS) { Fail("too_late"); }
		}
	}
	bWasHunted = Seen.bHunted;
	if (!Why.IsNone())
	{
		Events.Add(TEXT("fail,") + Why.ToString().ToLower());
		return;
	}

	const FCabJobStep& Is = Mine.Steps[At];
	const double Need = Is.HoldS >= 0 ? Is.HoldS : Numbers.HoldS;
	if (Is.Type == "reach")
	{
		if (FVector::Dist(Seen.Place, Target()->Place) <= Numbers.ArriveM) { Finish(Events); }
	}
	else if (Is.Type == "pickup" || Is.Type == "load")
	{
		if (Hovers(Seen, Target()->Place, Seconds, Need))
		{
			bAboard = true;
			if (!IsCargo()) { MoodFrom = MoodNow = FMath::Min(100.0, MoodNow + Seen.MoodMore); }
			Finish(Events);
		}
	}
	else if (Is.Type == "dropoff" || Is.Type == "deliver")
	{
		bWaiting = Seen.bPursuit && FVector::Dist(Seen.Place, Target()->Place) <= Numbers.ArriveM;
		if (Seen.bPursuit) { HeldS = 0; }
		else if (Hovers(Seen, Target()->Place, Seconds, Need))
		{
			bOnTime = Clock <= Mine.TargetS;
			if (bOnTime && !IsCargo()) { Feel(TEXT("on_time"), Numbers.OnTime); }
			if (IsCargo() && MoodNow >= Numbers.CargoPerfectAt) { Events.Add(Now + TEXT(",cargo_perfect")); }
			Finish(Events);
			bAboard = false;
		}
	}
	else if (Is.Type == "visit_all")
	{
		// Whichever stop it hovers at counts, also when the GPS shows another
		int32 Here = Next;
		for (int32 i = 0; i < Mine.Stops.Num(); ++i) { if (!Done.Contains(i) && FVector::Dist(Seen.Place, Mine.Stops[i].Place) <= Numbers.HoverM) { Here = i; } }
		if (Hovers(Seen, Mine.Stops[Here].Place, Seconds, Need))
		{
			Done.Add(Here);
			HeldS = 0;
			const bool bLast = Done.Num() == Mine.Stops.Num();
			Events.Add(Now + (bLast ? TEXT(",last") : TEXT(",each")));
			if (bLast)
			{
				if (Mine.TwistHeat > 0) { Events.Add(TEXT("heat")); }
				Finish(Events);
			}
			else if (Here == Next) { NextStop(); }
		}
	}
	else if (Is.Type == "survive")
	{
		if (Seen.bSeen && Seen.HeatLevel >= Numbers.DecoyLevel)
		{
			const bool bWasFirst = ChasedS < Mine.ChaseS / 2;
			ChasedS += Seconds;
			if (bWasFirst && ChasedS >= Mine.ChaseS / 2) { Events.Add(Now + TEXT(",half_time")); }
		}
		bUnnoticed = !Seen.bHunted;
		UnnoticedS = bUnnoticed ? UnnoticedS + Seconds : 0;
		if (UnnoticedS >= Numbers.TipAfterS)
		{
			UnnoticedS = 0;
			Events.Add(TEXT("tip"));
		}
		if (ChasedS >= Mine.ChaseS) { Finish(Events); }
	}
	// The police need a moment to begin
	else if (Is.Type == "escape") { if (!Seen.bHunted && StepS > 1) { Finish(Events); } }
	else { Finish(Events); }
}

TArray<FCabPayLine> FCabRide::Pay(double Health, double RepairEach, int32& OutTotal) const
{
	TArray<FCabPayLine> Out;
	const double Base = Mine.Pay;
	auto Add = [&](FName Words, double Marks) { if (const int32 Whole = FMath::RoundToInt(Marks)) { Out.Add({ Words, Whole }); } };
	Add("base", Base * Mine.BaseShare);
	if (Mine.bOrdinary)
	{
		// They pay for the ride and how it was. The rest is for people who know what sort of cab this is
		Add("tip", MoodNow / 100 * Numbers.MostTip * Base);
		OutTotal = 0;
		for (const FCabPayLine& One : Out) { OutTotal += One.Marks; }
		return Out;
	}
	const bool bEmpty = Mine.Fare.IsEmpty() && !IsCargo(); // A decoy
	if (!bEmpty && !bMade) { Add("clean", Base * Numbers.Clean); }
	if (!bEmpty && bOnTime) { Add("quick", Base * Numbers.Quick); }
	if (100 - Health < Numbers.UnscratchedUnder) { Add("unscratched", Base * Numbers.Unscratched); }
	if (!bEmpty) { Add("tip", MoodNow / 100 * Numbers.MostTip * Base); }
	Add("repairs", -(100 - Health) * RepairEach);
	OutTotal = 0;
	for (const FCabPayLine& One : Out) { OutTotal += One.Marks; }
	return Out;
}
