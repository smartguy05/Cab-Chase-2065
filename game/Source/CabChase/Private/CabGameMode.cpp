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
	const int32 Index = Player->GetLocalPlayer() ? Player->GetLocalPlayer()->GetIndexInGameInstance() : 0;
	const FRotator Facing(0, -District->StartHeading, 0); // Unreal's Y points south
	RestartPlayerAtTransform(NewPlayer, FTransform(Facing, CabUnits::ToUnreal(District->StartFor(Index))));
	if (ACabPawn* Cab = Cast<ACabPawn>(NewPlayer->GetPawn()))
	{
		if (!UCabNavigator::Of(Cab))
		{
			UCabNavigator* Navigator = NewObject<UCabNavigator>(Cab, TEXT("Navigator"));
			Navigator->RegisterComponent();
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
				UCabWanted::Of(Caught)->Forget();
			});
		}
		// A wreck goes back to the garage. Until there is one, that is the start, and the repair is free
		Cab->OnWreckOver.AddWeakLambda(this, [Index](ACabPawn* Wreck)
		{
			const FCabGreyDistrict* Here = FCabGreyDistrict::Current();
			Wreck->PutAt(Here->StartFor(Index), Here->StartHeading);
			Wreck->Damage()->RepairTo(100);
			if (UCabWanted* Wanted = UCabWanted::Of(Wreck)) { Wanted->Forget(); }
		});
	}
}
