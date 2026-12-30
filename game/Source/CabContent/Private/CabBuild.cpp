#include "CabBuild.h"

const TCHAR* FCabBuild::TrackName(int32 Track)
{
	static const TCHAR* const Names[Tracks] = { TEXT("engine"), TEXT("thrusters"), TEXT("vanes"), TEXT("plating"), TEXT("muffling"), TEXT("lanes") };
	return Names[Track];
}

bool FCabBuilt::Read(const FCabContent& Content, const FCabBuild& Build, FCabBuilt& Out, FString& OutProblem)
{
	const FCabCab* Kind = Content.Cab(Build.Cab);
	if (!Kind)
	{
		OutProblem = FString::Printf(TEXT("cabs.csv has no cab called %s."), *Build.Cab);
		return false;
	}
	FCabBuilt Made;
	Made.Cab = *Kind;
	Made.Take(Kind->TraitValues);
	for (const FString& Id : Build.Fitted)
	{
		// What a button sets off changes nothing until it is pressed
		const FCabItem* Item = Content.Find(TEXT("accessories"), Id);
		if (Item && Item->Text(TEXT("type")) == TEXT("passive")) { Made.Take(Item->Text(TEXT("effects"))); }
	}
	int32* const Stats[FCabBuild::Stats] = { &Made.Cab.Speed, &Made.Cab.Acceleration, &Made.Cab.Handling, &Made.Cab.Toughness, &Made.Cab.LowProfile };
	const TCHAR* const Names[FCabBuild::Stats] = { TEXT("stat_speed"), TEXT("stat_acceleration"), TEXT("stat_handling"), TEXT("stat_toughness"), TEXT("stat_low_profile") };
	for (int32 i = 0; i < FCabBuild::Stats; ++i)
	{
		*Stats[i] = FMath::Clamp(FMath::RoundToInt(Made.Changed(Names[i], *Stats[i] + Build.Tiers[i])), 1, 10);
	}
	Made.LaneTier = Build.Tiers[FCabBuild::LaneKeeper];
	Out = MoveTemp(Made);
	return true;
}

void FCabBuilt::Take(const FString& Effects)
{
	TArray<FString> Each;
	Effects.ParseIntoArray(Each, TEXT(";"));
	for (const FString& One : Each)
	{
		FString Name, Value;
		if (!One.TrimStartAndEnd().Split(TEXT(":"), &Name, &Value)) { continue; }
		FChange* Change = Changes.FindByPredicate([&](const FChange& Old) { return Old.Effect.Equals(Name); });
		if (!Change) { Change = &Changes.AddDefaulted_GetRef(); Change->Effect = Name; }
		(Value.EndsWith(TEXT("%")) ? Change->Share : Change->Add) += FCString::Atod(*Value) / (Value.EndsWith(TEXT("%")) ? 100 : 1);
	}
}

double FCabBuilt::Changed(FStringView Effect, double Usual) const
{
	const FChange* Change = Changes.FindByPredicate([&](const FChange& One) { return FStringView(One.Effect).Equals(Effect); });
	return Change ? (Usual + Change->Add) * FMath::Max(0.0, 1 + Change->Share) : Usual;
}
