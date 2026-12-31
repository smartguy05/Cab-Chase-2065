#include "CabTeacher.h"

#include "CabContent.h"

bool FCabTeacher::Read(const FCabContent& Content)
{
	auto Rule = [&](const TCHAR* Name) { const TSharedPtr<FJsonValue> Its = Content.Value(TEXT("prompts"), FString(TEXT("rules.")) + Name); return Its ? Its->AsNumber() : 0.0; };
	WaitAfterLineS = Rule(TEXT("wait_after_line_s"));
	ShownS = Rule(TEXT("shown_s"));
	GapS = Rule(TEXT("gap_s"));
	AgainAfterS = Rule(TEXT("again_after_s"));
	MostTimes = FMath::RoundToInt32(Rule(TEXT("most_times")));
	return ShownS > 0 && MostTimes > 0;
}

void FCabTeacher::Hide(bool bCounts, TArray<FString>& Learned)
{
	FTold& Its = Told.FindOrAdd(Now);
	Its.AgainInS = AgainAfterS;
	if (bCounts && ++Its.Times >= MostTimes) { Learned.AddUnique(Now); }
	Now.Reset();
	NowS = 0;
	GapLeftS = GapS;
}

void FCabTeacher::Step(double Seconds, const TArray<FString>& Due, bool bHeldBack, TArray<FString>& Learned)
{
	GapLeftS -= Seconds;
	QuietS = bHeldBack ? 0 : QuietS + Seconds;
	for (TPair<FString, FTold>& One : Told) { One.Value.AgainInS -= Seconds; }
	if (!Now.IsEmpty())
	{
		NowS += Seconds;
		// Two seconds are enough to have read it
		if (Learned.Contains(Now)) { Hide(false, Learned); }
		else if (NowS >= ShownS) { Hide(true, Learned); }
		else if (bHeldBack || !Due.Contains(Now)) { Hide(NowS > 2, Learned); }
		return;
	}
	if (GapLeftS > 0 || QuietS < WaitAfterLineS) { return; }
	for (const FString& One : Due)
	{
		const FTold* Before = Told.Find(One);
		if (Learned.Contains(One) || (Before && Before->AgainInS > 0)) { continue; }
		Now = One;
		return;
	}
}
