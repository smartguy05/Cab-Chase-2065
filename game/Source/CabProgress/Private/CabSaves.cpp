#include "CabSaves.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CabProgress)
DEFINE_LOG_CATEGORY(LogCabSaves);

bool FCabSaveFile::Save(const FCabProgress& Progress) const
{
	IFileManager& Files = IFileManager::Get();
	// The old one stays until the new one is whole. Load looks for all three, in case the game stops in between
	if (!FFileHelper::SaveStringToFile(Progress.ToText(), *New(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) { return false; }
	FCabProgress Old;
	FString Text;
	// A damaged file must not take the place of a good copy
	if (FFileHelper::LoadFileToString(Text, *Path) && FCabProgress::FromText(Text, *FCabContent::Current(), Old) == FCabProgress::ERead::Good
		&& !Files.Move(*Before(), *Path, true, false, false, true)) { return false; }
	return Files.Move(*Path, *New(), true, false, false, true);
}

FCabSaveFile::EFound FCabSaveFile::Load(const FCabContent& Content, FCabProgress& Out) const
{
	bool bAny = false;
	auto Try = [&](const FString& File)
	{
		if (!IFileManager::Get().FileExists(*File)) { return FCabProgress::ERead::Damaged; }
		bAny = true;
		FString Text;
		FFileHelper::LoadFileToString(Text, *File);
		return FCabProgress::FromText(Text, Content, Out);
	};
	const FCabProgress::ERead Newest = Try(Path);
	if (Newest == FCabProgress::ERead::Good) { return EFound::Good; }
	if (Newest == FCabProgress::ERead::TooNew) { return EFound::TooNew; }
	const bool bHadOne = bAny;
	// The game stopped between the two moves of Save: the new one is whole, and nothing was lost
	const FCabProgress::ERead Next = Try(New());
	if (Next == FCabProgress::ERead::Good) { return bHadOne ? EFound::Previous : EFound::Good; }
	const FCabProgress::ERead Last = Try(Before());
	if (Last == FCabProgress::ERead::Good) { return EFound::Previous; }
	if (Next == FCabProgress::ERead::TooNew || Last == FCabProgress::ERead::TooNew) { return EFound::TooNew; }
	return bAny ? EFound::Damaged : EFound::Nothing;
}

void FCabSaveFile::SetAside() const
{
	if (!IFileManager::Get().FileExists(*Path)) { return; }
	FString To;
	for (int32 i = 1; To.IsEmpty() || IFileManager::Get().FileExists(*To); ++i) { To = FString::Printf(TEXT("%s.damaged%d"), *Path, i); }
	IFileManager::Get().Move(*To, *Path, false);
}

UCabSaves* UCabSaves::Of(const UObject* World)
{
	const UWorld* Here = World && GEngine ? GEngine->GetWorldFromContextObject(World, EGetWorldErrorMode::ReturnNull) : nullptr;
	return Here && Here->GetGameInstance() ? Here->GetGameInstance()->GetSubsystem<UCabSaves>() : nullptr;
}

FString UCabSaves::FileOf(int32 InSlot) const { return Where / FString::Printf(TEXT("slot%d.json"), InSlot); }

void UCabSaves::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const TSharedPtr<FCabProgress> First = MakeShared<FCabProgress>(FCabProgress::New(*FCabContent::Current()));
	Players.Add(0, First);
	FString Script;
	if (FParse::Value(FCommandLine::Get(), TEXT("-CabSaves="), Where)) { Where = FPaths::ConvertRelativePathToFull(Where); }
	// A film or a test must never touch what somebody played for
	else if (GIsAutomationTesting || IsRunningCommandlet() || FApp::IsUnattended() || FParse::Value(FCommandLine::Get(), TEXT("-CabScript="), Script)) { return; }
	else { Where = FString(FPlatformProcess::UserSettingsDir()) / TEXT("CabChase2165/Saves"); }

	Use(FMath::Max(1, Newest()), false);
}

FCabSaveSlot UCabSaves::Look(int32 InSlot) const
{
	FCabSaveSlot Is;
	if (Where.IsEmpty()) { return Is; }
	const FCabSaveFile File(FileOf(InSlot));
	FCabProgress Its;
	Is.State = File.Load(*FCabContent::Current(), Its);
	if (!Is.IsGood()) { return Is; }
	Is.Rank = Its.Rank(*FCabContent::Current());
	Is.JobsDone = Its.JobsDone;
	Is.PlayedS = Its.PlayedS;
	for (const FString& One : { File.Path, File.New(), File.Before() }) { Is.At = FMath::Max(Is.At, IFileManager::Get().GetTimeStamp(*One)); }
	return Is;
}

int32 UCabSaves::Newest() const
{
	int32 Best = 0;
	FDateTime At = FDateTime::MinValue();
	for (int32 i = 1; i <= Slots; ++i)
	{
		const FCabSaveSlot Is = Look(i);
		if (Is.IsGood() && (Best == 0 || Is.At > At)) { Best = i; At = Is.At; }
	}
	return Best;
}

void UCabSaves::Use(int32 InSlot, bool bNew)
{
	Slot = FMath::Clamp(InSlot, 1, Slots);
	bLeaveAlone = false;
	FCabProgress& Mine = Player(0);
	Mine = FCabProgress::New(*FCabContent::Current());
	if (Where.IsEmpty()) { return; }
	if (bNew)
	{
		const FCabSaveFile Old(FileOf(Slot));
		IFileManager& Files = IFileManager::Get();
		const FString Aside = Old.Path + TEXT(".replaced");
		// All three, or the game that was there would come back if the new one is ever damaged
		for (const FString& One : { Old.Before(), Old.New(), Old.Path }) { if (Files.FileExists(*One)) { Files.Move(*Aside, *One, true, false, false, true); } }
		UE_LOG(LogCabSaves, Display, TEXT("A new game in slot %d"), Slot);
		Save();
		return;
	}
	const FCabSaveFile File(FileOf(Slot));
	switch (File.Load(*FCabContent::Current(), Mine))
	{
	case FCabSaveFile::EFound::Nothing:
		UE_LOG(LogCabSaves, Display, TEXT("A new game, to be saved in %s"), *Where);
		break;
	case FCabSaveFile::EFound::Good:
		UE_LOG(LogCabSaves, Display, TEXT("Loaded %d marks and %d jobs, driving the %s"), Mine.Marks, Mine.JobsDone, *Mine.Driving);
		break;
	case FCabSaveFile::EFound::Previous:
		UE_LOG(LogCabSaves, Warning, TEXT("The save was damaged. The one before it has %d marks and %d jobs"), Mine.Marks, Mine.JobsDone);
		File.SetAside();
		break;
	case FCabSaveFile::EFound::Damaged:
		UE_LOG(LogCabSaves, Error, TEXT("The save cannot be read, and there is no good copy. It was put aside in %s"), *Where);
		File.SetAside();
		break;
	case FCabSaveFile::EFound::TooNew:
		UE_LOG(LogCabSaves, Error, TEXT("The save is from a newer version of the game. It is left alone, and nothing is saved"));
		bLeaveAlone = true;
		break;
	}
}

FCabProgress& UCabSaves::Player(int32 Index)
{
	TSharedPtr<FCabProgress>& Found = Players.FindOrAdd(Index);
	if (!Found) { Found = MakeShared<FCabProgress>(FCabProgress::New(*FCabContent::Current())); }
	return *Found;
}

void UCabSaves::Save()
{
	if (Where.IsEmpty() || bLeaveAlone) { return; }
	if (!FCabSaveFile(FileOf(Slot)).Save(Player(0))) { UE_LOG(LogCabSaves, Error, TEXT("The game could not be saved in %s"), *Where); }
}
