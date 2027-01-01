#pragma once

#include "CabRadioDial.h"
#include "Async/Future.h"
#include "Subsystems/WorldSubsystem.h"
#include "CabRadio.generated.h"

class UAudioComponent;
class ULocalPlayer;
class SCabRadioName;

// One song from its file, a little at a time.
class CABRADIO_API FCabRadioReader
{
public:
	static constexpr int32 Rate = 48000, Channels = 2;
	// Once on the game thread before any is opened on another one. Unreal has the reader of such files ready only while it plays sound.
	static void Prepare();
	// Null if the file is not there or is no song.
	// One that loops begins again without a gap, and is never over.
	static TSharedPtr<FCabRadioReader> Open(const FString& File, double AtS, bool bLoops = false);
	// Left and right in turn. False once the song is over; the rest is silent.
	bool Read(TArrayView<int16> Out);

private:
	TArray64<uint8> Bytes;
	TUniquePtr<class ICompressedAudioInfo> Info; // Reads Bytes
	bool bOver = false, bAgain = false;
};

namespace CabStream
{
	// Keeps a speaker full a little ahead of time. Make fills each part, left and right in turn. It makes the speaker when it is first heard.
	void Feed(UObject* Owner, TObjectPtr<UAudioComponent>& Speaker, bool& bNoSound, double Loud, TFunctionRef<void(TArrayView<int16>)> Make);
}

// The radio. Everybody on this computer hears the same one, each player can change it, and it is as clear as for whoever hears it best.
// So far only songs: hosts, news and adverts belong to step 2.9.
UCLASS()
class CABRADIO_API UCabRadio : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCabRadio* Of(const UObject* Anything);
	static FString FileOf(const FString& Song);

	const FCabRadioDial& Dial() const { return Its; }
	int32 Station() const { return On; }
	double Signal() const { return Clear; }
	// The name of the song, or empty.
	FString Song() const;
	void Tune(int32 NewStation);
	// Its name stands on the screen for a while after a change.
	bool IsShown() const { return ShownS > 0; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void Deinitialize() override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCabRadio, STATGROUP_Tickables); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Type) const override { return Type == EWorldType::Game || Type == EWorldType::PIE; }

private:
	FCabRadioDial Its;
	int32 On = FCabRadioDial::Off, SongNo = INDEX_NONE;
	TMap<FString, FString> Boosters; // Their places on the map, and the station of each
	double Clear = 0, ClockS = 0, ShownS = 0, TuningS = 0, Fade = 0;
	bool bRead = false, bBegun = false, bNoSound = false;
	TSharedPtr<FCabRadioReader> Now;
	TFuture<TSharedPtr<FCabRadioReader>> Coming; // From the disk, so that no frame waits for it
	UPROPERTY() TObjectPtr<UAudioComponent> Speaker;
	TMap<TWeakObjectPtr<ULocalPlayer>, TSharedPtr<SWidget>> Names;
	FRandomStream Dice{ 5 };
	double Crackle = 0, Low = 0;

	void Load(int32 NewSong, double AtS);
	void Boost();
	void Make(TArrayView<int16> Out);
	void ShowNames();
};
