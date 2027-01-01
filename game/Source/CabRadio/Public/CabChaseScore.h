#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Subsystems/WorldSubsystem.h"
#include "CabChaseScore.generated.h"

class FCabContent;
class FCabRadioReader;
class UAudioComponent;

// How loud each loop of the chase music is, from the quiet one to the wild one. It knows nothing of the world.
// docs/audio/radio-voice-and-sound.md, Radio stations. Numbers are in chase_music in tuning.json.
struct CABRADIO_API FCabChaseMix
{
	static bool Read(const FCabContent& Content, FCabChaseMix& Out, FString& OutProblem);

	// Level is that of the Heat, from 1 to 5. Share is how much of the music this moment wants, and 0 is none.
	// MusicS is how much of the loops has been heard.
	void Step(int32 Level, double Share, double Seconds, double MusicS);
	int32 LoopFor(int32 Level) const;
	bool IsSilent() const { return Whole <= 0 && Wants <= 0; }

	TArray<FString> Songs;
	TArray<int32> FromLevel; // Each from this level on
	double Loud = 0, InS = 1, OutS = 1, SwapS = 1, BeatS = 1, SearchShare = 0, RadioShare = 0;

	double Whole = 0;      // From 0 to 1
	TArray<double> Each;   // Their squares add up to about 1

private:
	double Wants = 0;
	int64 Beat = 0;
	int32 Now = 0;
};

// The music of a chase. It comes in when somebody is chased, follows the Heat, and goes away while they hide.
// Everybody on this computer hears the same one, as loud as for whoever is in the most trouble.
UCLASS()
class CABRADIO_API UCabChaseScore : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCabChaseScore* Of(const UObject* Anything);
	// How loud the radio may be beside it, from 0 to 1.
	double RadioShare() const;
	const FCabChaseMix& Mix() const { return Its; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void Deinitialize() override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UCabChaseScore, STATGROUP_Tickables); }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type Type) const override { return Type == EWorldType::Game || Type == EWorldType::PIE; }

private:
	FCabChaseMix Its;
	TArray<TSharedPtr<FCabRadioReader>> Loops;
	TFuture<TArray<TSharedPtr<FCabRadioReader>>> Coming; // From the disk, so that no chase begins with a stutter
	TArray<double> Was; // How loud each was at the end of the last part, so that none jumps
	UPROPERTY() TObjectPtr<UAudioComponent> Speaker;
	bool bRead = false, bGood = false, bNoSound = false;
	double Set = 1, ReadS = 0;
	int32 Told = INDEX_NONE;

	void Make(TArrayView<int16> Out);
};
