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

bool CabPaint::Nobody(const FString&) { return false; }

FString CabPaint::From(const FCabContent& Content, const FString& Id)
{
	const TSharedPtr<FJsonValue> Found = Content.Value(TEXT("tuning"), TEXT("paint.from.") + Id);
	return Found ? Found->AsString() : FString();
}

// What a friend gives, or somebody leaves behind in the cab, cannot be bought before
static TArray<FString> OpenUnder(const FCabContent& Content, const FString& Under, CabPaint::FOpen Open)
{
	TArray<FString> Out = NamesUnder(Content, Under);
	Out.RemoveAll([&](const FString& One) { const FString From = CabPaint::From(Content, One); return !From.IsEmpty() && !Open(From); });
	return Out;
}

TArray<FString> CabPaint::Colours(const FCabContent& Content, FOpen Open) { return OpenUnder(Content, TEXT("paint.colours."), Open); }
TArray<FString> CabPaint::Finishes(const FCabContent& Content, FOpen Open) { return OpenUnder(Content, TEXT("paint.finishes."), Open); }
TArray<FString> CabPaint::Patterns(const FCabContent& Content, FOpen Open) { return OpenUnder(Content, TEXT("paint.patterns."), Open); }
TArray<FString> CabPaint::Horns(const FCabContent& Content, FOpen Open) { return OpenUnder(Content, TEXT("paint.horns."), Open); }
TArray<FString> CabPaint::Trails(const FCabContent& Content, FOpen Open) { return OpenUnder(Content, TEXT("paint.trails."), Open); }

FString CabPaint::SignsFrom(const FCabContent& Content) { return Content.TuningText(TEXT("paint.signs.from")).Get(FString()).TrimQuotes(); }
int32 CabPaint::SignLetters(const FCabContent& Content) { return FMath::Clamp(FMath::RoundToInt32(Content.Tuning(TEXT("paint.signs.letters")).Get(0)), 1, 20); }
FString CabPaint::SignAlphabet(const FCabContent& Content) { const TSharedPtr<FJsonValue> Found = Content.Value(TEXT("tuning"), TEXT("paint.signs.alphabet")); return Found ? Found->AsString() : FString(); }
bool CabPaint::IsOwnSign(const FString& Sign) { return Sign.StartsWith(TEXT("=")); }

TArray<FString> CabPaint::Signs(const FCabContent& Content, FOpen Open)
{
	TArray<FString> Out;
	if (Open(SignsFrom(Content))) { Content.TuningText(TEXT("paint.signs.ready")).Get(FString()).TrimQuotes().ParseIntoArray(Out, TEXT(" ")); }
	return Out;
}

FString CabPaint::OwnSign(const FCabContent& Content, const FString& Words)
{
	const FString Has = SignAlphabet(Content);
	FString Out;
	for (const TCHAR One : Words.ToUpper()) { if (int32 At = 0; One == TEXT(' ') || Has.FindChar(One, At)) { Out.AppendChar(One); } }
	Out = Out.TrimStart().Left(SignLetters(Content)).TrimEnd();
	return Out.IsEmpty() ? FString() : TEXT("=") + Out;
}

FString CabPaint::SignWords(const FCabContent& Content, const FString& Sign)
{
	// A save could hold anything
	if (const FString Own = IsOwnSign(Sign) ? OwnSign(Content, Sign.RightChop(1)) : FString(); !Own.IsEmpty()) { return Own.RightChop(1); }
	TOptional<FString> Words;
	if (!Sign.IsEmpty() && !IsOwnSign(Sign)) { Words = Content.Text(TEXT("roof.") + Sign); }
	return (Words ? *Words : Content.Text(TEXT("roof.usual")).Get(FString())).ToUpper();
}

TOptional<FCabSignBoard> CabPaint::SignBoard(const FCabContent& Content, const FString& CabId)
{
	auto Number = [&](const TCHAR* Name) { return Content.Tuning(TEXT("paint.signs.boards.") + CabId + TEXT(".") + Name); };
	const TOptional<double> Wide = Number(TEXT("wide_m"));
	if (!Wide) { return {}; }
	return FCabSignBoard{ Number(TEXT("front_m")).Get(0), Number(TEXT("back_m")).Get(0), Number(TEXT("up_m")).Get(0), *Wide, Number(TEXT("high_m")).Get(0) };
}

TConstArrayView<FCabLook::FPart> FCabLook::Parts()
{
	static const FPart All[] = { { TEXT("main"), &FCabLook::Main }, { TEXT("second"), &FCabLook::Second }, { TEXT("finish"), &FCabLook::Finish }, { TEXT("pattern"), &FCabLook::Pattern }, { TEXT("glow"), &FCabLook::Glow }, { TEXT("horn"), &FCabLook::Horn }, { TEXT("trail"), &FCabLook::Trail }, { TEXT("sign"), &FCabLook::Sign } };
	return All;
}

bool FCabLook::operator==(const FCabLook& Other) const
{
	for (const FPart& One : Parts()) { if (!(this->*One.Is).Equals(Other.*One.Is)) { return false; } }
	return true;
}

TOptional<FCabPattern> CabPaint::Pattern(const FCabContent& Content, const FString& Id)
{
	const TOptional<double> Kind = Id.IsEmpty() ? TOptional<double>() : Content.Tuning(TEXT("paint.patterns.") + Id + TEXT(".kind"));
	return Kind ? FCabPattern{ FMath::RoundToInt32(*Kind), Content.Tuning(TEXT("paint.patterns.") + Id + TEXT(".size_cm")).Get(20) } : TOptional<FCabPattern>();
}

TOptional<FCabTrail> CabPaint::Trail(const FCabContent& Content, const FString& Id) { return Id.IsEmpty() ? TOptional<FCabTrail>() : TrailIn(Content, TEXT("paint.trails.") + Id); }

TOptional<FCabTrail> CabPaint::TrailIn(const FCabContent& Content, const FString& Path)
{
	const FString In = Path + TEXT(".");
	auto Number = [&](const TCHAR* Name) { return Content.Tuning(In + Name).Get(0); };
	FCabTrail Out;
	TArray<FString> Names;
	Content.TuningText(In + TEXT("colours")).Get(FString()).TrimQuotes().ParseIntoArray(Names, TEXT(" "));
	for (const FString& One : Names) { if (const TOptional<FLinearColor> Is = Colour(Content, One)) { Out.Colours.Add(*Is); } }
	Out.WideM = Number(TEXT("wide_m"));
	Out.ApartM = Number(TEXT("apart_m"));
	Out.LastsS = FMath::Max(0.1, Number(TEXT("lasts_s")));
	Out.Glow = Number(TEXT("glow"));
	Out.BitsPerS = Number(TEXT("bits_per_s"));
	Out.bTakesGlow = Number(TEXT("takes_glow")) > 0;
	Out.bNarrows = Number(TEXT("narrows")) > 0;
	return Out.Colours.Num() && Out.WideM > 0 ? Out : TOptional<FCabTrail>();
}

TOptional<FCabTune> CabPaint::Horn(const FCabContent& Content, const FString& Id)
{
	if (Id.IsEmpty()) { return {}; }
	const FString In = TEXT("paint.horns.") + Id;
	FCabTune Out{ Content.TuningList(In + TEXT(".low")), Content.TuningList(In + TEXT(".high")), FMath::Max(0.05, Content.Tuning(In + TEXT(".each_s")).Get(1)) };
	return Out.Low.Num() && Out.Low.Num() == Out.High.Num() ? Out : TOptional<FCabTune>();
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
