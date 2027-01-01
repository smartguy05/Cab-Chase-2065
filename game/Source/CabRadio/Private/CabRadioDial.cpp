#include "CabRadioDial.h"

#include "CabContent.h"
#include "Dom/JsonObject.h"

namespace
{
	constexpr double TopFloor = 1000;
}

double FCabRadioStation::Length() const
{
	double Sum = 0;
	for (const FCabRadioSong& One : Songs) { Sum += One.Seconds; }
	return Sum;
}

bool FCabRadioDial::Read(const FCabContent& Content, TFunctionRef<bool(const FString&)> IsThere, int32 Seed, FCabRadioDial& Out, FString& OutProblem)
{
	auto N = [&](const TCHAR* Id)
	{
		const TOptional<double> Is = Content.Tuning(FString(TEXT("radio.")) + Id);
		if (!Is) { OutProblem = FString::Printf(TEXT("radio.%s is missing"), Id); }
		return Is.Get(0);
	};
	Out = FCabRadioDial();
	Out.EdgeFloors = N(TEXT("edge_floors"));
	Out.ShowS = N(TEXT("show_s"));
	Out.HissLoud = N(TEXT("hiss"));
	Out.TuneS = N(TEXT("tune_s"));
	const int32 Between = FMath::Max(1, FMath::RoundToInt32(N(TEXT("songs_between_jingles"))));
	Out.Loud = Content.Tuning(TEXT("sounds.loud.radio")).Get(0);
	// Songs of one part of the story wait until there is a story
	TSet<FString> Waits;
	if (const TSharedPtr<FJsonValue> Times = Content.Value(TEXT("radio"), TEXT("song_times")))
	{
		for (const TSharedPtr<FJsonValue>& One : Times->AsArray()) { if (One->AsObject()->HasField(TEXT("stages"))) { Waits.Add(One->AsObject()->GetStringField(TEXT("song"))); } }
	}
	FRandomStream Dice(Seed);
	const TArray<const FCabItem*> Tracks = Content.All(TEXT("music/tracks"));
	for (const FCabItem* One : Content.All(TEXT("radio/stations")))
	{
		FCabRadioStation Its;
		Its.Id = One->Id;
		Its.Name = One->Text(TEXT("name"));
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Songs = nullptr;
		if (!One->Fields || !One->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2 || !One->Fields->TryGetArrayField(TEXT("songs"), Songs)) { continue; }
		Its.Low = (*Floors)[0]->AsNumber();
		Its.High = (*Floors)[1]->AsNumber();
		for (const TSharedPtr<FJsonValue>& Song : *Songs)
		{
			const FCabItem* Track = Content.Find(TEXT("music/tracks"), Song->AsString());
			if (!Track || Waits.Contains(Track->Id) || !IsThere(Track->Id)) { continue; }
			Its.Songs.Add({ Track->Id, Track->Text(TEXT("name")), FMath::Max(1.0, Track->Number(TEXT("seconds")).Get(0)) });
		}
		// Its jingle comes back after every few songs, but never follows itself
		const FCabItem* const* Jingle = Its.Songs.IsEmpty() ? nullptr : Tracks.FindByPredicate([&Its](const FCabItem* Track) { return Track->Text(TEXT("asset")) == TEXT("song_station-jingles") && Track->Text(TEXT("used_in")) == Its.Name; });
		if (Jingle && IsThere((*Jingle)->Id))
		{
			const double Seconds = FMath::Max(1.0, (*Jingle)->Number(TEXT("seconds")).Get(0));
			for (int32 At = Its.Songs.Num() - Its.Songs.Num() % Between; At > 0; At -= Between) { Its.Songs.Insert({ (*Jingle)->Id, FString(), Seconds }, At); }
			if (Its.Songs.Last().Name.Len()) { Its.Songs.Add({ (*Jingle)->Id, FString(), Seconds }); }
		}
		Its.StartS = Dice.FRand() * Its.Length();
		if (Its.Songs.Num()) { Out.Stations.Add(MoveTemp(Its)); }
	}
	return OutProblem.IsEmpty();
}

double FCabRadioDial::Signal(int32 Station, double Floor) const
{
	if (!Stations.IsValidIndex(Station)) { return 0; }
	const FCabRadioStation& Its = Stations[Station];
	if (Its.bEverywhere) { return 1; }
	// The ends of the city are no edges: nobody can leave a station there
	const double Up = Its.High >= TopFloor ? EdgeFloors : Its.High - Floor, Down = Its.Low <= 0 ? EdgeFloors : Floor - Its.Low;
	return FMath::Clamp(FMath::Min(Up, Down) / FMath::Max(1.0, EdgeFloors), 0.0, 1.0);
}

int32 FCabRadioDial::Step(int32 From, int32 Way, double Floor) const
{
	const int32 All = Stations.Num() + 1;
	for (int32 i = 1; i <= All; ++i)
	{
		const int32 At = ((From + 1 + Way * i) % All + All) % All - 1;
		if (At == Off || Signal(At, Floor) > 0) { return At; }
	}
	return Off;
}

int32 FCabRadioDial::Clearest(double Floor) const
{
	int32 Best = Off;
	double Most = 0;
	for (int32 i = 0; i < Stations.Num(); ++i)
	{
		// Of those that are clear, the one whose middle is closest
		const double Is = Signal(i, Floor) - FMath::Abs((Stations[i].Low + Stations[i].High) / 2 - Floor) / 10000;
		if (Signal(i, Floor) > 0 && (Best == Off || Is > Most)) { Best = i; Most = Is; }
	}
	return Best;
}

int32 FCabRadioDial::SongAt(int32 Station, double ClockS, double& OutAtS) const
{
	const FCabRadioStation& Its = Stations[Station];
	OutAtS = FMath::Fmod(Its.StartS + ClockS, FMath::Max(1.0, Its.Length()));
	for (int32 i = 0; i < Its.Songs.Num(); ++i)
	{
		if (OutAtS < Its.Songs[i].Seconds) { return i; }
		OutAtS -= Its.Songs[i].Seconds;
	}
	OutAtS = 0;
	return 0;
}
