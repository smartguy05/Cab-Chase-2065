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

// ---- Paint

namespace
{
	TArray<FString> NamesUnder(const FCabContent& Content, const FString& Start)
	{
		TArray<FString> Out;
		for (const FString& Path : Content.TuningPaths())
		{
			FString Name = Path, Rest;
			if (!Name.RemoveFromStart(Start)) { continue; }
			FString First;
			Out.AddUnique(Name.Split(TEXT("."), &First, &Rest) ? First : Name);
		}
		return Out;
	}
}

TArray<FString> CabPaint::Colours(const FCabContent& Content) { return NamesUnder(Content, TEXT("paint.colours.")); }

TArray<FString> CabPaint::Finishes(const FCabContent& Content)
{
	TArray<FString> Out = NamesUnder(Content, TEXT("paint.finishes."));
	Out.RemoveAll([&](const FString& One) { return Content.TuningFlag(TEXT("paint.finishes.") + One + TEXT(".earned")).Get(false); });
	return Out;
}

TOptional<FLinearColor> CabPaint::Colour(const FCabContent& Content, const FString& Id)
{
	const TArray<double> Found = Id.IsEmpty() ? TArray<double>() : Content.TuningList(TEXT("paint.colours.") + Id);
	return Found.Num() == 3 ? FLinearColor(Found[0], Found[1], Found[2]) : TOptional<FLinearColor>();
}

TOptional<FCabFinish> CabPaint::Finish(const FCabContent& Content, const FString& Id)
{
	auto Number = [&](const TCHAR* Name) { return Content.Tuning(TEXT("paint.finishes.") + Id + TEXT(".") + Name); };
	if (Id.IsEmpty() || !Number(TEXT("rough"))) { return {}; }
	FCabFinish Out;
	Out.Metal = Number(TEXT("metal")).Get(0);
	Out.Rough = Number(TEXT("rough")).Get(1);
	Out.Rust = Number(TEXT("rust")).Get(0);
	Out.Shift = Number(TEXT("shift")).Get(0);
	Out.ShiftDeg = Number(TEXT("shift_deg")).Get(0);
	Out.Pale = Number(TEXT("pale")).Get(0);
	return Out;
}
