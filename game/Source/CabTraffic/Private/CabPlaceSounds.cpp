#include "CabPlaceSounds.h"

#include "CabContent.h"
#include "CabUnits.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabPlaceSounds, Log, All);

ACabPlaceSounds::ACabPlaceSounds()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabPlaceSounds::Build()
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double NearM = Content->Tuning(TEXT("sounds.sight_near_m")).Get(0);
	FarM = Content->Tuning(TEXT("sounds.sight_far_m")).Get(0);
	const TSharedPtr<FJsonValue> List = Content->Value(TEXT("tuning"), TEXT("sounds.places"));
	if (!List || List->Type != EJson::Object || FarM <= NearM) { UE_LOG(LogCabPlaceSounds, Error, TEXT("No landmark is heard: sounds.places is missing")); return; }
	for (const auto& Row : List->AsObject()->Values)
	{
		const FString Id(Row.Key);
		const FCabItem* Place = Content->Find(TEXT("map/places/places"), Id);
		const FString Kind = Row.Value->AsString(); // A name would forget which letters are large
		const double Loud = Content->Tuning(FString(TEXT("sounds.loud.")) + Kind).Get(0);
		if (!Place || Loud <= 0) { UE_LOG(LogCabPlaceSounds, Error, TEXT("%s is not heard: it is not on the map, or its sound has no loudness"), *Id); continue; }
		USceneComponent* From = NewObject<USceneComponent>(this, *(TEXT("At_") + Id));
		From->SetupAttachment(RootComponent);
		From->SetWorldLocation(CabUnits::ToUnreal(FVector(Place->Number(TEXT("x")).Get(0), Place->Number(TEXT("y")).Get(0), Place->Number(TEXT("floor")).Get(0) * CabUnits::FloorM)));
		From->RegisterComponent();
		FOne& One = All.AddDefaulted_GetRef();
		One.Kind = *Kind;
		One.At = From->GetComponentLocation();
		One.Loud = Loud;
		One.Loop.Fit(From, *(TEXT("Sound_") + Id), NearM, FarM - NearM);
	}
	UE_LOG(LogCabPlaceSounds, Display, TEXT("%d landmarks are heard"), All.Num());
}

void ACabPlaceSounds::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	for (FOne& One : All)
	{
		bool bNear = false;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APawn* Who = It->IsValid() ? (*It)->GetPawn() : nullptr;
			bNear |= Who && FVector::DistSquared(Who->GetActorLocation(), One.At) < FMath::Square(FarM * CabUnits::CmPerM);
		}
		if (!bNear) { One.Loop.Stop(); continue; }
		if (!One.Loop.Sounds()) { UE_LOG(LogCabPlaceSounds, Verbose, TEXT("%s is heard"), *One.Kind.ToString()); }
		One.Loop.Feed(One.Loud, [&](TArrayView<int16> Out) { One.Voice.Make(Out, One.Kind); });
	}
}
