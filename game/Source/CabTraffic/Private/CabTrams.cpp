#include "CabTrams.h"

#include "CabContent.h"
#include "CabFumes.h"
#include "CabGaps.h"
#include "CabHorn.h"
#include "CabLaneAssist.h"
#include "CabMoving.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabTrams, Log, All);

namespace
{
	// As tools/middles/landmarks/cross.py makes the Star
	constexpr double RingM = 16, PostTopM = 23, HubAtM = 22, HubM = 14, LevelM = 8, ArmsM = 84, SideM = 3.55;

	double Radius(const FVector& A, const FVector& B, const FVector& C)
	{
		const double Area = FMath::Abs((B.X - A.X) * (C.Y - A.Y) - (B.Y - A.Y) * (C.X - A.X)) / 2;
		return Area > 0.01 ? FVector::Dist2D(A, B) * FVector::Dist2D(B, C) * FVector::Dist2D(A, C) / (4 * Area) : 1e9;
	}

	FVector Numbers3(const TArray<TSharedPtr<FJsonValue>>& Row) { return FVector(Row[0]->AsNumber(), Row[1]->AsNumber(), Row[2]->AsNumber()); }
}

// ---- Where they are

void FCabTramLine::Plan(double SpeedMs, double StarMs, double StarHalfM, double FasterMs2, double BendMs2, double StopS, double TrainM)
{
	const TArray<FVector>& P = Rails[0];
	double Longest = 0;
	for (int32 End = 0; End < 2; ++End)
	{
		const int32 On = End ? 1 : -1;
		// The middle of the group stops where its first tram is still on the rail
		const int32 Many = (End ? P.Num() - 1 - Star : Star) - FMath::CeilToInt32(TrainM / 2 / StepM);
		TArray<double> Fast;
		for (int32 i = 0; i <= Many; ++i)
		{
			const int32 At = Star + On * i;
			double Most = i * StepM < StarHalfM ? StarMs : SpeedMs;
			if (P.IsValidIndex(At - 3) && P.IsValidIndex(At + 3)) { Most = FMath::Min(Most, FMath::Sqrt(BendMs2 * Radius(P[At - 3], P[At], P[At + 3]))); }
			Fast.Add(Most);
		}
		if (Fast.Num() < 2) { return; }
		Fast.Last() = 0;
		for (int32 i = 1; i < Fast.Num(); ++i) { Fast[i] = FMath::Min(Fast[i], FMath::Sqrt(Fast[i - 1] * Fast[i - 1] + 2 * FasterMs2 * StepM)); }
		for (int32 i = Fast.Num() - 2; i >= 0; --i) { Fast[i] = FMath::Min(Fast[i], FMath::Sqrt(Fast[i + 1] * Fast[i + 1] + 2 * FasterMs2 * StepM)); }
		Times[End] = { 0 };
		for (int32 i = 1; i < Fast.Num(); ++i) { Times[End].Add(Times[End].Last() + 2 * StepM / (Fast[i] + Fast[i - 1])); }
		Longest = FMath::Max(Longest, Times[End].Last());
	}
	HalfS = 2 * Longest + StopS;
}

double FCabTramLine::At(double ClockS, int32 Group, double& OutWay, double& OutMs) const
{
	double Its = FMath::Fmod(ClockS, 2 * HalfS);
	const bool bSecond = Its >= HalfS;
	Its -= bSecond ? HalfS : 0;
	const int32 End = bSecond != (Group == 1) ? 1 : 0;
	const double Out = End ? 1 : -1;
	const TArray<double>& T = Times[End];
	// Out to the end, where it waits until the other one is as far from the Star as it is in time, and back
	const bool bBack = Its > HalfS / 2;
	const double From = FMath::Min(bBack ? HalfS - Its : Its, T.Last());
	const int32 i = FMath::Clamp(Algo::UpperBound(T, From) - 1, 0, T.Num() - 2);
	const double Took = T[i + 1] - T[i];
	OutWay = bBack ? -Out : Out;
	OutMs = From >= T.Last() ? 0 : StepM / Took;
	return (Star + Out * (i + (From - T[i]) / Took)) * StepM;
}

double FCabTramLine::Brakes(double ClockS, int32 Group, double FasterMs2) const
{
	constexpr double AfterS = 0.5;
	double Way, Now, Then;
	At(ClockS, Group, Way, Now);
	At(ClockS + AfterS, Group, Way, Then);
	return Now > 0.5 ? FMath::Clamp((Now - Then) / (AfterS * FasterMs2), 0.0, 1.0) : 0;
}

bool FCabTramLine::Rings(double WasS, double ClockS, int32 Group, double BeforeM) const
{
	double Way, Was, Now;
	const double From = FMath::Abs(At(WasS, Group, Way, Was) / StepM - Star) * StepM, To = FMath::Abs(At(ClockS, Group, Way, Now) / StepM - Star) * StepM;
	return (Was <= 0 && Now > 0) || (From > BeforeM && To <= BeforeM);
}

FVector FCabTramLine::Where(double AlongM, double Way, FVector& OutFacing) const
{
	const TArray<FVector>& P = Rails[Way > 0 ? 0 : 1];
	auto On = [&](double M)
	{
		const double A = FMath::Clamp(M / StepM, 0.0, P.Num() - 1.001);
		const int32 i = FMath::FloorToInt32(A);
		return FMath::Lerp(P[i], P[i + 1], A - i);
	};
	// It hangs on two pairs of wheels
	constexpr double WheelsM = 5;
	const FVector A = On(AlongM - WheelsM), B = On(AlongM + WheelsM);
	OutFacing = (B - A).GetSafeNormal() * Way;
	return (A + B) / 2;
}

bool FCabTramTracks::Read(FCabTramTracks& Out, FString& OutProblem)
{
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Grey/trams.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root)
	{
		OutProblem = TEXT("Grey/trams.json is missing or broken. tools/grey_district/trams.py makes it");
		return false;
	}
	const TArray<TSharedPtr<FJsonValue>>& Middle = Root->GetArrayField(TEXT("star"));
	Out.Star = Numbers3(Middle);
	Out.StarYaw = Middle[3]->AsNumber();
	for (const TSharedPtr<FJsonValue>& Row : Root->GetArrayField(TEXT("lines")))
	{
		const TSharedPtr<FJsonObject>& Its = Row->AsObject();
		FCabTramLine Line;
		for (const TSharedPtr<FJsonValue>& Name : Its->GetArrayField(TEXT("lines"))) { Line.Names.Add(FMath::RoundToInt32(Name->AsNumber())); }
		Line.StepM = Root->GetNumberField(TEXT("step_m"));
		Line.Star = Its->GetIntegerField(TEXT("star"));
		for (const TSharedPtr<FJsonValue>& One : Its->GetArrayField(TEXT("right"))) { Line.Rails[0].Add(Numbers3(One->AsArray())); }
		for (const TSharedPtr<FJsonValue>& One : Its->GetArrayField(TEXT("left"))) { Line.Rails[1].Add(Numbers3(One->AsArray())); }
		Out.Lines.Add(Line);
	}
	auto Add = [](const TArray<TSharedPtr<FJsonValue>>& Rows, TArray<FCabTramTracks::FRail>& To)
	{
		for (const TSharedPtr<FJsonValue>& Row : Rows)
		{
			const TArray<TSharedPtr<FJsonValue>>& Its = Row->AsArray();
			To.Add({ Numbers3(Its), Its[3]->AsNumber(), Its[4]->AsNumber(), Its[5]->AsNumber() });
		}
	};
	Add(Root->GetArrayField(TEXT("rails")), Out.Rails);
	Add(Root->GetArrayField(TEXT("wires")), Out.Wires);
	const TSharedPtr<FJsonObject>* Nine = nullptr;
	if (!Root->TryGetObjectField(TEXT("line_9"), Nine)) { OutProblem = TEXT("Line 9 is missing in Grey/trams.json"); return false; }
	Add((*Nine)->GetArrayField(TEXT("rails")), Out.Rails);
	Add((*Nine)->GetArrayField(TEXT("wires")), Out.Wires);
	const TArray<TSharedPtr<FJsonValue>>& End = (*Nine)->GetArrayField(TEXT("end"));
	Out.Broken = { Numbers3(End), End[3]->AsNumber(), 0, 20 };
	return Out.Lines.Num() > 0;
}

// ---- What is seen of them

ACabTrams::ACabTrams() { RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root")); }

bool ACabTrams::Start(FString& OutProblem)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const TOptional<double> Found = Content->Tuning(FString(TEXT("trams.")) + Name);
		if (!Found) { Missing.Add(FString(TEXT("trams.")) + Name); }
		return Found.Get(1);
	};
	UStaticMesh* Tram = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Vehicles/Traffic/meridian/SM_meridian.SM_meridian"));
	UStaticMesh* Rail = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/City/Pieces/tram_rail/SM_tram_rail.SM_tram_rail"));
	UStaticMesh* Junction = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/City/Pieces/star/SM_star.SM_star"));
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Paint = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Vehicles/M_Vehicle.M_Vehicle"));
	UStaticMesh* Torn = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/City/Pieces/tram_wreck/SM_tram_wreck.SM_tram_wreck"));
	if (!Tram || !Rail || !Torn || !Junction || !Cube || !Paint) { OutProblem = TEXT("the model of the tram, its rail or the Star was not found"); return false; }
	FCabTramTracks Read;
	if (!FCabTramTracks::Read(Read, OutProblem)) { return false; }
	Together = FMath::Max(1, FMath::RoundToInt32(G(TEXT("together"))));
	ApartM = G(TEXT("apart_m")), HangM = G(TEXT("hang_m")), HeardM = G(TEXT("heard_m"));
	SizeM = Tram->GetBoundingBox().GetSize() / CabUnits::CmPerM;
	Middle = Tram->GetBoundingBox().GetCenter();
	const double Kmh = 1 / 3.6;
	for (FCabTramLine& Line : Read.Lines)
	{
		Line.Plan(G(TEXT("speed_kmh")) * Kmh, G(TEXT("star_kmh")) * Kmh, G(TEXT("star.half_m")), G(TEXT("faster_ms2")), G(TEXT("bend_ms2")), G(TEXT("stop_s")), (Together - 1) * ApartM + SizeM.X + 4);
		if (Line.HalfS <= 0) { OutProblem = FString::Printf(TEXT("line %d is too short for its trams"), Line.Names[0]); return false; }
	}
	BesideM = G(TEXT("tracks_m"));
	const int32 Solid = FMath::RoundToInt32(G(TEXT("solid")));
	Loud = { G(TEXT("bell_before_star_m")), G(TEXT("warn_s")), G(TEXT("warn_again_s")), G(TEXT("sparks_per_s")), G(TEXT("sparks_seen_m")), G(TEXT("faster_ms2")) };
	const double WindowGlow = G(TEXT("window_glow")), LampGlow = G(TEXT("lamp_glow"));
	if (!Missing.IsEmpty()) { OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", ")); return false; }
	Tracks = MoveTemp(Read);

	auto Many = [&](const TCHAR* Name, UStaticMesh* Mesh, const TArray<FTransform>& Where, bool bMoves)
	{
		UInstancedStaticMeshComponent* All = NewObject<UInstancedStaticMeshComponent>(this, Name);
		if (bMoves) { CabMoves(*All); All->SetHasPerInstancePrevTransforms(true); }
		All->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		All->SetCanEverAffectNavigation(false);
		All->SetStaticMesh(Mesh);
		All->SetupAttachment(RootComponent);
		All->RegisterComponent();
		All->AddInstances(Where, false, true);
		return All;
	};
	TArray<FTransform> Seen, Hard, Thin, None;
	const FQuat StarTurn = FRotator(0, -Tracks.StarYaw, 0).Quaternion();
	for (const FCabTramTracks::FRail& One : Tracks.Rails)
	{
		const FQuat Turn = FRotator(One.Pitch, -One.Yaw, 0).Quaternion();
		Seen.Add(FTransform(Turn, CabUnits::ToUnreal(One.Middle), FVector(One.LongM / 20, 1, 1)));
		Hard.Add(FTransform(Turn, CabUnits::ToUnreal(One.Middle + FVector(0, 0, 0.75)), FVector(One.LongM, 1.6, 1.5)));
	}
	for (const FCabTramTracks::FRail& One : Tracks.Wires)
	{
		const FQuat Turn = FRotator(One.Pitch, -One.Yaw, 0).Quaternion();
		Thin.Add(FTransform(Turn, CabUnits::ToUnreal(One.Middle) + Turn.GetForwardVector() * One.LongM / 2 * CabUnits::CmPerM, FVector(One.LongM, 0.12, 0.12)));
	}
	// The Star, to bump into: its rails, rings, posts and cabin
	auto OnStar = [&](double Deg, const FVector& At, const FVector& Its)
	{
		const FQuat Turn = StarTurn * FRotator(0, -Deg, 0).Quaternion();
		Hard.Add(FTransform(Turn, CabUnits::ToUnreal(Tracks.Star) + Turn.RotateVector(FVector(At.X, -At.Y, At.Z) * CabUnits::CmPerM), Its));
	};
	for (int32 i = 0; i < 3; ++i)
	{
		for (const double Side : { -SideM, SideM }) { OnStar(60 * i, FVector(0, Side, LevelM * i + 0.75), FVector(ArmsM, 1.6, 1.5)); }
		for (int32 k = 0; k < 18; ++k) { OnStar(20 * k, FVector(RingM, 0, LevelM * i + 1.9), FVector(1.4, 5.8, 0.9)); }
	}
	for (int32 k = 0; k < 6; ++k) { OnStar(60 * k + 30, FVector(RingM, 0, PostTopM / 2), FVector(1.4, 0.8, PostTopM)); }
	for (const double Deg : { 0.0, 45.0 }) { OnStar(Deg, FVector(0, 0, HubAtM), FVector(HubM, HubM, 8.5)); }

	// What is left of Line 9. It bends down where it broke
	const FQuat NineTurn = FRotator(0, -Tracks.Broken.Yaw, 0).Quaternion();
	auto OnNine = [&](const FVector& At, double Pitch, const FVector& Its) { Hard.Add(FTransform(NineTurn * FRotator(Pitch, 0, 0).Quaternion(), CabUnits::ToUnreal(Tracks.Broken.Middle) + NineTurn.RotateVector(At * CabUnits::CmPerM), Its)); };
	OnNine(FVector(0, 0, 0.75), 0, FVector(20, 1.8, 1.5));
	OnNine(FVector(12.5, 0, -0.6), -25, FVector(6, 1.6, 0.9));
	Many(TEXT("Nine"), Torn, { FTransform(NineTurn, CabUnits::ToUnreal(Tracks.Broken.Middle)) }, false);
	Many(TEXT("Rails"), Rail, Seen, false);
	UInstancedStaticMeshComponent* Walls = Many(TEXT("Hard"), Cube, Hard, false);
	Walls->SetVisibility(false);
	Walls->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	UMaterialInstanceDynamic* Dark = UMaterialInstanceDynamic::Create(Paint, this);
	Dark->SetVectorParameterValue(TEXT("Colour"), FLinearColor(0.02f, 0.025f, 0.025f));
	Dark->SetVectorParameterValue(TEXT("Glow"), FLinearColor::Black);
	UInstancedStaticMeshComponent* Ropes = Many(TEXT("Wires"), Cube, Thin, false);
	Ropes->SetMaterial(0, Dark);
	Ropes->SetCastShadow(false);
	UStaticMeshComponent* Star = NewObject<UStaticMeshComponent>(this, TEXT("Star"));
	Star->SetStaticMesh(Junction);
	Star->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Star->SetupAttachment(RootComponent);
	Star->SetWorldLocationAndRotation(CabUnits::ToUnreal(Tracks.Star), StarTurn);
	Star->RegisterComponent();
	None.Init(FTransform::Identity, Count());
	Trams = Many(TEXT("Trams"), Tram, None, true);
	// People sit in there, so there is light
	const TArray<FStaticMaterial>& Looks = Tram->GetStaticMaterials();
	for (int32 i = 0; i < Looks.Num(); ++i)
	{
		const FString Slot = Looks[i].MaterialSlotName.ToString();
		if (!Slot.StartsWith(TEXT("glass")) && !Slot.StartsWith(TEXT("glow_"))) { continue; }
		UMaterialInstanceDynamic* Look = UMaterialInstanceDynamic::Create(Looks[i].MaterialInterface, this);
		if (Slot.StartsWith(TEXT("glass"))) { Look->SetVectorParameterValue(TEXT("Glow"), FLinearColor(1.f, 0.66f, 0.32f)); }
		Look->SetScalarParameterValue(TEXT("GlowPower"), Slot.StartsWith(TEXT("glass")) ? WindowGlow : LampGlow);
		Trams->SetMaterial(i, Look);
	}
	for (int32 i = 0; i < Solid; ++i)
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this, *FString::Printf(TEXT("Solid_%d"), i));
		Box->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
		Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->SetCanEverAffectNavigation(false);
		Box->SetBoxExtent(SizeM / 2 * CabUnits::CmPerM, false);
		Box->SetupAttachment(RootComponent);
		Box->RegisterComponent();
		Boxes.Add(Box);
	}
	BoxVelocity.Init(FVector::ZeroVector, Boxes.Num());
	Sparks = NewObject<UCabFumes>(this, TEXT("Sparks"));
	Sparks->SetupAttachment(RootComponent);
	Sparks->RegisterComponent();
	Sparks->SparkSize = G(TEXT("spark_size"));
	USceneComponent* Wheels = NewObject<USceneComponent>(this, TEXT("Wheels"));
	Wheels->SetupAttachment(RootComponent);
	Wheels->RegisterComponent();
	Brake.Fit(Wheels, TEXT("Brake"), 15, 140);
	WarnedS.Init(-1000, Count());
	Fly(0);
	UE_LOG(LogCabTrams, Display, TEXT("%d trams on %d lines, %d pieces of rail and %d wires. They meet in the Star every %.0f, %.0f and %.0f s"), Count(), Tracks.Lines.Num() * 2, Seen.Num(), Thin.Num(), Tracks.Lines[0].HalfS, Tracks.Lines[1].HalfS, Tracks.Lines.Last().HalfS);
	return true;
}

void ACabTrams::Fly(double ClockS)
{
	if (!Trams) { return; }
	const double Seconds = LastS < 0 ? 0 : FMath::Clamp(ClockS - LastS, 0.0, 0.5);
	SparksOwed = Seconds > 0 ? SparksOwed + Seconds * Loud.SparksPerS : 0;
	const bool bSpark = SparksOwed >= 1;
	SparksOwed -= FMath::FloorToDouble(SparksOwed);
	double Hardest = 0;
	FVector Squeals = FVector::ZeroVector;
	struct FNear { double Away; FVector Place, Facing; double Ms; int32 Id; };
	TArray<FNear> Close;
	TArray<FVector> Players;
	for (TActorIterator<ACabPawn> It(GetWorld()); It; ++It) { Players.Add(CabUnits::FromUnreal(It->GetActorLocation())); }
	TArray<FTransform> Now;
	for (int32 i = 0; i < Tracks.Lines.Num(); ++i)
	{
		const FCabTramLine& Line = Tracks.Lines[i];
		for (int32 Group = 0; Group < 2; ++Group)
		{
			double Way, Ms;
			// Not all lines meet in the Star at the same time
			const double Along = Line.At(ClockS + Line.HalfS * i / Tracks.Lines.Num(), Group, Way, Ms);
			const double Shifted = ClockS + Line.HalfS * i / Tracks.Lines.Num(), Hard = Line.Brakes(Shifted, Group, Loud.FasterMs2);
			const bool bRings = Seconds > 0 && Line.Rings(Shifted - Seconds, Shifted, Group, Loud.BellBeforeM);
			for (int32 k = 0; k < Together; ++k)
			{
				FVector To;
				const FVector Place = Line.Where(Along + (k - (Together - 1) / 2.0) * ApartM, Way, To) - FVector(0, 0, HangM / 2);
				const FQuat Turn = FRotationMatrix::MakeFromXZ(FVector(To.X, -To.Y, To.Z), FVector::UpVector).ToQuat();
				Now.Add(FTransform(Turn, CabUnits::ToUnreal(Place) - Turn.RotateVector(Middle)));
				double Away = HeardM;
				for (const FVector& Player : Players) { Away = FMath::Min(Away, FVector::Dist(Player, Place)); }
				if (Away >= HeardM) { continue; }
				Close.Add({ Away, Place, To, Ms, Now.Num() });
				const int32 Its = Now.Num() - 1;
				const bool bFirst = k == (Way > 0 ? Together - 1 : 0);
				if (bRings && bFirst) { CabVoices::Bell(this, CabUnits::ToUnreal(Place), 2); }
				// Somebody is in its way
				for (const FVector& Player : Players)
				{
					const FVector Off = Player - Place;
					const double Ahead = Off | To;
					if (Ms <= 0 || ClockS - WarnedS[Its] < Loud.WarnAgainS || Ahead < SizeM.X / 2 || Ahead > SizeM.X / 2 + Ms * Loud.WarnS || (Off - To * Ahead).Size2D() > SizeM.Y || FMath::Abs((Off - To * Ahead).Z) > SizeM.Z) { continue; }
					WarnedS[Its] = ClockS;
					CabVoices::Bell(this, CabUnits::ToUnreal(Place), 4);
				}
				if (Hard <= 0.2) { continue; }
				if (Hard / FMath::Max(20.0, Away) > Hardest) { Hardest = Hard / FMath::Max(20.0, Away); Squeals = Place + FVector(0, 0, HangM / 2); }
				// Off the rail behind the wheels
				if (bSpark && Away < Loud.SparksSeenM) { for (const double Wheel : { -5.0, 5.0 }) { Sparks->Knock(Place + To * Wheel + FVector(0, 0, HangM / 2), -To - FVector(0, 0, 0.6), To * Ms, 0.04 * Hard); } }
			}
		}
	}
	Trams->BatchUpdateInstancesTransforms(0, Now, true, true, false);
	LastS = ClockS;
	if (Hardest > 0)
	{
		Brake.MoveTo(CabUnits::ToUnreal(Squeals));
		Brake.Feed(FCabContent::Current()->Tuning(TEXT("sounds.loud.tram_brake")).Get(0), [this](TArrayView<int16> Out) { Squeal.Make(Out, 1); });
	}
	else { Brake.Stop(); }
	Close.Sort([](const FNear& A, const FNear& B) { return A.Away < B.Away; });
	TArray<FCabPassers::FOne> Around;
	for (const FNear& One : Close)
	{
		FCabPassAsk Ask{ SizeM.X, One.Ms };
		Ask.bRails = true;
		Around.Add({ One.Id, One.Place, Ask, One.Away });
	}
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Heard.Hear(RootComponent, TEXT("Heard"), Around, Content->Tuning(TEXT("sounds.loud.trains")).Get(0), Content->Tuning(TEXT("sounds.train_near_m")).Get(0), HeardM);
	for (int32 i = 0; i < Boxes.Num(); ++i)
	{
		const bool bUsed = Close.IsValidIndex(i);
		if (bUsed)
		{
			const FVector& To = Close[i].Facing;
			Boxes[i]->SetWorldLocationAndRotation(CabUnits::ToUnreal(Close[i].Place), FRotationMatrix::MakeFromXZ(FVector(To.X, -To.Y, To.Z), FVector::UpVector).ToQuat(), false, nullptr, ETeleportType::TeleportPhysics);
			BoxVelocity[i] = To * Close[i].Ms;
		}
		const ECollisionEnabled::Type Want = bUsed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision;
		if (Boxes[i]->GetCollisionEnabled() != Want) { Boxes[i]->SetCollisionEnabled(Want); }
	}
}

FVector ACabTrams::WaitingPlace() const
{
	const double Turn = FMath::DegreesToRadians(Tracks.StarYaw);
	return Tracks.Star + FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0) * (RingM + 10) - FVector(0, 0, HangM / 2);
}

bool ACabTrams::IsBetween(const FVector& PlaceM) const
{
	if (!Trams || LastS < 0) { return false; }
	for (int32 i = 0; i < Tracks.Lines.Num(); ++i)
	{
		const FCabTramLine& Line = Tracks.Lines[i];
		TArray<FVector> Seen[2];
		for (int32 Group = 0; Group < 2; ++Group)
		{
			double Way, Ms;
			const double Along = Line.At(LastS + Line.HalfS * i / Tracks.Lines.Num(), Group, Way, Ms);
			for (int32 k = 0; k < Together; ++k)
			{
				FVector To;
				const FVector Off = PlaceM - Line.Where(Along + (k - (Together - 1) / 2.0) * ApartM, Way, To) + FVector(0, 0, HangM / 2);
				Seen[Group].Add(FVector(Off | To, Off | CabLane::Right(To), Off.Z));
			}
		}
		for (const FVector& A : Seen[0]) { for (const FVector& B : Seen[1]) { if (CabGaps::BetweenTwo(A, B, SizeM.X, SizeM.Z, BesideM)) { return true; } } }
	}
	return false;
}

FVector ACabTrams::VelocityOf(const UPrimitiveComponent* Part) const
{
	const int32 Its = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& One) { return One == Part; });
	return Its != INDEX_NONE ? BoxVelocity[Its] : FVector::ZeroVector;
}
