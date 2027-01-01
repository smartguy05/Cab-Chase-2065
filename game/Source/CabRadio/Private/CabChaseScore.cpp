#include "CabChaseScore.h"

#include "Async/Async.h"
#include "CabContent.h"
#include "CabHeat.h"
#include "CabInputGame.h"
#include "CabPawn.h"
#include "CabRadio.h"
#include "CabWanted.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabChaseScore, Log, All);

bool FCabChaseMix::Read(const FCabContent& Content, FCabChaseMix& Out, FString& OutProblem)
{
	FCabChaseMix T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const TOptional<double> Found = Content.Tuning(FString(TEXT("chase_music.")) + Name);
		if (!Found) { Missing.Add(FString(TEXT("chase_music.")) + Name); }
		return Found.Get(0);
	};
	T.Loud = G(TEXT("loud"));
	T.InS = FMath::Max(0.01, G(TEXT("in_s")));
	T.OutS = FMath::Max(0.01, G(TEXT("out_s")));
	T.SwapS = FMath::Max(0.01, G(TEXT("swap_s")));
	T.BeatS = 60 / FMath::Max(1.0, G(TEXT("beats_a_minute")));
	T.SearchShare = G(TEXT("search_share"));
	T.RadioShare = G(TEXT("radio_share"));
	for (const double One : Content.TuningList(TEXT("chase_music.from_level"))) { T.FromLevel.Add(FMath::RoundToInt32(One)); }
	Content.TuningText(TEXT("chase_music.songs")).Get(FString()).TrimQuotes().ParseIntoArray(T.Songs, TEXT(" "));
	if (T.Songs.IsEmpty() || T.Songs.Num() != T.FromLevel.Num()) { Missing.Add(TEXT("chase_music.songs and from_level, one for each")); }
	if (Missing.Num()) { OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", ")); return false; }
	T.Each.SetNumZeroed(T.Songs.Num());
	T.Each[0] = 1;
	Out = MoveTemp(T);
	return true;
}

int32 FCabChaseMix::LoopFor(int32 Level) const
{
	int32 Which = 0;
	for (int32 i = 0; i < FromLevel.Num(); ++i) { if (Level >= FromLevel[i]) { Which = i; } }
	return Which;
}

void FCabChaseMix::Step(int32 Level, double Share, double Seconds, double MusicS)
{
	const bool bBegins = IsSilent() && Share > 0;
	Wants = FMath::Clamp(Share, 0.0, 1.0);
	// Another loop comes in on a beat. All have the same speed and begin on one
	const int64 Is = FMath::FloorToInt64(MusicS / BeatS);
	const bool bBeat = Is != Beat;
	Beat = Is;
	if (Wants > 0 && (bBeat || bBegins)) { Now = LoopFor(Level); }
	if (bBegins) { for (int32 i = 0; i < Each.Num(); ++i) { Each[i] = i == Now; } }
	Whole = Wants > Whole ? FMath::Min(Wants, Whole + Seconds / InS) : FMath::Max(Wants, Whole - Seconds / OutS);
	// Equally loud all the way from one to the other
	double Sum = 0;
	for (int32 i = 0; i < Each.Num(); ++i)
	{
		const double Angle = FMath::Asin(FMath::Clamp(Each[i], 0.0, 1.0)) + (i == Now ? 1 : -1) * UE_DOUBLE_HALF_PI * Seconds / SwapS;
		Each[i] = FMath::Sin(FMath::Clamp(Angle, 0.0, UE_DOUBLE_HALF_PI));
		Sum += Each[i] * Each[i];
	}
	if (Sum > 1) { for (double& One : Each) { One /= FMath::Sqrt(Sum); } }
}

UCabChaseScore* UCabChaseScore::Of(const UObject* Anything)
{
	const UWorld* World = Anything ? Anything->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCabChaseScore>() : nullptr;
}

double UCabChaseScore::RadioShare() const { return bGood && Set > 0 ? FMath::Lerp(1.0, Its.RadioShare, Its.Whole) : 1; }

void UCabChaseScore::Tick(float DeltaSeconds)
{
	int32 Level = 0;
	double Share = 0;
	bool bAnybody = false;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const UCabWanted* One = It->IsValid() ? UCabWanted::Of((*It)->GetPawn()) : nullptr;
		const FCabHeat* Heat = One ? One->Heat() : nullptr;
		bAnybody |= Heat != nullptr;
		if (!Heat || !Heat->IsHunted() || One->IsHidden()) { continue; }
		Share = FMath::Max(Share, Heat->Hunt() == ECabHunt::Pursuit ? 1 : Its.SearchShare);
		Level = FMath::Max(Level, Heat->Level());
	}
	if (!bRead && bAnybody)
	{
		bRead = true;
		FString Problem;
		if (!FCabChaseMix::Read(*FCabContent::Current(), Its, Problem)) { UE_LOG(LogCabChaseScore, Error, TEXT("No chase music: %s"), *Problem); return; }
		FCabRadioReader::Prepare();
		Coming = Async(EAsyncExecution::ThreadPool, [Songs = Its.Songs]
		{
			TArray<TSharedPtr<FCabRadioReader>> All;
			for (const FString& One : Songs) { All.Add(FCabRadioReader::Open(UCabRadio::FileOf(One), 0, true)); }
			return All;
		});
	}
	if (Coming.IsValid() && Coming.IsReady())
	{
		Loops = Coming.Get();
		Coming = {};
		Was.SetNumZeroed(Loops.Num());
		bGood = !Loops.Contains(nullptr);
		if (!bGood) { UE_LOG(LogCabChaseScore, Error, TEXT("A loop of the chase music is missing or broken")); }
	}
	if (!bGood) { return; }
	const UCabInputHost* Host = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UCabInputHost>() : nullptr;
	Set = Host ? Host->Option(FCabControlSettings::Shared, "volume_music") / 100 : 1;
	Its.Step(Level, Share, DeltaSeconds, ReadS);
	const int32 Now = Share > 0 ? Its.LoopFor(Level) : INDEX_NONE;
	if (Now != Told)
	{
		Told = Now;
		UE_LOG(LogCabChaseScore, Display, TEXT("%s"), Now == INDEX_NONE ? TEXT("It fades away") : *Its.Songs[Now]);
	}
	// It stops where it is, and goes on from there in the next chase
	if (Its.IsSilent()) { if (Speaker) { Speaker->SetVolumeMultiplier(0.0001f); } return; }
	CabStream::Feed(this, Speaker, bNoSound, Its.Loud * FMath::Square(Set), [this](TArrayView<int16> Out) { Make(Out); });
}

void UCabChaseScore::Make(TArrayView<int16> Out)
{
	ReadS += double(Out.Num() / FCabRadioReader::Channels) / FCabRadioReader::Rate;
	TArray<int16> Part;
	Part.SetNumUninitialized(Out.Num());
	TArray<float> Sum;
	Sum.SetNumZeroed(Out.Num());
	for (int32 k = 0; k < Loops.Num(); ++k)
	{
		Loops[k]->Read(Part); // Also one that is not heard, or they would fall out of step
		const double From = Was[k], To = Its.Each[k] * Its.Whole;
		Was[k] = To;
		if (From <= 0 && To <= 0) { continue; }
		for (int32 i = 0; i < Out.Num(); ++i) { Sum[i] += float(Part[i] * FMath::Lerp(From, To, double(i) / Out.Num())); }
	}
	for (int32 i = 0; i < Out.Num(); ++i) { Out[i] = int16(FMath::Clamp(Sum[i], -32767.f, 32767.f)); }
}

void UCabChaseScore::Deinitialize()
{
	if (Speaker) { Speaker->Stop(); }
	Super::Deinitialize();
}
