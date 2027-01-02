#include "CabRadio.h"

#include "Async/Async.h"
#include "AudioDecompress.h"
#include "CabContent.h"
#include "CabFlightModel.h"
#include "CabInputGame.h"
#include "CabPawn.h"
#include "CabProgress.h"
#include "CabChaseScore.h"
#include "CabSaves.h"
#include "CabUnits.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Interfaces/IAudioFormat.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabRadio, Log, All);

namespace
{
	constexpr double AheadS = 0.4; // How much is read before it is needed, for frames that take long
	constexpr double PartS = 0.05;
	constexpr double FadeInS = 0.4; // Into the middle of a song
}

void FCabRadioReader::Prepare() { FModuleManager::Get().LoadModule(TEXT("VorbisAudioDecoder")); }

TSharedPtr<FCabRadioReader> FCabRadioReader::Open(const FString& File, double AtS, bool bLoops)
{
	if (IsInGameThread()) { Prepare(); }
	TSharedRef<FCabRadioReader> Made = MakeShared<FCabRadioReader>();
	Made->bAgain = bLoops;
	if (!FFileHelper::LoadFileToArray(Made->Bytes, *File)) { return nullptr; }
	IAudioInfoFactory* Factory = IAudioInfoFactoryRegistry::Get().Find(TEXT("OGG"));
	Made->Info.Reset(Factory ? Factory->Create() : nullptr);
	FSoundQualityInfo About;
	FMemory::Memzero(About);
	if (!Made->Info || !Made->Info->ReadCompressedInfo(Made->Bytes.GetData(), uint32(Made->Bytes.Num()), &About) || About.NumChannels != Channels || About.SampleRate != Rate) { return nullptr; }
	if (AtS >= About.Duration) { Made->bOver = true; }
	else if (AtS > 0) { Made->Info->SeekToTime(float(AtS)); }
	return Made;
}

bool FCabRadioReader::Read(TArrayView<int16> Out)
{
	if (bOver) { FMemory::Memzero(Out.GetData(), Out.NumBytes()); return false; }
	bOver = Info->ReadCompressedData(reinterpret_cast<uint8*>(Out.GetData()), bAgain, uint32(Out.NumBytes())) && !bAgain;
	return !bOver;
}

// Its name and its song, above the small map. It goes away by itself.
class SCabRadioName : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCabRadioName) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, UCabRadio* InRadio, const ULocalPlayer* InLocal)
	{
		Radio = InRadio;
		Local = InLocal;
		auto Line = [this](int32 Size, float Alpha, TFunction<FString(const UCabRadio&)> Says)
		{
			return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, Alpha)).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f))
				.Text_Lambda([this, Says] { return Radio.IsValid() ? FText::FromString(Says(*Radio)) : FText::GetEmpty(); });
		};
		auto Word = [](const TCHAR* Id) { return FCabContent::Current()->Text(Id).Get(FString()); };
		SetVisibility(EVisibility::HitTestInvisible);
		ChildSlot.HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(TAttribute<FMargin>::CreateLambda([this] { return FMargin(32.f, 0.f, 0.f, float(94 + 230 * ACabPlayerController::MapTimes(Local.Get()))); })) // Above the small map, and above the name that the GPS writes there
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Line(17, 0.95f, [Word](const UCabRadio& It) { return !It.IsShown() ? FString() : It.Station() == FCabRadioDial::Off ? Word(TEXT("flight.radio_off")) : It.Dial().Stations[It.Station()].Name; })]
			+ SVerticalBox::Slot().AutoHeight()[Line(13, 0.85f, [Word](const UCabRadio& It) { return !It.IsShown() || It.Station() == FCabRadioDial::Off ? FString() : It.Signal() <= 0 ? Word(TEXT("flight.no_signal")) : It.Song(); })]
		];
	}

private:
	TWeakObjectPtr<UCabRadio> Radio;
	TWeakObjectPtr<const ULocalPlayer> Local;
};

UCabRadio* UCabRadio::Of(const UObject* Anything)
{
	const UWorld* World = Anything ? Anything->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCabRadio>() : nullptr;
}

FString UCabRadio::FileOf(const FString& Song) { return FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Music") / Song + TEXT(".ogg")); }

FString UCabRadio::Song() const { return Its.Stations.IsValidIndex(On) && Its.Stations[On].Songs.IsValidIndex(SongNo) ? Its.Stations[On].Songs[SongNo].Name : FString(); }

void UCabRadio::Load(int32 NewSong, double AtS)
{
	SongNo = NewSong;
	Now.Reset();
	Fade = AtS > 0 ? 0 : 1;
	const FCabRadioSong& One = Its.Stations[On].Songs[SongNo];
	UE_LOG(LogCabRadio, Display, TEXT("%s plays %s, %s, from %.0f s"), *Its.Stations[On].Id, *One.Id, *One.Name, AtS);
	Coming = Async(EAsyncExecution::ThreadPool, [File = FileOf(One.Id), AtS] { return FCabRadioReader::Open(File, AtS); });
}

void UCabRadio::Tune(int32 NewStation)
{
	On = Its.Stations.IsValidIndex(NewStation) ? NewStation : FCabRadioDial::Off;
	ShownS = Its.ShowS;
	TuningS = Its.TuneS;
	Now.Reset();
	Coming = {};
	SongNo = INDEX_NONE;
	if (Speaker) { if (USoundWaveProcedural* Sound = Cast<USoundWaveProcedural>(Speaker->Sound)) { Sound->ResetAudio(); } }
	if (On == FCabRadioDial::Off) { UE_LOG(LogCabRadio, Display, TEXT("The radio is off")); return; }
	double AtS = 0;
	const int32 Its1 = Its.SongAt(On, ClockS, AtS);
	Load(Its1, AtS);
}

void UCabRadio::Boost()
{
	UCabSaves* Saves = UCabSaves::Of(this);
	if (!Saves || Boosters.IsEmpty()) { return; }
	TSet<FString> Found;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ULocalPlayer* Local = It->IsValid() ? (*It)->GetLocalPlayer() : nullptr;
		if (!Local) { continue; }
		for (const FString& One : Saves->Player(UCabInputHost::Seat(Local)).HiddenFound) { if (const FString* Station = Boosters.Find(One)) { Found.Add(*Station); } }
	}
	for (FCabRadioStation& One : Its.Stations)
	{
		const bool bIs = Found.Contains(One.Id);
		if (bIs != One.bEverywhere) { UE_LOG(LogCabRadio, Display, TEXT("%s is heard %s"), *One.Id, bIs ? TEXT("everywhere") : TEXT("only at its own height")); }
		One.bEverywhere = bIs;
	}
}

void UCabRadio::Tick(float DeltaSeconds)
{
	double Best = 0;
	bool bAnybody = false;
	int32 Turned = 0;
	double Floor = 0;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ACabPlayerController* One = Cast<ACabPlayerController>(It->Get());
		const ACabPawn* Cab = One ? Cast<ACabPawn>(One->GetPawn()) : nullptr;
		if (!Cab || !Cab->Flight()) { continue; }
		const double At = Cab->Flight()->State.Place.Z / CabUnits::FloorM;
		if (!bAnybody) { Floor = At; }
		bAnybody = true;
		Best = FMath::Max(Best, Its.Signal(On, At));
		for (const FCabInputEvent& Event : One->CabEvents())
		{
			if (Event.Action == "radio" && Event.bStarted && Turned == 0) { Turned = Event.Value.X < 0 ? -1 : 1; Floor = At; }
		}
	}
	if (!bAnybody) { return; }
	if (!bRead)
	{
		bRead = true;
		FCabRadioReader::Prepare();
		FString Problem;
		if (!FCabRadioDial::Read(*FCabContent::Current(), [](const FString& Id) { return IFileManager::Get().FileExists(*FileOf(Id)); }, FPlatformTime::Cycles(), Its, Problem)) { UE_LOG(LogCabRadio, Error, TEXT("No radio: %s"), *Problem); Its.Stations.Reset(); }
		for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
		{
			if (One->Text(TEXT("set")) == TEXT("boosters")) { Boosters.Add(One->Id, One->Text(TEXT("station"))); }
		}
		FString All;
		for (const FCabRadioStation& One : Its.Stations) { All += FString::Printf(TEXT(" %s %d"), *One.Id, One.Songs.Num()); }
		UE_LOG(LogCabRadio, Display, TEXT("%d stations have songs:%s"), Its.Stations.Num(), *All);
	}
	if (Its.Stations.IsEmpty()) { return; }
	// A mast is found now and then, and another save may begin. Once a second is soon enough
	if (FMath::FloorToInt64(ClockS) != FMath::FloorToInt64(ClockS + DeltaSeconds) || !bBegun) { Boost(); }
	ClockS += DeltaSeconds;
	ShownS = FMath::Max(0.0, ShownS - DeltaSeconds);
	if (!bBegun) { bBegun = true; Tune(Its.Clearest(Floor)); }
	else if (Turned) { Tune(Its.Step(On, Turned, Floor)); }
	if (Turned || Best > 0 != Clear > 0) { ShownS = Its.ShowS; }
	Clear = Turned ? Its.Signal(On, Floor) : Best;
	ShowNames();
	if (Coming.IsValid() && Coming.IsReady())
	{
		Now = Coming.Get();
		Coming = {};
		if (!Now) { UE_LOG(LogCabRadio, Error, TEXT("%s cannot be played"), *Its.Stations[On].Songs[SongNo].Id); }
	}
	const UCabInputHost* Host = GetWorld()->GetGameInstance() ? GetWorld()->GetGameInstance()->GetSubsystem<UCabInputHost>() : nullptr;
	const double Set = Host ? Host->Option(0, "volume_radio") / 100 : 1;
	TuningS = FMath::Max(0.0, TuningS - DeltaSeconds);
	// It makes room for the music of a chase
	const UCabChaseScore* Score = UCabChaseScore::Of(this);
	const double Loud = On == FCabRadioDial::Off || (Clear <= 0 && TuningS <= 0) ? 0 : Its.Loud * FMath::Square(Set) * (Score ? Score->RadioShare() : 1);
	CabStream::Feed(this, Speaker, bNoSound, Loud, [this](TArrayView<int16> Out) { Make(Out); });
}

void CabStream::Feed(UObject* Owner, TObjectPtr<UAudioComponent>& Speaker, bool& bNoSound, double Loud, TFunctionRef<void(TArrayView<int16>)> Make)
{
	if (!Speaker && (Loud <= 0 || bNoSound)) { return; }
	if (!Speaker)
	{
		USoundWaveProcedural* Sound = NewObject<USoundWaveProcedural>(Owner);
		Sound->SetSampleRate(FCabRadioReader::Rate);
		Sound->NumChannels = FCabRadioReader::Channels;
		Sound->Duration = INDEFINITELY_LOOPING_DURATION;
		Sound->SoundGroup = SOUNDGROUP_Music;
		Speaker = UGameplayStatics::CreateSound2D(Owner, Sound, 1.f, 1.f, 0.f, nullptr, false, false);
		if (!Speaker) { bNoSound = true; return; } // This computer plays none
		Speaker->Play();
	}
	USoundWaveProcedural* Sound = CastChecked<USoundWaveProcedural>(Speaker->Sound);
	TArray<int16, TInlineAllocator<int32(PartS * FCabRadioReader::Rate) * FCabRadioReader::Channels>> Part;
	Part.SetNumUninitialized(int32(PartS * FCabRadioReader::Rate) * FCabRadioReader::Channels);
	// Also while it is silent: the music goes on
	while (Sound->GetAvailableAudioByteCount() < AheadS * FCabRadioReader::Rate * FCabRadioReader::Channels * sizeof(int16))
	{
		Make(Part);
		Sound->QueueAudio(reinterpret_cast<const uint8*>(Part.GetData()), Part.NumBytes());
	}
	Speaker->SetVolumeMultiplier(FMath::Max(0.0001, Loud));
}

void UCabRadio::Make(TArrayView<int16> Out)
{
	if (!Now) { FMemory::Memzero(Out.GetData(), Out.NumBytes()); }
	else if (!Now->Read(Out)) { Load((SongNo + 1) % Its.Stations[On].Songs.Num(), 0); ShownS = Its.ShowS; }
	const double Hiss = (1 - FMath::Max(Clear, 0.0)) * Its.HissLoud, Clean = FMath::Sqrt(Clear);
	const bool bTuning = On != FCabRadioDial::Off && (TuningS > 0 || !Now);
	constexpr double StepS = 1.0 / FCabRadioReader::Rate;
	for (int32 i = 0; i + 1 < Out.Num(); i += 2)
	{
		if (Now) { Fade = FMath::Min(1.0, Fade + StepS / FadeInS); }
		// Now and then it nearly goes away
		if (Dice.FRand() < StepS * 9 * (1 - Clear)) { Crackle = 1; }
		Crackle *= 1 - StepS * 25;
		Low += (Dice.FRandRange(-1.f, 1.f) - Low) * 0.35;
		const double Noise = Low * 32767 * (bTuning ? Its.HissLoud * 0.7 : Hiss * (0.5 + Crackle));
		const double Music = Clean * Fade * (1 - 0.8 * Crackle);
		for (int32 k = 0; k < 2; ++k) { Out[i + k] = int16(FMath::Clamp(Out[i + k] * Music + Noise, -32767.0, 32767.0)); }
	}
}

void UCabRadio::ShowNames()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ULocalPlayer* Local = It->IsValid() ? (*It)->GetLocalPlayer() : nullptr;
		if (!Local || !Local->ViewportClient || Names.Contains(Local)) { continue; }
		const TSharedRef<SWidget> Name = ACabPlayerController::Part(Local, "part_radio", SNew(SCabRadioName, this, Local));
		const TSharedRef<SWidget> Whole = SNew(SOverlay).Visibility(ACabPlayerController::HudSeen(Local)) + SOverlay::Slot()[Name];
		Local->ViewportClient->AddViewportWidgetForPlayer(Local, Whole, 9);
		Names.Add(Local, Whole);
	}
}

void UCabRadio::Deinitialize()
{
	for (const TPair<TWeakObjectPtr<ULocalPlayer>, TSharedPtr<SWidget>>& One : Names)
	{
		ULocalPlayer* Local = One.Key.Get();
		if (Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, One.Value.ToSharedRef()); }
	}
	Names.Reset();
	if (Speaker) { Speaker->Stop(); }
	Super::Deinitialize();
}
