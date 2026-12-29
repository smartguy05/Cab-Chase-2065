#include "CabGameMode.h"

#include "CabCity.h"
#include "CabGreyDistrict.h"
#include "CabInputGame.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabLaw.h"
#include "CabUnits.h"
#include "CabWanted.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// Puts a cab in the nearest lane, facing along it, so that the first thing you see is where to fly. Players start one behind the other.
	void PutInLane(ACabPawn& Cab, int32 Index)
	{
		const UCabCity* City = UCabCity::Of(&Cab);
		if (!City || !City->IsOpen() || !Cab.Flight()) { return; }
		const FCabLaneSpot Spot = City->Network().NearestOfficial(Cab.Flight()->State.Place, 400);
		if (!Spot.IsSet()) { return; }
		const FCabRouteLine& Line = City->Network().Lines()[Spot.Line];
		const double EndsM = 40, RightM = FMath::Min(3.0, Line.WidthM / 4), Length = Line.Path.LengthM();
		const double Along = FMath::Clamp(Spot.AlongM, FMath::Min(EndsM, Length / 2), FMath::Max(Length - EndsM, Length / 2));
		// A lane with two directions is taken whichever way has more of it ahead
		const bool bForward = Line.bOneWay || Along < Length / 2;
		FVector Way;
		const double Mine = FMath::Clamp(Along - (bForward ? 1 : -1) * Index * 15.0, 0.0, Length);
		FVector Place = Line.Path.At(Mine, &Way);
		Place.Z += Line.RiseM(bForward, Mine);
		if (!bForward) { Way = -Way; }
		Cab.PutAt(Place + CabLane::Right(Way) * RightM, FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)));
	}
	int32 IndexOf(const APlayerController* Player) { return Player && Player->GetLocalPlayer() ? Player->GetLocalPlayer()->GetIndexInGameInstance() : 0; }
}

ACabGameMode::ACabGameMode()
{
	PlayerControllerClass = ACabPlayerController::StaticClass();
	DefaultPawnClass = ACabPawn::StaticClass();
}

void ACabGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	// Until the city exists, every game is in one grey district. Step 2.2
	if (const FCabGreyDistrict* District = FCabGreyDistrict::Current())
	{
		if (ACabGreyTowers* Towers = GetWorld()->SpawnActor<ACabGreyTowers>()) { Towers->Build(*District); }
	}
}

void ACabGameMode::StartPlay()
{
	Super::StartPlay();
	FString Problem;
	UCabCity* City = UCabCity::Of(this);
	if (City && !City->Open(Problem)) { UE_LOG(LogTemp, Error, TEXT("LogCabCity: the city cannot open: %s"), *Problem); }
	// Whoever was here before the city opened. Later players are put there when they join
	for (FConstPlayerControllerIterator One = GetWorld()->GetPlayerControllerIterator(); One; ++One)
	{
		if (ACabPawn* Cab = One->IsValid() ? Cast<ACabPawn>((*One)->GetPawn()) : nullptr) { PutInLane(*Cab, IndexOf(One->Get())); }
	}
	UCabLaw* Law = UCabLaw::Of(this);
	if (Law && !Law->Open(Problem)) { UE_LOG(LogTemp, Error, TEXT("LogCabPolice: there are no police: %s"), *Problem); }
}

void ACabGameMode::RestartPlayer(AController* NewPlayer)
{
	const FCabGreyDistrict* District = FCabGreyDistrict::Current();
	const APlayerController* Player = Cast<APlayerController>(NewPlayer);
	if (!District || !Player)
	{
		Super::RestartPlayer(NewPlayer);
		return;
	}
	// Each player has their own place at the start, whoever joins first
	const int32 Index = IndexOf(Player);
	const FRotator Facing(0, -District->StartHeading, 0); // Unreal's Y points south
	RestartPlayerAtTransform(NewPlayer, FTransform(Facing, CabUnits::ToUnreal(District->StartFor(Index))));
	if (ACabPawn* Cab = Cast<ACabPawn>(NewPlayer->GetPawn()))
	{
		PutInLane(*Cab, Index);
		if (!UCabNavigator::Of(Cab))
		{
			UCabNavigator* Navigator = NewObject<UCabNavigator>(Cab, TEXT("Navigator"));
			Navigator->RegisterComponent();
			Navigator->bTours = true; // Until there are jobs to send you somewhere. Step 2.6
		}
		if (!UCabWanted::Of(Cab))
		{
			UCabWanted* Wanted = NewObject<UCabWanted>(Cab, TEXT("Wanted"));
			Wanted->RegisterComponent();
			// Until there are jobs to fail, whoever is caught starts again with a clean slate
			Wanted->OnCaughtOver.AddWeakLambda(this, [Index](ACabPawn* Caught)
			{
				const FCabGreyDistrict* Here = FCabGreyDistrict::Current();
				Caught->PutAt(Here->StartFor(Index), Here->StartHeading);
				PutInLane(*Caught, Index);
				UCabWanted::Of(Caught)->Forget();
			});
		}
		// The cab is back where it was. Until there are marks to pay with, the repair is free
		Cab->OnWreckOver.AddWeakLambda(this, [Index](ACabPawn* Wreck)
		{
			if (!Wreck->PutBack())
			{
				const FCabGreyDistrict* Here = FCabGreyDistrict::Current();
				Wreck->PutAt(Here->StartFor(Index), Here->StartHeading);
				PutInLane(*Wreck, Index);
				Wreck->Damage()->RepairTo(100);
			}
			if (UCabWanted* Wanted = UCabWanted::Of(Wreck)) { Wanted->Forget(); }
		});
	}
}
