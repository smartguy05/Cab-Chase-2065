#include "CabLifts.h"

#include "CabContent.h"
#include "CabFacing.h"
#include "CabHorn.h"
#include "CabMoving.h"
#include "CabObstacle.h"
#include "CabPawn.h"
#include "CabSignals.h"
#include "CabUnits.h"
#include "CabVoices.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabLifts, Log, All);

namespace
{
	// As the model is: its doors are 14 by 10 m, and its deck 12 m deep
	constexpr double HalfWideM = 7, HighM = 10, DeepM = 12, WallM = 0.8, BackM = 10.7, FrontM = -6, UnderM = 4;
	constexpr double FreeM = 1.4, AsideMs = 2.5, TurnsDegS = 75; // How a cab is moved and turned in there
	constexpr double PushMs2 = 5, InM = 3.2; // A cab is in when its middle is so far behind the doors
}

FCabLiftNumbers FCabLiftNumbers::Read(const FCabContent& Content)
{
	auto N = [&](const TCHAR* Name) { return Content.Tuning(FString(TEXT("freight_lift.")) + Name).Get(0); };
	FCabLiftNumbers Out;
	Out.ArrivesS = N(TEXT("arrives_within_s")), Out.CalledM = N(TEXT("called_within_m")), Out.OpensM = N(TEXT("opens_within_m")), Out.ShutsS = N(TEXT("doors_shut_after_s"));
	Out.SpeedMs = N(TEXT("speed_ms")), Out.StaysS = N(TEXT("stays_s")), Out.SlideS = FMath::Max(0.1, N(TEXT("doors_slide_s"))), Out.ComesFromM = N(TEXT("comes_from_m"));
	Out.DrawsMs = N(TEXT("draws_in_below_kmh")) / 3.6;
	return Out;
}

double FCabLiftCar::FarInM(double LongM) { return FMath::Max(InM + 0.5, LongM / 2 + FreeM); }

bool FCabLiftCar::DrawsIn(const FCabLiftNumbers& N, double Behind, double LongM, double Ahead, double InMs)
{
	// Whoever flies out again is let go, and so is whoever stands there nose first after a ride
	constexpr double NoseInM = 1, LooksIn = 0.7, LeavesMs = -0.3;
	return Behind + LongM / 2 > NoseInM && Behind < FarInM(LongM) && Ahead > LooksIn && InMs > LeavesMs && InMs < N.DrawsMs;
}

int32 FCabLiftCar::Next() const
{
	if (bGoes) { return At; }
	return Stops.IsValidIndex(At + Way) ? At + Way : At - Way;
}

bool FCabLiftCar::Change()
{
	if (!bGoes)
	{
		if (!Stops.IsValidIndex(At + Way) || !Stops.IsValidIndex(At - Way)) { return false; }
		Way = -Way;
		return true;
	}
	// On through the next stop, if there is one behind it and it can still pass
	if (!Stops.IsValidIndex(At + Way)) { return false; }
	At += Way;
	return true;
}

void FCabLiftCar::Step(const FCabLiftNumbers& N, int32 Called, bool bNear, bool bIn, bool bDoorway, double Dt)
{
	if (bGoes)
	{
		const double Left = Stops[At] - Z, Top = bRidden ? N.SpeedMs : FMath::Max(N.SpeedMs, N.ComesFromM / FMath::Max(1.0, N.ArrivesS - 4));
		Ms = FMath::Min3(Ms + PushMs2 * Dt, Top, FMath::Sqrt(2 * PushMs2 * FMath::Abs(Left)) + 0.1);
		const double By = Ms * Dt;
		if (FMath::Abs(Left) > By) { Z += FMath::Sign(Left) * By; return; }
		Z = Stops[At];
		Ms = 0;
		bGoes = false;
		StayS = bRidden ? N.StaysS : 0;
		InS = 0;
		if (!Stops.IsValidIndex(At + Way)) { Way = -Way; }
		return;
	}
	StayS = bIn ? FMath::Max(0.0, StayS - Dt) : 0;
	InS = bIn && Open >= 1 && StayS <= 0 ? InS + Dt : bIn && Open < 1 && InS > N.ShutsS ? InS : 0;
	const bool bShuts = bIn ? InS > N.ShutsS : Called != At || !bNear;
	// It never shuts on anybody
	if (!bShuts) { Open = FMath::Min(1.0, Open + Dt / N.SlideS); }
	else if (!bDoorway) { Open = FMath::Max(0.0, Open - Dt / N.SlideS); }
	if (Open > 0) { return; }
	if (bIn)
	{
		const int32 To = Next();
		bRidden = bGoes = true;
		Way = To > At ? 1 : -1;
		At = To;
	}
	else if (Called != INDEX_NONE && Called != At)
	{
		// However far away it was, it is there in time. Nobody has seen where it came from
		const double Left = Stops[Called] - Z;
		if (FMath::Abs(Left) > N.ComesFromM) { Z = Stops[Called] - FMath::Sign(Left) * N.ComesFromM; }
		Way = Called > At ? 1 : -1;
		At = Called;
		bRidden = false;
		bGoes = true;
	}
}

ACabLifts::ACabLifts()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ACabLifts::Build(const FJsonObject& Streets)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Numbers = FCabLiftNumbers::Read(*Content);
	UMaterialInterface* Letters = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Letters.M_Letters")), * Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (!Streets.TryGetArrayField(TEXT("lifts"), Rows)) { UE_LOG(LogCabLifts, Error, TEXT("There are no freight lifts: run tools/grey_district/lifts.py and streets.py")); return; }
	auto Words = [&](USceneComponent* On, const FString& Text, const FVector& Cm, double HighCm)
	{
		UTextRenderComponent* Its = NewObject<UTextRenderComponent>(this);
		if (Letters) { Its->SetTextMaterial(Letters); }
		Its->SetText(FText::FromString(Text));
		Its->SetWorldSize(HighCm);
		Its->SetHorizontalAlignment(EHTA_Center);
		Its->SetVerticalAlignment(EVRTA_TextCenter);
		Its->SetTextRenderColor(FColor(255, 214, 150));
		Its->SetupAttachment(On);
		Its->SetRelativeLocationAndRotation(Cm, FRotator(0, 90, 0)); // To be read from outside the doors
		Its->RegisterComponent();
		return Its;
	};
	for (const TSharedPtr<FJsonValue>& One : *Rows)
	{
		const FJsonObject& Its = *One->AsObject();
		const TArray<TSharedPtr<FJsonValue>>& Place = Its.GetArrayField(TEXT("at"));
		FLift Lift;
		Lift.Id = Its.GetStringField(TEXT("id")), Lift.Name = Its.GetStringField(TEXT("name"));
		Lift.Foot = CabFacing(FVector(Place[0]->AsNumber(), Place[1]->AsNumber(), 0), Its.GetNumberField(TEXT("heading")), 0);
		for (const TSharedPtr<FJsonValue>& Floor : Its.GetArrayField(TEXT("floors")))
		{
			Lift.Floors.Add(FMath::RoundToInt32(Floor->AsNumber()));
			Lift.Car.Stops.Add(Lift.Floors.Last() * CabUnits::FloorM);
		}
		Lift.Car.At = Lifts.Num() % Lift.Floors.Num(); // Not all at the same height
		Lift.Car.Z = Lift.Car.Stops[Lift.Car.At];
		Lift.Carriage = NewObject<USceneComponent>(this);
		Lift.Carriage->SetupAttachment(RootComponent);
		Lift.Carriage->RegisterComponent();
		auto Part = [&](const FString& Name) -> UStaticMeshComponent*
		{
			UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Places/%s/SM_%s.SM_%s"), *Name, *Name, *Name));
			if (!Mesh) { UE_LOG(LogCabLifts, Error, TEXT("The model %s was not found"), *Name); return nullptr; }
			UStaticMeshComponent* It = NewObject<UStaticMeshComponent>(this);
			CabMoves(*It);
			It->SetStaticMesh(Mesh);
			It->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
			It->SetupAttachment(Lift.Carriage);
			It->RegisterComponent();
			return It;
		};
		if (UStaticMeshComponent* Whole = Part(TEXT("freight_lift")); Whole && Paint)
		{
			Lift.Lamps = UMaterialInstanceDynamic::Create(Paint, this);
			Lift.Lamps->SetVectorParameterValue(TEXT("Colour"), FLinearColor::Black);
			Lift.Lamps->SetScalarParameterValue(TEXT("GlowPower"), Content->Tuning(TEXT("doors.lamp_power")).Get(1));
			Paints.Add(Lift.Lamps);
			for (const FName Slot : Whole->GetMaterialSlotNames()) { if (Slot.ToString().Contains(TEXT("Clear"))) { Whole->SetMaterialByName(Slot, Lift.Lamps); } }
		}
		for (const TCHAR* Side : { TEXT("L"), TEXT("R") })
		{
			for (int32 k = 1; k <= 3; ++k)
			{
				// As the model has it, it is open. Shut, each leaf covers its own sixth
				if (UStaticMeshComponent* Leaf = Part(FString::Printf(TEXT("freight_door_%s%d"), Side, k)))
				{
					const double Sixth = HalfWideM * 2 / 6, Shut = (*Side == 'L' ? -1 : 1) * (k - 0.5) * Sixth * CabUnits::CmPerM;
					Lift.Leaves.Add({ Leaf, Shut - Leaf->GetStaticMesh()->GetBoundingBox().GetCenter().X });
				}
			}
		}
		// Plain walls, or the cab would catch on every rail of the model
		auto Wall = [&](const FVector& MiddleM, const FVector& HalfM)
		{
			UBoxComponent* It = NewObject<UBoxComponent>(this);
			CabMoves(*It);
			It->SetBoxExtent(HalfM * CabUnits::CmPerM);
			It->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			It->SetCollisionObjectType(ECC_WorldDynamic);
			It->SetupAttachment(Lift.Carriage);
			It->SetRelativeLocation(FVector(MiddleM.X, -MiddleM.Y, MiddleM.Z) * CabUnits::CmPerM); // Unreal's Y is the other way round
			It->RegisterComponent();
			return It;
		};
		for (const double s : { -1.0, 1.0 }) { Wall(FVector(s * (HalfWideM + 1.7), DeepM / 2, HighM / 2), FVector(1.7, DeepM / 2 + 0.5, HighM / 2)); }
		// The back one is before its struts and its board, or the camera looks at them from inside
		Wall(FVector(0, (BackM + DeepM + WallM) / 2, HighM / 2), FVector(HalfWideM, (DeepM + WallM - BackM) / 2, HighM / 2));
		Wall(FVector(0, DeepM / 2, -0.6), FVector(HalfWideM + 3.4, DeepM / 2 + 0.5, 0.75));
		Wall(FVector(0, DeepM / 2, HighM + 1.5), FVector(HalfWideM + 3.4, DeepM / 2 + 0.5, 1.5));
		Lift.Plate = Wall(FVector(0, 0, HighM / 2), FVector(HalfWideM, 0.5, HighM / 2));
		Lift.Says = Words(Lift.Carriage, FString(), FVector(0, -(DeepM - 0.9), 7.2) * CabUnits::CmPerM, 90);
		// Also over the doors, for whoever looks out
		Lift.SaysOut = Words(Lift.Carriage, FString(), FVector(0, -1.1, 8.6) * CabUnits::CmPerM, 75);
		Lift.SaysOut->SetRelativeRotation(FRotator(0, -90, 0));
		for (int32 i = 0; i < Lift.Floors.Num(); ++i)
		{
			USceneComponent* At = NewObject<USceneComponent>(this);
			At->SetupAttachment(RootComponent);
			At->SetWorldTransform(FTransform(FVector(0, 0, Lift.Car.Stops[i] * CabUnits::CmPerM)) * Lift.Foot);
			At->RegisterComponent();
			constexpr double BoardM = -9.2 - 0.35, HighOnM = 14.3; // The board of tools/rooms/lifts.py
			Words(At, Content->Fill(Content->Text(TEXT("lift.board")).Get(FString()), { { TEXT("name"), Lift.Name }, { TEXT("floor"), FString::FromInt(Lift.Floors[i]) } }).ToUpper(), FVector(0, -BoardM, HighOnM) * CabUnits::CmPerM, 190);
		}
		Lifts.Add(Lift);
		Show(Lifts.Last());
	}
	UE_LOG(LogCabLifts, Display, TEXT("%d freight lifts"), Lifts.Num());
}

FVector ACabLifts::Local(const FLift& Lift, const FVector& CabM) const
{
	const FVector In = Lift.Foot.InverseTransformPosition(CabUnits::ToUnreal(CabM)) / CabUnits::CmPerM;
	return FVector(In.X, -In.Y - FrontM, In.Z - Lift.Car.Z + UnderM);
}

int32 ACabLifts::In(const FVector& CabM) const
{
	return Lifts.IndexOfByPredicate([&](const FLift& One)
	{
		const FVector At = Local(One, CabM);
		return FMath::Abs(At.X) < HalfWideM && At.Y > InM && At.Y < DeepM && At.Z > -0.5 && At.Z < HighM;
	});
}

bool ACabLifts::KeepsOut(const FVector& PlaceM, double LongM, FVector& OutWay) const
{
	for (const FLift& One : Lifts)
	{
		const FVector At = Local(One, PlaceM);
		if (FMath::Abs(At.X) > HalfWideM || At.Y < -LongM / 2 - 0.6 || At.Y > DeepM || At.Z < -0.5 || At.Z > HighM) { continue; }
		const FVector Out = One.Foot.TransformVectorNoScale(FVector(0, 1, 0));
		OutWay = FVector(Out.X, -Out.Y, 0);
		return true;
	}
	return false;
}

bool ACabLifts::Near(const FVector& CabM, double M) const
{
	double Heading;
	for (int32 i = 0; i < Lifts.Num(); ++i)
	{
		for (int32 k = 0; k < Lifts[i].Floors.Num(); ++k) { if (FVector::Dist(CabM, Before(i, k, 0, Heading)) < M) { return true; } }
	}
	return false;
}

bool ACabLifts::Hides(const FVector& CabM) const
{
	const int32 Its = In(CabM);
	return Its != INDEX_NONE && Lifts[Its].Car.IsShut();
}

FVector ACabLifts::Before(int32 Lift, int32 Stop, double M, double& OutHeading) const
{
	const FLift& Its = Lifts[Lift];
	const FVector At = CabUnits::FromUnreal(Its.Foot.TransformPosition(FVector(0, -(FrontM - M), Its.Car.Stops[Stop]) * CabUnits::CmPerM));
	const FVector To = CabUnits::FromUnreal(Its.Foot.TransformPosition(FVector(0, 0, Its.Car.Stops[Stop]) * CabUnits::CmPerM)) - At;
	OutHeading = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
	return At;
}

void ACabLifts::Show(FLift& Lift)
{
	Lift.Carriage->SetWorldTransform(FTransform(FVector(0, -FrontM, Lift.Car.Z - UnderM) * CabUnits::CmPerM) * Lift.Foot);
	const double Shut = 1 - FMath::SmoothStep(0.0, 1.0, Lift.Car.Open);
	for (const TPair<UStaticMeshComponent*, double>& One : Lift.Leaves) { One.Key->SetRelativeLocation(FVector(One.Value * Shut, 0, 0)); }
	if (Lift.Lamps) { Lift.Lamps->SetVectorParameterValue(TEXT("Glow"), Lift.Car.Open >= 1 ? CabSignals::Good() : Lift.Car.Open > 0 ? CabSignals::Fair() : CabSignals::Bad()); }
	if (const int32 Next = Lift.Floors[Lift.Car.Next()]; Next != Lift.Said)
	{
		Lift.Said = Next;
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		for (UTextRenderComponent* One : { Lift.Says, Lift.SaysOut }) { One->SetText(FText::FromString(Content->Fill(Content->Text(TEXT("lift.next")).Get(FString()), { { TEXT("floor"), FString::FromInt(Next) } }).ToUpper())); }
	}
}

void ACabLifts::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TArray<ACabPawn*, TInlineAllocator<4>> Cabs;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { if (It->Flight()) { Cabs.Add(*It); } }
	for (FLift& Lift : Lifts)
	{
		int32 Called = INDEX_NONE;
		double Nearest = Numbers.CalledM;
		TArray<ACabPawn*, TInlineAllocator<4>> Aboard;
		bool bHonks = false, bHeard = false;
		for (ACabPawn* Cab : Cabs)
		{
			const FVector Place = Cab->Flight()->State.Place, At = Local(Lift, Place);
			if (FMath::Square(At.X) + FMath::Square(At.Y) > FMath::Square(Numbers.CalledM + DeepM)) { continue; }
			bHeard = true;
			if (FMath::Abs(At.X) < HalfWideM && At.Y > InM && At.Y < DeepM && At.Z > -0.5 && At.Z < HighM) { Aboard.Add(Cab); bHonks |= Cab->IsHonking(); continue; }
			for (int32 i = 0; i < Lift.Car.Stops.Num(); ++i)
			{
				double Heading;
				const double Away = FVector::Dist(Place, Before(int32(&Lift - Lifts.GetData()), i, 0, Heading));
				if (Away < Nearest) { Nearest = Away; Called = i; }
			}
		}
		FCabLiftCar& Car = Lift.Car;
		if (Aboard.IsEmpty() && Called == INDEX_NONE && !Car.bGoes && Car.IsShut()) { continue; }
		const bool bHonked = bHonks && !Lift.bHonked;
		Lift.bHonked = bHonks;
		const FVector Plate = Lift.Plate->GetComponentLocation();
		if (bHonked && Car.Change()) { CabHorn::Chime(this, Plate, true); }
		bool bDoorway = false;
		if (!Car.bGoes && Car.Open > 0)
		{
			TArray<FOverlapResult> Those;
			FCollisionObjectQueryParams Kinds(ECC_Pawn);
			Kinds.AddObjectTypesToQuery(ECC_WorldDynamic);
			Kinds.AddObjectTypesToQuery(ECC_Vehicle);
			GetWorld()->OverlapMultiByObjectType(Those, Plate, Lift.Plate->GetComponentQuat(), Kinds, FCollisionShape::MakeBox(Lift.Plate->GetUnscaledBoxExtent() + FVector(0, 20, 0)));
			bDoorway = Those.ContainsByPredicate([](const FOverlapResult& Each) { return Cast<ACabPawn>(Each.GetActor()) || Cast<ICabObstacle>(Each.GetActor()); });
		}
		// A cab with its tail in the doorway looks as if it were in, and the doors would wait for it for ever
		if (!Car.bGoes && Car.Open >= 1)
		{
			const FVector Inwards = -Lift.Foot.TransformVectorNoScale(FVector(0, 1, 0));
			for (ACabPawn* Cab : Cabs)
			{
				const FCabFlightState& State = Cab->Flight()->State;
				const FVector At = Local(Lift, State.Place), Velocity = State.Velocity();
				const double LongM = Cab->Flight()->Numbers().SizeM.X, Nose = FMath::DegreesToRadians(State.Nose);
				if (FMath::Abs(At.X) > HalfWideM || At.Z < -0.5 || At.Z > HighM) { continue; }
				const double Ahead = FMath::Cos(Nose) * Inwards.X - FMath::Sin(Nose) * Inwards.Y, InMs = Velocity.X * Inwards.X - Velocity.Y * Inwards.Y;
				if (!FCabLiftCar::DrawsIn(Numbers, At.Y, LongM, Ahead, InMs)) { continue; }
				const FVector Aside = FVector(-FMath::Sign(At.X) * FMath::Max(0.0, FMath::Abs(At.X) - 3), FCabLiftCar::FarInM(LongM) + 0.2 - At.Y, 0).GetClampedToMaxSize(AsideMs * DeltaSeconds);
				Cab->TakeAlong(Lift.Foot.TransformVectorNoScale(FVector(Aside.X, -Aside.Y, 0)) * CabUnits::CmPerM);
			}
		}
		const double Was = Car.Z, WasOpen = Car.Open;
		const bool bWent = Car.bGoes;
		Car.Step(Numbers, Called, Nearest < Numbers.OpensM, Aboard.Num() > 0, bDoorway, DeltaSeconds);
		if (bWent && !Car.bGoes) { Lift.Watched = INDEX_NONE; }
		Lift.Plate->SetCollisionEnabled(Car.Open < 0.85 ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Show(Lift);
		// Everybody on board goes with it
		if (Car.bGoes && Car.bRidden)
		{
			// It comes out nose first, as out of every lift, and far enough in front for its player to see it
			const FVector Out = Lift.Foot.TransformVectorNoScale(FVector(0, 1, 0));
			const double Heading = FMath::RadiansToDegrees(FMath::Atan2(-Out.Y, Out.X));
			for (int32 i = 0; i < Aboard.Num(); ++i)
			{
				const FCabFlightState& State = Aboard[i]->Flight()->State;
				const FVector Size = Aboard[i]->Flight()->Numbers().SizeM, Here = Local(Lift, State.Place);
				const FVector To((i - (Aboard.Num() - 1) * 0.5) * (Size.Y + 1), FCabLiftCar::FarInM(Size.X), UnderM * 0.75);
				FVector Aside = To - Here;
				Aside.Z += (Was - Car.Z); // Its deck has moved already
				Aside = Aside.GetClampedToMaxSize(AsideMs * DeltaSeconds);
				const double Turn = CabFlight::TurnBetween(State.Nose, Heading);
				Aboard[i]->TakeAlong(Lift.Foot.TransformVectorNoScale(FVector(Aside.X, -Aside.Y, Aside.Z)) * CabUnits::CmPerM + FVector(0, 0, (Car.Z - Was) * CabUnits::CmPerM), FMath::Clamp(Turn * 2, -TurnsDegS, TurnsDegS) * DeltaSeconds);
			}
		}
		else if (const FVector By(0, 0, (Car.Z - Was) * CabUnits::CmPerM); !By.IsZero()) { for (ACabPawn* Cab : Aboard) { Cab->TakeAlong(By); } }
		if (bHeard && ((WasOpen > 0) != (Car.Open > 0))) { CabHorn::Thud(this, Plate, 0.5); }
		if (bHeard && bWent != Car.bGoes) { CabVoices::Bell(this, Plate, 1); }
		if (bWent != Car.bGoes) { UE_LOG(LogCabLifts, Log, TEXT("%s %s floor %d%s"), *Lift.Name, Car.bGoes ? TEXT("leaves for") : TEXT("is at"), Lift.Floors[Car.At], Aboard.Num() ? TEXT(", with a cab") : TEXT("")); }
	}
}
