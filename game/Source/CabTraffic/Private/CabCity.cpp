#include "CabCity.h"

#include "CabContent.h"
#include "CabDrones.h"
#include "CabDust.h"
#include "CabBooths.h"
#include "CabGaps.h"
#include "CabGates.h"
#include "CabGlows.h"
#include "CabLandmarks.h"
#include "CabLedgeActor.h"
#include "CabSigns.h"
#include "CabTrafficActors.h"
#include "CabTrams.h"
#include "CabUnits.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabCity, Log, All);

UCabCity* UCabCity::Of(const UObject* Anything)
{
	const UWorld* World = Anything ? Anything->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UCabCity>() : nullptr;
}

bool UCabCity::Open(FString& OutProblem)
{
	if (bOpen) { return true; }
	if (!FCabRouteNetwork::Read(*FCabContent::Current(), Routes, OutProblem)) { return false; }
	bOpen = true;
	const double ClearM = FCabContent::Current()->Tuning(TEXT("gps.clear_m")).Get(0);
	Routes.SetAir([Weak = TWeakObjectPtr<const UWorld>(GetWorld()), ClearM](const FVector& From, const FVector& To)
	{
		// Buildings only. Whatever moves will be somewhere else by then
		return !Weak.IsValid() || !Weak->SweepTestByObjectType(CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(ClearM * CabUnits::CmPerM));
	});
	Moving = GetWorld()->SpawnActor<ACabTraffic>();
	Ships = GetWorld()->SpawnActor<ACabGiants>();
	Rail = GetWorld()->SpawnActor<ACabTrains>();
	Trolleys = GetWorld()->SpawnActor<ACabTrams>();
	Markers = GetWorld()->SpawnActor<ACabLaneMarkers>();
	FString Problem;
	// The city can be flown in without them, so a problem with one does not stop the rest
	if (!Moving->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There is no traffic: %s"), *Problem); }
	if (!Ships->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no giants: %s"), *Problem); }
	if (!Rail->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no trains: %s"), *Problem); }
	if (!Trolleys->Start(Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no trams: %s"), *Problem); }
	Couriers = GetWorld()->SpawnActor<ACabDrones>();
	if (!Couriers->Start(*Ships, Problem)) { UE_LOG(LogCabCity, Error, TEXT("There are no delivery drones: %s"), *Problem); }
	Markers->Build(Routes);
	GetWorld()->SpawnActor<ACabSigns>()->Build(Routes);
	GetWorld()->SpawnActor<ACabGates>()->Build(Routes);
	GetWorld()->SpawnActor<ACabLedges>()->Build(Routes);
	Painters = GetWorld()->SpawnActor<ACabBooths>();
	Painters->Build();
	GetWorld()->SpawnActor<ACabDust>();
	Lights = GetWorld()->SpawnActor<ACabGlows>();
	Lights->Build();
	Sights = GetWorld()->SpawnActor<ACabLandmarks>();
	Sights->Build();
	UE_LOG(LogCabCity, Display, TEXT("The city is open: %d lines, %d giants, %d trains of %d cars, %d lane lights, %d lights far away"), Routes.Lines().Num(), Ships->Count(), Rail->Count(), Rail->Cars(), Markers->Count(), Markers->InStreams());
	return true;
}

TArray<TPair<FString, FVector>> UCabCity::GapMarks() const
{
	TArray<TPair<FString, FVector>> Out;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TSharedPtr<FJsonValue> All = Content->Value(TEXT("tuning"), TEXT("gaps.those"));
	const TSharedPtr<FJsonObject>* Those = nullptr;
	if (!All || !All->TryGetObject(Those)) { return Out; }
	for (const auto& One : (*Those)->Values)
	{
		const FString Id(One.Key), Kind = CabGaps::Word(*Content, Id, TEXT("kind"));
		TOptional<FVector> At;
		if (Kind == TEXT("slot") && Sights) { At = Sights->MiddleOf(CabGaps::Word(*Content, Id, TEXT("model")), Content->TuningList(TEXT("gaps.those.") + Id + TEXT(".opening_m"))); }
		else if (Kind == TEXT("wheel") && Lights) { At = Lights->WheelMark(); }
		else if (Kind == TEXT("trams") && Trolleys) { At = Trolleys->WaitingPlace(); }
		else if (Kind == TEXT("into"))
		{
			// Over the hole where the first way begins. Inside of it nobody would see the mark
			const FString First = CabGaps::Word(*Content, Id, TEXT("from"));
			if (const FCabRouteLine* Line = Routes.Lines().FindByPredicate([&](const FCabRouteLine& Its) { return Its.Id == First; })) { At = Line->Path.Places[0] + FVector(0, 0, Content->Tuning(TEXT("map.chute_above_m")).Get(0)); }
		}
		else if (Kind == TEXT("way"))
		{
			const FString Way = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabRouteLine* Line = Routes.Lines().FindByPredicate([&](const FCabRouteLine& Its) { return Its.Id == Way; });
			if (!Line) { continue; }
			const double LongM = Line->Path.LengthM(), InM = Content->Tuning(TEXT("gaps.mark_in_m")).Get(0);
			Out.Emplace(Id, Line->Path.At(FMath::Min(InM, LongM / 2)));
			At = Line->Path.At(FMath::Max(LongM - InM, LongM / 2));
		}
		if (At) { Out.Emplace(Id, *At); }
	}
	return Out;
}

TArray<FString> UCabCity::GapsPassed(const FVector& FromM, const FVector& ToM, double Kmh, CabGaps::FRuns& Runs) const
{
	TArray<FString> Out;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TSharedPtr<FJsonValue> All = Content->Value(TEXT("tuning"), TEXT("gaps.those"));
	const TSharedPtr<FJsonObject>* Those = nullptr;
	// Nobody flies this far in a frame, so somebody was put there
	if (!All || !All->TryGetObject(Those) || FVector::Dist(FromM, ToM) > 20)
	{
		Runs.Reset();
		return Out;
	}
	// Whoever creeps through dares nothing. Between trams, it is they who are quick
	const bool bQuick = Kmh >= Content->Tuning(TEXT("gaps.from_kmh")).Get(0);
	for (const auto& One : (*Those)->Values)
	{
		const FString Id(One.Key), Its = TEXT("gaps.those.") + Id + TEXT("."), Kind = CabGaps::Word(*Content, Id, TEXT("kind"));
		if (Kind == TEXT("into"))
		{
			const FString First = CabGaps::Word(*Content, Id, TEXT("from")), Second = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabLaneSpot Spot = Routes.Nearest(ToM, [&](int32 Line) { return Routes.Lines()[Line].Id == First || Routes.Lines()[Line].Id == Second; }, 30);
			CabGaps::FRun& Run = Runs.FindOrAdd(Id);
			const FCabRouteLine* Line = Spot.IsSet() ? &Routes.Lines()[Spot.Line] : nullptr;
			if (!Line || FVector::Dist(ToM, Line->Path.At(Spot.AlongM)) > Line->WidthM / 2 + 3) { Run.Leave(); continue; }
			const double EachM = Content->Tuning(Its + TEXT("each_m")).Get(1);
			const bool bSecond = Line->Id == Second;
			if (Run.Step(CabGaps::Joined(bSecond, Spot.AlongM, Line->Path.LengthM(), EachM), EachM * 2, 1, bQuick) && bSecond) { Out.Add(Id); }
			continue;
		}
		if (Kind == TEXT("way"))
		{
			const FString Way = CabGaps::Word(*Content, Id, TEXT("route"));
			const FCabLaneSpot Spot = Routes.Nearest(ToM, [&](int32 Line) { return Routes.Lines()[Line].Id == Way; }, 40);
			CabGaps::FRun& Run = Runs.FindOrAdd(Id);
			// Streets are often taller than the way that is drawn in them
			const FVector Off = Spot.IsSet() ? ToM - Routes.Lines()[Spot.Line].Path.At(Spot.AlongM) : FVector::ZeroVector;
			if (!Spot.IsSet() || Off.Size2D() > Routes.Lines()[Spot.Line].WidthM / 2 + 2 || FMath::Abs(Off.Z) > Content->Tuning(TEXT("gaps.way_high_m")).Get(0)) { Run.Leave(); }
			else if (Run.Step(Spot.AlongM, Routes.Lines()[Spot.Line].Path.LengthM(), Content->Tuning(TEXT("gaps.way_share")).Get(1), Kmh >= Content->Tuning(Its + TEXT("from_kmh")).Get(0))) { Out.Add(Id); }
			continue;
		}
		const bool bDone = Kind == TEXT("slot") ? bQuick && Sights && Sights->Through(CabGaps::Word(*Content, Id, TEXT("model")), FromM, ToM, Content->TuningList(Its + TEXT("opening_m")))
			: Kind == TEXT("wheel") ? bQuick && Lights && Lights->ThroughWheel(FromM, ToM, Content->Tuning(Its + TEXT("clear_m")).Get(1))
			: Kind == TEXT("trams") && Trolleys && Trolleys->IsBetween(ToM);
		if (bDone) { Out.Add(Id); }
	}
	return Out;
}

void UCabCity::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bOpen) { return; }
	ClockS += DeltaSeconds;
	if (Ships) { Ships->Fly(ClockS); }
	if (Ships && Couriers) { Couriers->Fly(*Ships, DeltaSeconds); }
	if (Rail) { Rail->Fly(ClockS); }
	if (Trolleys) { Trolleys->Fly(ClockS); }
	if (Moving) { Moving->Fly(Routes, DeltaSeconds); }
}
