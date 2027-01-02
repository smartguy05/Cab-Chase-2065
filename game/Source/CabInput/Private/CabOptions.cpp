#include "CabOptions.h"

#include "CabContent.h"
#include "CabMachine.h"
#include "Dom/JsonObject.h"

double FCabOption::Sound(double Value) const
{
	if (!FMath::IsFinite(Value)) { return Start; }
	if (Values.IsEmpty()) { return FMath::Clamp(Value, Least, Most); }
	return Values.Contains(Value) ? Value : Start;
}

double FCabOption::Next(double Value, int32 By, bool bRound) const
{
	if (Values.IsEmpty())
	{
		// Steps are counted from the least, so that ten of them there and back end where they began
		const double Now = FMath::RoundToDouble((Sound(Value) - Least) / Step) + By;
		return FMath::Clamp(Least + Now * Step, Least, Most);
	}
	const int32 At = Values.IndexOfByKey(Sound(Value)) + By;
	return Values[bRound ? (At + Values.Num()) % Values.Num() : FMath::Clamp(At, 0, Values.Num() - 1)];
}

FString FCabOption::Says(double Value) const
{
	const double Is = Sound(Value);
	if (Values.IsEmpty()) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt32(Is)); }
	const int32 At = Values.IndexOfByKey(Is);
	return Words.IsValidIndex(At) ? Words[At] : FString::FromInt(FMath::RoundToInt32(Is));
}

FString FCabOption::Tells(double Value) const
{
	const int32 At = Values.IndexOfByKey(Sound(Value));
	return About.IsValidIndex(At) ? About[At] : FString();
}

const FCabOption* FCabOptionList::Find(FName Id) const
{
	for (const FCabOptionPage& Page : Pages) { for (const FCabOption& One : Page.Options) { if (One.Id == Id) { return &One; } } }
	return nullptr;
}

bool FCabOptionList::Read(const FCabContent& Content, FCabOptionList& Out, FString& OutProblem)
{
	Out = FCabOptionList();
	const TSharedPtr<FJsonValue> Its = Content.Value(TEXT("tuning"), TEXT("settings"));
	const TSharedPtr<FJsonObject>* All = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Pages = nullptr;
	if (!Its || !Its->TryGetObject(All) || !(*All)->TryGetArrayField(TEXT("pages"), Pages)) { OutProblem = TEXT("settings.pages is missing"); return false; }
	auto Texts = [&Content](const FJsonObject& From, const TCHAR* Field)
	{
		TArray<FString> Ids, Made;
		From.TryGetStringArrayField(Field, Ids);
		for (const FString& Id : Ids) { Made.Add(Content.Text(Id).Get(Id)); }
		return Made;
	};
	for (const TSharedPtr<FJsonValue>& Page : *Pages)
	{
		const TSharedPtr<FJsonObject>* Fields = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Options = nullptr;
		FString Id;
		if (!Page->TryGetObject(Fields) || !(*Fields)->TryGetStringField(TEXT("page"), Id) || !(*Fields)->TryGetArrayField(TEXT("options"), Options)) { OutProblem = TEXT("A page of settings needs page and options"); return false; }
		FCabOptionPage& Made = Out.Pages.AddDefaulted_GetRef();
		Made.Id = *Id;
		for (const TSharedPtr<FJsonValue>& Option : *Options)
		{
			const TSharedPtr<FJsonObject>* From = nullptr;
			FCabOption One;
			if (!Option->TryGetObject(From) || !(*From)->TryGetStringField(TEXT("set"), Id) || !(*From)->TryGetNumberField(TEXT("start"), One.Start)) { OutProblem = TEXT("A setting needs set and start"); return false; }
			One.Id = *Id;
			(*From)->TryGetBoolField(TEXT("shared"), One.bShared);
			const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
			if ((*From)->TryGetArrayField(TEXT("values"), Values)) { for (const TSharedPtr<FJsonValue>& Value : *Values) { One.Values.Add(Value->AsNumber()); } }
			One.Words = Texts(**From, TEXT("words"));
			One.About = Texts(**From, TEXT("about"));
			(*From)->TryGetNumberField(TEXT("least"), One.Least);
			(*From)->TryGetNumberField(TEXT("most"), One.Most);
			(*From)->TryGetNumberField(TEXT("step"), One.Step);
			const bool bGood = One.Values.IsEmpty() ? One.Step > 0 && One.Most > One.Least && One.Start >= One.Least && One.Start <= One.Most
				: One.Values.Contains(One.Start) && (One.Words.IsEmpty() || One.Words.Num() == One.Values.Num()) && (One.About.IsEmpty() || One.About.Num() == One.Values.Num());
			double OnDeck = One.Start;
			const bool bOther = (*From)->TryGetNumberField(TEXT("start_on_deck"), OnDeck);
			if (!bGood || One.Sound(OnDeck) != OnDeck || Out.Find(One.Id)) { OutProblem = FString::Printf(TEXT("settings: the numbers of %s do not fit together"), *Id); return false; }
			if (bOther && CabMachine::IsSteamDeck()) { One.Start = OnDeck; One.bOwnStart = true; }
			Made.Options.Add(MoveTemp(One));
		}
	}
	const TSharedPtr<FJsonObject>* Quality = nullptr;
	if ((*All)->TryGetObjectField(TEXT("quality"), Quality))
	{
		for (const auto& Pair : (*Quality)->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>* Levels = nullptr;
			if (!Pair.Value || !Pair.Value->TryGetArray(Levels)) { continue; }
			TArray<double>& Made = Out.Quality.Add(FName(Pair.Key.ToView()));
			for (const TSharedPtr<FJsonValue>& One : *Levels) { Made.Add(One->AsNumber()); }
		}
	}
	return true;
}
