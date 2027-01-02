#include "CabGameMode.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabGreyDistrict.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabLaw.h"
#include "CabUnits.h"
#include "CabWanted.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PBDRigidsSolver.h"
#include "Physics/Experimental/PhysScene_Chaos.h"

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
	// Into a garage, with its nose to the door. Without one, into the player's own
	bool PutInGarage(ACabPawn& Cab, int32 Index, const FString& Id)
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		const FCabItem* Garage = Id.IsEmpty() ? nullptr : Content->Find(TEXT("map/places/places"), Id);
		if (!Garage) { Garage = Content->Find(TEXT("map/places/places"), TEXT("last_call")); }
		if (!Garage) { return false; }
		constexpr double ApartM = 4; // Two players may be there at once
		const FVector Place(Garage->Number(TEXT("x")).Get(0) + Index * ApartM, Garage->Number(TEXT("y")).Get(0), Garage->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		const double Heading = FCabGreyDistrict::Current()->StartHeading;
		// Its place on the map is outside, before the door. Where its model stands, the cab begins indoors
		const TArray<TSharedPtr<FJsonValue>>* Names = nullptr;
		const TArray<TSharedPtr<FJsonValue>>* Door = nullptr;
		if (Garage->Fields->TryGetArrayField(TEXT("models"), Names) && Names->Num() > 0 && Garage->Fields->TryGetArrayField(TEXT("door_m"), Door) && Door->Num() == 3)
		{
			const FName Name(*(*Names)[0]->AsString());
			if (const FCabGreyModel* Model = FCabGreyDistrict::Current()->Models.FindByPredicate([&](const FCabGreyModel& One) { return One.Id == Name; }))
			{
				constexpr double InM = 2.5; // From its middle to the door, so that the hood is not in the wall behind
				const FVector DoorM((*Door)[0]->AsNumber(), (*Door)[1]->AsNumber(), (*Door)[2]->AsNumber());
				// Models look at their own -Y
				const FVector Local(DoorM.X - Index * ApartM, -InM, DoorM.Z);
				Cab.PutAt(Model->Place + Local.RotateAngleAxis(Model->Yaw, FVector::UpVector), Model->Yaw - 90);
				return true;
			}
		}
		Cab.PutAt(Place, Heading);
		return true;
	}
	int32 IndexOf(const APlayerController* Player) { return Player ? UCabInputHost::Seat(Player->GetLocalPlayer()) : 0; }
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
	// Everything solid is there now. Without this, Unreal sorts all of it while the game is already open, and then adds all 81,000
	// bodies to what it sorted, one by one: the game stood still for half a second
	if (FPhysScene* Bodies = GetWorld()->GetPhysicsScene())
	{
		const double Began = FPlatformTime::Seconds();
		// While playing it does a little in each picture. Here nobody sees a picture yet
		TArray<TPair<IConsoleVariable*, int32>> Slices;
		auto For = [&Slices](const TCHAR* Name, int32 Value)
		{
			if (IConsoleVariable* Its = IConsoleManager::Get().FindConsoleVariable(Name)) { Slices.Emplace(Its, Its->GetInt()); Its->Set(Value, ECVF_SetByCode); }
		};
		For(TEXT("p.aabbtree.UseTimeSliceMillisecondBudget"), 0);
		For(TEXT("p.IterationsPerTimeSlice"), MAX_int32);
		For(TEXT("p.Chaos.AccelerationStructureTimeSlicingMaxBytesCopy"), MAX_int32);
		// The empty step makes what it sorts newer than what it knows, so that nothing is added again
		if (auto* Solver = Bodies->GetSolver())
		{
			Solver->AdvanceAndDispatch_External(0);
			Solver->WaitOnPendingTasks_External();
		}
		Bodies->Flush();
		for (const auto& One : Slices) { One.Key->Set(One.Value, ECVF_SetByCode); }
		UE_LOG(LogTemp, Display, TEXT("LogCabCity: everything solid was sorted in %.0f ms"), (FPlatformTime::Seconds() - Began) * 1000);
	}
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
		}
		if (!UCabWanted::Of(Cab))
		{
			UCabWanted* Wanted = NewObject<UCabWanted>(Cab, TEXT("Wanted"));
			Wanted->RegisterComponent();
			// Whoever is caught starts again with a clean slate
			Wanted->OnCaughtOver.AddWeakLambda(this, [Index](ACabPawn* Caught)
			{
				const FCabGreyDistrict* Here = FCabGreyDistrict::Current();
				Caught->PutAt(Here->StartFor(Index), Here->StartHeading);
				PutInLane(*Caught, Index);
				UCabWanted::Of(Caught)->Forget();
			});
		}
		if (!UCabJobs::Of(Cab))
		{
			UCabJobs* Jobs = NewObject<UCabJobs>(Cab, TEXT("Jobs"));
			// Films, tests and anything unattended begin at once, unless they ask for the title
			FString Script;
			Jobs->bAtTitle = Index == 0 && (FParse::Param(FCommandLine::Get(), TEXT("CabTitle"))
				|| !(GIsAutomationTesting || IsRunningCommandlet() || FApp::IsUnattended() || GIsEditor || FParse::Value(FCommandLine::Get(), TEXT("-CabScript="), Script)));
			Jobs->OnBegin.AddWeakLambda(this, [Index](ACabPawn* Mine)
			{
				// The developer was hit by traffic each time, when it began in a lane
				if (PutInGarage(*Mine, Index, UCabJobs::Of(Mine)->LastGarage())) { return; }
				const FCabGreyDistrict* Here = FCabGreyDistrict::Current();
				Mine->PutAt(Here->StartFor(Index), Here->StartHeading);
				PutInLane(*Mine, Index);
			});
			Jobs->RegisterComponent();
			Jobs->OnTow.AddWeakLambda(this, [Index](ACabPawn* Towed)
			{
				PutInGarage(*Towed, Index, TEXT("last_call"));
			});
		}
		// The cab is back where it was. UCabJobs sends the bill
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
