#include "CabLaw.h"

#include "CabSofter.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabGreyDistrict.h"
#include "CabHeat.h"
#include "CabLifts.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabUnits.h"
#include "CabWatchers.h"
#include "CabWanted.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CabMoving.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabPolice, Log, All);

namespace
{
	FQuat Facing(const FVector& Way) { return FRotationMatrix::MakeFromXZ(FVector(Way.X, -Way.Y, Way.Z), FVector::UpVector).ToQuat(); }
	FVector ToData(const FVector& Unreal) { return FVector(Unreal.X, -Unreal.Y, Unreal.Z); }
}

// ---- The units

ACabPoliceUnits::ACabPoliceUnits() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

UStaticMesh* ACabPoliceUnits::ModelOf(ECabUnit Kind, bool bDented)
{
	const TCHAR* Names[] = { TEXT("wrench"), TEXT("snake"), TEXT("drip") };
	if (!ensure((int32)Kind < (int32)UE_ARRAY_COUNT(Names))) { return nullptr; }
	const FString Name = FString(Names[(int32)Kind]) + (bDented ? TEXT("_damaged") : TEXT(""));
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Police/%s/SM_%s.SM_%s"), *Name, *Name, *Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
}

ACabPoliceUnits::FBody ACabPoliceUnits::Build(const FCabPoliceUnit& Unit, const FCabUnitKind& Kind)
{
	FBody Out;
	Out.Unit = Unit.Id;
	const FString Name = FString::Printf(TEXT("%s_%d"), *Kind.Id, ++Made);
	const FVector Size = Kind.SizeM * CabUnits::CmPerM;
	UBoxComponent* Box = NewObject<UBoxComponent>(this, *Name);
	Box->SetBoxExtent(Size / 2, false);
	Box->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); // Or a car behind the cab would push the camera into it
	Box->SetCanEverAffectNavigation(false);
	Box->SetupAttachment(RootComponent);
	Box->RegisterComponent();
	Out.Solid = Box;
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	auto Light = [&](const TCHAR* Shape, const FVector& At, const FVector& Of, const FLinearColor& Colour) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* One = NewObject<UStaticMeshComponent>(this);
		CabMoves(*One);
		One->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape)));
		One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		One->SetCanEverAffectNavigation(false);
		One->SetCastShadow(false);
		One->SetupAttachment(Box);
		One->SetRelativeLocation(At * Size);
		One->SetRelativeScale3D(Of * Kind.SizeM);
		One->SetVisibility(false);
		One->RegisterComponent();
		if (Paint)
		{
			UMaterialInstanceDynamic* Shine = UMaterialInstanceDynamic::Create(Paint, this);
			Shine->SetVectorParameterValue(TEXT("Colour"), Colour);
			Shine->SetVectorParameterValue(TEXT("Glow"), Colour);
			Shine->SetScalarParameterValue(TEXT("GlowPower"), 35.f);
			One->SetMaterial(0, Shine);
		}
		return One;
	};
	UStaticMeshComponent* Look = NewObject<UStaticMeshComponent>(this);
	CabMoves(*Look);
	Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Look->SetCanEverAffectNavigation(false);
	Look->SetupAttachment(Box);
	Look->RegisterComponent();
	Out.Look = Look;
	UStaticMesh* Plain = nullptr;
	if (Unit.bPlain)
	{
		const FString Its = FCabContent::Current()->TuningText(TEXT("police.unmarked")).Get(FString()).TrimQuotes();
		Plain = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Traffic/%s/SM_%s.SM_%s"), *Its, *Its, *Its), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	if (UStaticMesh* Model = Plain ? Plain : ModelOf(Unit.Kind, false))
	{
		Look->SetStaticMesh(Model);
		Look->SetRelativeLocation(-Model->GetBoundingBox().GetCenter());
	}
	else { UE_LOG(LogCabPolice, Warning, TEXT("The model of %s was not found, so only its lights show"), *Kind.Id); }

	// The model's roof lights share their colours with its tail lights and thrusters. These cover them while they flash
	const FLinearColor Red(1.f, 0.02f, 0.02f), Blue(0.02f, 0.1f, 1.f);
	// Its searchlight, for whoever looks into it
	Out.Lamp = Light(TEXT("Sphere"), FVector(0.5, 0, 0), FVector(0.7) / Kind.SizeM, FLinearColor(0.78f, 0.92f, 1.f));
	if (Unit.Kind == ECabUnit::Drip) // One round lamp, in both colours by turns
	{
		Out.Red = Light(TEXT("Sphere"), FVector(0, 0, 0.44), FVector(0.52, 0.52, 0.17), Red);
		Out.Blue = Light(TEXT("Sphere"), FVector(0, 0, 0.44), FVector(0.52, 0.52, 0.17), Blue);
	}
	else if (Unit.Kind == ECabUnit::Snake)
	{
		Out.Red = Light(TEXT("Cube"), FVector(-0.165, -0.118, 0.388), FVector(0.036, 0.222, 0.055), Red);
		Out.Blue = Light(TEXT("Cube"), FVector(-0.165, 0.118, 0.388), FVector(0.036, 0.222, 0.055), Blue);
	}
	else
	{
		Out.Red = Light(TEXT("Cube"), FVector(0.094, -0.196, 0.4635), FVector(0.062, 0.31, 0.077), Red);
		Out.Blue = Light(TEXT("Cube"), FVector(0.094, 0.196, 0.4635), FVector(0.062, 0.31, 0.077), Blue);
	}
	return Out;
}

void ACabPoliceUnits::Show(const FCabPoliceModel& Model, double ClockS)
{
	constexpr double RingS = 0.6;
	constexpr int32 RingPieces = 40;
	Rings.RemoveAll([&](const FRing& One) { return ClockS - One.FromS > RingS; });
	if (Sparks)
	{
		TArray<FTransform> All;
		for (const FRing& One : Rings)
		{
			const double Share = (ClockS - One.FromS) / RingS, Out = One.ReachM * FMath::Sqrt(Share), Thick = 0.35 * (1 - Share);
			for (int32 i = 0; i < RingPieces; ++i)
			{
				const double Turn = UE_DOUBLE_TWO_PI * i / RingPieces;
				const FVector Side(FMath::Cos(Turn), FMath::Sin(Turn), 0);
				All.Add(FTransform(Facing(Side), CabUnits::ToUnreal(One.Place + Side * Out), FVector(Thick, FMath::Max(0.5, Out * 0.1), Thick)));
			}
		}
		Sparks->ClearInstances();
		if (All.Num()) { Sparks->AddInstances(All, false, true); }
	}
	Glitter(Model, ClockS);
	Sound(Model);
	for (int32 i = Bodies.Num() - 1; i >= 0; --i)
	{
		if (Model.Find(Bodies[i].Unit)) { continue; }
		if (UBoxComponent* Box = Bodies[i].Solid.Get())
		{
			TArray<USceneComponent*> Parts;
			Box->GetChildrenComponents(true, Parts);
			for (USceneComponent* One : Parts) { One->DestroyComponent(); }
			Box->DestroyComponent();
		}
		Bodies.RemoveAt(i);
	}
	for (const FCabPoliceUnit& Unit : Model.Units())
	{
		FBody* Body = Bodies.FindByPredicate([&](const FBody& One) { return One.Unit == Unit.Id; });
		if (!Body) { Body = &Bodies.Add_GetRef(Build(Unit, Model.Tuned().Kinds[(int32)Unit.Kind])); }
		UBoxComponent* Box = Body->Solid.Get();
		if (!Box) { continue; }
		Body->Velocity = Unit.Duty == ECabDuty::Disabled ? Unit.Thrown : Unit.Velocity();
		FQuat Turn = Facing(Unit.Way);
		if (Unit.Duty == ECabDuty::Disabled) { Turn *= FRotator(-15, 0, 25).Quaternion(); }
		else if (Unit.StunS > 0) { Turn *= FRotator(FMath::Sin(ClockS * 9 + Unit.Id) * 12, 0, 20 + FMath::Sin(ClockS * 13) * 6).Quaternion(); }
		Box->SetWorldLocationAndRotation(CabUnits::ToUnreal(Unit.Place), Turn, false, nullptr, ETeleportType::TeleportPhysics);
		// Lights turn only when somebody is wanted. A disabled one goes out
		const bool bOn = (Unit.Duty == ECabDuty::Chase || Unit.Duty == ECabDuty::Search) && Unit.StunS <= 0;
		const double Every = CabSofter::Every(0.5);
		// All together when they are softer, or many cars would still make many flashes
		const bool bFirst = FMath::Fmod(ClockS + (CabSofter::Lights() ? 0 : Unit.Id * 0.13), Every) < Every / 2;
		if (UStaticMeshComponent* Red = Body->Red.Get()) { Red->SetVisibility(bOn && bFirst); }
		if (UStaticMeshComponent* Blue = Body->Blue.Get()) { Blue->SetVisibility(bOn && !bFirst); }
		Shine(*Body, Unit, Model.Tuned());
		if (Unit.Hits > 0 && !Body->bDented && !Unit.bPlain)
		{
			Body->bDented = true;
			UStaticMesh* Dented = ModelOf(Unit.Kind, true);
			if (Dented && Body->Look.IsValid()) { Body->Look->SetStaticMesh(Dented); }
		}
	}
}

// The beam of its searchlight, as far as the next wall.
void ACabPoliceUnits::Shine(FBody& Body, const FCabPoliceUnit& Unit, const FCabPoliceNumbers& Numbers)
{
	UStaticMeshComponent* Beam = Body.Beam.Get();
	const bool bOn = Unit.bBeam && Unit.StunS <= 0 && Unit.Duty != ECabDuty::Disabled;
	if (!Beam && bOn)
	{
		UMaterialInterface* Air = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Beam.M_Beam"));
		if (!Air || !Body.Solid.IsValid()) { return; }
		Beam = NewObject<UStaticMeshComponent>(this);
		CabMoves(*Beam);
		Beam->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone")));
		Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Beam->SetCanEverAffectNavigation(false);
		Beam->SetCastShadow(false);
		Beam->SetAbsolute(true, true, true);
		Beam->SetupAttachment(Body.Solid.Get());
		Beam->RegisterComponent();
		UMaterialInstanceDynamic* Shine = UMaterialInstanceDynamic::Create(Air, this);
		Shine->SetScalarParameterValue(TEXT("Most"), Numbers.BeamM);
		Shine->SetScalarParameterValue(TEXT("Glows"), FCabContent::Current()->Tuning(TEXT("glow_in_smog_m.searchlight")).Get(0));
		Beam->SetMaterial(0, Shine);
		Body.Beam = Beam;
	}
	if (UStaticMeshComponent* Lamp = Body.Lamp.Get())
	{
		Lamp->SetVisibility(bOn);
		const FVector At = Unit.Place + Unit.Beam * Numbers.Kinds[(int32)Unit.Kind].SizeM.X * 0.5;
		if (bOn) { Lamp->SetWorldLocation(CabUnits::ToUnreal(At)); }
	}
	if (!Beam) { return; }
	Beam->SetVisibility(bOn);
	if (!bOn) { return; }
	const FVector From = Unit.Place + Unit.Beam * Numbers.Kinds[(int32)Unit.Kind].SizeM.X * 0.5;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabBeam), false, this);
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Params.AddIgnoredActor(*It); }
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, CabUnits::ToUnreal(From), CabUnits::ToUnreal(From + Unit.Beam * Numbers.BeamM), ECC_Pawn, Params);
	// A little into the wall, so that the round end does not float before it
	const double LongM = bWall ? FMath::Min(Numbers.BeamM, FMath::Max(1.0, Hit.Time * Numbers.BeamM) * 1.05 + 1) : Numbers.BeamM;
	const double WideM = 2 * LongM * FMath::Tan(FMath::DegreesToRadians(Numbers.BeamDeg / 2));
	const FVector Back(-Unit.Beam.X, Unit.Beam.Y, -Unit.Beam.Z);
	Beam->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(Back).ToQuat(), CabUnits::ToUnreal(From + Unit.Beam * LongM / 2), FVector(WideM, WideM, LongM)));
	if (UMaterialInstanceDynamic* Shine = Cast<UMaterialInstanceDynamic>(Beam->GetMaterial(0))) { Shine->SetScalarParameterValue(TEXT("Long"), LongM); }
}

// What Oriel threw, until nobody looks for it any more.
void ACabPoliceUnits::Glitter(const FCabPoliceModel& Model, double ClockS)
{
	TArray<FTransform> All;
	for (const FCabPoliceUnit& One : Model.Units())
	{
		if (One.LureS <= 0 || One.Duty == ECabDuty::Disabled) { continue; }
		// It turns as it falls, and catches the light. Larger than life, or nobody would see it
		const double Big = CabSofter::Lights() ? 0.7 : 0.55 + 0.25 * FMath::Sin(ClockS * 11);
		All.Add(FTransform(FRotator(45 + ClockS * 140, ClockS * 220, 45), CabUnits::ToUnreal(One.Lure), FVector(Big)));
	}
	if (!Jewels)
	{
		if (All.IsEmpty()) { return; }
		Jewels = NewObject<UInstancedStaticMeshComponent>(this);
		CabMoves(*Jewels);
		Jewels->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Jewels->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Jewels->SetCanEverAffectNavigation(false);
		Jewels->SetCastShadow(false);
		Jewels->SetupAttachment(RootComponent);
		Jewels->RegisterComponent();
		if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
		{
			UMaterialInstanceDynamic* Its = UMaterialInstanceDynamic::Create(Paint, this);
			const FLinearColor Colour(1.f, 0.25f, 0.75f);
			Its->SetVectorParameterValue(TEXT("Colour"), Colour);
			Its->SetVectorParameterValue(TEXT("Glow"), Colour);
			Its->SetScalarParameterValue(TEXT("GlowPower"), 40.f);
			Jewels->SetMaterial(0, Its);
		}
	}
	Jewels->ClearInstances();
	if (All.Num()) { Jewels->AddInstances(All, false, true); }
}

void ACabPoliceUnits::Sound(const FCabPoliceModel& Model)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double Loud = Content->Tuning(TEXT("sounds.loud.siren")).Get(0), FarM = Content->Tuning(TEXT("sounds.siren_far_m")).Get(0), NearM = Content->Tuning(TEXT("sounds.siren_near_m")).Get(0);
	auto AwayM = [&](const FCabPoliceUnit& Unit)
	{
		double Least = MAX_dbl;
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			if (const APawn* One = It->IsValid() ? (*It)->GetPawn() : nullptr) { Least = FMath::Min(Least, FVector::Dist(CabUnits::FromUnreal(One->GetActorLocation()), Unit.Place)); }
		}
		return Least;
	};
	// A drone also pings while it looks for somebody
	TArray<TPair<double, const FCabPoliceUnit*>> Loudest;
	for (const FCabPoliceUnit& Unit : Model.Units())
	{
		if (Unit.StunS > 0 || (Unit.Duty != ECabDuty::Chase && !(Unit.Kind == ECabUnit::Drip && Unit.Duty == ECabDuty::Search))) { continue; }
		const double Away = AwayM(Unit);
		if (Away < FarM) { Loudest.Add({ Away, &Unit }); }
	}
	Loudest.Sort([](const auto& A, const auto& B) { return A.Key < B.Key; });
	Loudest.SetNum(FMath::Min(Loudest.Num(), (int32)UE_ARRAY_COUNT(Sirens)));
	for (FSiren& One : Sirens) { if (!Loudest.ContainsByPredicate([&](const auto& Its) { return Its.Value->Id == One.Unit; })) { One.Unit = 0; One.Loop.Stop(); } }
	for (const auto& Its : Loudest)
	{
		FSiren* Has = nullptr;
		for (FSiren& One : Sirens) { if (One.Unit == Its.Value->Id) { Has = &One; } }
		for (int32 i = 0; !Has && i < (int32)UE_ARRAY_COUNT(Sirens); ++i)
		{
			if (Sirens[i].Unit) { continue; }
			Has = &Sirens[i];
			Has->Unit = Its.Value->Id;
			Has->Voice = FCabSirenVoice();
			Has->Loop.Fit(RootComponent, *FString::Printf(TEXT("Siren_%d"), i), NearM, FarM);
		}
		if (!Has) { continue; }
		static const FName Kinds[] = { "wrench", "snake", "drip" };
		Has->Loop.MoveTo(CabUnits::ToUnreal(Its.Value->Place));
		Has->Loop.Feed(Loud, [&](TArrayView<int16> Out) { Has->Voice.Make(Out, Kinds[(int32)Its.Value->Kind], 1 - Its.Key / 150); });
	}
}

void ACabPoliceUnits::Flash(const FVector& Place, double ReachM, double ClockS)
{
	if (!Sparks)
	{
		Sparks = NewObject<UInstancedStaticMeshComponent>(this);
		CabMoves(*Sparks);
		Sparks->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Sparks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sparks->SetCanEverAffectNavigation(false);
		Sparks->SetCastShadow(false);
		Sparks->SetupAttachment(RootComponent);
		Sparks->RegisterComponent();
		if (UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle")))
		{
			UMaterialInstanceDynamic* Shine = UMaterialInstanceDynamic::Create(Paint, this);
			const FLinearColor Colour(0.2f, 0.8f, 1.f);
			Shine->SetVectorParameterValue(TEXT("Colour"), Colour);
			Shine->SetVectorParameterValue(TEXT("Glow"), Colour);
			Sparks->SetMaterial(0, Shine);
		}
	}
	if (UMaterialInstanceDynamic* Shine = Cast<UMaterialInstanceDynamic>(Sparks->GetMaterial(0))) { Shine->SetScalarParameterValue(TEXT("GlowPower"), CabSofter::Bright(35)); }
	Rings.Add({ Place, ReachM, ClockS });
}

const ACabPoliceUnits::FBody* ACabPoliceUnits::BodyOf(const UPrimitiveComponent* Part) const
{
	return Bodies.FindByPredicate([Part](const FBody& One) { return One.Solid.Get() == Part; });
}

FVector ACabPoliceUnits::VelocityOf(const UPrimitiveComponent* Part) const
{
	const FBody* Body = BodyOf(Part);
	return Body ? Body->Velocity : FVector::ZeroVector;
}

void ACabPoliceUnits::WasHit(const UPrimitiveComponent* Part, ACabPawn& By, const FVector& Push, double Share, bool bCrash)
{
	const FBody* Body = BodyOf(Part);
	UCabLaw* Law = UCabLaw::Of(this);
	if (Body && Law && Law->Model() && bCrash) { Law->Model()->Knock(Body->Unit, Push, Share); }
}

double ACabPoliceUnits::WeightOf(const UPrimitiveComponent* Part) const
{
	const FBody* Body = BodyOf(Part);
	const UCabLaw* Law = UCabLaw::Of(this);
	const FCabPoliceUnit* Unit = Body && Law && Law->Model() ? Law->Model()->Find(Body->Unit) : nullptr;
	return Unit ? Law->Model()->WeightOf(*Unit) : 0;
}

// ---- The police of a game

UCabLaw* UCabLaw::Of(const UObject* Anything)
{
	const UWorld* In = Anything ? Anything->GetWorld() : nullptr;
	return In ? In->GetSubsystem<UCabLaw>() : nullptr;
}

bool UCabLaw::Clear(const FVector& From, const FVector& To) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabSight), false);
	Params.AddIgnoredActor(Shown);
	Params.AddIgnoredActor(Watchers); // Or no gate could see out of its own frame
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Params.AddIgnoredActor(*It); }
	const FVector A = CabUnits::ToUnreal(From), B = CabUnits::ToUnreal(To);
	// What stops a cab, and the trees, which only stop a look. A line does not notice the tree that it starts in, so look back as well
	return !GetWorld()->LineTraceTestByChannel(A, B, ECC_Pawn, Params) && !GetWorld()->LineTraceTestByChannel(A, B, ECC_Visibility, Params) && !GetWorld()->LineTraceTestByChannel(B, A, ECC_Visibility, Params);
}

bool UCabLaw::IsInTrees(const FVector& Place) const
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const double WithinM = Content->Tuning(TEXT("greenery.cover.within_m")).Get(0), Least = Content->Tuning(TEXT("greenery.cover.least")).Get(0);
	TArray<FOverlapResult> Near;
	if (WithinM <= 0 || Least < 1) { return false; }
	GetWorld()->OverlapMultiByObjectType(Near, CabUnits::ToUnreal(Place), FQuat::Identity, ECC_Destructible, FCollisionShape::MakeSphere(WithinM * CabUnits::CmPerM));
	int32 Trees = 0;
	for (const FOverlapResult& One : Near) { Trees += One.GetComponent() && One.GetComponent()->ComponentHasTag(CabGreyTags::Crown); }
	return Trees >= Least;
}

bool UCabLaw::Open(FString& OutProblem)
{
	if (Units) { return true; }
	UCabCity* City = UCabCity::Of(this);
	if (!City || !City->IsOpen())
	{
		OutProblem = TEXT("The city is not open.");
		return false;
	}
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabPoliceNumbers Numbers;
	FCabRouteFinder Finder;
	if (!FCabPoliceNumbers::Read(*Content, Numbers, OutProblem) || !FCabRouteFinder::Read(*Content, Finder, OutProblem)) { return false; }
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		const FString Kind = One->Text(TEXT("kind"));
		const FVector Place(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
		if (Kind == TEXT("camera")) { CameraList.Add({ Place, One->Number(TEXT("facing_deg")).Get(0), One->Id, One->Text(TEXT("name")) }); }
		else if (Kind == TEXT("hiding"))
		{
			const FCabHideSpot* Shape = City->HideSpot(One->Id);
			HideList.Add({ One->Id, FName(*One->Text(TEXT("hiding"))), Shape ? Shape->Place : Place, Shape ? *Shape : FCabHideSpot() });
		}
		else if (Kind == TEXT("scanner_gate"))
		{
			FCabWatchPlace Gate{ Place, 0, FString(), FString(), City->Network().FindLine(One->Text(TEXT("line"))) };
			if (Gate.Line == INDEX_NONE) { UE_LOG(LogCabPolice, Warning, TEXT("The gate %s is on no line"), *One->Id); continue; }
			// On the road itself
			const FCabPath& Path = City->Network().Lines()[Gate.Line].Path;
			Path.Nearest(Place, Gate.AlongM);
			Gate.Place = Path.At(Gate.AlongM);
			GateList.Add(Gate);
		}
	}
	World.Clear = [this](const FVector& From, const FVector& To) { return Clear(From, To); };
	World.Sweep = [this](const FVector& From, const FVector& To, const FVector& Half, double Heading, FVector& OutNormal)
	{
		const UCabCity* Around = UCabCity::Of(this);
		if (FVector Out; Around && Around->Lifts() && Around->Lifts()->KeepsOut(To, Half.X * 2, Out) && FVector::DotProduct(To - From, Out) < 0) { OutNormal = Out; return 0.0; }
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CabPoliceMove), false, Shown);
		for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Params.AddIgnoredActor(*It); }
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByChannel(Hit, CabUnits::ToUnreal(From), CabUnits::ToUnreal(To), FRotator(0, -Heading, 0).Quaternion(), ECC_Pawn, FCollisionShape::MakeBox(Half * CabUnits::CmPerM), Params)) { return 1.0; }
		OutNormal = ToData(Hit.Normal);
		if (Hit.bStartPenetrating) { return FVector::DotProduct(To - From, OutNormal) >= 0 ? 1.0 : 0.0; }
		// Not quite touching, so that the next step does not begin inside
		return FMath::Max(0.0, Hit.Time - 1.0 / FMath::Max(1.0, FVector::Dist(Hit.TraceStart, Hit.TraceEnd)));
	};
	Shown = GetWorld()->SpawnActor<ACabPoliceUnits>();
	Watchers = GetWorld()->SpawnActor<ACabWatchers>();
	Watchers->Build(City->Network(), CameraList, GateList);
	Units = MakeUnique<FCabPoliceModel>(Numbers, Finder, FMath::Rand());

	const TWeakObjectPtr<UCabLaw> Weak(this);
	if (City->Traffic())
	{
		City->Traffic()->Others.Add([Weak](TArray<FCabTrafficWatcher>& Out)
		{
			if (!Weak.IsValid() || !Weak->Units) { return; }
			for (const FCabPoliceUnit& One : Weak->Units->Units())
			{
				const bool bSiren = One.Duty == ECabDuty::Chase;
				Out.Add({ One.Place, One.Velocity(), One.Way, Weak->Units->Tuned().Kinds[(int32)One.Kind].SizeM, false, bSiren });
			}
		});
	}
	// Police a player knows of, each kind with its own shape, and the hiding places they found
	City->Blips.Add([Weak](const APawn* For, TArray<FCabBlip>& Out)
	{
		const UCabWanted* Wanted = UCabWanted::Of(For);
		if (!Weak.IsValid() || !Weak->Units || !Wanted || !Wanted->Cab() || !Wanted->Cab()->Flight()) { return; }
		const FVector Me = Wanted->Cab()->Flight()->State.Place;
		// A police radio knows of all of them, seen or not
		const bool bRadio = Wanted->Cab()->Built().Changed(TEXT("show_police"), 0) > 0;
		const double KnownM = bRadio ? FCabContent::Current()->Tuning(TEXT("police.radio_m")).Get(0) : 400;
		for (const FCabPoliceUnit& One : Weak->Units->Units())
		{
			if (One.Duty == ECabDuty::Disabled || FVector::Dist(One.Place, Me) > KnownM || (!bRadio && !One.bSees && !Weak->Clear(Me, One.Place))) { continue; }
			FCabBlip Blip;
			Blip.Place = One.Place;
			const bool bAfter = One.Duty != ECabDuty::Patrol && One.Duty != ECabDuty::Leave;
			Blip.bKeepAtEdge = bAfter;
			Blip.Colour = bAfter ? FLinearColor(1.f, 0.15f, 0.15f) : FLinearColor(0.35f, 0.6f, 1.f);
			if (One.Kind == ECabUnit::Wrench) { Blip.Shape = { { -5, -5 }, { 5, -5 }, { 5, 5 }, { -5, 5 }, { -5, -5 } }; }
			else if (One.Kind == ECabUnit::Snake) { Blip.Shape = { { 0, -8 }, { 6, 6 }, { -6, 6 }, { 0, -8 } }; }
			else { Blip.Shape = { { 0, -5 }, { 4, 0 }, { 0, 5 }, { -4, 0 }, { 0, -5 } }; }
			Out.Add(Blip);
		}
		for (const FCabHidePlace& One : Weak->HideList)
		{
			if (!Wanted->HasFound(One.Id)) { continue; }
			// A little roof
			Out.Add({ One.Place, { { -6, 4 }, { -6, 0 }, { 0, -5 }, { 6, 0 }, { 6, 4 } }, FLinearColor(0.3f, 1.f, 0.6f), false });
		}
	});
	UE_LOG(LogCabPolice, Display, TEXT("The police are ready: %d cameras, %d gates, %d hiding places"), CameraList.Num(), GateList.Num(), HideList.Num());
	return true;
}

const FCabWatchPlace* UCabLaw::WatchedRoad(const FVector& Near, double AwayM, FVector& OutSpot) const
{
	constexpr double Surely = 0.75, EveryM = 5; // Well inside what it sees, and not at the edge
	const UCabCity* City = UCabCity::Of(this);
	if (!City || !Units) { return nullptr; }
	TArray<const FCabWatchPlace*> Cameras;
	const FString Layer = City->Network().LayerAt(Near.Z);
	for (const FCabWatchPlace& One : CameraList) { if (City->Network().LayerAt(One.Place.Z) == Layer) { Cameras.Add(&One); } }
	Cameras.Sort([&](const FCabWatchPlace& A, const FCabWatchPlace& B) { return FVector::DistSquared(A.Place, Near) < FVector::DistSquared(B.Place, Near); });
	const double Range = Units->Tuned().CameraM * Surely, Least = FMath::Cos(FMath::DegreesToRadians(Units->Tuned().CameraDeg / 2 * Surely));
	for (const FCabWatchPlace* Camera : Cameras)
	{
		const double Turn = FMath::DegreesToRadians(Camera->Facing);
		const FVector Looks(FMath::Cos(Turn), FMath::Sin(Turn), 0);
		double BestOff = 1e9;
		for (const FCabRouteLine& Line : City->Network().Lines())
		{
			if (!Line.bOfficial || !Line.Around.ExpandBy(Range + Line.WidthM).IsInside(Camera->Place)) { continue; }
			double Nearest = 0;
			Line.Path.Nearest(Camera->Place, Nearest);
			for (double At = FMath::Max(0.0, Nearest - Range); At <= FMath::Min(Line.Path.LengthM(), Nearest + Range); At += EveryM)
			{
				FVector Way;
				const FVector Middle = Line.Path.At(At, &Way);
				const FVector Spot = Middle + CabLane::Right(Way) * (Line.bOneWay ? 0 : Line.WidthM / 4) + FVector(0, 0, Line.RiseM(true, At));
				const FVector To = Spot - Camera->Place;
				const double Away = To.Size(), Off = FMath::Abs(Away - AwayM);
				if (Away > Range || Off >= BestOff || FVector::DotProduct(To.GetSafeNormal(), Looks) < Least || !Clear(Camera->Place, Spot)) { continue; }
				BestOff = Off;
				OutSpot = Spot;
			}
		}
		if (BestOff < 1e9) { return Camera; }
	}
	return nullptr;
}

int32 UCabLaw::Zap(const FVector& Place, double ReachM, double Seconds)
{
	if (Shown) { Shown->Flash(Place, ReachM, ClockS); }
	return Units ? Units->Stun(Place, ReachM, Seconds) : 0;
}

void UCabLaw::Struck(const FVector& Place)
{
	constexpr double RingM = 7;
	if (Shown) { Shown->Flash(Place, RingM, ClockS); }
	CabVoices::Thump(this, CabUnits::ToUnreal(Place));
}

int32 UCabLaw::Stall(const FVector& Place, double ReachM, double Seconds)
{
	if (Shown) { Shown->Flash(Place, ReachM, ClockS); }
	CabVoices::Thump(this, CabUnits::ToUnreal(Place));
	const UCabCity* City = UCabCity::Of(this);
	FCabTrafficModel* Traffic = City && City->Traffic() ? City->Traffic()->Model() : nullptr;
	return (Units ? Units->Stun(Place, ReachM, Seconds, true) : 0) + (Traffic ? Traffic->Stall(Place, ReachM, Seconds) : 0);
}

void UCabLaw::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UCabCity* City = UCabCity::Of(this);
	if (!Units || !City || DeltaSeconds <= 0) { return; }
	const double Seconds = FMath::Min(DeltaSeconds, 0.1f);
	ClockS += Seconds;
	TArray<FCabSuspect> Suspects;
	TArray<UCabWanted*> Theirs;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It)
	{
		UCabWanted* One = UCabWanted::Of(*It);
		if (!One || !One->Heat() || !It->Flight()) { continue; }
		Suspects.Add(One->Suspect());
		Theirs.Add(One);
	}
	if (Suspects.IsEmpty()) { return; }
	const int32 Steps = FMath::CeilToInt(Seconds * 30 - 0.01);
	TArray<double> Gained;
	Gained.Init(0, Suspects.Num());
	TArray<bool> Seen, Boxed;
	Seen.Init(false, Suspects.Num());
	Boxed.Init(false, Suspects.Num());
	for (int32 i = 0; i < FMath::Max(1, Steps); ++i)
	{
		Units->Step(City->Network(), World, Suspects, Seconds / FMath::Max(1, Steps));
		for (int32 s = 0; s < Suspects.Num(); ++s)
		{
			Gained[s] += Suspects[s].IdGained;
			Seen[s] |= Suspects[s].bSeen;
			Boxed[s] |= Suspects[s].bBoxed;
		}
	}
	for (int32 s = 0; s < Suspects.Num(); ++s)
	{
		Suspects[s].IdGained = Gained[s];
		Suspects[s].bSeen = Seen[s];
		Suspects[s].bBoxed = Boxed[s];
		Theirs[s]->Told(Suspects[s], Seconds);
	}
	if (Shown) { Shown->Show(*Units, ClockS); }
	if (Watchers) { Watchers->Show(CameraList, GateList, ClockS); }
#if ENABLE_DRAW_DEBUG
	if (bShowSight)
	{
		for (const FCabPoliceUnit& One : Units->Units())
		{
			const bool bDrone = One.Kind == ECabUnit::Drip;
			const double Deg = bDrone ? Units->Tuned().DroneDeg : Units->Tuned().EyesDeg, M = bDrone ? Units->Tuned().DroneM : Units->Tuned().EyesM;
			DrawDebugCone(GetWorld(), CabUnits::ToUnreal(One.Place), Facing(One.Way).GetForwardVector(), M * CabUnits::CmPerM, FMath::DegreesToRadians(Deg / 2), FMath::DegreesToRadians(Deg / 2), 16, One.bSees ? FColor::Red : FColor::Cyan, false, -1, 0, 20);
		}
	}
#endif
}
