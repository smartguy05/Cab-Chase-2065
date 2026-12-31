#include "CabJobs.h"

#include "CabContent.h"
#include "CabHeat.h"
#include "CabWanted.h"

// What passengers do for the player. docs/gameplay/systems-reference.md, Fares in numbers.
namespace
{
	TMap<FString, double> NumbersOf(const FCabItem& Fare, const TCHAR* Which)
	{
		TMap<FString, double> Out;
		const TSharedPtr<FJsonObject>* From = nullptr;
		if (Fare.Fields && Fare.Fields->TryGetObjectField(Which, From))
		{
			for (const auto& One : (*From)->Values) { if (One.Value && One.Value->Type == EJson::Number) { Out.Add(FString(One.Key), One.Value->AsNumber()); } }
		}
		return Out;
	}

	// Whoever is in the cab now, if they are one of the people of the story
	const FCabItem* Aboard(const FCabRide* Ride, const FCabContent& Content)
	{
		return Ride && Ride->IsAboard() && Ride->HasPassenger() && !Ride->Job().bOrdinary ? Content.Find(TEXT("fares/fares"), Ride->Job().Fare) : nullptr;
	}
}

bool UCabJobs::CanAsk() const
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabItem* Who = Aboard(Now.Get(), *Content);
	return !bHelped && Who && Wanted() && Wanted()->CanHelp(Who->Text(TEXT("assist")), NumbersOf(*Who, TEXT("assist_values")));
}

void UCabJobs::Ask()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabItem* Who = Aboard(Now.Get(), *Content);
	if (!Who || Who->Text(TEXT("assist")).IsEmpty() || !Wanted()) { return; }
	if (bHelped) { Tell(Content->Text(TEXT("job.assist_used")).Get(FString())); return; }
	if (!Wanted()->Help(Who->Text(TEXT("assist")), NumbersOf(*Who, TEXT("assist_values")))) { Tell(Content->Text(TEXT("job.assist_no")).Get(FString())); return; }
	bHelped = true;
	UE_LOG(LogTemp, Display, TEXT("%s helped: %s"), *Who->Id, *Who->Text(TEXT("assist")));
}

// Anders, whether anybody asked him or not.
void UCabJobs::AnyShots(double Seconds)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabItem* Who = Aboard(Now.Get(), *Content);
	const FCabHeat* Heat = Wanted() ? Wanted()->Heat() : nullptr;
	if (!Who || !Heat || Who->Text(TEXT("quirk")) != TEXT("anders_shoots")) { return; }
	const TMap<FString, double> Its = NumbersOf(*Who, TEXT("quirk_values"));
	if (Heat->Hunt() != ECabHunt::Pursuit || Heat->Level() < Its.FindRef(TEXT("needs_heat_level"))) { return; }
	GunS += Seconds;
	// He waits for a clear shot
	if (GunS < Its.FindRef(TEXT("every_s")) || !Wanted()->Shoot(Its.FindRef(TEXT("range_m")), Its.FindRef(TEXT("heat")))) { return; }
	GunS = 0;
	UE_LOG(LogTemp, Display, TEXT("Anders stopped one, Heat %.0f"), Heat->Heat());
}
