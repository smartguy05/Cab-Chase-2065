#include "CabCity.h"

#include "CabContent.h"
#include "CabDrones.h"
#include "CabDust.h"
#include "CabBooths.h"
#include "CabGates.h"
#include "CabGlows.h"
#include "CabLandmarks.h"
#include "CabLedgeActor.h"
#include "CabSigns.h"
#include "CabTrafficActors.h"
#include "CabTrams.h"
#include "CabUnits.h"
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
	GetWorld()->SpawnActor<ACabGlows>()->Build();
	GetWorld()->SpawnActor<ACabLandmarks>()->Build();
	UE_LOG(LogCabCity, Display, TEXT("The city is open: %d lines, %d giants, %d trains of %d cars, %d lane lights, %d lights far away"), Routes.Lines().Num(), Ships->Count(), Rail->Count(), Rail->Cars(), Markers->Count(), Markers->InStreams());
	return true;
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
