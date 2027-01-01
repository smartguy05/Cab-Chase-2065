#include "CabHeat.h"

#include "CabContent.h"

bool FCabHeatNumbers::Read(const FCabContent& Content, FStringView Difficulty, FCabHeatNumbers& Out, FString& OutProblem)
{
	FCabHeatNumbers T;
	TArray<FString> Missing;
	auto G = [&](const FString& Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	T.Levels = Content.TuningList(TEXT("heat.levels"));
	T.SearchS = Content.TuningList(TEXT("escape.search_s"));
	if (T.Levels.Num() != 5) { Missing.Add(TEXT("heat.levels")); }
	if (T.SearchS.Num() != 5) { Missing.Add(TEXT("escape.search_s")); }
	for (const TCHAR* Kind : { TEXT("leave_lane"), TEXT("speeding_per_s"), TEXT("no_lights_per_s"), TEXT("against_traffic_per_s"), TEXT("hit_vehicle"), TEXT("hit_property"), TEXT("restricted_airspace"), TEXT("ignore_stop"), TEXT("hit_police") })
	{
		T.Offences.Add(Kind, G(FString(TEXT("heat.offences.")) + Kind));
	}
	T.CrashLeast = G(TEXT("heat.police_crash.least"));
	T.CrashHardFromKmh = G(TEXT("heat.police_crash.hard_from_kmh"));
	T.CrashHardLeast = G(TEXT("heat.police_crash.hard_least"));
	T.CrashId = G(TEXT("heat.police_crash.id"));
	T.FallsPerS = G(TEXT("heat.falls_per_s"));
	T.PressureHeat = G(TEXT("heat.pressure.heat"));
	T.PressureEveryS = G(TEXT("heat.pressure.every_s"));
	T.SameObjectS = G(TEXT("heat.same_object_s"));
	T.FlaggedAt = G(TEXT("id.flagged_at"));
	T.MadeAt = G(TEXT("id.made_at"));
	T.MadeMinHeat = G(TEXT("id.made_min_heat"));
	T.CheckWaitS = G(TEXT("id.check.wait_s"));
	T.CheckId = G(TEXT("id.check.id"));
	T.LeftAloneS = G(TEXT("id.check.left_alone_s"));
	T.CheckAnswerS = G(TEXT("id.check.answer_s"));
	T.UnseenS = G(TEXT("escape.unseen_s"));
	T.HidingSpeed = G(TEXT("escape.hiding_speed"));
	T.BoxedKmh = G(TEXT("escape.boxed.below_kmh"));
	T.BoxedM = G(TEXT("escape.boxed.within_m"));
	T.BoxedS = G(FString::Printf(TEXT("difficulty.%s.boxed_s"), *FString(Difficulty)));
	T.BoxedEmpties = G(TEXT("escape.boxed.empties_x"));
	T.Gain = G(FString::Printf(TEXT("difficulty.%s.gain"), *FString(Difficulty)));
	T.SearchTimes = G(FString::Printf(TEXT("difficulty.%s.search"), *FString(Difficulty)));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

int32 FCabHeat::Level() const
{
	int32 Out = 0;
	for (const double From : Numbers.Levels) { Out += HeatNow >= From; }
	return Out;
}

bool FCabHeat::Offence(FName Kind, double Seconds, uint32 Object)
{
	const double* Costs = Numbers.Offences.Find(Kind);
	// The Heat stands still during a search, and nobody counts after the end
	if (!Costs || Now == ECabHunt::Search || Now == ECabHunt::Caught) { return false; }
	if (Object != 0)
	{
		double& Last = LastHit.FindOrAdd(Object, -1e9);
		const bool bAgain = Clock - Last < Numbers.SameObjectS;
		Last = Clock;
		if (bAgain) { return false; }
	}
	HeatNow = FMath::Clamp(HeatNow + *Costs * (Kind.ToString().EndsWith(TEXT("_per_s")) ? Seconds : 1) * Numbers.Gain, 0.0, 100.0);
	return true;
}

void FCabHeat::HitPolice(double IntoKmh, uint32 Object)
{
	if (!Offence("hit_police", 0, Object)) { return; }
	HeatNow = FMath::Max(HeatNow, IntoKmh >= Numbers.CrashHardFromKmh ? Numbers.CrashHardLeast : Numbers.CrashLeast);
	AddId(Numbers.CrashId);
}

void FCabHeat::AddId(double Amount)
{
	if (!bTracksId) { return; }
	SetId(IdNow + (Amount > 0 ? Amount * Numbers.Gain : Amount));
}

void FCabHeat::SetHeat(double To) { HeatNow = FMath::Clamp(To, 0.0, 100.0); }

void FCabHeat::SetId(double To)
{
	IdNow = FMath::Clamp(To, 0.0, 100.0);
	if (IdNow < Numbers.FlaggedAt)
	{
		// Nobody asks a cab to stop for a face that no longer fits
		if (bFlagged) { CheckLeftS = CheckedS = 0; }
		bFlagged = false;
	}
	else if (!bFlagged)
	{
		bFlagged = true;
		if (Now == ECabHunt::None && AloneS <= 0 && IdNow < Numbers.MadeAt)
		{
			CheckLeftS = Numbers.CheckAnswerS;
			CheckedS = 0;
			Waiting.Add("flagged");
		}
	}
	if (IdNow >= Numbers.MadeAt && !bMade)
	{
		bMade = true;
		CheckLeftS = 0;
		if (Now == ECabHunt::None || Now == ECabHunt::Pursuit) { HeatNow = FMath::Max(HeatNow, Numbers.MadeMinHeat); }
		Waiting.Add("made");
	}
	else if (IdNow < Numbers.MadeAt) { bMade = false; }
}

void FCabHeat::Unload()
{
	bTracksId = bMade = bFlagged = false;
	IdNow = CheckLeftS = CheckedS = 0;
}

void FCabHeat::Clear()
{
	HeatNow = IdNow = 0;
	Now = ECabHunt::None;
	bMade = bFlagged = false;
	Unseen = SearchLeft = SearchAll = Pressure = Boxed = CheckLeftS = CheckedS = AloneS = 0;
	SaidLevel = 0;
	LastHit.Reset();
	Waiting.Reset();
}

void FCabHeat::Step(const FCabHeatStep& Seen, double Seconds, TArray<FName>& Events)
{
	Clock += Seconds;
	AloneS = FMath::Max(0.0, AloneS - Seconds);
	Events.Append(Waiting);
	Waiting.Reset();
	if (Now == ECabHunt::Caught) { return; }

	// A check: stop and wait, or run
	bCheckWaits = CheckLeftS > 0 && Seen.bCarried && Seen.Kmh >= Numbers.BoxedKmh;
	if (bCheckWaits) { CheckLeftS = Numbers.CheckAnswerS; }
	else if (CheckLeftS > 0)
	{
		if (Seen.Kmh < Numbers.BoxedKmh)
		{
			CheckedS += Seconds;
			if (CheckedS >= Numbers.CheckWaitS)
			{
				CheckLeftS = 0;
				AloneS = Numbers.LeftAloneS;
				AddId(Numbers.CheckId);
				if (!bMade) { Events.Add("let_go"); }
			}
		}
		else
		{
			CheckLeftS -= Seconds;
			if (CheckLeftS <= 0)
			{
				CheckLeftS = 0;
				Offence("ignore_stop");
				if (Now == ECabHunt::None)
				{
					Now = ECabHunt::Pursuit;
					Unseen = Pressure = 0;
				}
				Events.Add("ran");
				Events.Add("pursuit");
			}
		}
	}

	switch (Now)
	{
	case ECabHunt::None:
		if (bMade && Seen.bSeen) { HeatNow = FMath::Max(HeatNow, Numbers.MadeMinHeat); }
		if (Level() >= 2)
		{
			Now = ECabHunt::Pursuit;
			Unseen = Pressure = 0;
			CheckLeftS = 0;
			Events.Add("pursuit");
		}
		else if (HeatNow > 0 && (Seen.bLawful || !Seen.bSeen))
		{
			HeatNow = FMath::Max(0.0, HeatNow - Numbers.FallsPerS * Seconds);
		}
		break;

	case ECabHunt::Pursuit:
		if (Seen.bSeen)
		{
			Unseen = 0;
			Pressure += Seconds;
			if (Pressure >= Numbers.PressureEveryS)
			{
				Pressure -= Numbers.PressureEveryS;
				HeatNow = FMath::Min(100.0, HeatNow + Numbers.PressureHeat);
			}
		}
		else
		{
			Unseen += Seconds;
			if (Unseen >= Numbers.UnseenS)
			{
				Now = ECabHunt::Search;
				SearchAll = SearchLeft = Numbers.SearchS[FMath::Clamp(Level(), 1, 5) - 1] * Numbers.SearchTimes;
				Events.Add("search");
			}
		}
		break;

	case ECabHunt::Search:
		if (Seen.bSeen)
		{
			Now = ECabHunt::Pursuit;
			Unseen = Pressure = 0;
			Events.Add("spotted");
			break;
		}
		SearchLeft -= Seen.bAwaited ? 0 : Seconds * (Seen.bHidden ? Numbers.HidingSpeed : 1);
		if (SearchLeft <= 0)
		{
			Now = ECabHunt::None;
			HeatNow = SearchLeft = 0;
			Events.Add("escaped");
		}
		break;

	default: break;
	}

	if (Now == ECabHunt::Pursuit && Seen.bBoxed) { Boxed += Seconds / Numbers.BoxedS; }
	else { Boxed -= Seconds * Numbers.BoxedEmpties / Numbers.BoxedS; }
	Boxed = FMath::Clamp(Boxed, 0.0, 1.0);
	if (Boxed >= 1)
	{
		Now = ECabHunt::Caught;
		Events.Add("caught");
		return;
	}

	const int32 Is = Level();
	if (Is > SaidLevel) { Events.Add(FName(*FString::Printf(TEXT("level_%d"), Is))); }
	else if (Is == 0 && SaidLevel > 0) { Events.Add("calm"); }
	SaidLevel = Is;
}
