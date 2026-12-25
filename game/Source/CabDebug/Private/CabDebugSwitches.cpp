#include "CabDebugSwitches.h"

#include "CabDebugRegistry.h"

FCabDebugRequest CabDebug::ReadSwitches(const TCHAR* CommandLine)
{
	FCabDebugRequest Out;
	TArray<FString> Parts;
	FString(CommandLine).ParseIntoArrayWS(Parts);
	for (const FString& Part : Parts)
	{
		FString Name = Part.TrimQuotes(), Value;
		Part.TrimQuotes().Split(TEXT("="), &Name, &Value);
		if (Name == TEXT("-CabShowPacks")) { Out.bPacks = true; }
		if (Name == TEXT("-CabShowTuning"))
		{
			Out.bTuning = true;
			Out.Tuning = Value.TrimQuotes();
		}
	}
	return Out;
}

FCabDebugAnswer CabDebug::Answer(const FCabDebugRequest& Request, const FCabDebugSources& Sources)
{
	FCabDebugAnswer Out;
	auto Say = [&Out](const FString& Words) { Out.Lines.Add(TEXT("CabDebug: ") + OneLine(Words)); };
	if (Request.bTuning)
	{
		const TOptional<FCabDebugTuning> Found = Sources.Tuning ? Sources.Tuning(Request.Tuning) : TOptional<FCabDebugTuning>();
		Say(Found ? FString::Printf(TEXT("tuning %s = %s from %s"), *Request.Tuning, *Found->Value, *Found->Pack) : FString::Printf(TEXT("tuning %s not found"), *Request.Tuning));
		if (!Found) { Out.ExitCode = 1; }
	}
	if (Request.bPacks && !Sources.Packs)
	{
		Say(TEXT("the packs could not be read"));
		Out.ExitCode = 1;
	}
	else if (Request.bPacks)
	{
		for (const FCabDebugPack& Pack : Sources.Packs())
		{
			const TCHAR* State = Pack.State == ECabDebugPackState::On ? TEXT("on") : Pack.State == ECabDebugPackState::Off ? TEXT("off") : TEXT("broken");
			Say(FString::Printf(TEXT("pack %s %s %s"), *Pack.Id, *Pack.Version, State));
			for (const FString& Message : Pack.Messages) { Say(FString::Printf(TEXT("pack %s says %s"), *Pack.Id, *Message)); }
		}
	}
	return Out;
}
