#include "CabDamageModel.h"

#include "CabContent.h"

const TCHAR* CabDamage::Name(ECabArea Area)
{
	static const TCHAR* const Names[] = { TEXT("front"), TEXT("rear"), TEXT("left"), TEXT("right"), TEXT("roof"), TEXT("underside") };
	return Area < ECabArea::Count ? Names[(int32)Area] : TEXT("");
}

ECabArea CabDamage::AreaFor(const FVector& D)
{
	const FVector A = D.GetAbs();
	if (A.Z > A.X && A.Z > A.Y) { return D.Z > 0 ? ECabArea::Roof : ECabArea::Underside; }
	if (A.Y > A.X) { return D.Y > 0 ? ECabArea::Right : ECabArea::Left; }
	return D.X >= 0 ? ECabArea::Front : ECabArea::Rear;
}

bool FCabDamageNumbers::Read(const FCabContent& Content, FStringView CabId, FStringView Difficulty, FCabDamageNumbers& Out, FString& OutProblem)
{
	const FCabCab* Cab = Content.Cab(CabId);
	if (!Cab)
	{
		OutProblem = FString::Printf(TEXT("There is no cab called %s."), *FString(CabId));
		return false;
	}
	return Read(Content, *Cab, Difficulty, Out, OutProblem);
}

bool FCabDamageNumbers::Read(const FCabContent& Content, const FCabCab& Cab, FStringView Difficulty, FCabDamageNumbers& Out, FString& OutProblem)
{
	TArray<FString> Missing;
	auto Number = [&](const FString& Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	auto List = [&](const TSharedPtr<FJsonObject>& From, const TCHAR* Field) -> TArray<double>
	{
		TArray<double> Found;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (From && From->TryGetArrayField(Field, Values)) { for (const TSharedPtr<FJsonValue>& One : *Values) { Found.Add(One->AsNumber()); } }
		return Found;
	};
	auto Objects = [&](const TCHAR* Path)
	{
		TArray<TSharedPtr<FJsonObject>> Found;
		const TSharedPtr<FJsonValue> Value = Content.Value(TEXT("tuning"), Path);
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Value && Value->TryGetArray(Values))
		{
			for (const TSharedPtr<FJsonValue>& One : *Values)
			{
				const TSharedPtr<FJsonObject>* Object = nullptr;
				if (One->TryGetObject(Object)) { Found.Add(*Object); }
			}
		}
		if (Found.IsEmpty()) { Missing.Add(Path); }
		return Found;
	};

	FCabDamageNumbers T;
	const double FullAt = Number(TEXT("damage.full_at_kmh"));
	double From = 0;
	for (const TSharedPtr<FJsonObject>& One : Objects(TEXT("damage.bands")))
	{
		FBand Band;
		const TArray<double> Percent = List(One, TEXT("percent"));
		if (Percent.Num() != 2) { Missing.Add(TEXT("damage.bands percent")); break; }
		Band.FromKmh = From;
		if (!One->TryGetNumberField(TEXT("below_kmh"), Band.ToKmh)) { Band.ToKmh = FullAt; } // The last band has no end
		Band.FromPercent = Percent[0];
		Band.ToPercent = Percent[1];
		From = Band.ToKmh;
		T.Bands.Add(Band);
	}
	T.CapPercent = Number(TEXT("damage.cap"));
	T.SameCrashS = Number(TEXT("damage.same_crash_s"));
	T.GivesWay = Number(TEXT("damage.vehicle_share"));
	T.ScrapePerS = Number(TEXT("damage.scrape_per_s"));
	T.ScrapeFromKmh = T.Bands.Num() ? T.Bands[0].ToKmh : 0;
	T.WreckedS = Number(TEXT("damage.wrecked_s"));
	T.BackS = Number(TEXT("damage.back_s"));
	T.BackRoomM = Number(TEXT("damage.back_room_m"));
	T.Taken = FMath::Max(0.0, Number(TEXT("flight.damage_multiplier.base")) + Number(TEXT("flight.damage_multiplier.per_toughness")) * Cab.Toughness)
		* Number(FString::Printf(TEXT("difficulty.%s.damage"), *FString(Difficulty)));
	for (const TSharedPtr<FJsonObject>& One : Objects(TEXT("damage.stages")))
	{
		FCabDamageStage Stage;
		double Low = 0;
		if (!One->TryGetNumberField(TEXT("from_health"), Stage.FromHealth) || !One->TryGetNumberField(TEXT("low_profile"), Low)
			|| !One->TryGetNumberField(TEXT("boost_refill_multiplier"), Stage.BoostRefillTimes) || !One->TryGetNumberField(TEXT("pull_deg_per_s"), Stage.PullDegS))
		{
			Missing.Add(TEXT("a number in damage.stages"));
			break;
		}
		Stage.LowProfile = FMath::RoundToInt(Low);
		T.Stages.Add(Stage);
	}
	auto Shape = [&](const TCHAR* Name, const TCHAR* Field, bool bSidesOnly)
	{
		const TArray<double> Range = Content.TuningList(FString(TEXT("damage.shapes.")) + Field);
		if (Range.Num() != 2) { Missing.Add(FString(TEXT("damage.shapes.")) + Field); return; }
		T.Shapes.Add({ Name, Range[0], Range[1], bSidesOnly });
	};
	Shape(TEXT("Scuff"), TEXT("scuff"), false);
	Shape(TEXT("Dent"), TEXT("dent"), false);
	Shape(TEXT("LooseDoor"), TEXT("loose_door"), true);
	Shape(TEXT("Breach"), TEXT("breach"), false);
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

double FCabDamageNumbers::Percent(double IntoKmh) const
{
	for (const FBand& Band : Bands)
	{
		if (IntoKmh >= Band.ToKmh) { continue; }
		const double Along = FMath::Clamp((IntoKmh - Band.FromKmh) / FMath::Max(0.001, Band.ToKmh - Band.FromKmh), 0.0, 1.0);
		return FMath::Min(CapPercent, FMath::Lerp(Band.FromPercent, Band.ToPercent, Along));
	}
	return CapPercent;
}

const FCabDamageStage& FCabDamageModel::Stage() const
{
	static const FCabDamageStage None;
	for (const FCabDamageStage& One : Tuned.Stages) { if (HealthNow >= One.FromHealth) { return One; } }
	return Tuned.Stages.Num() ? Tuned.Stages.Last() : None;
}

double FCabDamageModel::Pull() const
{
	return At(ECabArea::Left) > At(ECabArea::Right) ? -Stage().PullDegS : Stage().PullDegS;
}

void FCabDamageModel::Pass(double Seconds)
{
	CrashLeftS = FMath::Max(0.0, CrashLeftS - Seconds);
	UnhurtS += Seconds;
	if (UnhurtS >= ShieldBackS) { ShieldNow = ShieldMost; }
}

void FCabDamageModel::SetShield(double Most, double Takes, double BackS)
{
	if (ShieldMost == Most && ShieldTakes == Takes && ShieldBackS == BackS) { return; }
	ShieldMost = ShieldNow = Most;
	ShieldTakes = FMath::Clamp(Takes, 0.0, 1.0);
	ShieldBackS = BackS;
}

// What is left of a hit for the cab.
double FCabDamageModel::Shielded(double Percent)
{
	if (Percent <= 0) { return Percent; }
	UnhurtS = 0;
	const double Its = FMath::Min(Percent * ShieldTakes, ShieldNow);
	ShieldNow -= Its;
	return Percent - Its;
}

double FCabDamageModel::Crash(double IntoKmh, ECabArea Area, bool bGivesWay)
{
	// The time runs from the first hit, so a cab that stays wedged does not get the rest for nothing
	if (!IsCrashing())
	{
		CrashLeftS = Tuned.SameCrashS;
		CrashCost = 0;
	}
	const double More = FMath::Max(0.0, Tuned.Percent(IntoKmh) * (bGivesWay ? Tuned.GivesWay : 1) - CrashCost);
	CrashCost += More;
	return Take(Shielded(More * Tuned.Taken), Area);
}

double FCabDamageModel::Scrape(double Seconds, double AlongKmh, ECabArea Area)
{
	return AlongKmh < Tuned.ScrapeFromKmh ? 0 : Take(Shielded(Tuned.ScrapePerS * Seconds * Tuned.Taken), Area);
}

double FCabDamageModel::Take(double Percent, ECabArea Area)
{
	const double Lost = FMath::Clamp(Percent, 0.0, HealthNow);
	if (Area < ECabArea::Count) { Hurt[(int32)Area] += Lost; }
	HealthNow -= Lost;
	if (HealthNow < 1e-6) { HealthNow = 0; }
	return Lost;
}

void FCabDamageModel::RepairTo(double Health)
{
	const double To = FMath::Clamp(Health, 0.0, 100.0);
	if (To <= HealthNow) { return; }
	const double Left = (100 - To) / (100 - HealthNow);
	for (double& One : Hurt) { One *= Left; }
	HealthNow = To;
}

void FCabDamageModel::ForEachShape(TFunctionRef<void(FName, double)> Do) const
{
	for (int32 i = 0; i < CabDamage::Areas; ++i)
	{
		const ECabArea Area = (ECabArea)i;
		for (const FCabDamageNumbers::FShape& One : Tuned.Shapes)
		{
			if (One.bSidesOnly && Area != ECabArea::Left && Area != ECabArea::Right) { continue; }
			const double Weight = FMath::Clamp((Hurt[i] - One.From) / FMath::Max(0.001, One.Full - One.From), 0.0, 1.0);
			Do(FName(*FString::Printf(TEXT("%s_%s"), CabDamage::Name(Area), One.Name)), Weight);
		}
	}
}
