#include "CabJobs.h"

#include "CabContent.h"
#include "CabCity.h"
#include "CabFlightModel.h"
#include "CabHeat.h"
#include "CabLaw.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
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
	if (!Who || !Wanted()) { return; }
	if (!UCabWanted::KnowsHelp(Who->Text(TEXT("assist")))) { Tell(Content->Text(TEXT("job.no_assist")).Get(FString())); return; }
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

// ---- Favours of the help. systems-reference.md, Favours from the help

bool UCabJobs::FavourHelps(const FCabJob& Job) const
{
	const FString& Who = Owns().Favour;
	const UCabCity* City = UCabCity::Of(this);
	const UCabLaw* Law = UCabLaw::Of(this);
	if (Who.IsEmpty() || Job.bOrdinary || !Pinned || !City || !City->IsOpen() || !Law) { return false; }
	const TSharedPtr<FJsonValue> Kind = FCabContent::Current()->Value(TEXT("tuning"), TEXT("help.favours.") + Who + TEXT(".kind"));
	if (!Kind || Kind->AsString() != TEXT("show_cover")) { return false; }
	TArray<FVector> Gates;
	for (const FCabWatchPlace& One : Law->Gates()) { Gates.Add(One.Place); }
	return Pinned->Passes(City->Network(), Job, Gates);
}

// Posy knows the trucks: long and tall enough to stand between a cab and the scanner, and on the way to a gate.
void UCabJobs::ShowCover(TArray<FCabBlip>& Out) const
{
	const UCabCity* City = UCabCity::Of(this);
	const UCabLaw* Law = UCabLaw::Of(this);
	if (Using.IsEmpty() || !Now || Now->IsOver() || !City || !City->Traffic() || !City->Traffic()->Model() || !Law || !Cab() || !Cab()->Flight()) { return; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FString Its = TEXT("help.favours.") + Using + TEXT(".");
	const double WithinM = Content->Tuning(Its + TEXT("range_m")).Get(0), AheadM = Content->Tuning(Its + TEXT("gate_within_m")).Get(0), LongM = Content->Tuning(Its + TEXT("least_long_m")).Get(0), HighM = Content->Tuning(Its + TEXT("least_high_m")).Get(0);
	const FCabTrafficModel& Model = *City->Traffic()->Model();
	for (const FCabTrafficVehicle& One : Model.Vehicles())
	{
		const FVector& Size = Model.Tuned().Kinds[One.Kind].SizeM;
		if (Size.X < LongM || Size.Z < HighM || !City->Network().Lines().IsValidIndex(One.Line) || FVector::Dist(One.Place, Cab()->Flight()->State.Place) > WithinM) { continue; }
		const double Whole = City->Network().Lines()[One.Line].Path.LengthM();
		if (!Law->Gates().ContainsByPredicate([&](const FCabWatchPlace& Gate)
		{
			const double Left = (One.bForwards ? Gate.AlongM : Whole - Gate.AlongM) - One.AlongM;
			return Gate.Line == One.Line && Left > 0 && Left < AheadM;
		})) { continue; }
		// A truck from the side, with its cabin in front
		Out.Add({ One.Place, { { -8, 5 }, { -8, -5 }, { 3, -5 }, { 3, -1 }, { 8, -1 }, { 8, 5 }, { -8, 5 } }, FLinearColor(0.3f, 1.f, 0.6f), true });
	}
}
