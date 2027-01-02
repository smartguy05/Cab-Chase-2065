#include "CabTrafficModel.h"

#include "CabContent.h"
#include "CabFlightModel.h"
#include "CabLaneAssist.h"

namespace
{
	constexpr double BrakeMs2 = 9;
	constexpr double PushMs2 = 5;
	constexpr double LiftMs2 = 15; // In a lane straight up or down, which carries them
	constexpr double WobbleS = 2;
	constexpr double SwingDegS = 100;
	constexpr double RoundDegS = 40; // In a column, to face the way out
	constexpr double SteepWay = 0.8; // Up or down more than this is a column
	constexpr double SwerveM = 2.6;
	constexpr double SlideFromM = 4; // Further beside its way than this it steers there
	constexpr double PullAsideM = 2;
	constexpr double GivesUpS = 15, FreeM = 12; // First in line for so long, somebody takes any exit with so much room
	constexpr double SqueezeM = 3; // Free before and behind somebody who changes lanes in a jam
	constexpr double JamMs = 4, JamS = 5; // Slower than this for so long is a jam
	constexpr double StandsM = 25; // The longest two vehicles, half of each, and the room between them
	constexpr double SoonM = 60; // Whoever goes first counts from so far before the end
	constexpr double ShortM = 250; // A lane shorter than this, such as a piece of a roundabout, is emptied first: when it is full, all behind it stand
	constexpr double StopsM = 10; // Nearer to the end than this nobody stops for somebody else
	constexpr double MergeM = 120; // This far before two ways become one, vehicles look at each other
	constexpr double SpawnEveryS = 0.25;
	constexpr double KeepBeyondM = 120; // Past the simple distance, so that nothing appears and disappears at one edge

	double NearestPlayer(const TArray<FCabTrafficWatcher>& Watchers, const FVector& Place)
	{
		double Best = UE_DOUBLE_BIG_NUMBER;
		for (const FCabTrafficWatcher& One : Watchers) { if (One.bPlayer) { Best = FMath::Min(Best, FVector::Dist(One.Place, Place)); } }
		return Best;
	}

	double HeadingFor(const FCabRouteNetwork& Network, const FCabTrafficVehicle& One)
	{
		FVector Way = One.Way;
		if (FMath::Abs(Way.Z) > SteepWay)
		{
			const FCabPath& Path = Network.Lines()[One.Line].Path;
			Path.At(One.bForwards ? Path.LengthM() : 0, &Way);
			if (!One.bForwards) { Way = -Way; }
		}
		return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	}
}

bool FCabTrafficNumbers::Read(const FCabContent& Content, bool bSteamDeck, FCabTrafficNumbers& Out, FString& OutProblem)
{
	FCabTrafficNumbers T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	T.FullM = G(TEXT("traffic.full_m"));
	T.SimpleM = G(TEXT("traffic.simple_m"));
	T.MostFull = FMath::RoundToInt(G(bSteamDeck ? TEXT("traffic.steam_deck.full") : TEXT("traffic.desktop.full")));
	T.MostSimple = FMath::RoundToInt(G(bSteamDeck ? TEXT("traffic.steam_deck.simple") : TEXT("traffic.desktop.simple")));
	T.GapS = G(TEXT("traffic.gap_s"));
	T.MostLocal = FMath::RoundToInt(G(bSteamDeck ? TEXT("traffic.steam_deck.local") : TEXT("traffic.desktop.local")));
	T.LocalWithinM = G(TEXT("traffic.local.within_m"));
	T.LocalLongestM = G(TEXT("traffic.local.longest_m"));
	T.LocalHeightM = G(TEXT("traffic.local.height_m"));
	T.LocalReachM = G(TEXT("traffic.local.reach_m"));
	T.LocalMs = G(TEXT("traffic.local.kmh")) / 3.6;
	T.LocalToLedges = G(TEXT("traffic.local.to_dropoffs"));
	T.LocalJoins = G(TEXT("traffic.local.joins"));
	T.LocalLeavesEveryS = G(TEXT("traffic.local.leaves_every_s"));
	T.InsideM = G(TEXT("traffic.garages.inside_m"));
	T.MouthEveryS = G(TEXT("traffic.garages.each_every_s"));
	T.GoesIn = G(TEXT("traffic.garages.goes_in"));
	const TArray<double> Mouth = Content.TuningList(TEXT("traffic.garages.mouth_m"));
	if (Mouth.Num() == 3) { T.MouthWideM = Mouth[0]; } else { Missing.Add(TEXT("traffic.garages.mouth_m")); }
	T.LocalWaitsS = Content.TuningList(TEXT("traffic.local.waits_s"));
	if (T.LocalWaitsS.Num() != 2) { Missing.Add(TEXT("traffic.local.waits_s")); }
	T.WaitsM = G(TEXT("traffic.waits_m"));
	T.SwerveS = G(TEXT("traffic.swerve_s"));
	T.Fill = G(TEXT("traffic.fill"));
	auto PerLayer = [&](const TCHAR* Path, TMap<FString, double>& Into)
	{
		for (const TCHAR* Layer : { TEXT("halo"), TEXT("glassline"), TEXT("middles"), TEXT("shade"), TEXT("sump") }) { Into.Add(Layer, G(*(FString(Path) + TEXT(".") + Layer))); }
	};
	PerLayer(TEXT("traffic.fill_by_layer"), T.FillOf);
	PerLayer(TEXT("traffic.local.by_layer"), T.LocalOf);
	T.OtherTrips = G(TEXT("traffic.trips.other"));
	PerLayer(TEXT("traffic.trips.work"), T.Work);
	PerLayer(TEXT("traffic.trips.work_in"), T.WorkIn);
	PerLayer(TEXT("traffic.trips.leisure_in"), T.LeisureIn);
	T.SpeedSpread = G(TEXT("traffic.speed_spread"));
	T.HornAgainS = G(TEXT("traffic.horn_again_s"));
	T.NearMissAgainS = G(TEXT("traffic.near_miss_again_s"));
	T.StoppedS = G(TEXT("traffic.stopped_s"));
	T.TurnMs2 = G(TEXT("traffic.turn_ms2"));
	T.SharpMs = G(TEXT("traffic.sharp_kmh")) / 3.6;
	T.HonkReachM = G(TEXT("traffic.honk.reach_m"));
	T.HonkBesideM = G(TEXT("traffic.honk.beside_m"));
	T.HonkForS = G(TEXT("traffic.honk.for_s"));
	T.HonkAsideM = G(TEXT("traffic.honk.aside_m"));
	T.CrawlShare = G(TEXT("traffic.crawl_share"));
	T.WaitingMs = G(TEXT("traffic.waiting_ms"));
	T.QueueS = G(TEXT("traffic.queue_s"));
	T.SlideMs = G(TEXT("traffic.slide_ms"));
	T.HonkGapM = G(TEXT("traffic.honk.gap_m"));
	T.HonkHurry = G(TEXT("traffic.honk.hurry"));
	T.HonkSlow = G(TEXT("traffic.honk.slow"));
	T.HonkAnswers = G(TEXT("traffic.honk.answers"));
	T.HitSpring = G(TEXT("traffic.hit.spring"));
	T.WreckMs = G(TEXT("traffic.hit.wreck_from_kmh")) / 3.6;
	T.WreckGoneS = G(TEXT("traffic.hit.wreck_gone_s"));
	T.HitFadePerS = G(TEXT("traffic.hit.fade_per_s"));
	T.HitKeeps = G(TEXT("traffic.hit.keeps"));
	T.CrushS = G(TEXT("flight.crash.crush_s"));
	T.CrushDeep = G(TEXT("flight.crash.crush_deep"));
	T.CrushFullMs = G(TEXT("flight.crash.crush_full_kmh")) / 3.6;
	T.SpringBackS = G(TEXT("flight.crash.spring_back_s"));
	T.NearMissM = G(TEXT("damage.near_miss.within_m"));
	T.NearMissMs = G(TEXT("damage.near_miss.above_kmh")) / 3.6;
	const double CabsInMiddles = G(TEXT("traffic.cab_share.middles")), CabsElsewhere = G(TEXT("traffic.cab_share.other"));

	const TSharedPtr<FJsonValue> Mix = Content.Value(TEXT("tuning"), TEXT("traffic.mix"));
	const TSharedPtr<FJsonObject>* Layers = nullptr;
	if (!Mix || !Mix->TryGetObject(Layers)) { Missing.Add(TEXT("traffic.mix")); }
	else
	{
		// Other people's cabs. The first kind is one of them
		TArray<int32> CabKinds;
		const TSharedPtr<FJsonValue> Cabs1 = Content.Value(TEXT("tuning"), TEXT("traffic.cabs"));
		const TArray<TSharedPtr<FJsonValue>>* CabIds = nullptr;
		if (Cabs1 && Cabs1->TryGetArray(CabIds)) { for (const TSharedPtr<FJsonValue>& One : *CabIds) { CabKinds.Add(T.Kinds.Add({ One->AsString() })); } }
		if (CabKinds.IsEmpty()) { Missing.Add(TEXT("traffic.cabs")); }
		else { T.CabKind = CabKinds[0]; }
		for (const auto& Layer : (*Layers)->Values)
		{
			TArray<TPair<int32, double>>& List = T.Mix.Add(FString(Layer.Key));
			const TSharedPtr<FJsonObject>* Kinds = nullptr;
			if (!Layer.Value->TryGetObject(Kinds)) { continue; }
			double All = 0;
			for (const auto& One : (*Kinds)->Values)
			{
				const FString Id(One.Key);
				int32 Index = T.Kinds.IndexOfByPredicate([&](const FCabTrafficKind& Kind) { return Kind.Id == Id; });
				if (Index == INDEX_NONE) { Index = T.Kinds.Add({ Id }); }
				List.Emplace(Index, One.Value->AsNumber());
				All += One.Value->AsNumber();
			}
			const double Cabs = FString(Layer.Key) == TEXT("middles") ? CabsInMiddles : CabsElsewhere;
			for (const int32 One : CabKinds) { List.Emplace(One, All * Cabs / FMath::Max(0.01, 1 - Cabs) / CabKinds.Num()); }
		}
	}
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

FVector FCabTrafficModel::Spot(const FCabRouteNetwork& Network, int32 Line, bool bForwards, double AlongM, FVector& OutWay)
{
	return CabLane::Spot(Network.Lines()[Line], bForwards, AlongM, &OutWay);
}

FVector FCabTrafficVehicle::Nose() const
{
	const double Up = FMath::DegreesToRadians(0.5 * FMath::RadiansToDegrees(FMath::Sin(2 * FMath::Asin(FMath::Clamp(Way.Z, -1.0, 1.0))))), Turn = FMath::DegreesToRadians(Heading);
	return FVector(FMath::Cos(Turn) * FMath::Cos(Up), FMath::Sin(Turn) * FMath::Cos(Up), FMath::Sin(Up));
}

int32 FCabTrafficModel::KindFor(const FString& Layer)
{
	const TArray<TPair<int32, double>>* List = Numbers.Mix.Find(Layer);
	if (!List || List->IsEmpty()) { return INDEX_NONE; }
	double Sum = 0;
	for (const TPair<int32, double>& One : *List) { Sum += One.Value; }
	double At = Random.FRand() * Sum;
	for (const TPair<int32, double>& One : *List)
	{
		At -= One.Value;
		if (At <= 0) { return One.Key; }
	}
	return List->Last().Key;
}

bool FCabTrafficModel::Belongs(int32 Kind, const FString& Layer) const
{
	const TArray<TPair<int32, double>>* List = Numbers.Mix.Find(Layer);
	return List && List->ContainsByPredicate([Kind](const TPair<int32, double>& One) { return One.Key == Kind; });
}

int32 FCabTrafficModel::PlaceIn(const FCabRouteNetwork& Network, int32 Kind, const TMap<FString, double>& Layers)
{
	// By layer, as hundreds of vehicles ask at once when somebody turns up far away
	if (PlacesFor != Network.Points().Num())
	{
		PlacesFor = Network.Points().Num();
		PlacesOf.Reset();
		for (int32 i = 0; i < PlacesFor; ++i) { PlacesOf.FindOrAdd(Network.Points()[i].Layer).Add(i); }
	}
	auto Weight = [&](const TPair<FString, double>& One) { const TArray<int32>* Its = PlacesOf.Find(One.Key); return Its && Belongs(Kind, One.Key) ? One.Value * Its->Num() : 0.0; };
	double Sum = 0;
	for (const TPair<FString, double>& One : Layers) { Sum += Weight(One); }
	double At = Random.FRand() * Sum;
	for (const TPair<FString, double>& One : Layers)
	{
		const double Its = Weight(One);
		At -= Its;
		if (Its > 0 && At <= 0) { const TArray<int32>& Those = PlacesOf[One.Key]; return Those[Random.RandRange(0, Those.Num() - 1)]; }
	}
	return INDEX_NONE;
}

void FCabTrafficModel::NewGoal(const FCabRouteNetwork& Network, FCabTrafficVehicle& One)
{
	if (One.Home == INDEX_NONE) { return; }
	const double Any = Random.FRand();
	if (One.Purpose != ECabTrip::Home && Any >= Numbers.OtherTrips)
	{
		One.Purpose = ECabTrip::Home;
		One.Goal = One.Home;
		return;
	}
	const FString& Lives = Network.Points()[One.Home].Layer;
	// No road leads out of the Sump, so whoever is down there stays
	if (Lives == TEXT("sump"))
	{
		One.Purpose = ECabTrip::Work;
		One.Goal = PlaceIn(Network, One.Kind, { { Lives, 1.0 } });
		return;
	}
	One.Purpose = Any < Numbers.OtherTrips ? ECabTrip::Other : Random.FRand() < Numbers.Work.FindRef(Lives) ? ECabTrip::Work : ECabTrip::Leisure;
	One.Goal = PlaceIn(Network, One.Kind, One.Purpose == ECabTrip::Work ? Numbers.WorkIn : Numbers.LeisureIn);
}

const TArray<double>& FCabTrafficModel::SecondsTo(const FCabRouteNetwork& Network, int32 Goal)
{
	if (WaysFor != Network.Version()) { Ways.Reset(); WaysFor = Network.Version(); }
	if (const TArray<double>* Known = Ways.Find(Goal)) { return *Known; }
	TArray<double>& Far = Ways.Add(Goal);
	const int32 Count = Network.Points().Num();
	Far.Init(UE_DOUBLE_BIG_NUMBER, Count);
	Far[Goal] = 0;
	TArray<bool> Done;
	Done.Init(false, Count);
	while (true)
	{
		int32 Now = INDEX_NONE;
		for (int32 i = 0; i < Count; ++i) { if (!Done[i] && Far[i] < UE_DOUBLE_BIG_NUMBER && (Now == INDEX_NONE || Far[i] < Far[Now])) { Now = i; } }
		if (Now == INDEX_NONE) { return Far; }
		Done[Now] = true;
		for (const int32 Try : Network.Points()[Now].Lines)
		{
			const FCabRouteLine& Line = Network.Lines()[Try];
			// Backwards, from the goal to where they come from
			if (!Line.IsRoad() || !Network.IsOpen(Try) || Line.SpeedMs <= 0 || (Line.bOneWay && Line.To != Now)) { continue; }
			double& Its = Far[Line.Other(Now)];
			Its = FMath::Min(Its, Far[Now] + Line.Path.LengthM() / FMath::Max(1.0, Line.AverageMs));
		}
	}
}

void FCabTrafficModel::ChooseNext(const FCabRouteNetwork& Network, FCabTrafficVehicle& One, int32 Avoid)
{
	const FCabRouteLine& Line = Network.Lines()[One.Line];
	const int32 Point = One.bForwards ? Line.To : Line.From;
	One.Next = INDEX_NONE;
	int32 Seen = 0;
	double Sharpest = UE_DOUBLE_BIG_NUMBER, Soonest = UE_DOUBLE_BIG_NUMBER;
	if (Point == One.Goal) { NewGoal(Network, One); }
	const TArray<double>* Far = One.Goal != INDEX_NONE ? &SecondsTo(Network, One.Goal) : nullptr;
	for (const int32 Try : Network.Points()[Point].Lines)
	{
		const FCabRouteLine& Onto = Network.Lines()[Try];
		const bool bAlong = Onto.From == Point;
		if (Try == One.Line || Try == Avoid || !Onto.IsRoad() || !Network.IsOpen(Try) || Onto.SpeedMs <= 0 || (Onto.bOneWay && !bAlong)) { continue; }
		// Of the exits with a ramp, the one that gets there soonest. Without any, the least sharp
		const FCabLaneWay Mine{ One.Line, One.bForwards }, Its{ Try, bAlong };
		const double Bend = Network.IsHard(Mine, Its) ? FMath::Max(Network.RampTuning().SharpDeg + 1, Network.BendDeg(Mine, Its)) : Network.RampTuning().SharpDeg;
		if (Bend > Sharpest) { continue; }
		// Nobody takes a truck where trucks do not go, if there is another way
		const double Takes = !Far ? 0 : (*Far)[Onto.Other(Point)] + Onto.Path.LengthM() / FMath::Max(1.0, Onto.AverageMs) + (Belongs(One.Kind, Onto.Layer) ? 0 : 1e6)
			+ Heading.FindRef(Try * 2 + bAlong) * Numbers.QueueS / FMath::Max(1, Onto.Rows);
		if (Bend == Sharpest && Takes > Soonest) { continue; }
		if (Bend < Sharpest || Takes < Soonest) { Seen = 0; }
		Sharpest = Bend;
		Soonest = Takes;
		if (Random.RandRange(0, Seen++) == 0)
		{
			One.Next = Try;
			One.bNextForwards = bAlong;
		}
	}
	// The only way out of a dead end is back
	if (One.Next == INDEX_NONE && !Line.bOneWay)
	{
		One.Next = One.Line;
		One.bNextForwards = !One.bForwards;
	}
	if (One.Next != INDEX_NONE) { ++Heading.FindOrAdd(One.Next * 2 + One.bNextForwards); }
}

int32 FCabTrafficModel::Put(const FCabRouteNetwork& Network, int32 Kind, int32 Line, bool bForwards, double AlongM, int32 Row)
{
	FCabTrafficVehicle One;
	One.Row = Row;
	One.Id = ++LastId;
	One.Kind = Kind;
	One.Line = Line;
	One.bForwards = bForwards;
	One.AlongM = AlongM;
	One.Pace = 1 + Random.FRandRange(-1.f, 1.f) * Numbers.SpeedSpread;
	One.SpeedMs = Network.Lines()[Line].SpeedMs * One.Pace;
	One.Aside = Network.Lines()[Line].RowAside(Row);
	One.Place = Spot(Network, Line, bForwards, AlongM, One.Way);
	One.Place += CabLane::Right(One.Way) * One.Aside;
	One.Heading = HeadingFor(Network, One);
	// It is already on its way: half of them out, half of them back
	const FCabRouteLine& Its = Network.Lines()[Line];
	One.Home = PlaceIn(Network, Kind, { { Its.Layer, 1.0 } });
	One.Purpose = Random.FRand() < 0.5 ? ECabTrip::Home : ECabTrip::Other;
	NewGoal(Network, One);
	ChooseNext(Network, One);
	All.Add(One);
	return One.Id;
}

void FCabTrafficModel::Spawn(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, double NearestM, double FurthestM, int32 Most)
{
	// Every place where a vehicle could be, one gap apart, on the lines around the players
	struct FSlot { int32 Line; bool bForwards; double Along; int32 Row; };
	TArray<FSlot> Free;
	TArray<double> Chances; // How full its layer is
	double Slots = 0;
	TMultiMap<int32, FVector> Taken; // Where its middle is, its length and its speed
	TMap<int32, FVector2D> Pace; // How many there are in each lane, and the sum of their speeds
	int32 Have = 0;
	for (const FCabTrafficVehicle& One : All)
	{
		if (One.Line == INDEX_NONE) { continue; }
		++Have;
		Pace.FindOrAdd(LaneKey(Network, One.Line, One.bForwards, One.Row), FVector2D::ZeroVector) += FVector2D(1, One.SpeedMs);
		Taken.Add(LaneKey(Network, One.Line, One.bForwards, One.Row), FVector(One.AlongM, Numbers.Kinds[One.Kind].SizeM.X, One.SpeedMs));
	}
	for (int32 i = 0; i < Network.Lines().Num(); ++i)
	{
		const FCabRouteLine& Line = Network.Lines()[i];
		if (!Line.IsRoad() || !Network.IsOpen(i) || Line.SpeedMs <= 0) { continue; }
		bool bAround = false;
		for (const FCabTrafficWatcher& One : Watchers) { bAround |= One.bPlayer && Line.Around.ComputeSquaredDistanceToPoint(One.Place) < FurthestM * FurthestM; }
		if (!bAround) { continue; }
		const double Every = Line.SpeedMs * Numbers.GapS + 14;
		const double Length = Line.Path.LengthM(), Full = Numbers.FillOf.FindRef(Line.Layer);
		for (int32 Side = 0; Side < (Line.bOneWay ? 1 : 2) * Line.Rows; ++Side)
		{
			const int32 Back = Line.bOneWay ? 0 : Side % 2, Row = Line.bOneWay ? 0 : Side / 2;
			TArray<FVector> Others;
			Taken.MultiFind(LaneKey(Network, i, Back == 0, Row), Others);
			constexpr int32 Queue = 6;
			const FVector2D Flow = Pace.FindRef(LaneKey(Network, i, Back == 0, Row), FVector2D::ZeroVector);
			const bool bCrawls = Flow.X >= Queue && Flow.Y / Flow.X < Line.SpeedMs * Numbers.CrawlShare;
			// The rows are not side by side like soldiers
			for (double Along = Every * (Row ? 0.95 : 0.5); Along < Length; Along += Every)
			{
				FVector Way;
				const double Away = NearestPlayer(Watchers, Spot(Network, i, Back == 0, Along, Way));
				if (Away > FurthestM) { continue; }
				Slots += Full;
				// Not just before or behind a junction either: at full speed it could not stop for a queue there
				if (Away < NearestM || bCrawls || Along < SoonM || Length - Along < SoonM || Others.ContainsByPredicate([&](const FVector& Other) { return FMath::Abs(Other.X - Along) < Every * 0.9; })) { continue; }
				Free.Add({ i, Back == 0, Along, Row });
				Chances.Add(Full);
			}
		}
	}
	WantNow = FMath::Min(Most, FMath::RoundToInt(Slots * Numbers.Fill));
	int32 Refused = 0;
	while (Have < WantNow && Free.Num())
	{
		const int32 Pick = Random.RandRange(0, Free.Num() - 1);
		const FSlot Slot = Free[Pick];
		// The busier layers get theirs more often
		if (Random.FRand() >= Chances[Pick]) { if (++Refused > 5000) { break; } continue; }
		Free.RemoveAtSwap(Pick);
		Chances.RemoveAtSwap(Pick);
		const int32 Kind = KindFor(Network.Lines()[Slot.Line].Layer);
		if (Kind == INDEX_NONE) { continue; }
		// Long ones need more than a place each
		const int32 Way = LaneKey(Network, Slot.Line, Slot.bForwards, Slot.Row);
		const double LongM = Numbers.Kinds[Kind].SizeM.X;
		TArray<FVector> Others;
		Taken.MultiFind(Way, Others);
		if (Others.ContainsByPredicate([&](const FVector& Other) { return FMath::Abs(Other.X - Slot.Along) < (Other.Y + LongM) / 2 + 4; })) { continue; }
		Put(Network, Kind, Slot.Line, Slot.bForwards, Slot.Along, Slot.Row);
		// No faster than it can slow down for whoever is ahead, who may stand in a queue
		double& Ms = All.Last().SpeedMs;
		for (const FVector& Other : Others)
		{
			if (Other.X > Slot.Along) { Ms = FMath::Min(Ms, FMath::Sqrt(Other.Z * Other.Z + BrakeMs2 * FMath::Max(0.0, Other.X - Slot.Along - (Other.Y + LongM) / 2 - 5))); }
		}
		++Have;
		Taken.Add(Way, FVector(Slot.Along, LongM, Ms));
	}
}

void FCabTrafficModel::Fill(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers)
{
	bFilled = true;
	FillS = 6;
	Spawn(Network, Watchers, 60, Numbers.SimpleM, Numbers.MostSimple + Numbers.MostFull);
}

double FCabTrafficModel::CrumpledNow(const FCabTrafficVehicle& V) const
{
	if (V.Driver == ECabDriver::Wrecked) { return V.DentDeep; }
	if (V.Driver != ECabDriver::Wobbling) { return V.DentDeep * Numbers.HitKeeps; }
	if (V.StateS < Numbers.CrushS) { return V.DentDeep * V.StateS / Numbers.CrushS; }
	return V.DentDeep * FMath::Lerp(Numbers.HitKeeps, 1.0, FMath::Exp(-(V.StateS - Numbers.CrushS) / FMath::Max(0.01, Numbers.SpringBackS)));
}

void FCabTrafficModel::Hit(int32 Id, const FVector& Push, double Share)
{
	FCabTrafficVehicle* One = All.FindByPredicate([Id](const FCabTrafficVehicle& V) { return V.Id == Id; });
	if (!One || One->Driver == ECabDriver::Wrecked) { return; }
	// The more it is hit from behind, the more of its own speed it keeps
	One->Thrown = One->Velocity() * ((One->Driver == ECabDriver::Flying || One->Driver == ECabDriver::Local) && FVector::DotProduct(One->Way, Push) < 0 ? 0.4 : 1) + Push * Share * Numbers.HitSpring;
	const double Kept = CrumpledNow(*One), Fresh = Numbers.CrushDeep * FMath::Clamp(Push.Size() / FMath::Max(1.0, Numbers.CrushFullMs), 0.0, 1.0);
	if (Fresh > Kept) { One->Dent = -Push.GetSafeNormal(); }
	One->DentDeep = FMath::Max(Fresh, Kept);
	One->Driver = ECabDriver::Wobbling;
	One->StateS = 0;
	One->SpeedMs = 0;
}

int32 FCabTrafficModel::Stall(const FVector& Place, double ReachM, double Seconds)
{
	int32 Count = 0;
	for (FCabTrafficVehicle& One : All)
	{
		if (FVector::Dist(One.Place, Place) > ReachM) { continue; }
		One.StalledS = Seconds;
		++Count;
	}
	return Count;
}

void FCabTrafficModel::Shove(int32 Id, const FVector& Push, double Share)
{
	FCabTrafficVehicle* One = All.FindByPredicate([Id](const FCabTrafficVehicle& V) { return V.Id == Id; });
	if (One && One->Driver != ECabDriver::Flying && One->Driver != ECabDriver::Local && One->Driver != ECabDriver::Wrecked) { One->Thrown += Push * Share; }
}

// Whatever was hit flies on, into others and into buildings.
void FCabTrafficModel::Throw(FCabTrafficVehicle& V, double Seconds, TArray<FCabTrafficEvent>& Events)
{
	constexpr double FallMs2 = 15, StillMs = 3; // Slower than this it hits nothing
	const FVector Size = Numbers.Kinds[V.Kind].SizeM;
	if (V.Driver == ECabDriver::Wrecked) { V.Thrown.Z -= FallMs2 * Seconds; }
	else { V.Thrown *= FMath::Exp(-Seconds * Numbers.HitFadePerS); }
	const FVector To = V.Place + V.Thrown * Seconds;
	FVector Normal;
	const double Free = Sweep && V.bNear && V.Thrown.Size() > StillMs ? Sweep(V.Place, To, Size, V.Way, Normal) : 1;
	V.Place += (To - V.Place) * Free;
	if (Free < 1)
	{
		const double Into = -FVector::DotProduct(V.Thrown, Normal);
		if (Into <= 0) { V.Place += Normal * 0.1; }
		else
		{
			V.Thrown += Normal * Into * 1.2; // Crumpled, so hardly any bounce
			V.Place += Normal * 0.05;
			V.Dent = -Normal;
			V.DentDeep = FMath::Max(V.DentDeep, Numbers.CrushDeep * FMath::Clamp(Into / FMath::Max(1.0, Numbers.CrushFullMs), 0.0, 1.0));
			if (Into >= Numbers.WreckMs && V.Driver != ECabDriver::Wrecked)
			{
				V.Driver = ECabDriver::Wrecked;
				V.StateS = 0;
				Events.Add({ FCabTrafficEvent::EKind::Wreck, V.Id, 0 });
			}
		}
	}
	if (!V.bNear || V.Driver == ECabDriver::Wrecked || V.Thrown.Size() < StillMs) { return; }
	for (const FCabTrafficVehicle& Other : All)
	{
		if (Other.Id == V.Id || Other.Driver == ECabDriver::Wrecked) { continue; }
		// Its middle against the other one's box, grown by half its width
		const FVector Off = Other.Place - V.Place, Its = Numbers.Kinds[Other.Kind].SizeM / 2 + FVector(Size.Y / 2);
		if (Off.SizeSquared() > FMath::Square(Its.Size())) { continue; }
		const FVector Right = CabLane::Right(Other.Way);
		if (FMath::Abs(FVector::DotProduct(Off, Other.Way)) > Its.X || FMath::Abs(FVector::DotProduct(Off, Right)) > Its.Y || FMath::Abs(Off.Z) > Its.Z) { continue; }
		const FVector Way = Off.GetSafeNormal(UE_SMALL_NUMBER, Right);
		const double Into = FVector::DotProduct(V.Thrown - Other.Velocity(), Way);
		if (Into < StillMs) { continue; }
		const double Mine = WeightOf(V), Share = Mine / (Mine + WeightOf(Other));
		V.Thrown -= Way * Into * (1 - Share);
		Hit(Other.Id, Way * Into, Share);
		break;
	}
}

void FCabTrafficModel::Step(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, double Seconds, TArray<FCabTrafficEvent>& Events)
{
	if (Seconds <= 0) { return; }
	bool bAnyPlayer = false;
	for (const FCabTrafficWatcher& One : Watchers) { bAnyPlayer |= One.bPlayer; }
	if (!bAnyPlayer)
	{
		All.Reset();
		bFilled = false;
		return;
	}

	// Away with those that nobody can see, and with lines that shut
	const double Beyond = Numbers.SimpleM + KeepBeyondM;
	All.RemoveAllSwap([&](const FCabTrafficVehicle& One)
	{
		const double Away = NearestPlayer(Watchers, One.Place);
		return One.bGone || Away > Beyond || (One.Driver == ECabDriver::Local && Away > Numbers.LocalWithinM + KeepBeyondM) || (One.Driver == ECabDriver::Wrecked && One.StateS > Numbers.WreckGoneS) || (One.Driver == ECabDriver::Stopped && One.StateS > Numbers.StoppedS && Away > Numbers.FullM * 2);
	});
	// Everybody took the quickest way, however many stood there already, and whole lanes waited for one exit
	Heading.Reset();
	for (const FCabTrafficVehicle& One : All) { if (One.Next != INDEX_NONE && One.Driver == ECabDriver::Flying) { ++Heading.FindOrAdd(One.Next * 2 + One.bNextForwards); } }
	if (!bFilled || (All.Num() == 0 && WantNow > 0)) { Fill(Network, Watchers); }
	SpawnS -= Seconds;
	if (SpawnS <= 0)
	{
		SpawnS = SpawnEveryS;
		Spawn(Network, Watchers, Numbers.SimpleM, Beyond, Numbers.MostSimple + Numbers.MostFull);
	}

	StepLocals(Network, Watchers, Seconds);

	// Who is ahead of whom, for each line and way
	TMap<int32, TArray<int32>> Queue;
	for (int32 i = 0; i < All.Num(); ++i) { if (All[i].Line != INDEX_NONE) { Queue.FindOrAdd(LaneKey(Network, All[i].Line, All[i].bForwards, All[i].Row)).Add(i); } }
	for (TPair<int32, TArray<int32>>& One : Queue) { One.Value.Sort([this](int32 A, int32 B) { return All[A].AlongM < All[B].AlongM; }); }
	// Whose turn it is where ways become one: the lower, the sooner, like a zip. Whoever comes from a lane up or down has a start, or people
	// would queue in it. Waiting brings everybody nearer, as somebody may always come. Whoever can no longer stop goes first. Nobody is before
	// the one ahead in its own lane, so that no two can wait for each other
	TMap<int32, TArray<int32>> Merging;
	TArray<double> Turns;
	Turns.Init(0, All.Num());
	for (const TPair<int32, TArray<int32>>& One : Queue)
	{
		double Before = -UE_DOUBLE_BIG_NUMBER;
		int32 Blocked = INDEX_NONE; // Where somebody wants to go who stands. Nobody waits for those behind it who want to go elsewhere
		for (int32 k = One.Value.Num() - 1; k >= 0; --k)
		{
			const FCabTrafficVehicle& V = All[One.Value[k]];
			const double Left = LengthOf(Network, V.Line) - V.AlongM;
			if (Left > MergeM) { break; }
			double Its = Left - V.LetsInS * Numbers.WaitingMs - (Network.Lines()[V.Line].IsColumn() || LengthOf(Network, V.Line) < ShortM ? SoonM : 0);
			if (V.SpeedMs * V.SpeedMs / (2 * BrakeMs2) > Left - StopsM) { Its = Left - 1e6; }
			Before = Turns[One.Value[k]] = FMath::Max(Its, Before + 0.01);
			const int32 Onto = V.Next != INDEX_NONE && V.Driver == ECabDriver::Flying ? LaneKey(Network, V.Next, V.bNextForwards, V.Row) : -2;
			if (Blocked != INDEX_NONE && Blocked != Onto) { break; }
			if (Onto >= 0) { Merging.FindOrAdd(Onto).Add(One.Value[k]); }
			if (V.SpeedMs < 1 || V.StalledS > 0) { Blocked = Onto; }
		}
	}
	TArray<double> MostMs; // How fast each may go for those ahead. The nearest is not always the one that matters
	MostMs.Init(UE_DOUBLE_BIG_NUMBER, All.Num());
	for (const TPair<int32, TArray<int32>>& One : Queue)
	{
		for (int32 k = 0; k < One.Value.Num(); ++k)
		{
			const int32 Me = One.Value[k];
			const FCabTrafficVehicle& V = All[Me];
			int32 Other = INDEX_NONE;
			double Between = 0;
			if (k + 1 < One.Value.Num())
			{
				Other = One.Value[k + 1];
				Between = All[Other].AlongM - V.AlongM;
			}
			else if (V.Next != INDEX_NONE)
			{
				if (const TArray<int32>* Onto = Queue.Find(LaneKey(Network, V.Next, V.bNextForwards, V.Row)))
				{
					if ((*Onto)[0] != Me)
					{
						Other = (*Onto)[0];
						Between = LengthOf(Network, V.Line) - V.AlongM + All[Other].AlongM;
					}
				}
			}
			auto Follow = [&](int32 Whom, double Metres)
			{
				const double Gap = Metres - (Numbers.Kinds[V.Kind].SizeM.X + Numbers.Kinds[All[Whom].Kind].SizeM.X) / 2 - 5;
				const double Its = All[Whom].Velocity().Size();
				MostMs[Me] = FMath::Min(MostMs[Me], FMath::Max(0.0, FMath::Min(Gap / Numbers.GapS, FMath::Sqrt(Its * Its + 1.4 * BrakeMs2 * FMath::Max(0.0, Gap)))));
			};
			// One that was knocked out of the lane is in nobody's way
			if (Other != INDEX_NONE && FVector::Dist(All[Other].Place, V.Place) <= Between + 12) { Follow(Other, Between); }
			// Where two ways become one
			const double ToEnd = LengthOf(Network, V.Line) - V.AlongM;
			const TArray<int32>* Same = ToEnd < MergeM && V.Next != INDEX_NONE && V.Driver == ECabDriver::Flying ? Merging.Find(LaneKey(Network, V.Next, V.bNextForwards, V.Row)) : nullptr;
			for (int32 w = 0; Same && w < Same->Num(); ++w)
			{
				const int32 Its = (*Same)[w];
				const FCabTrafficVehicle& Theirs = All[Its];
				if (Its == Me || (Theirs.Line == V.Line && Theirs.bForwards == V.bForwards)) { continue; }
				if (Turns[Its] > Turns[Me] || (Turns[Its] == Turns[Me] && Its > Me)) { continue; }
				const double Ahead = ToEnd - (LengthOf(Network, Theirs.Line) - Theirs.AlongM);
				Follow(Its, FMath::Max(Ahead, ToEnd > SoonM ? ToEnd - SoonM : Ahead > StopsM ? Ahead : ToEnd - StopsM));
			}
		}
	}

	for (int32 i = 0; i < All.Num(); ++i)
	{
		FCabTrafficVehicle& V = All[i];
		V.StateS += Seconds;
		V.HornS = FMath::Max(0.0, V.HornS - Seconds);
		V.StalledS = FMath::Max(0.0, V.StalledS - Seconds);
		V.NearMissS = FMath::Max(0.0, V.NearMissS - Seconds);
		const FVector Size = Numbers.Kinds[V.Kind].SizeM;
		const double Away = NearestPlayer(Watchers, V.Place);
		V.bNear = Away < Numbers.FullM;
		V.AwayM = Away;

		if (V.Driver == ECabDriver::Local)
		{
			if (V.StalledS > 0) { continue; }
			StepLocal(Network, V, Watchers, Seconds);
			continue;
		}
		if (V.Driver != ECabDriver::Flying)
		{
			Throw(V, Seconds, Events);
			if (V.Driver == ECabDriver::Wobbling && V.StateS > WobbleS)
			{
				V.Driver = ECabDriver::Stopped;
				V.StateS = 0;
			}
			continue;
		}

		const FCabRouteLine& Line = Network.Lines()[V.Line];
		V.HonkedS = FMath::Max(0.0, V.HonkedS - Seconds);
		V.bGaveWay &= V.HonkedS > 0;
		for (int32 w = 0; V.bNear && w < Watchers.Num(); ++w)
		{
			// The player's horn: whoever is ahead makes room, to the side that they are already on
			const FCabTrafficWatcher& Watcher = Watchers[w];
			if (!Watcher.bHonks) { continue; }
			const FVector From = V.Place - Watcher.Place;
			const double AheadM = FVector::DotProduct(From, Watcher.Ahead);
			const FVector Off = From - Watcher.Ahead * AheadM;
			if (AheadM < 0 || AheadM > Numbers.HonkReachM || Off.Size() > Numbers.HonkBesideM) { continue; }
			if (V.HonkedS <= 0)
			{
				const double Side = FVector::DotProduct(Off, CabLane::Right(V.Way));
				V.HonkSide = Side < -0.5 ? -1 : 1;
				V.HonkPace = FVector::DotProduct(V.Way, Watcher.Ahead) > 0.3 ? Numbers.HonkHurry : Numbers.HonkSlow;
				if (V.HornS <= 0 && Random.FRand() < Numbers.HonkAnswers)
				{
					V.HornS = Numbers.HornAgainS;
					Events.Add({ FCabTrafficEvent::EKind::Horn, V.Id, w });
				}
			}
			V.HonkedS = Numbers.HonkForS;
			// Where there are two lanes it changes to the other one as soon as there is a gap. Until then it only hurries: beside it somebody flies
			if (Line.Rows < 2 || V.bGaveWay || Line.IsColumn()) { continue; }
			if (V.Row == 0) { V.HonkSide = 0; }
			const double Beside = FMath::Abs(FVector::DotProduct(Off, CabLane::Right(V.Way))), HalfM = Numbers.Kinds[V.Kind].SizeM.X / 2;
			if (Beside > (Numbers.Kinds[V.Kind].SizeM.Y + Watcher.SizeM.Y) / 2 + 1) { continue; }
			const int32 Other = 1 - V.Row, Key = LaneKey(Network, V.Line, V.bForwards, Other);
			const bool bFull = All.ContainsByPredicate([&](const FCabTrafficVehicle& One)
			{
				return One.Id != V.Id && One.Line == V.Line && LaneKey(Network, One.Line, One.bForwards, One.Row) == Key && FMath::Abs(One.AlongM - V.AlongM) < HalfM + Numbers.Kinds[One.Kind].SizeM.X / 2 + Numbers.HonkGapM;
			});
			const double OverM = (Line.RowAside(Other) - Line.RowAside(V.Row));
			const bool bCab = Watchers.ContainsByPredicate([&](const FCabTrafficWatcher& One)
			{
				const FVector Its = One.Place - V.Place;
				return FMath::Abs(Its.Z) < 5 && FMath::Abs(FVector::DotProduct(Its, CabLane::Right(V.Way)) - OverM) < Numbers.Kinds[V.Kind].SizeM.Y / 2 + 2 && FMath::Abs(FVector::DotProduct(Its, V.Way)) < HalfM + Numbers.HonkGapM;
			});
			if (!bFull && !bCab) { V.Row = Other; V.bGaveWay = true; V.HonkSide = 0; }
		}
		const bool bLifted = Line.IsColumn() && V.AlongM > Line.ColumnFromM && V.AlongM < Line.ColumnToM;
		double Want = Line.LimitMs(V.AlongM) * V.Pace * (V.HonkedS > 0 ? V.HonkPace : 1);
		if (V.StalledS > 0)
		{
			constexpr double StallMs2 = 40;
			Want = 0;
			V.SpeedMs = FMath::Max(0.0, V.SpeedMs - StallMs2 * Seconds);
		}
		// Slowly enough for the next bend, and for the one it is in
		const double ToEnd = Line.Path.LengthM() - V.AlongM;
		const FCabRamp& Ahead1 = Network.Ramp({ V.Line, V.bForwards }, { V.Next, V.bNextForwards });
		const FCabRamp& Behind1 = Network.Ramp(V.Last, { V.Line, V.bForwards });
		auto Dares = [&](const FCabRamp& Ramp) { return FMath::Sqrt(Numbers.TurnMs2 * Ramp.RadiusM); };
		auto Before = [&](double Ms, double Metres) { return FMath::Sqrt(Ms * Ms + BrakeMs2 * FMath::Max(0.0, Metres)); };
		if (Ahead1.IsSet()) { Want = FMath::Min(Want, Before(Dares(Ahead1), ToEnd - Ahead1.CutM)); }
		else if (V.Next == V.Line || (V.Next != INDEX_NONE && Network.BendDeg({ V.Line, V.bForwards }, { V.Next, V.bNextForwards }) > 20)) { Want = FMath::Min(Want, Before(Numbers.SharpMs, ToEnd - 10)); }
		if (Behind1.IsSet() && V.AlongM < Behind1.CutM) { Want = FMath::Min(Want, Dares(Behind1)); }
		else if (V.Last.IsSet() && !Behind1.IsSet() && V.AlongM < 16 && Network.BendDeg(V.Last, { V.Line, V.bForwards }) > 20) { Want = FMath::Min(Want, Numbers.SharpMs); }
		if (Line.IsColumn())
		{
			// Round both corners of a column as slowly as round any other bend
			const double Slow = FMath::Sqrt(Numbers.TurnMs2 * Line.ColumnTurnM), Corner = Line.ColumnTurnM * UE_DOUBLE_HALF_PI;
			if (V.AlongM < Line.ColumnFromM) { Want = FMath::Min(Want, Before(Slow, Line.ColumnFromM - Corner - V.AlongM)); }
			else if (V.AlongM < Line.ColumnToM + Corner) { Want = FMath::Min(Want, FMath::Sqrt(Slow * Slow + LiftMs2 * 2 * FMath::Max(0.0, Line.ColumnToM - V.AlongM))); }
		}
		// A ramp is shorter than the corner that it cuts off
		const FCabRamp* Under = Ahead1.IsSet() && ToEnd < Ahead1.CutM ? &Ahead1 : Behind1.IsSet() && V.AlongM < Behind1.CutM ? &Behind1 : nullptr;
		const double Counts = Under ? 2 * Under->CutM / Under->LengthM() : 1;
		// So many seconds behind whoever is ahead, and always able to stop when they do
		Want = FMath::Min(Want, MostMs[i]);
		const double Keeps = Line.RowAside(V.Row);
		bool bSwerves = false;
		double AsideWant = Keeps + (V.HonkedS > 0 ? V.HonkSide * Numbers.HonkAsideM : 0);
		if (V.bNear)
		{
			for (int32 w = 0; w < Watchers.Num(); ++w)
			{
				const FCabTrafficWatcher& Watcher = Watchers[w];
				const FVector To = Watcher.Place - V.Place;
				const FVector Right = CabLane::Right(V.Way);
				const double Along = FVector::DotProduct(To, V.Way), Side = FVector::DotProduct(To, Right), Up = (To - V.Way * Along - Right * Side).Size();
				const FVector Closing = V.Way * V.SpeedMs - Watcher.Velocity;
				const double ClosingAlong = FVector::DotProduct(Closing, V.Way);
				const double Longs = (Size.X + Watcher.SizeM.X) / 2, Wides = (Size.Y + Watcher.SizeM.Y) / 2, Highs = FMath::Abs(V.Way.Z) > SteepWay ? Longs : (Size.Z + Watcher.SizeM.Z) / 2; // Upright, its length lies across its way
				if (Watcher.bSiren && Along < 0 && Along > -100 && FMath::Abs(Side) < 12) { AsideWant = Keeps + PullAsideM; }
				// Something in the way is braked for: on its way, which may bend, and not only straight ahead
				double InWayM = Along > 0 && Along < Longs + 6 && FMath::Abs(Side) < Wides + 0.4 && FMath::Abs(Up) < Highs + 0.4 ? Along : -1;
				const double LooksM = FMath::Max(30.0, V.SpeedMs * 3);
				if (InWayM < 0 && To.SizeSquared() < FMath::Square(LooksM + Longs))
				{
					const FCabLaneTrip Trip = V.Trip();
					FVector HereWay;
					const FVector Here = Trip.At(Network, V.AlongM, HereWay);
					const double Slip = FVector::DotProduct(V.Place - Here, HereWay); // Where it is may be ahead of its count
					for (double On = 0; On < LooksM; On += 4)
					{
						FVector ItsWay;
						const FVector Off = Watcher.Place - Trip.At(Network, V.AlongM + On, ItsWay);
						const double Past = FVector::DotProduct(Off, ItsWay);
						if (Past < -1 || Past > 6) { continue; } // More than one step, so that nothing hides between two
						const FVector ItsRight = CabLane::Right(ItsWay);
						const double ItsSide = FVector::DotProduct(Off, ItsRight);
						if (FMath::Abs(ItsSide - V.Aside) < Wides + 0.4 && (Off - ItsWay * Past - ItsRight * ItsSide).Size() < Highs + 0.4) { InWayM = FMath::Max(0.0, On + Past - Slip); break; }
					}
				}
				if (InWayM >= 0)
				{
					const double Gap = InWayM - Longs - (Watcher.bPlayer ? Numbers.WaitsM : 3), Its = FMath::Max(0.0, FVector::DotProduct(Watcher.Velocity, V.Way));
					Want = FMath::Min(Want, FMath::Max(0.0, FMath::Sqrt(2 * BrakeMs2 * FMath::Max(0.0, Gap)) + (Gap > 0 ? Its : 0)));
				}
				// About to be hit: where will the two be closest, and is that soon?
				const FVector Apart = V.Place - Watcher.Place;
				const double Speed2 = Closing.SizeSquared();
				const double When = Speed2 > 1 ? -FVector::DotProduct(Apart, Closing) / Speed2 : -1;
				FVector LaneWay = V.Way;
				const bool bSoon = When > 0 && When < Numbers.SwerveS;
				if (bSoon) { V.Trip().At(Network, V.AlongM, LaneWay); }
				// By its lane and not by its nose: that one turns as it swerves, and led trucks further and further across into the lane of the other way
				const FVector LaneRight = CabLane::Right(LaneWay), Then = Apart + Closing * When;
				const double PastM = FMath::Abs(FVector::DotProduct(Then, LaneRight)), ItsSide = -FVector::DotProduct(Then, LaneRight);
				const bool bMeets = PastM < Wides + 1 && FMath::Abs(FVector::DotProduct(Then, LaneWay)) < Longs && (Then - LaneRight * FVector::DotProduct(Then, LaneRight) - LaneWay * FVector::DotProduct(Then, LaneWay)).Size() < Highs + 1;
				if (bSoon && bMeets && FMath::Abs(ClosingAlong) > 5 && Watcher.Velocity.Size() > 8)
				{
					// Whoever meets somebody head-on gives way to the right, as far as there is a choice
					const bool bHeadOn = FVector::DotProduct(Watcher.Velocity, LaneWay) < -5;
					AsideWant = Keeps + (ItsSide > (bHeadOn ? 1 : 0) ? -SwerveM : SwerveM);
					bSwerves = true;
					if (V.HornS <= 0 && Watcher.bPlayer)
					{
						V.HornS = Numbers.HornAgainS;
						Events.Add({ FCabTrafficEvent::EKind::Horn, V.Id, w });
					}
				}
				// Passing close by, faster than most would dare
				if (Watcher.bPlayer && V.NearMissS <= 0 && Watcher.Velocity.Size() > Numbers.NearMissMs)
				{
					const FVector Gap(FMath::Max(0.0, FMath::Abs(Along) - Longs), FMath::Max(0.0, FMath::Abs(Side) - Wides), FMath::Max(0.0, FMath::Abs(Up) - Highs));
					if (Gap.Size() > 0 && Gap.Size() < Numbers.NearMissM)
					{
						V.NearMissS = Numbers.NearMissAgainS;
						Events.Add({ FCabTrafficEvent::EKind::NearMiss, V.Id, w });
					}
				}
			}
		}
		if (Line.IsColumn() && V.AlongM > Line.ColumnFromM - Line.ColumnTurnM * 3) { AsideWant = 0; } // Upright there is no side to make room on
		// In a jam some take another way, as far as there is one without turning on the spot
		V.StuckS = V.SpeedMs < JamMs && V.StalledS <= 0 ? V.StuckS + Seconds : 0;
		// Whoever lets others in stands a length or two before that place, and one that did not count there waited for ever
		if (V.SpeedMs < 1 && ToEnd < SoonM + StandsM) { V.LetsInS += Seconds; }
		if (V.StuckS > JamS && Line.Rows > 1 && !Line.IsColumn())
		{
			// Or the other lane, if somebody can get in and it moves. Lanes that met in a ring stood for ever, with a free one beside them
			const int32 Other = 1 - V.Row, Key = LaneKey(Network, V.Line, V.bForwards, Other), Onto = V.Next != INDEX_NONE ? LaneKey(Network, V.Next, V.bNextForwards, Other) : INDEX_NONE;
			double NextM = UE_DOUBLE_BIG_NUMBER, NextMs = 0;
			bool bRoom = true;
			for (const FCabTrafficVehicle& One : All)
			{
				if (One.Line == INDEX_NONE || One.Id == V.Id) { continue; }
				const int32 Its = LaneKey(Network, One.Line, One.bForwards, One.Row);
				// At the end, nobody may be coming from another way
				if (ToEnd < SoonM && Its != Key && One.Next == V.Next && One.Next != INDEX_NONE && LaneKey(Network, One.Next, One.bNextForwards, One.Row) == Onto) { bRoom &= LengthOf(Network, One.Line) - One.AlongM > SoonM; }
				// Nor turn into the lane beside it just now
				if (V.AlongM < SoonM && One.Next != INDEX_NONE && LaneKey(Network, One.Next, One.bNextForwards, One.Row) == Key) { bRoom &= LengthOf(Network, One.Line) - One.AlongM + V.AlongM > SoonM; }
				if (Its != Key && Its != Onto) { continue; }
				const double Apart = Its == Key ? One.AlongM - V.AlongM : ToEnd + One.AlongM, Half = (Size.X + Numbers.Kinds[One.Kind].SizeM.X) / 2;
				bRoom &= FMath::Abs(Apart) > Half + SqueezeM;
				if (Apart > 0 && Apart < NextM) { NextM = Apart; NextMs = One.SpeedMs; }
			}
			// Whoever stands behind a cab waits for it
			for (const FCabTrafficWatcher& One : Watchers) { bRoom &= FVector::Dist(One.Place, V.Place) > SoonM; }
			if (bRoom && (NextMs > JamMs || NextM > Size.X + 30)) { V.Row = Other; V.StuckS = 0; }
		}
		if (V.StuckS > JamS && V.Next != INDEX_NONE && V.Next != V.Line && !Line.IsColumn() && ToEnd > (Ahead1.IsSet() ? Ahead1.CutM : 0) + 10)
		{
			V.StuckS = 0;
			const FCabLaneWay Was{ V.Next, V.bNextForwards };
			ChooseNext(Network, V, Was.Line);
			const FCabRamp& New = Network.Ramp({ V.Line, V.bForwards }, { V.Next, V.bNextForwards });
			if (V.Next == INDEX_NONE || V.Next == V.Line || (New.IsSet() && ToEnd < New.CutM + 10) || Network.IsHard({ V.Line, V.bForwards }, { V.Next, V.bNextForwards }) || Network.Lines()[V.Next].IsColumn()) { V.Next = Was.Line; V.bNextForwards = Was.bForwards; }
		}
		if (V.StuckS > JamS && V.LetsInS > GivesUpS && V.Next != INDEX_NONE && !Line.IsColumn())
		{
			// First in line, and the way on is full for so long that it may be a ring of lanes that wait for each other. Any exit with room will do
			auto RoomIn = [&](int32 To, bool bForwards)
			{
				const int32 Key = LaneKey(Network, To, bForwards, V.Row);
				return !All.ContainsByPredicate([&](const FCabTrafficVehicle& One)
				{
					if (One.Line == INDEX_NONE || One.Id == V.Id) { return false; }
					if (One.Line == To && LaneKey(Network, One.Line, One.bForwards, One.Row) == Key) { return One.AlongM < (Size.X + Numbers.Kinds[One.Kind].SizeM.X) / 2 + FreeM; }
					return One.Next == To && LaneKey(Network, One.Next, One.bNextForwards, One.Row) == Key && LengthOf(Network, One.Line) - One.AlongM < SoonM;
				});
			};
			const bool bFirst = !All.ContainsByPredicate([&](const FCabTrafficVehicle& One) { return One.Line == V.Line && One.bForwards == V.bForwards && One.Row == V.Row && One.AlongM > V.AlongM; });
			const int32 Point = V.bForwards ? Line.To : Line.From;
			if (bFirst && !RoomIn(V.Next, V.bNextForwards))
			{
				for (const int32 Try : Network.Points()[Point].Lines)
				{
					const FCabRouteLine& Exit = Network.Lines()[Try];
					const bool bAlong = Exit.From == Point;
					if (Try == V.Line || Try == V.Next || !Exit.IsRoad() || Exit.IsColumn() || !Network.IsOpen(Try) || Exit.SpeedMs <= 0 || (Exit.bOneWay && !bAlong) || Network.IsHard({ V.Line, V.bForwards }, { Try, bAlong }) || !RoomIn(Try, bAlong)) { continue; }
					V.Next = Try;
					V.bNextForwards = bAlong;
					break;
				}
			}
		}
		if (V.StuckS > JamS) { V.StuckS = 0; } // Looks again after as long
		V.SpeedMs = V.SpeedMs < Want ? FMath::Min(Want, V.SpeedMs + (bLifted ? LiftMs2 : PushMs2) * Seconds) : FMath::Max(Want, V.SpeedMs - (bLifted ? LiftMs2 * 2 : BrakeMs2) * Seconds);
		V.AlongM += V.SpeedMs * Seconds * Counts;
		const double Over = (AsideWant - V.Aside) * (1 - FMath::Exp(-Seconds * 3)), MostOver = bSwerves ? UE_DOUBLE_BIG_NUMBER : Numbers.SlideMs * Seconds;
		V.Aside += FMath::Clamp(Over, -MostOver, MostOver);

		const double Length = Line.Path.LengthM();
		if (V.AlongM >= Length)
		{
			if (V.Next == INDEX_NONE || !Network.IsOpen(V.Next)) { ChooseNext(Network, V); }
			if (V.Next == INDEX_NONE)
			{
				V.AlongM = Length;
				V.SpeedMs = 0;
			}
			else
			{
				V.AlongM -= Length;
				V.LetsInS = 0;
				V.Last = { V.Line, V.bForwards };
				V.Line = V.Next;
				V.bForwards = V.bNextForwards;
				ChooseNext(Network, V);
			}
		}
		// It flies at a spot a little ahead
		FVector AimWay, HereWay;
		const double Ahead = FMath::Max(6.0, V.SpeedMs * 0.5);
		const FCabLaneTrip Trip = V.Trip();
		FVector Aim = Trip.At(Network, V.AlongM + Ahead, AimWay);
		const FVector Here = Trip.At(Network, V.AlongM, HereWay);
		// It moves over level, with its nose straight ahead. Steering there would turn a slow truck across the lane. Only from further away it steers
		const bool bSlides = FMath::Abs(HereWay.Z) < SteepWay;
		const double Off = bSlides ? FMath::Clamp(FVector::DotProduct(V.Place - Here, CabLane::Right(HereWay)) - V.Aside, -SlideFromM, SlideFromM) : 0;
		Aim += CabLane::Right(AimWay) * (V.Aside + Off);
		const FVector To = Aim - V.Place;
		if (To.Size() > 1)
		{
			// Nothing this heavy swings round at once
			const FVector Want1 = FMath::Lerp(V.Way, To.GetSafeNormal(), 1 - FMath::Exp(-Seconds * 4)).GetSafeNormal(UE_SMALL_NUMBER, AimWay);
			const double Turn = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(V.Way, Want1), -1.0, 1.0)));
			V.Way = Turn > SwingDegS * Seconds ? FMath::Lerp(V.Way, Want1, SwingDegS * Seconds / Turn).GetSafeNormal(UE_SMALL_NUMBER, AimWay) : Want1;
		}
		V.Place += To.GetSafeNormal() * V.SpeedMs * Seconds;
		if (bSlides) { V.Place -= CabLane::Right(HereWay) * Off * (1 - FMath::Exp(-Seconds * 6)); }
		const double Round = CabFlight::TurnBetween(V.Heading, HeadingFor(Network, V)), MostRound = (FMath::Abs(V.Way.Z) > SteepWay ? RoundDegS : SwingDegS * 2) * Seconds;
		V.Heading = FMath::UnwindDegrees(V.Heading + FMath::Clamp(Round, -MostRound, MostRound));
		// Cutting corners gets ahead of the count along the line, so the two are kept together
		const double Slip = FVector::DotProduct(V.Place - Here, HereWay);
		if (FMath::Abs(Slip) > 4) { V.AlongM = FMath::Clamp(V.AlongM + FMath::Clamp(Slip, -1.0, 1.0) * Seconds * 6, 0.0, LengthOf(Network, V.Line)); }
	}
}

// ---- Outside the lanes

bool FCabTrafficModel::FindDoor(const FCabRouteNetwork& Network, const FVector& From, const FVector& Way, const FVector& SizeM, FVector& OutPlace, FVector& OutWay)
{
	constexpr double BesideM = 1.5, NearestM = 30, LaneM = 16;
	FVector Normal = FVector::ZeroVector;
	const double Free = Sweep(From, From + Way * Numbers.LocalReachM, SizeM, Way, Normal);
	// Nothing there, too near to turn, or a roof
	if (Free >= 1 || Free * Numbers.LocalReachM < NearestM || FMath::Abs(Normal.Z) > 0.2) { return false; }
	const FVector Out = FVector(Normal.X, Normal.Y, 0).GetSafeNormal();
	OutPlace = From + Way * Numbers.LocalReachM * Free + Out * BesideM;
	OutWay = CabLane::Right(Out);
	if (FVector::DotProduct(OutWay, Way) < 0) { OutWay = -OutWay; }
	return Network.Nearest(OutPlace, [&](int32 One) { return Network.Lines()[One].IsRoad(); }, LaneM * 2).AwayM > LaneM;
}

bool FCabTrafficModel::GoTo(FCabTrafficVehicle& V, const FVector& Place, const FVector& Way, const FVector* Mouth)
{
	// In the mouth of a garage it flies into the wall on purpose
	auto InMouth = [&](const FVector& At) { return Mouth && FVector::DistSquared(At, *Mouth) < FMath::Square(Numbers.InsideM + Numbers.MouthWideM / 2); };
	const int32 Pieces = FMath::Clamp(FMath::CeilToInt32(FVector::Dist(V.Place, Place) / 10), 6, 26); // Short enough to follow the curve
	const double Bend = FMath::Clamp(FVector::Dist(V.Place, Place) * 0.4, 8.0, 60.0);
	const FVector P[4] = { V.Place, V.Place + V.Way * Bend, Place - Way * Bend, Place };
	const FVector Size = Numbers.Kinds[V.Kind].SizeM;
	FVector From = P[0];
	for (int32 i = 1; i <= Pieces; ++i)
	{
		const double T = double(i) / Pieces, U = 1 - T;
		const FVector To = P[0] * (U * U * U) + P[1] * (3 * U * U * T) + P[2] * (3 * U * T * T) + P[3] * (T * T * T);
		FVector Normal;
		if (FMath::Abs((To - From).GetSafeNormal().Z) > 0.6) { return false; }
		if (!(InMouth(From) && InMouth(To)) && Sweep(From, To, Size, (To - From).GetSafeNormal(), Normal) < 1) { return false; }
		From = To;
	}
	for (int32 i = 0; i < 4; ++i) { V.Curve[i] = P[i]; }
	V.Done = V.WaitS = V.StuckS = 0;
	V.bGoesIn = false;
	V.ToLine = INDEX_NONE;
	V.Driver = ECabDriver::Local;
	V.Line = V.Next = INDEX_NONE;
	V.Last = FCabLaneWay();
	return true;
}

bool FCabTrafficModel::SpotAt(const FCabLedge& Ledge, const FVector& Going, const FVector& SizeM, FVector& OutPlace, FVector& OutWay) const
{
	constexpr double BesideM = 0.7, SillM = 0.2, OwnM = 11;
	OutPlace = Ledge.Place + Ledge.Out * (SizeM.Y / 2 + BesideM) + FVector(0, 0, SizeM.Z / 2 - SillM);
	OutWay = CabLane::Right(Ledge.Out);
	if (FVector::DotProduct(OutWay, Going) < 0) { OutWay = -OutWay; }
	return !All.ContainsByPredicate([&](const FCabTrafficVehicle& One) { return One.Driver == ECabDriver::Local && One.ToLine == INDEX_NONE && FVector::DistSquared(One.Done < 1 ? One.Curve[3] : One.Place, OutPlace) < OwnM * OwnM; });
}

bool FCabTrafficModel::GoToDoor(const FCabRouteNetwork& Network, FCabTrafficVehicle& V)
{
	constexpr double LeastM = 30;
	if (LedgesNear.Num() && Random.FRand() < Numbers.LocalToLedges)
	{
		// The first few that are ahead, beginning anywhere in the list
		const int32 First = Random.RandRange(0, LedgesNear.Num() - 1);
		int32 Tries = 3;
		for (int32 i = 0; i < LedgesNear.Num() && Tries > 0; ++i)
		{
			const FCabLedge& One = Ledges[LedgesNear[(First + i) % LedgesNear.Num()]];
			const FVector To = One.Place - V.Place;
			if (To.Size() > Numbers.LocalReachM || FVector::DotProduct(To, V.Way) < LeastM || FVector::DotProduct(To, One.Out) > -6) { continue; }
			FVector Place, Way;
			if (!SpotAt(One, To, Numbers.Kinds[V.Kind].SizeM, Place, Way)) { continue; }
			--Tries;
			if (GoTo(V, Place, Way)) { return true; }
		}
	}
	const double Turn = FMath::Atan2(V.Way.Y, V.Way.X) + FMath::DegreesToRadians(Random.FRandRange(-80.f, 80.f));
	FVector Place, Way;
	return FindDoor(Network, V.Place, FVector(FMath::Cos(Turn), FMath::Sin(Turn), Random.FRandRange(-0.3f, 0.3f)).GetSafeNormal(), Numbers.Kinds[V.Kind].SizeM, Place, Way) && GoTo(V, Place, Way);
}

bool FCabTrafficModel::GoIn(FCabTrafficVehicle& V)
{
	constexpr double LeastM = 35;
	// The first that is ahead and not across the other lanes, beginning anywhere in the list
	const int32 First = MouthsNear.IsEmpty() ? 0 : Random.RandRange(0, MouthsNear.Num() - 1);
	for (int32 i = 0; i < MouthsNear.Num(); ++i)
	{
		const FCabMouth& One = Mouths[MouthsNear[(First + i) % MouthsNear.Num()]];
		const FVector To = One.Place - V.Place;
		const double Ahead = FVector::DotProduct(To, V.Way), Aside = FVector::DotProduct(To, CabLane::Right(V.Way));
		if (Ahead < LeastM || Aside < 10 || To.Size() > Numbers.LocalReachM || FVector::DotProduct(To, One.Out) > -LeastM / 2) { continue; }
		// In on the right, like everybody
		if (!GoTo(V, One.Place - One.Out * Numbers.InsideM + CabLane::Right(-One.Out) * Numbers.MouthWideM / 4, -One.Out, &One.Place)) { continue; }
		V.bGoesIn = true;
		return true;
	}
	return false;
}

void FCabTrafficModel::ComeOut(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, int32 Have, double Seconds)
{
	MouthsS -= Seconds;
	if (MouthsS <= 0)
	{
		MouthsS = 1;
		MouthsNear.Reset();
		LedgesNear.Reset();
		for (int32 i = 0; i < Ledges.Num(); ++i) { if (NearestPlayer(Watchers, Ledges[i].Place) < Numbers.LocalWithinM) { LedgesNear.Add(i); } }
		for (int32 i = 0; i < Mouths.Num(); ++i) { if (NearestPlayer(Watchers, Mouths[i].Place) < Numbers.LocalWithinM) { MouthsNear.Add(i); } }
	}
	for (const int32 i : MouthsNear)
	{
		if (Have >= Numbers.MostLocal) { return; }
		if (Random.FRand() >= Seconds / FMath::Max(0.1, Numbers.MouthEveryS)) { continue; }
		const FCabMouth& Its = Mouths[i];
		const FString Layer = Network.LayerAt(Its.Place.Z);
		const int32 Kind = KindFor(Layer);
		if (Kind == INDEX_NONE || Numbers.Kinds[Kind].SizeM.X > Numbers.LocalLongestM) { continue; }
		FCabTrafficVehicle One;
		One.Place = Its.Place - Its.Out * Numbers.InsideM + CabLane::Right(Its.Out) * Numbers.MouthWideM / 4;
		if (All.ContainsByPredicate([&](const FCabTrafficVehicle& Other) { return FVector::DistSquared(Other.Place, One.Place) < 15 * 15; })) { continue; }
		One.Kind = Kind;
		One.Way = Its.Out;
		One.Heading = Its.Yaw;
		One.Pace = 1 + Random.FRandRange(-1.f, 1.f) * Numbers.SpeedSpread * 2;
		if (!GoToLane(Network, One, &Its.Place)) { continue; }
		One.Id = ++LastId;
		One.SpeedMs = 5;
		One.Home = PlaceIn(Network, Kind, { { Layer, 1.0 } });
		All.Add(One);
		++Have;
	}
}

bool FCabTrafficModel::GoToLane(const FCabRouteNetwork& Network, FCabTrafficVehicle& V, const FVector* Mouth)
{
	const FCabLaneSpot Near = Network.Nearest(V.Place, [&](int32 One) { const FCabRouteLine& Line = Network.Lines()[One]; return Line.IsRoad() && Network.IsOpen(One) && !Line.bOneWay && Line.SpeedMs > 0 && Belongs(V.Kind, Line.Layer); }, Numbers.LocalReachM);
	if (!Near.IsSet()) { return false; }
	const FCabRouteLine& Line = Network.Lines()[Near.Line];
	FVector Way;
	Line.Path.At(Near.AlongM, &Way);
	// Out of a garage into the lane on this side, and otherwise the way that it already flies
	const bool bForwards = Mouth ? FVector::DotProduct(V.Place - Line.Path.At(Near.AlongM), CabLane::Right(Way)) >= 0 : FVector::DotProduct(Way, V.Way) >= 0;
	const double Length = Line.Path.LengthM(), Along = (bForwards ? Near.AlongM : Length - Near.AlongM) + Near.AwayM * 0.8 + 20;
	if (Along < 100 || Along > Length - 100) { return false; } // Not among those who turn
	const int32 Row = Line.Rows - 1;
	const FVector Place = Spot(Network, Near.Line, bForwards, Along, Way) + CabLane::Right(Way) * Line.RowAside(Row);
	if (!GoTo(V, Place, Way, Mouth)) { return false; }
	V.ToLine = Near.Line;
	V.bToForwards = bForwards;
	V.ToAlongM = Along;
	V.Row = Row;
	return true;
}

void FCabTrafficModel::StepLocals(const FCabRouteNetwork& Network, const TArray<FCabTrafficWatcher>& Watchers, double Seconds)
{
	if (!Sweep || Numbers.MostLocal <= 0) { return; }
	constexpr double SeenM = 350;
	constexpr int32 Leavers = 12;
	FillS = FMath::Max(0.0, FillS - Seconds);
	TArray<int32> Players;
	for (int32 i = 0; i < Watchers.Num(); ++i) { if (Watchers[i].bPlayer) { Players.Add(i); } }
	int32 Have = 0;
	for (const FCabTrafficVehicle& One : All) { Have += One.Driver == ECabDriver::Local; }
	ComeOut(Network, Watchers, Have, Seconds);
	// With garages around, few stop outside at a door
	const int32 MostDoors = MouthsNear.Num() > 8 ? Numbers.MostLocal / 3 : Numbers.MostLocal;
	for (int32 Try = 0; Try < (FillS > 0 ? 12 : 2) && Have < MostDoors; ++Try)
	{
		const FVector& Me = Watchers[Players[Random.RandRange(0, Players.Num() - 1)]].Place;
		const double Turn = Random.FRandRange(0.f, UE_TWO_PI), Far = Numbers.LocalWithinM * FMath::Sqrt(Random.FRandRange(0.02f, 1.f));
		const FVector From = Me + FVector(FMath::Cos(Turn) * Far, FMath::Sin(Turn) * Far, Random.FRandRange(-1.f, 1.f) * Numbers.LocalHeightM);
		const FString Layer = Network.LayerAt(From.Z);
		if (Random.FRand() >= Numbers.LocalOf.FindRef(Layer)) { continue; }
		const int32 Kind = KindFor(Layer);
		if (Kind == INDEX_NONE || Numbers.Kinds[Kind].SizeM.X > Numbers.LocalLongestM) { continue; }
		const double Looks = Random.FRandRange(0.f, UE_TWO_PI);
		FCabTrafficVehicle One;
		const FVector Looking(FMath::Cos(Looks), FMath::Sin(Looks), 0);
		if (LedgesNear.Num() && Random.FRand() < Numbers.LocalToLedges)
		{
			const FCabLedge& Its = Ledges[LedgesNear[Random.RandRange(0, LedgesNear.Num() - 1)]];
			if (Network.LayerAt(Its.Place.Z) != Layer || !SpotAt(Its, Looking, Numbers.Kinds[Kind].SizeM, One.Place, One.Way)) { continue; }
		}
		else if (!FindDoor(Network, From, Looking, Numbers.Kinds[Kind].SizeM, One.Place, One.Way)) { continue; }
		const double Away = NearestPlayer(Watchers, One.Place);
		if (Away < 40) { continue; }
		// Nobody sees it come out of nothing
		FVector Normal;
		if (FillS <= 0 && Away < SeenM && Players.ContainsByPredicate([&](int32 i) { const FVector To = One.Place - Watchers[i].Place; return To.Size() < SeenM && Sweep(Watchers[i].Place, One.Place, FVector(0.3), To.GetSafeNormal(), Normal) >= 1; })) { continue; }
		if (All.ContainsByPredicate([&](const FCabTrafficVehicle& Other) { return FVector::DistSquared(Other.Place, One.Place) < 100; })) { continue; }
		One.Id = ++LastId;
		One.Kind = Kind;
		One.Driver = ECabDriver::Local;
		One.Pace = 1 + Random.FRandRange(-1.f, 1.f) * Numbers.SpeedSpread * 2;
		One.Heading = FMath::RadiansToDegrees(FMath::Atan2(One.Way.Y, One.Way.X));
		One.Home = PlaceIn(Network, Kind, { { Layer, 1.0 } });
		One.WaitS = Random.FRandRange(0.f, float(Numbers.LocalWaitsS[1])) * (FillS > 0 ? 0.4 : 1);
		One.Done = 1;
		All.Add(One);
		++Have;
	}
	// Somebody who is nearly home leaves the lane
	LeaveS -= Seconds;
	if (LeaveS > 0 || Have >= Numbers.MostLocal * 1.3 || All.IsEmpty()) { return; }
	LeaveS = Numbers.LocalLeavesEveryS;
	for (int32 Try = 0; Try < Leavers; ++Try)
	{
		FCabTrafficVehicle& V = All[Random.RandRange(0, All.Num() - 1)];
		if (V.Driver != ECabDriver::Flying || V.AwayM > Numbers.LocalWithinM || Numbers.Kinds[V.Kind].SizeM.X > Numbers.LocalLongestM || FMath::Abs(V.Way.Z) > 0.4 || Network.Lines()[V.Line].bOneWay) { continue; }
		if ((Random.FRand() < Numbers.GoesIn && GoIn(V)) || GoToDoor(Network, V)) { V.Purpose = ECabTrip::Home; break; }
	}
}

void FCabTrafficModel::StepLocal(const FCabRouteNetwork& Network, FCabTrafficVehicle& V, const TArray<FCabTrafficWatcher>& Watchers, double Seconds)
{
	constexpr double SlowMs2 = 4;
	const FVector Size = Numbers.Kinds[V.Kind].SizeM;
	if (V.Done >= 1)
	{
		V.SpeedMs = 0;
		V.WaitS -= Seconds;
		if (V.WaitS > 0) { return; }
		V.WaitS = Random.FRandRange(0.3f, 1.5f); // Until the next try
		if (Sweep && !(Random.FRand() < Numbers.LocalJoins && GoToLane(Network, V))) { GoToDoor(Network, V); }
		return;
	}
	const double LeftM = FVector::Dist(V.Place, V.Curve[3]);
	double Want = Numbers.LocalMs * V.Pace;
	auto StopIn = [&](double Metres) { Want = FMath::Min(Want, FMath::Sqrt(2 * SlowMs2 * FMath::Max(0.0, Metres))); };
	if (V.ToLine == INDEX_NONE) { StopIn(LeftM + (V.bGoesIn ? 8 : 0.3)); }
	else if (LeftM < 70)
	{
		// Waits beside the lane until there is a gap
		const int32 Key = LaneKey(Network, V.ToLine, V.bToForwards, V.Row);
		const bool bFull = All.ContainsByPredicate([&](const FCabTrafficVehicle& One) { return One.Line != INDEX_NONE && LaneKey(Network, One.Line, One.bForwards, One.Row) == Key && One.AlongM > V.ToAlongM - 45 && One.AlongM < V.ToAlongM + 15; });
		if (bFull) { StopIn(LeftM - 14); }
	}
	auto Mind = [&](const FVector& Place, const FVector& ItsSize, double Spare)
	{
		const FVector To = Place - V.Place;
		const double Along = FVector::DotProduct(To, V.Way), Side = (To - V.Way * Along).Size();
		if (Along > 0 && Along < V.SpeedMs * 2.5 + 20 && Side < (Size.Y + ItsSize.GetMax()) / 2 + 1) { StopIn(Along - (Size.X + ItsSize.GetMax()) / 2 - Spare); }
	};
	if (V.bNear)
	{
		for (const FCabTrafficWatcher& One : Watchers) { Mind(One.Place, One.SizeM, 5); }
		// Two who wait for each other would wait for ever
		if (V.StuckS < 3) { for (const FCabTrafficVehicle& One : All) { if (One.Id != V.Id && FVector::DistSquared(One.Place, V.Place) < 45 * 45) { Mind(One.Place, Numbers.Kinds[One.Kind].SizeM, 2); } } }
	}
	V.SpeedMs = V.SpeedMs < Want ? FMath::Min(Want, V.SpeedMs + SlowMs2 * Seconds) : FMath::Max(Want, V.SpeedMs - BrakeMs2 * Seconds);
	V.StuckS = V.SpeedMs < 0.5 ? V.StuckS + Seconds : FMath::Max(0.0, V.StuckS - Seconds * 0.5);
	const FVector* P = V.Curve;
	const double T = V.Done, U = 1 - T;
	const FVector Slope = (P[1] - P[0]) * (3 * U * U) + (P[2] - P[1]) * (6 * U * T) + (P[3] - P[2]) * (3 * T * T);
	V.Done = FMath::Min(1.0, V.Done + V.SpeedMs * Seconds / FMath::Max(4.0, Slope.Size()));
	const double Q = V.Done, W = 1 - Q;
	V.Place = P[0] * (W * W * W) + P[1] * (3 * W * W * Q) + P[2] * (3 * W * Q * Q) + P[3] * (Q * Q * Q);
	V.Way = Slope.GetSafeNormal(UE_SMALL_NUMBER, V.Way);
	V.Heading = FMath::RadiansToDegrees(FMath::Atan2(V.Way.Y, V.Way.X));
	if (LeftM < 0.4 && V.ToLine == INDEX_NONE) { V.Done = 1; }
	if (V.Done < 1) { return; }
	if (V.bGoesIn)
	{
		V.bGone = true;
		return;
	}
	if (V.ToLine == INDEX_NONE)
	{
		V.WaitS = Random.FRandRange(float(Numbers.LocalWaitsS[0]), float(Numbers.LocalWaitsS[1]));
		return;
	}
	// Off to work, or out
	V.Driver = ECabDriver::Flying;
	V.StateS = 0;
	V.Line = V.ToLine;
	V.bForwards = V.bToForwards;
	V.AlongM = V.ToAlongM;
	V.ToLine = INDEX_NONE;
	V.Aside = Network.Lines()[V.Line].RowAside(V.Row);
	V.Purpose = ECabTrip::Home;
	NewGoal(Network, V);
	ChooseNext(Network, V);
}
