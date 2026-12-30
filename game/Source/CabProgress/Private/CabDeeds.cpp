#include "CabDeeds.h"

#include "CabContent.h"
#include "CabProgress.h"

bool FCabDeeds::Read(const FCabContent& Content, FCabDeeds& Out, FString& OutProblem)
{
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const FString Path = FString(TEXT("achievements.")) + Name;
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	FCabDeeds T;
	T.NearMissesInJob = G(TEXT("near_misses_in_job"));
	T.CleanInARow = G(TEXT("clean_jobs_in_a_row"));
	T.EscapeLevel = G(TEXT("escape_from_level"));
	T.AgainstForS = G(TEXT("against_traffic_s"));
	T.HealthBelow = G(TEXT("rust_bucket_below"));
	T.CheckId = G(TEXT("check_passed_at_id"));
	T.CooledToId = G(TEXT("cooled_below_id"));
	T.StandsBelowKmh = G(TEXT("stands_below_kmh"));
	for (const FCabItem* One : Content.All(TEXT("map/places/places"))) { if (One->Text(TEXT("kind")) == TEXT("hiding")) { T.Hides.Add(One->Text(TEXT("hiding"))); } }
	const TSharedPtr<FJsonValue> Sets = Content.Value(TEXT("tuning"), TEXT("achievements.sets"));
	const TSharedPtr<FJsonObject>* Each = nullptr;
	if (Sets && Sets->TryGetObject(Each)) { for (const auto& One : (*Each)->Values) { T.EarnedBySet.Add(FString(One.Key), One.Value->AsString()); } }
	else { Missing.Add(TEXT("achievements.sets")); }
	for (const FCabItem* One : Content.All(TEXT("map/places/places"))) { if (One->Text(TEXT("kind")) == TEXT("hidden")) { T.SetOfThing.Add(One->Id, One->Text(TEXT("set"))); } }
	for (const FCabItem* One : Content.All(TEXT("map/districts/districts"))) { T.AllDistricts.Add(One->Id); }
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

void FCabDeeds::Earn(const TCHAR* Id, FCabProgress& Me, TArray<FString>& Earned)
{
	if (Me.Achievements.Contains(Id)) { return; }
	Me.Achievements.Add(Id);
	Earned.Add(Id);
}

int32 FCabDeeds::InSet(const FString& Set) const
{
	int32 Count = 0;
	for (const TPair<FString, FString>& One : SetOfThing) { Count += One.Value == Set; }
	return Count;
}

int32 FCabDeeds::FoundIn(const FString& Set, const FCabProgress& Me) const
{
	int32 Count = 0;
	for (const FString& One : Me.HiddenFound) { Count += SetOf(One) == Set; }
	return Count;
}

bool FCabDeeds::Find(const FString& Thing, FCabProgress& Me, TArray<FString>& Earned) const
{
	const FString Set = SetOf(Thing);
	if (Set.IsEmpty() || Me.HiddenFound.Contains(Thing)) { return false; }
	Me.HiddenFound.Add(Thing);
	const FString* Deed = EarnedBySet.Find(Set);
	if (Deed && FoundIn(Set, Me) >= InSet(Set)) { Earn(**Deed, Me, Earned); }
	return true;
}

void FCabDeeds::Begin()
{
	bRiding = true;
	bHot = bWasMade = false;
	Misses = 0;
}

void FCabDeeds::Step(const FCabDeedStep& Seen, double Seconds, FCabProgress& Me, TArray<FString>& Earned)
{
	if (bRiding)
	{
		bHot |= Seen.HeatLevel >= 1;
		bWasMade |= Seen.bMade;
		Misses += Seen.NearMisses;
		if (Misses >= NearMissesInJob) { Earn(TEXT("threading_it"), Me, Earned); }
		if (bWasMade && Seen.Id < CooledToId) { Earn(TEXT("new_coat"), Me, Earned); }
	}
	if (Seen.bLetGo && Seen.Id >= CheckId) { Earn(TEXT("nothing_to_see_here"), Me, Earned); }

	// The Heat is gone in the moment of the escape
	if (Seen.bEscaped && WorstLevel >= EscapeLevel) { Earn(TEXT("everything_theyve_got"), Me, Earned); }
	WorstLevel = Seen.bHunted && !Seen.bEscaped ? FMath::Max(WorstLevel, Seen.HeatLevel) : 0;

	// A moment at a junction does not end it
	SinceAgainstS = Seen.bAgainst ? 0 : SinceAgainstS + Seconds;
	AgainstS = Seen.bCrashed || SinceAgainstS > 2 ? 0 : AgainstS + (Seen.bAgainst ? Seconds : 0);
	if (AgainstS >= AgainstForS) { Earn(TEXT("wrong_way"), Me, Earned); }

	bFromHalo = Seen.Kmh >= StandsBelowKmh && (bFromHalo || Seen.Layer == TEXT("halo"));
	if (bFromHalo && Seen.Layer == TEXT("sump")) { Earn(TEXT("long_way_down"), Me, Earned); }

	auto Collect = [&](const FString& New, const TSet<FString>& All, TArray<FString>& Mine, const TCHAR* Id)
	{
		if (!All.Contains(New) || Mine.Contains(New)) { return; }
		Mine.Add(New);
		if (Mine.Num() >= All.Num()) { Earn(Id, Me, Earned); }
	};
	Collect(Seen.HidesIn, Hides, Me.HidesUsed, TEXT("hard_to_find"));
	Collect(Seen.District, AllDistricts, Me.Districts, TEXT("local"));
}

void FCabDeeds::Done(const FString& Fare, double Mood, double Health, FCabProgress& Me, TArray<FString>& Earned)
{
	if (!bRiding) { return; }
	bRiding = false;
	if (!bHot) { Earn(TEXT("just_another_cab"), Me, Earned); }
	if (Health < HealthBelow) { Earn(TEXT("rust_bucket"), Me, Earned); }
	if (Fare == TEXT("oriel") && Mood >= 100) { Earn(TEXT("smooth_operator"), Me, Earned); }
	Me.CleanJobs = bWasMade ? 0 : Me.CleanJobs + 1;
	if (Me.CleanJobs >= CleanInARow) { Earn(TEXT("ghost"), Me, Earned); }
	if (!Fare.IsEmpty()) { Me.Carried.AddUnique(Fare); } // The story counts them
}

void FCabDeeds::Failed(FCabProgress& Me)
{
	bRiding = false;
	Me.CleanJobs = 0;
}
