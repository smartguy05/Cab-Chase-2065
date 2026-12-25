#include "CabContentParts.h"

#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabContent, Log, All);

/** Loads the content as the game starts, so that nothing waits for it later, and writes in the log how it went. */
class FCabContentModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
		// The editor and its tools load it only if something asks
		if (GIsEditor || IsRunningCommandlet())
		{
			return;
		}
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		if (Content->IsReady())
		{
			UE_LOG(LogCabContent, Display, TEXT("The content is ready: %d missions, %d cabs, %d spoken lines"),
				Content->All(TEXT("missions")).Num(), Content->Cabs().Num(), Content->All(TEXT("script")).Num());
		}
		for (const FString& Problem : Content->Problems())
		{
			UE_LOG(LogCabContent, Error, TEXT("Our own content: %s"), *Problem);
		}
		for (const FCabPackReport& Pack : Content->Packs())
		{
			if (Pack.bOn)
			{
				UE_LOG(LogCabContent, Display, TEXT("Pack %s is on"), *Pack.Id);
			}
			else
			{
				UE_LOG(LogCabContent, Warning, TEXT("%s (Folder %s, problem %d, file \"%s\", at \"%s\")"), *Pack.Message, *Pack.Folder, (int32)Pack.Problem, *Pack.ProblemFile, *Pack.ProblemId);
			}
			if (!Pack.Ignored.IsEmpty())
			{
				UE_LOG(LogCabContent, Display, TEXT("Pack folder %s has %d files that the game does not use, such as %s"), *Pack.Folder, Pack.Ignored.Num(), *Pack.Ignored[0]);
			}
		}
		for (const FCabOverride& Change : Content->Overrides())
		{
			const FCabItem* Item = Change.Id.IsEmpty() ? nullptr : Content->Find(Change.Table, Change.Id);
			const FCabValue Now = Item ? CabContent::Dig(Item->Fields, Change.Field) : Content->Value(Change.Table, Change.Field);
			UE_LOG(LogCabContent, Display, TEXT("%s changed what %s had set: %s %s %s is now %s"), *Change.Winner, *Change.Loser, *Change.Table, *Change.Id, *Change.Field, *CabContent::Write(Now));
		}
	}
};

IMPLEMENT_MODULE(FCabContentModule, CabContent)
