#include "CabPawn.h"
#include "CabSpeedometer.h"

#include "Brushes/SlateColorBrush.h"

#include "CabBlast.h"
#include "CabFumes.h"
#include "CabTrail.h"
#include "CabMoving.h"
#include "CabChimes.h"
#include "CabContent.h"
#include "CabDeadZones.h"
#include "CabEdge.h"
#include "CabSmog.h"
#include "CabSofter.h"
#include "CabDamageOutline.h"
#include "CabInputGame.h"
#include "CabObstacle.h"
#include "CabSignals.h"
#include "CabUnits.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabFlight, Log, All);

namespace
{
	constexpr double LampsAside = 14; // Degrees to each side, where a wall still counts as in front
	constexpr double LampCandelas = 40000, LampFadesX = 1.6; // The light runs out a little further away than anybody can see by it
	constexpr float UnderCandelas = 2500; // The light of an underglow
	const TCHAR* const FirstCab = TEXT("hackney");
	// Until the settings screen has a choice
	// Shown only. First draft, not tested
	constexpr double MouseLookPerPixel = 1.0 / 300;
	constexpr double MouseLookBackS = 0.6;
	constexpr double LookPitchDeg = 30;
	constexpr double SteepestViewDeg = 85; // Past straight down the view would be upside down
	constexpr double TrailEveryS = 0.2;
	constexpr int32 TrailMost = 60;
	constexpr double WreckViewBackM = 7; // The camera moves back from an explosion
	constexpr double BoostGlow = 3;
	constexpr double BrakeGlow = 3;
	constexpr double SignFlickersBelow = 75; // gameplay-systems.md, Visible damage
	constexpr double MarkAheadM = 300;
	constexpr double MarkRadius = 9;
	constexpr int32 MarkSides = 24;
	constexpr float CabYellow[] = { 0.55f, 0.38f, 0.04f };

	FVector Dir(double Degrees) { const double R = FMath::DegreesToRadians(Degrees); return FVector(FMath::Cos(R), FMath::Sin(R), 0); }
	// Data normals are x east, y north. Unreal's are Y south
	FVector ToData(const FVector& UnrealWay) { return FVector(UnrealWay.X, -UnrealWay.Y, UnrealWay.Z); }
	double ToUnrealYaw(double Heading) { return -Heading; }
}

bool FCabCameraNumbers::Read(const FCabContent& Content, FCabCameraNumbers& Out, FString& OutProblem)
{
	TArray<FString> Missing;
	auto C = [&Content, &Missing](const TCHAR* Name)
	{
		const FString Path = FString(TEXT("camera.")) + Name;
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	FCabCameraNumbers T;
	T.BackM = C(TEXT("back_m"));
	T.UpM = C(TEXT("up_m"));
	T.LookDownDeg = C(TEXT("look_down_deg"));
	T.RollShare = C(TEXT("roll_share"));
	T.ViewDeg = C(TEXT("view_deg"));
	T.BoostViewDeg = C(TEXT("boost_view_deg"));
	T.DropBackM = C(TEXT("drop_back_m"));
	T.TiltDeg = C(TEXT("tilt_deg"));
	T.TiltLiftDeg = C(TEXT("tilt_lift_deg"));
	T.ClimbLiftDeg = C(TEXT("climb_lift_deg"));
	T.DropLookDownDeg = C(TEXT("drop_look_down_deg"));
	T.LookDeg = C(TEXT("look_deg"));
	T.FollowS = C(TEXT("follow_s"));
	T.SwingS = C(TEXT("swing_s"));
	T.ProbeM = C(TEXT("probe_m"));
	T.ChuteAboveM = C(TEXT("chute_above_m"));
	T.ShowRadii = C(TEXT("show_radii"));
	T.ShowViewDeg = C(TEXT("show_view_deg"));
	T.ShowAside = C(TEXT("show_aside"));
	T.ShowFromDeg = C(TEXT("show_from_deg"));
	T.ShowAboveDeg = C(TEXT("show_above_deg"));
	T.ShowTurnDegS = C(TEXT("show_turn_deg_s"));
	T.ShowDragDeg = C(TEXT("show_drag_deg"));
	T.ShowLowestDeg = C(TEXT("show_lowest_deg"));
	T.ShowHighestDeg = C(TEXT("show_highest_deg"));
	T.ShowExposure = C(TEXT("show_exposure"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

FCabCameraAim FCabCameraAim::For(const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabCameraNumbers& Camera, FVector2D Look, double TurnedDeg, const FCabPointer* Pointer)
{
	FCabCameraAim Aim;
	const bool bDrop = Cab.bDropping || Cab.bCatching;
	const double Back = bDrop ? Camera.DropBackM : Camera.BackM;
	Aim.Yaw = (Pointer ? Pointer->Heading + Pointer->Around.X : Cab.Nose) - FMath::Clamp(Look.X, -1.0, 1.0) * Camera.LookDeg + TurnedDeg;
	// Tilts towards where the cab is going, and looks down past it in a hard drop
	const double Climbing = FMath::Clamp(Cab.Rise / FMath::Max(1.0, Flight.ClimbMs), -1.0, 1.0);
	const double Tilt = !Pointer || Pointer->bClimbsByKey ? Climbing * Camera.TiltDeg : 0;
	Aim.Pitch = bDrop ? -Camera.DropLookDownDeg : FMath::Min(Tilt, 0.0);
	Aim.Pitch += FMath::Clamp(Look.Y, -1.0, 1.0) * LookPitchDeg;
	Aim.Roll = Cab.Roll * Camera.RollShare;
	Aim.Offset = -Dir(Aim.Yaw) * Back + FVector(0, 0, Camera.UpM);
	// Looking behind or aside is always level
	if (Pointer && TurnedDeg == 0) { Aim.Swing(FVector2D(0, FMath::Clamp(Pointer->Around.Y + (bDrop ? 0 : Pointer->Pitch), -SteepestViewDeg, SteepestViewDeg))); }
	// In a climb it goes under the cab instead of only looking up, so that all of the cab stays on the screen
	// On its side the cab is taller, and needs the same
	if (!bDrop && (Climbing > 0 || Cab.Tuck > 0))
	{
		const double Lift = FMath::Max(FMath::Max(Climbing, 0.0) * Camera.ClimbLiftDeg, Cab.Tuck * Camera.TiltLiftDeg);
		Aim.Swing(FVector2D(0, FMath::Max(Tilt, 0.0) + Lift));
		Aim.Pitch -= Lift;
	}
	// The cab stands above the middle of the lower half, with room for the speed under it
	if (!bDrop) { Aim.Pitch = FMath::Max(Aim.Pitch - Camera.LookDownDeg, FMath::Min(Aim.Pitch, -89.0)); }
	if (bDrop) { Aim.Offset.Z += Back * FMath::Sin(FMath::DegreesToRadians(Camera.DropLookDownDeg)); }
	// Widens past top speed, up to the boost's view at the boost's top speed
	const double Over = FMath::Clamp((Cab.Speed - Flight.TopMs) / FMath::Max(0.01, Flight.BoostTopMs - Flight.TopMs), 0.0, 1.0);
	Aim.ViewDeg = FMath::Lerp(Camera.ViewDeg, Camera.BoostViewDeg, Cab.bBoosting ? FMath::Max(Over, 0.5) : Over);
	return Aim;
}

void FCabCameraAim::Swing(FVector2D Degrees)
{
	Yaw += Degrees.X;
	Offset = Offset.RotateAngleAxis(Degrees.X, FVector::UpVector);
	// Up and down turns about the camera's own left and right
	const FVector Ahead = Dir(Yaw);
	const double Along = FVector::DotProduct(Offset, Ahead), R = FMath::DegreesToRadians(Degrees.Y);
	Offset += Ahead * (Along * FMath::Cos(R) - Offset.Z * FMath::Sin(R) - Along);
	Offset.Z = Along * FMath::Sin(R) + Offset.Z * FMath::Cos(R);
	Pitch += Degrees.Y;
}

ACabPawn::ACabPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	AutoPossessAI = EAutoPossessAI::Disabled;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	RootComponent = Box;
	Look = CreateDefaultSubobject<USceneComponent>(TEXT("Look"));
	Look->SetupAttachment(Box);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Look);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Nose = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Nose"));
	Nose->SetupAttachment(Look);
	Nose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Skin = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Skin"));
	Skin->SetupAttachment(Look);
	Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sign = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sign"));
	Sign->SetupAttachment(Skin);
	Sign->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 i = 0; i < 2; ++i)
	{
		UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(i ? TEXT("SignBack") : TEXT("SignFront"));
		SignWords[i] = Text;
		Text->SetupAttachment(Sign);
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetCastShadow(false);
		Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CabMoves(*Text);
	}
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	// The eye never closes further than Unreal can keep light for. It said so in red on the screen, with the camera squeezed in between lit walls
	constexpr float BrightestEv = 7;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	Camera->PostProcessSettings.AutoExposureMaxBrightness = BrightestEv;
	Camera->SetupAttachment(Box);
	Camera->SetUsingAbsoluteLocation(true);
	Camera->SetUsingAbsoluteRotation(true);
	Blast = CreateDefaultSubobject<UCabBlast>(TEXT("Blast"));
	Blast->SetupAttachment(Box);
	Fumes = CreateDefaultSubobject<UCabFumes>(TEXT("Fumes"));
	Fumes->SetupAttachment(Box);
	Wake = CreateDefaultSubobject<UCabTrail>(TEXT("Wake"));
	Wake->SetupAttachment(Box);
	Stirred = CreateDefaultSubobject<UCabTrail>(TEXT("Stirred"));
	Stirred->SetupAttachment(Box);
	Sheets = CreateDefaultSubobject<UCabTrail>(TEXT("Sheets"));
	Sheets->SetupAttachment(Box);
	Lamps = CreateDefaultSubobject<USpotLightComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(Look);
	Lamps->SetMobility(EComponentMobility::Movable);
	Lamps->SetIntensityUnits(ELightUnits::Candelas);
	Lamps->SetIntensity(LampCandelas);
	Lamps->SetLightColor(FLinearColor(1.f, 0.88f, 0.68f));
	Lamps->SetRelativeRotation(FRotator(-7, 0, 0));
	Lamps->SetInnerConeAngle(16);
	Lamps->SetOuterConeAngle(52);
	Lamps->SetSourceRadius(40);
	Lamps->SetVisibility(false);
	UnderLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("UnderLight"));
	UnderLight->SetupAttachment(Look);
	UnderLight->SetMobility(EComponentMobility::Movable);
	UnderLight->SetIntensityUnits(ELightUnits::Candelas);
	UnderLight->SetIntensity(UnderCandelas);
	UnderLight->SetAttenuationRadius(900);
	UnderLight->SetCastShadows(false);
	UnderLight->SetVisibility(false);
}

bool ACabPawn::IsInTheDark() const { return Model && Model->State.Place.Z < DarkBelowM; }

void ACabPawn::BeginPlay()
{
	Super::BeginPlay();
	// A stand-in for a cab without its model: Unreal's cube at the cab's size, with a lamp at the front
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")))
	{
		Body->SetStaticMesh(Cube);
		Nose->SetStaticMesh(Cube);
		if (UMaterialInterface* Plain = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Plain, this);
			Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(CabYellow[0], CabYellow[1], CabYellow[2]));
			Body->SetMaterial(0, Paint);
			UMaterialInstanceDynamic* Lamp = UMaterialInstanceDynamic::Create(Plain, this);
			Lamp->SetVectorParameterValue(TEXT("Color"), FLinearColor::White);
			Nose->SetMaterial(0, Lamp);
		}
	}
	FString Problem;
	if (!FCabCameraNumbers::Read(*FCabContent::Current(), CameraNumbers, Problem)) { UE_LOG(LogCabFlight, Error, TEXT("The camera cannot follow: %s"), *Problem); }
	LaneRefills = FMath::Max(1.0, FCabContent::Current()->Tuning(TEXT("flight.boost.lane_refill_x")).Get(1));
	NearMissGivesS = FCabContent::Current()->Tuning(TEXT("flight.boost.near_miss_gives_s")).Get(0);
	bCanPoint = FCabPointNumbers::Read(*FCabContent::Current(), PointNumbers, Problem);
	if (!bCanPoint) { UE_LOG(LogCabFlight, Error, TEXT("Nobody can fly by pointing: %s"), *Problem); }
	Horn.Fit(RootComponent);
	Engine.Fit(RootComponent, TEXT("Engine"), 22, 70);
	Air.Fit(RootComponent, TEXT("Air"), 22, 70, true);
	LampsM = FCabContent::Current()->Tuning(TEXT("headlights.reach_m")).Get(0);
	LampsSmogM = FCabContent::Current()->Tuning(TEXT("headlights.reach_in_smog_m")).Get(0);
	FString NoTubes;
	if (!FCabTubeNumbers::Read(*FCabContent::Current(), RideNumbers, NoTubes)) { UE_LOG(LogCabFlight, Error, TEXT("%s"), *NoTubes); }
	TubeLamps = FCabContent::Current()->Tuning(TEXT("tubes.lamps")).Get(1);
	TubeEye = FCabContent::Current()->Tuning(TEXT("tubes.eye_stops_s")).Get(3);
	TubeBackM = FCabContent::Current()->Tuning(TEXT("tubes.camera_back_m")).Get(0);
	TubeUpM = FCabContent::Current()->Tuning(TEXT("tubes.camera_up_m")).Get(0);
	LampsDipM = FCabContent::Current()->Tuning(TEXT("headlights.dip_within_m")).Get(0);
	LampsRoom = FCabContent::Current()->Tuning(TEXT("headlights.in_room")).Get(1);
	LampsRoomM = FCabContent::Current()->Tuning(TEXT("headlights.room_high_m")).Get(0);
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/districts/layers")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (!One->Fields || !One->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2) { continue; }
		if (One->Id == "shade") { DarkBelowM = (*Floors)[1]->AsNumber() * CabUnits::FloorM; }
		const int32 Its = One->Id == "sump" ? CabAir::Sump : One->Id == "shade" ? CabAir::Shade : One->Id == "middles" ? CabAir::Middles : One->Id == "glassline" ? CabAir::Glassline : CabAir::Halo;
		if (Its < CabAir::Halo) { LayerTops[Its] = (*Floors)[1]->AsNumber() * CabUnits::FloorM; }
		if (One->Id == "sump") { SumpTopM = (*Floors)[1]->AsNumber() * CabUnits::FloorM; }
	}
	{
		auto G = [](const TCHAR* What) { return FCabContent::Current()->Tuning(FString(TEXT("flight.grapple.")) + What).Get(0); };
		GrappleLeastM = G(TEXT("least_m"));
		GrappleGapM = G(TEXT("corner_gap_m"));
		GrappleClearM = G(TEXT("clear_m"));
		GrappleFromDeg = G(TEXT("from_deg"));
		GrappleMostDeg = G(TEXT("most_deg"));
		GrappleMostS = G(TEXT("most_s"));
		GrappleTowM3 = G(TEXT("tow_from_m3"));
		HookSizeX = G(TEXT("hook_size_x"));
	}
	ClampWithinM = FCabContent::Current()->Tuning(TEXT("flight.clamp.within_m")).Get(0);
	ClampMostMs = FCabContent::Current()->Tuning(TEXT("flight.clamp.below_kmh")).Get(0) / 3.6;
	AirLoud = FCabContent::Current()->Tuning(TEXT("sounds.loud.air")).Get(0);
	AirBlendM = FCabContent::Current()->Tuning(TEXT("sounds.air_blend_m")).Get(1);
	if (!Shakes.Read(*FCabContent::Current())) { UE_LOG(LogCabFlight, Error, TEXT("Nothing can be felt in the controller, because rumble is not whole")); }
	if (LampsM <= 0 || LampsSmogM <= 0 || LampsDipM <= 0 || DarkBelowM <= 0) { UE_LOG(LogCabFlight, Error, TEXT("The headlights have no reach, or nowhere is dark")); }
	// Its parts begin before it does, and one of them may already have put the player's own cab here
	if (CabNow.IsEmpty() && !UseCab(FirstCab, Problem)) { UE_LOG(LogCabFlight, Error, TEXT("The cab cannot fly: %s"), *Problem); }
}

bool ACabPawn::UseCab(const FString& CabId, FString& OutProblem) { return UseCab(FCabBuild::Stock(CabId), OutProblem); }

bool ACabPawn::UseCab(const FCabBuild& Build, FString& OutProblem)
{
	FCabBuilt Made;
	FCabFlightNumbers Numbers;
	FCabDamageNumbers DamageNumbers;
	if (!FCabBuilt::Read(*FCabContent::Current(), Build, Made, OutProblem)) { return false; }
	if (!FCabFlightNumbers::Read(*FCabContent::Current(), Made, Numbers, OutProblem)) { return false; }
	if (!FCabDamageNumbers::Read(*FCabContent::Current(), Made.Cab, FCabDamageNumbers::Hardness(ACabPlayerController::OptionOf(this, "difficulty")), DamageNumbers, OutProblem)) { return false; }
	if (ACabPlayerController::OptionOf(this, "wall_glide") <= 0) { Numbers.WallGlideDeg = 0; }
	if (ACabPlayerController::OptionOf(this, "catch") <= 0) { Numbers.SteadyAfterHitS = 0; }
	if (Hurt) { Hurt->SetNumbers(DamageNumbers); }
	else { Hurt = MakeUnique<FCabDamageModel>(DamageNumbers); }
	if (Model) { Model->SetNumbers(Numbers); }
	else
	{
		Model = MakeUnique<FCabFlightModel>(Numbers);
		Model->State.Place = CabUnits::FromUnreal(GetActorLocation());
		Model->State.Nose = Model->State.Travel = -GetActorRotation().Yaw;
	}
	CabNow = Build.Cab;
	EngineVoice.Numbers = FCabEngineNumbers::Read(*FCabContent::Current(), Build.Cab);
	BuildNow = FCabBuild(Build);
	BuiltNow = MoveTemp(Made);
	Hurt->SetShield(BuiltNow.Changed(TEXT("shield_health"), 0), BuiltNow.Changed(TEXT("shield_takes"), 0), BuiltNow.Changed(TEXT("shield_back_s"), 0));
	Dress();
	Size();
	const FCabCab& Is = BuiltNow.Cab;
	UE_LOG(LogCabFlight, Display, TEXT("Flying the %s%s, stats %d %d %d %d %d%s%s"), *CabNow, bHasModel ? TEXT("") : TEXT(", without its model"),
		Is.Speed, Is.Acceleration, Is.Handling, Is.Toughness, Is.LowProfile, BuildNow.Fitted.Num() ? TEXT(", with ") : TEXT(""), *FString::Join(BuildNow.Fitted, TEXT(" and ")));
	return true;
}

// Puts on the model of the cab, from Content/Vehicles, which tools/import_vehicles.sh makes.
void ACabPawn::Dress()
{
	const FCabBuild& Is = OnShow ? *OnShow : BuildNow;
	DressedAs = Is.Cab;
	const FString Folder = TEXT("/Game/Vehicles/Cabs/") + DressedAs;
	USkeletalMesh* Whole = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/Body/SK_%s.SK_%s"), *Folder, *DressedAs, *DressedAs), nullptr, LOAD_NoWarn | LOAD_Quiet);
	UStaticMesh* Fare = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s/Sign/SM_%s_sign.SM_%s_sign"), *Folder, *DressedAs, *DressedAs), nullptr, LOAD_NoWarn | LOAD_Quiet);
	bHasModel = Whole != nullptr;
	if (!bHasModel) { UE_LOG(LogCabFlight, Warning, TEXT("There is no model in %s"), *Folder); }
	Skin->EmptyOverrideMaterials();
	Sign->EmptyOverrideMaterials();
	Skin->SetSkeletalMeshAsset(Whole);
	Skin->ClearMorphTargets();
	Sign->SetStaticMesh(Fare);
	Body->SetVisibility(!bHasModel);
	Nose->SetVisibility(!bHasModel);
	Glows.Reset();
	ShownHealth = -1;
	if (!bHasModel) { return; }

	// The models stand on the ground at their middle. The cab flies by the middle of its box
	FBox Around = Whole->GetBounds().GetBox();
	if (Fare) { Around += Fare->GetBoundingBox(); }
	Skin->SetRelativeLocation(-Around.GetCenter());
	auto Light = [this](UMeshComponent& Part)
	{
		for (const FName Slot : Part.GetMaterialSlotNames())
		{
			if (!Slot.ToString().StartsWith(TEXT("glow_"))) { continue; }
			UMaterialInstanceDynamic* Paint = Part.CreateDynamicMaterialInstance(Part.GetMaterialIndex(Slot));
			FGlow Glow;
			if (!Paint || !Paint->GetScalarParameterValue(TEXT("GlowPower"), Glow.Power)) { continue; }
			Glow.Paint = Paint;
			Glow.Slot = Slot;
			Glows.Add(Glow);
		}
	};
	Light(*Skin);
	FitGear(Is);
	Light(*Sign);
	for (UStaticMeshComponent* One : Gear) { Light(*One); }
	Paint(Is.Look);
	WriteSign(Is);
}

// What is fitted sits on the cab where content/gear.json has it. The decoy sign takes the place of the cab's own.
void ACabPawn::FitGear(const FCabBuild& Is)
{
	for (UStaticMeshComponent* One : Gear) { One->DestroyComponent(); }
	Gear.Reset();
	DressedWith = Is.Fitted;
	Sign->SetRelativeTransform(FTransform::Identity);
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	struct FSpot { FVector At; int32 Before; };
	TArray<FSpot> Taken;
	for (const FString& Id : Is.Fitted)
	{
		const TSharedPtr<FJsonValue> Rows = Content->Value(TEXT("gear"), Is.Cab + TEXT(".") + Id);
		if (!Rows || Rows->Type != EJson::Array) { continue; } // Some are only programs
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Vehicles/Gear/%s/SM_gear_%s.SM_gear_%s"), *Id, *Id, *Id), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Mesh) { UE_LOG(LogCabFlight, Warning, TEXT("%s has no model: run tools/import_vehicles.sh gear"), *Id); continue; }
		for (const TSharedPtr<FJsonValue>& Row : Rows->AsArray())
		{
			const TArray<TSharedPtr<FJsonValue>>& V = Row->AsArray();
			if (V.Num() != 7) { continue; }
			auto N = [&V](int32 i) { return V[i]->AsNumber(); };
			FVector At(N(0), N(1), N(2));
			// Two at the same place sit side by side
			constexpr double SameM = 0.12, BesideM = 0.5;
			FSpot* Same = Taken.FindByPredicate([&](const FSpot& One) { return FVector::Dist(One.At, At) < SameM; });
			if (Same)
			{
				++Same->Before;
				const double Aside = BesideM * ((Same->Before + 1) / 2) * (Same->Before % 2 ? 1 : -1);
				(FMath::Abs(At.Y) > SameM ? At.X : At.Y) += Aside;
			}
			else { Taken.Add({ At, 0 }); }
			// Blender turns about x, then y, then z. Unreal's y is the other way round
			auto About = [](const FVector& Axis, double Degrees) { return FQuat(Axis, FMath::DegreesToRadians(Degrees)); };
			const FQuat Turn = About(FVector::ZAxisVector, -N(5)) * About(FVector::YAxisVector, N(4)) * About(FVector::XAxisVector, -N(3));
			const FTransform Spot(Turn, FVector(At.X, -At.Y, At.Z) * CabUnits::CmPerM, FVector(N(6)));
			if (Id == TEXT("decoy_sign"))
			{
				Sign->SetStaticMesh(Mesh);
				Sign->SetRelativeTransform(Spot);
				continue;
			}
			UStaticMeshComponent* Its = NewObject<UStaticMeshComponent>(this);
			CabMoves(*Its);
			Its->SetStaticMesh(Mesh);
			Its->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Its->SetCanEverAffectNavigation(false);
			Its->SetupAttachment(Skin);
			Its->SetRelativeTransform(Spot);
			Its->RegisterComponent();
			Gear.Add(Its);
		}
	}
}

void ACabPawn::LoseSign(bool bGone)
{
	if (bSignGone == bGone) { return; }
	bSignGone = bGone;
	Sign->SetVisibility(!bGone, true);
}

// Dark letters on the lit boards of the roof sign, one for those ahead and one for those behind
void ACabPawn::WriteSign(const FCabBuild& Is)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TOptional<FCabSignBoard> Board = CabPaint::SignBoard(*Content, Is.Fitted.Contains(TEXT("decoy_sign")) ? FString(TEXT("decoy_sign")) : Is.Cab);
	static const TCHAR* const Letters = TEXT("/Game/City/M_Letters.M_Letters");
	UMaterialInterface* Ink = LoadObject<UMaterialInterface>(nullptr, Letters, nullptr, LOAD_NoWarn | LOAD_Quiet);
	const FString Words = CabPaint::SignWords(*Content, Is.Look.Sign);
	for (int32 i = 0; i < 2; ++i)
	{
		UTextRenderComponent* Text = SignWords[i];
		Text->SetVisibility(Board.IsSet() && Ink && Sign->GetStaticMesh() && !bSignGone);
		if (!Board || !Ink) { continue; }
		Text->SetTextMaterial(Ink);
		Text->SetTextRenderColor(FColor::Black);
		Text->SetText(FText::FromString(Words));
		Text->SetXScale(1);
		Text->SetWorldSize(Board->HighM * CabUnits::CmPerM);
		Text->SetRelativeLocationAndRotation(FVector(i ? Board->BackM - 0.004 : Board->FrontM + 0.004, 0, Board->UpM) * CabUnits::CmPerM, FRotator(0, i ? 180 : 0, 0));
		const double Needs = Text->GetTextLocalSize().Y, Has = Board->WideM * CabUnits::CmPerM;
		if (Needs > Has) { Text->SetXScale(Has / Needs); }
	}
}

// On the parts whose material takes new paint, which import_vehicles.py makes. The second colour also goes on a patched panel.
void ACabPawn::Paint(const FCabLook& Is)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TOptional<FCabFinish> Finish = CabPaint::Finish(*Content, Is.Finish);
	const TOptional<FCabPattern> Pattern = CabPaint::Pattern(*Content, Is.Pattern);
	Horn.Use(Is.Horn);
	const TOptional<FLinearColor> Under = CabPaint::Colour(*Content, Is.Glow);
	for (const FGlow& One : Glows)
	{
		UMaterialInstanceDynamic* Its = One.Slot == "glow_thruster" ? One.Paint.Get() : nullptr;
		if (!Its) { continue; }
		Its->ClearParameterValues();
		if (Under) { Its->SetVectorParameterValue(TEXT("Glow"), *Under * (1 / FMath::Max(0.05f, Under->GetMax()))); }
	}
	UnderLight->SetVisibility(Under.IsSet());
	Wake->Use(CabPaint::Trail(*Content, Is.Trail), Under);
	if (!Stirred->HasAny()) { Stirred->Use(CabPaint::TrailIn(*Content, TEXT("tubes.mail")), {}); }
	if (!Sheets->HasAny()) { Sheets->Use(CabPaint::TrailIn(*Content, TEXT("tubes.linen")), {}); }
	if (Under)
	{
		UnderLight->SetLightColor(*Under * (1 / FMath::Max(0.05f, Under->GetMax())));
		UnderLight->SetRelativeLocation(FVector(0, 0, -Box->GetScaledBoxExtent().Z - 60));
	}
	for (const FName Slot : Skin->GetMaterialSlotNames())
	{
		const FString Name = Slot.ToString().ToLower();
		if (!Name.StartsWith(TEXT("paint_"))) { continue; }
		UMaterialInstanceDynamic* On = Skin->CreateDynamicMaterialInstance(Skin->GetMaterialIndex(Slot));
		if (!On) { continue; }
		On->ClearParameterValues(); // As it came
		const TOptional<FLinearColor> Colour = CabPaint::Colour(*Content, Name == TEXT("paint_main") ? Is.Main : Is.Second);
		FLinearColor Now = FLinearColor::White;
		if (Colour)
		{
			Now = *Colour;
			On->SetVectorParameterValue(TEXT("Paint"), Now);
			On->SetScalarParameterValue(TEXT("Repaint"), 1);
		}
		else { On->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Paint")), Now); }
		if (Pattern && Name == TEXT("paint_main"))
		{
			// In the second colour, or in one that shows on the first
			const FLinearColor Ink = CabPaint::Colour(*Content, Is.Second).Get(Now.GetLuminance() > 0.12f ? FLinearColor(0.008f, 0.008f, 0.01f) : FLinearColor(0.8f, 0.78f, 0.72f));
			const FBoxSphereBounds Around = Skin->GetSkeletalMeshAsset()->GetBounds();
			On->SetVectorParameterValue(TEXT("Ink"), Ink);
			On->SetVectorParameterValue(TEXT("Middle"), FLinearColor(Around.Origin));
			On->SetVectorParameterValue(TEXT("Half"), FLinearColor(Around.BoxExtent));
			On->SetScalarParameterValue(TEXT("Pattern"), Pattern->Kind);
			On->SetScalarParameterValue(TEXT("PatternCm"), Pattern->SizeCm);
		}
		if (!Finish) { continue; }
		On->SetScalarParameterValue(TEXT("Metal"), Finish->Metal);
		On->SetScalarParameterValue(TEXT("Rough"), Finish->Rough);
		On->SetScalarParameterValue(TEXT("Rust"), Finish->Rust);
		On->SetScalarParameterValue(TEXT("Shift"), Finish->Shift);
		FLinearColor Other = Now.LinearRGBToHSV();
		// Grey has no colour to turn, so it borrows some
		if (Finish->Shift > 0) { Other.G = FMath::Max(Other.G, 0.6f); Other.B = FMath::Max(Other.B, 0.35f); }
		Other.R = FMath::Fmod(Other.R + (float)Finish->ShiftDeg, 360.f);
		Other = FMath::Lerp(Other.HSVToLinearRGB(), FLinearColor::White, (float)Finish->Pale);
		On->SetVectorParameterValue(TEXT("ShiftTo"), Other);
	}
}

void ACabPawn::ShowOff(const FCabBuild* Is)
{
	const bool bWas = OnShow.IsSet();
	if (!Is)
	{
		OnShow.Reset();
		SetTickableWhenPaused(false);
		Skin->SetTickableWhenPaused(false);
		if (!bWas) { return; }
		Camera->PostProcessSettings.bOverride_AutoExposureBias = false;
		Dress();
		bAimed = false;
		if (Model) { ShowDamage(0); Show(0); }
		SeeNow();
		return;
	}
	OnShow = *Is;
	if (!bWas)
	{
		bFindShowTurn = true;
		ShowAbove = CameraNumbers.ShowAboveDeg;
		SetTickableWhenPaused(true);
		// Or the sun on light paint hides which colour it is
		Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
		Camera->PostProcessSettings.AutoExposureBias = CameraNumbers.ShowExposure;
		Skin->SetTickableWhenPaused(true);
		// It stands level, however it hovered
		Look->SetRelativeTransform(FTransform::Identity);
	}
	if (DressedAs.Equals(Is->Cab) && DressedWith == Is->Fitted) { Paint(Is->Look); WriteSign(*Is); }
	else { Dress(); }
}

// Unreal leaves the player's view as it is while the game stands still.
void ACabPawn::SeeNow()
{
	if (APlayerController* Player = Cast<APlayerController>(GetController())) { Player->UpdateCameraManager(0); }
}

// The game stands still, and the player walks around the cab with the right stick or the mouse.
void ACabPawn::ShowCase(double Seconds)
{
	ShowDamage(0);
	LeaveTrail(Seconds);
	const ACabPlayerController* Player = Cast<ACabPlayerController>(GetController());
	if (FCabShopMenu* Menu = Player ? Player->ShopMenu() : nullptr)
	{
		const FVector2D Moved = Menu->TurnStick() * CameraNumbers.ShowTurnDegS * Seconds + Menu->TakeDragged() * FVector2D(1, 1) * CameraNumbers.ShowDragDeg;
		ShowTurn = FMath::UnwindDegrees(ShowTurn - Moved.X);
		ShowAbove = FMath::Clamp(ShowAbove + Moved.Y, CameraNumbers.ShowLowestDeg, CameraNumbers.ShowHighestDeg);
	}
	const double Radius = bHasModel ? Skin->CalcBounds(FTransform::Identity).SphereRadius : Box->GetScaledBoxExtent().Size();
	const FVector Cab3 = GetActorLocation(), Ahead = GetActorForwardVector() * Radius * 0.8;
	const FCollisionShape Ball = FCollisionShape::MakeSphere(CameraNumbers.ProbeM * CabUnits::CmPerM);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabShow), false, this);
	FRotator Towards;
	FVector Place;
	// Where the camera stands for this turn. True if nothing stands before the cab, from its nose to its tail
	auto Stand = [&](double Turn)
	{
		Towards = FRotator(-ShowAbove, GetActorRotation().Yaw + Turn + 180, 0);
		// In the middle of what the page leaves free: the view goes to the left, so the cab goes to the right
		const double Aside = FMath::Tan(FMath::DegreesToRadians(CameraNumbers.ShowViewDeg / 2)) * CameraNumbers.ShowAside;
		const FVector Way = (-Towards.Vector() - FRotationMatrix(Towards).GetUnitAxis(EAxis::Y) * Aside) * Radius * CameraNumbers.ShowRadii;
		Place = Cab3 + Way;
		FHitResult Wall;
		if (GetWorld()->SweepSingleByChannel(Wall, Cab3, Place, FQuat::Identity, ECC_Camera, Ball, Params)) { Place = Cab3 + Way * Wall.Time; return false; }
		return !GetWorld()->LineTraceTestByChannel(Place, Cab3 + Ahead, ECC_Camera, Params) && !GetWorld()->LineTraceTestByChannel(Place, Cab3 - Ahead, ECC_Camera, Params);
	};
	if (bFindShowTurn)
	{
		// The garages are all different. The first turn from which all of the cab can be seen, or else the one from furthest away
		bFindShowTurn = false;
		double Furthest = 0;
		for (const double Times : { 1, -1, 2, -2, 3, -3, 4, -4 })
		{
			const double Turn = CameraNumbers.ShowFromDeg * Times;
			const bool bFree = Stand(Turn);
			const double Far = FVector::Dist(Place, Cab3);
			if (bFree || Far > Furthest + 1) { ShowTurn = Turn; Furthest = Far; }
			if (bFree) { break; }
		}
		UE_LOG(LogCabFlight, Verbose, TEXT("The garage shows the cab from %.0f degrees"), ShowTurn);
	}
	Stand(ShowTurn);
	Camera->SetWorldLocationAndRotation(Place, Towards);
	Camera->SetFieldOfView(CameraNumbers.ShowViewDeg);
	SeeNow();
}

// The place on the cab that met a surface, from the way the surface faces.
ECabArea ACabPawn::AreaOf(const FVector& UnrealNormal) const
{
	FVector Towards = GetActorQuat().UnrotateVector(-UnrealNormal);
	// On its side, a wall beside the cab meets the roof or the underside
	if (bOnNose) { Towards = FRotator(-90, 0, 0).UnrotateVector(Towards); }
	if (bOnSide) { Towards = FRotator(0, 0, Model->State.TuckSide * 90).UnrotateVector(Towards); }
	return CabDamage::AreaFor(Towards);
}

void ACabPawn::NearMiss()
{
	++NearMissCount;
	if (Model) { Model->AddBoost(NearMissGivesS); }
	CabVoices::Whoosh(this, GetActorLocation());
	Shakes.Tap("near_miss");
}

// Where the damage shows the most: a little inside the side that took the most of it.
FVector ACabPawn::WorstPlace() const
{
	int32 Worst = 0;
	for (int32 i = 1; i < CabDamage::Areas; ++i) { if (Hurt->At((ECabArea)i) > Hurt->At((ECabArea)Worst)) { Worst = i; } }
	const FVector Sides[] = { { 0.36, 0, 0.2 }, { -0.36, 0, 0.2 }, { 0, -0.4, 0.1 }, { 0, 0.4, 0.1 }, { 0, 0, 0.45 }, { 0, 0, -0.4 } };
	return CabUnits::FromUnreal(Look->GetComponentTransform().TransformPosition(Sides[Worst] * Model->Numbers().SizeM * CabUnits::CmPerM));
}

FTransform ACabPawn::Portrait(TArray<UPrimitiveComponent*>& OutParts) const
{
	TArray<USceneComponent*> Under = { Skin };
	Skin->GetChildrenComponents(true, Under);
	Under.Add(Skin);
	OutParts.Reset();
	for (USceneComponent* One : Under) { if (UPrimitiveComponent* Part = Cast<UPrimitiveComponent>(One); Part && Part->IsVisible()) { OutParts.AddUnique(Part); } }
	return FTransform(Skin->GetComponentQuat(), Box->GetComponentLocation());
}

// A skin of light round the cab, as long as it takes hits. It flares when it does.
void ACabPawn::ShowBubble(double Seconds)
{
	const double Share = Hurt->IsWrecked() || bDark ? 0 : Hurt->ShieldShare();
	if (!Bubble && Hurt->HasShield())
	{
		UMaterialInterface* Soap = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/City/M_Bubble.M_Bubble"));
		if (!Soap) { return; }
		Bubble = NewObject<UStaticMeshComponent>(this);
		CabMoves(*Bubble);
		Bubble->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Bubble->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bubble->SetCanEverAffectNavigation(false);
		Bubble->SetCastShadow(false);
		Bubble->SetupAttachment(Look);
		Bubble->RegisterComponent();
		BubblePaint = UMaterialInstanceDynamic::Create(Soap, this);
		Bubble->SetMaterial(0, BubblePaint);
	}
	if (!Bubble) { return; }
	if (Hurt->ShieldShare() < BubbleWas - 0.001) { BubbleFlash = 1; }
	BubbleWas = Hurt->ShieldShare();
	BubbleFlash = FMath::Max(0.0, BubbleFlash - Seconds * 2.5);
	const bool bShows = Share > 0 || BubbleFlash > 0;
	Bubble->SetVisibility(bShows);
	if (!bShows) { return; }
	constexpr double Room = 1.55; // So that the corners of the cab stay inside
	Bubble->SetRelativeScale3D(Model->Numbers().SizeM * Room);
	BubblePaint->SetScalarParameterValue(TEXT("Strength"), 0.25 + 0.75 * Share);
	BubblePaint->SetScalarParameterValue(TEXT("Flash"), CabSofter::Lights() ? BubbleFlash * 0.4 : BubbleFlash);
}

// While it boosts, and while somebody in the garage looks at how it would be
void ACabPawn::LeaveTrail(double Seconds)
{
	constexpr double ShowMs = 6, StirsMs = 8;
	FTransform Tail = Look->GetComponentTransform();
	Tail.SetScale3D(FVector::OneVector);
	const FVector Nosewards = Tail.GetUnitAxis(EAxis::X);
	Tail.AddToTranslation(-Nosewards * Model->Numbers().SizeM.X / 2 * CabUnits::CmPerM);
	Stirred->Step(Tail, CabUnits::ToUnreal(Model->State.Velocity()), FVector::ZeroVector, !OnShow && bRidden && InTube.bMail && Model->State.Velocity().Size() > StirsMs, Seconds);
	Sheets->Step(Tail, CabUnits::ToUnreal(Model->State.Velocity()), FVector::ZeroVector, !OnShow && bRidden && InTube.bLinen && Model->State.Velocity().Size() > StirsMs, Seconds);
	Wake->Step(Tail, OnShow ? FVector::ZeroVector : CabUnits::ToUnreal(Model->State.Velocity()), OnShow ? -Nosewards * ShowMs * CabUnits::CmPerM : FVector::ZeroVector,
		OnShow || (Model->State.bBoosting && !Hurt->IsWrecked()), Seconds);
}

void ACabPawn::ShowDamage(float DeltaSeconds)
{
	ShowBubble(DeltaSeconds);
	SinceHurtS += DeltaSeconds;
	SinceKnockS += DeltaSeconds;
	if (SmokeForS > 0 && !Hurt->IsWrecked())
	{
		SmokeForS -= DeltaSeconds;
		const double Turn = FMath::DegreesToRadians(Model->State.Nose);
		Fumes->Screen(Model->State.Place - FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0) * (Model->Numbers().SizeM.X / 2 + 1), Model->State.Velocity(), DeltaSeconds);
	}
	if (const double Torn = CabSmog::In(Model->State.Place) ? CabSmog::Trail(Model->State.Velocity().Size()) : -1; Torn >= 0 && !Hurt->IsWrecked())
	{
		Fumes->Stir(Model->State.Place - Model->State.Velocity().GetSafeNormal() * (Model->Numbers().SizeM.X / 2 + 1), Model->State.Velocity(), Torn, DeltaSeconds);
	}
	if (!Hurt->IsWrecked()) { Fumes->Hurting(Hurt->Health(), WorstPlace(), Model->State.Velocity(), DeltaSeconds); }
	if (!bHasModel) { return; }
	if (!DressedAs.Equals(CabNow)) {} // Another cab on show is whole
	else if (ShownHealth != Hurt->Health())
	{
		ShownHealth = Hurt->Health();
		Hurt->ForEachShape([this](FName Shape, double Weight) { Skin->SetMorphTarget(Shape, Weight); });
	}
	const double Now = GetWorld()->GetTimeSeconds();
	for (const FGlow& One : Glows)
	{
		UMaterialInstanceDynamic* Paint = One.Paint.Get();
		if (!Paint) { continue; }
		double Times = 1;
		if (bDark || Hurt->IsWrecked()) { Times = 0; }
		else if (One.Slot == "glow_thruster") { Times = Model->State.bBoosting ? BoostGlow : 1; }
		else if (One.Slot == "glow_tail") { Times = bBraking ? BrakeGlow : 1; }
		// A bent roof sign flickers
		else if (One.Slot == "glow_sign" && Hurt->Health() < SignFlickersBelow) { Times = FMath::PerlinNoise1D(Now * 9) > -0.1 ? 1 : 0.1; }
		Paint->SetScalarParameterValue(TEXT("GlowPower"), One.Power * Times);
	}
}

void ACabPawn::Size()
{
	const FVector Half = Model->Numbers().SizeM * CabUnits::CmPerM / 2;
	// On its side, the cab is as wide as it is tall
	// Nose down, it is as tall as it is long
	Box->SetBoxExtent(bOnNose ? FVector(Half.Z, Half.Y, Half.X) : bOnSide ? FVector(Half.X, Half.Z, Half.Y) : Half, true);
	// The cube is 1 metre across
	Body->SetRelativeScale3D(Model->Numbers().SizeM);
	Nose->SetRelativeScale3D(FVector(0.1, Model->Numbers().SizeM.Y * 0.6, 0.3));
	Nose->SetRelativeLocation(FVector(Half.X + 5, 0, 0));
}

void ACabPawn::TakeAlong(const FVector& Cm, double TurnDeg)
{
	if (!Model) { return; }
	AddActorWorldOffset(Cm);
	Model->State.Place = CabUnits::FromUnreal(GetActorLocation());
	// What is seen of it is somewhere between its last two places, so both move
	BeforeAt += Cm;
	SeenAt += Cm;
	if (TurnDeg == 0) { return; }
	FCabFlightState& S = Model->State;
	S.Nose = FMath::UnwindDegrees(S.Nose + TurnDeg);
	S.Travel = FMath::UnwindDegrees(S.Travel + TurnDeg);
	if (LastStep) { LastStep->Nose = FMath::UnwindDegrees(LastStep->Nose + TurnDeg); }
	// So does where its player points and looks, or the cab would turn back
	Pointer.Heading = FMath::UnwindDegrees(Pointer.Heading + TurnDeg);
	Pointer.Pitch *= 0.95;
	if (bAimed) { Aimed.Swing(FVector2D(TurnDeg, 0)); }
	SetActorRotation(FRotator(0, ToUnrealYaw(S.Nose), 0));
}

void ACabPawn::PutAt(const FVector& Metres, double Heading)
{
	SetActorLocationAndRotation(CabUnits::ToUnreal(Metres), FRotator(0, ToUnrealYaw(Heading), 0));
	LastStep.Reset();
	SeenAt = GetActorLocation();
	if (!Model) { return; }
	Clamped.Reset();
	Line.Reset();
	Model->State = FCabFlightState();
	Model->State.Place = Metres;
	Model->State.Nose = Model->State.Travel = Heading;
	Model->State.BoostLeftS = Model->Numbers().BoostSeconds;
	Pointer.Reset(Model->State);
	bAimed = false;
	Trail.Reset();
	TrailS = 0;
}

// The cab is gone, and its pieces fly. Nothing bumps into it until it is back.
void ACabPawn::Explode()
{
	bExploded = true;
	Clamped.Reset();
	Line.Reset();
	ShowLine();
	UE_LOG(LogCabFlight, Log, TEXT("The cab exploded"));
	if (Blast) { Blast->Start(CabUnits::FromUnreal(GetActorLocation()), Model->State.Velocity()); }
	Fumes->Burst(CabUnits::FromUnreal(GetActorLocation()), Model->State.Velocity());
	CabHorn::Boom(this, GetActorLocation());
	Shakes.Tap("explode");
	Look->SetVisibility(false, true);
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model->State.Speed = Model->State.Rise = 0;
	Model->State.CrushS = Model->State.Crush = 0;
	Model->State.bBoosting = Model->State.bDropping = Model->State.bCatching = false;
}

void ACabPawn::Unexplode()
{
	bExploded = false;
	Look->SetVisibility(true, true);
	// Only one of the two shows the cab
	Body->SetVisibility(!bHasModel);
	Nose->SetVisibility(!bHasModel);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

bool ACabPawn::PutBack()
{
	if (!Model || !Hurt) { return false; }
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabPutBack), false, this);
	const FVector Room = (Model->Numbers().SizeM / 2 + FVector(Hurt->Numbers().BackRoomM)) * CabUnits::CmPerM;
	auto IsFree = [&](const FTrail& One)
	{
		return !GetWorld()->OverlapBlockingTestByChannel(CabUnits::ToUnreal(One.Place), FRotator(0, ToUnrealYaw(One.Heading), 0).Quaternion(), ECC_Pawn, FCollisionShape::MakeBox(Room), Params);
	};
	// The newest place from before it all went wrong. Something may be in the way there now, so then an older one
	const FTrail* Best = nullptr;
	for (int32 i = Trail.Num() - 1; i >= 0 && !Best; --i)
	{
		if (Trail.Last().At - Trail[i].At >= Hurt->Numbers().BackS && IsFree(Trail[i])) { Best = &Trail[i]; }
	}
	for (int32 i = 0; i < Trail.Num() && !Best; ++i) { if (IsFree(Trail[i])) { Best = &Trail[i]; } }
	if (!Best) { return false; }
	FTrail Where = *Best;
	if (CabEdge::OutM(Where.Place) > CabEdge::Numbers().FullM - CabEdge::Numbers().TurnedWithinM) { Where.Heading = CabEdge::Inward(Where.Place); }
	PutAt(Where.Place, Where.Heading);
	Hurt->RepairTo(100);
	return true;
}

// docs/world/city.md, The edge of the city: whoever is out there for too long, or touches anything, is one more wreck on the pile.
void ACabPawn::CheckEdge(double Seconds)
{
	const CabEdge::FNumbers& Edge = CabEdge::Numbers();
	const double Out = CabEdge::OutM(Model->State.Place);
	const bool bTouched = bTouchedOutside || (Out > Edge.WallM && Model->State.Place.Z < Edge.GasM);
	bTouchedOutside = false;
	OutsideS = Out > Edge.NoneM ? OutsideS + Seconds : 0;
	if (OutsideS <= 0 || (!bTouched && OutsideS < Edge.LostS)) { return; }
	UE_LOG(LogCabFlight, Log, TEXT("The cab is lost outside the city, %s at %s"), bTouched ? TEXT("on the wrecks") : TEXT("falling"), *Model->State.Place.ToCompactString());
	OutsideS = 0;
	Hurt->Take(100, ECabArea::Underside);
}

// Remembers where the cab was, to put it back there after an explosion.
void ACabPawn::Remember(double Seconds)
{
	TrailClockS += Seconds;
	TrailS -= Seconds;
	// Nobody is put back where they would only fall again
	if (TrailS > 0 || CabEdge::OutM(Model->State.Place) > CabEdge::Numbers().FullM - CabEdge::Numbers().BackFromM) { return; }
	TrailS = TrailEveryS;
	if (Trail.Num() >= TrailMost) { Trail.RemoveAt(0); }
	Trail.Add({ Model->State.Place, Model->State.Nose, TrailClockS });
}

void ACabPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	// The controller reads the buttons first, so each step flies with this frame's
	if (NewController) { AddTickPrerequisiteActor(NewController); }
	ShowReadout();
}

void ACabPawn::EndPlay(const EEndPlayReason::Type Reason)
{
	HideReadout();
	Super::EndPlay(Reason);
}

FCabFlightInput ACabPawn::ReadInput()
{
	if (Script) { return *Script; }
	FCabFlightInput In;
	const ACabPlayerController* Player = Cast<ACabPlayerController>(GetController());
	const FCabPlayerInput* Cab = Player ? Player->Cab() : nullptr;
	if (!Cab) { return In; }
	In.Steer = Cab->Get("steer").Value.X;
	In.Climb = Cab->Get("climb").Value.Y;
	In.bStraightUp = In.Climb > 0;
	In.bLift = In.Climb != 0;
	In.Accelerate = Cab->Get("accelerate").Value.X;
	In.Brake = Cab->Get("brake").Value.X;
	if (Cab->LastDevice() == ECabDevice::Gamepad && bCanPoint)
	{
		// One stick goes forward, back and to the sides. Pushed to one side, it must not creep forward or brake
		auto Clearly = [this](double Push) { return FMath::Max(0.0, Push - PointNumbers.StickTakesOver) / (1 - PointNumbers.StickTakesOver); };
		In.Accelerate = Clearly(In.Accelerate);
		In.Brake = Clearly(In.Brake);
	}
	In.bHardDrop = Cab->Get("hard_drop").bActive;
	In.bDrift = Cab->Get("drift").bActive;
	In.bHonk = Cab->Get("horn").bActive;
	In.Tilt = Cab->Get("tilt").Value.X;
	In.bDark = Cab->Get("go_dark").bActive;
	for (const FCabInputEvent& Event : Player->CabEvents())
	{
		if (Event.bStarted && Event.Action == "boost") { bBoostWaiting = true; }
		if (Event.bStarted && Event.Action == "headlights")
		{
			bLights = !bLights;
			UE_LOG(LogCabFlight, Display, TEXT("Headlights %s"), bLights ? TEXT("on") : TEXT("off"));
		}
	}
	In.bBoost = bBoostWaiting || Cab->Get("boost").bActive; // Even a tap between two frames counts
	return In;
}

// Where the player points in this frame. Every step then flies towards it.
void ACabPawn::ReadPointer(double Seconds)
{
	const ACabPlayerController* Player = Cast<ACabPlayerController>(GetController());
	const FCabPlayerInput* Cab = Player ? Player->Cab() : nullptr;
	const bool bBefore = bPointing;
	bPointing = bCanPoint && Cab && Cab->Points() && !Script;
	if (!bPointing || !bBefore) { Pointer.Reset(Model->State); }
	if (!bPointing) { return; }
	bSteerKey = Cab->Get("steer").bActive;
	bClimbKey = Cab->Get("climb").bActive;
	const FVector2D Moved = Cab->MouseMoved();
	FVector2D Turned = Pointer.Move(Moved, Cab->Get("free_look").bActive, Model->State, PointNumbers);
	bMouseStill = Moved.IsNearlyZero();
	if (Cab->LastDevice() == ECabDevice::Gamepad)
	{
		// The right stick moves the pointer, which stays where it is left. The left stick steers the cab itself, like keys,
		// but only if it is clearly pushed that way: a thumb never goes quite straight
		bSteerKey = FMath::Abs(Cab->Get("steer").Push.X) > PointNumbers.StickTakesOver;
		// Held in, the stick only looks
		Turned += Pointer.Stick(Cab->Get("look_behind").bActive ? FVector2D::ZeroVector : Cab->Get("look").Push, Seconds, Model->State, Model->Numbers(), PointNumbers);
		bMouseStill &= Pointer.Push.IsZero();
	}
	// The view goes with the hand at once. Only the cab takes its time
	if (bAimed && !Cab->Get("look_behind").bActive) { Aimed.Swing(Turned); }
}

void ACabPawn::UseSettings()
{
	const int32 Now = ACabPlayerController::OptionsVersion(this);
	if (Now == SetAs || !Model) { return; }
	SetAs = Now;
	CameraAsSet = CameraNumbers;
	CameraAsSet.RollShare *= ACabPlayerController::OptionOf(this, "lean") / 2;
	if (ACabPlayerController::OptionOf(this, "view_width") > 0) { CameraAsSet.BoostViewDeg = CameraAsSet.ViewDeg; }
	bTucks = ACabPlayerController::OptionOf(this, "tuck") > 0;
	bDot = ACabPlayerController::OptionOf(this, "dot") > 0;
	ShakesTimes = ACabPlayerController::OptionOf(this, "vibration") / 2;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	FCabFlightNumbers Numbers = Model->Bare(); // What somebody heavy changes is not to be counted twice
	FCabDamageNumbers DamageNumbers;
	FString Problem;
	Numbers.WallGlideDeg = ACabPlayerController::OptionOf(this, "wall_glide") > 0 ? Content->Tuning(TEXT("flight.assists.wall_glide_deg")).Get(0) : 0;
	Numbers.SteadyAfterHitS = ACabPlayerController::OptionOf(this, "catch") > 0 ? Content->Tuning(TEXT("flight.assists.steady_after_hit_s")).Get(0) : 0;
	Model->SetNumbers(Numbers);
	if (FCabDamageNumbers::Read(*Content, BuiltNow.Cab, FCabDamageNumbers::Hardness(ACabPlayerController::OptionOf(this, "difficulty")), DamageNumbers, Problem)) { Hurt->SetNumbers(DamageNumbers); }
}

void ACabPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Model) { return; }
	UseSettings();
	if (!OnShow) { Feel(DeltaSeconds); }
	{
		double Shares[CabAir::Layers];
		CabAir::Mix(Model->State.Place.Z, LayerTops, AirBlendM, Shares);
		Air.Feed(AirLoud, [&](TArrayView<int16> Out) { AirVoice.Make(Out, Shares); });
	}
	if (OnShow)
	{
		Engine.Stop();
		ShowCase(FApp::GetDeltaTime());
		return;
	}
	FCabFlightInput In = ReadInput();
	ReadPointer(DeltaSeconds);
	bHonks = In.bHonk && !Hurt->IsWrecked();
	Horn.Hold(bHonks);
	if (Hurt->IsWrecked())
	{
		bPointing = bBoostWaiting = false;
		Engine.Stop();
		if (!bExploded) { Explode(); }
		const bool bWasOver = WreckedForS >= Hurt->Numbers().WreckedS;
		WreckedForS += DeltaSeconds;
		if (!bWasOver && WreckedForS >= Hurt->Numbers().WreckedS) { OnWreckOver.Broadcast(this); }
		if (Hurt->IsWrecked())
		{
			// The camera stays and draws back a little
			const double Away = WreckViewBackM * CabUnits::CmPerM * DeltaSeconds * FMath::Exp(-2 * WreckedForS) * 2;
			Camera->AddWorldOffset(-Camera->GetForwardVector() * Away);
			return;
		}
	}
	WreckedForS = 0;
	if (bExploded) { Unexplode(); }
	Remember(DeltaSeconds);
	if (Clamped && CabEdge::Grid(Model->State.Place) < 1)
	{
		// An airship would carry it out of the city. What holds on needs the grid too
		Unclamp();
	}
	if (Clamped) { Hang(In, DeltaSeconds); }
	LastSteer = bPointing && FMath::Abs(In.Steer) < 0.1 ? FMath::Clamp(-CabFlight::TurnBetween(Model->State.Nose, Pointer.Heading) / 20, -1.0, 1.0) : In.Steer;
	if (Line) { HoldLine(In, DeltaSeconds); }
	if (bDark != In.bDark && IsPlayerControlled()) { CabChimes::Play(this, In.bDark ? "dark" : "lights"); }
	bDark = In.bDark;
	bBraking = In.Brake > 0;
	In.PullDegS = Hurt->Pull();
	In.BoostRefillTimes = Hurt->Stage().BoostRefillTimes / (bInLane ? LaneRefills : 1);
	const int32 Steps = FCabFlightModel::StepsFor(DeltaSeconds, Model->Numbers().StepS, Carry);
	FCabFlightInput Now = In;
	bool bHolds = Steps == 0 && bHeldLane;
	if (Steps > 0 && !Clamped) { CheckRunInto(); }
	if (Clamped) { LastStep.Reset(); }
	for (int32 i = 0; i < Steps && !Clamped; ++i)
	{
		LastStep = Model->State;
		BeforeAt = GetActorLocation();
		if (Line)
		{
			if (bPointing) { Pointer.Fly(Now, bSteerKey, bClimbKey, Model->State, Model->Numbers(), PointNumbers); }
			const double Was = Model->State.Nose;
			FCabFlightInput Held = Now;
			Held.Draw = Line->Rope.Step(Model->State, Model->Numbers().StepS);
			// Where the player points swings round with the cab
			if (bPointing && !Pointer.bLooks) { Pointer.Heading = FMath::UnwindDegrees(Pointer.Heading + CabFlight::TurnBetween(Was, Model->State.Nose)); }
			FlyOneStep(Held);
			continue;
		}
		if (bPointing)
		{
			Pointer.Fly(Now, bSteerKey, bClimbKey, Model->State, Model->Numbers(), PointNumbers);
			FCabFlightInput Held = Now;
			if (Assist && Assist(Model->State, Model->Numbers(), Held, &Pointer, bMouseStill))
			{
				bHolds = true;
				// The lane turns the cab, and where the player points goes with it
				const double Off = CabFlight::TurnBetween(Model->State.Nose, Pointer.Heading);
				FlyOneStep(Held);
				if (!Pointer.bLooks) { Pointer.Heading = FMath::UnwindDegrees(Model->State.Nose + Off); }
				continue;
			}
		}
		else if (Assist)
		{
			FCabFlightInput Held = Now;
			bHolds = Assist(Model->State, Model->Numbers(), Held, nullptr, true);
			FlyOneStep(Held);
			continue;
		}
		FlyOneStep(Now);
	}
	if (Steps > 0) { bBoostWaiting = false; }
	if (bRidden && bPointing)
	{
		// The chute steers, and the pointer waits before the nose
		Pointer.Heading = Model->State.Nose;
		Pointer.Pitch = 0;
	}
	if (bHolds != bHeldLane) { Shakes.Tap(bHolds ? FName("lane_on") : FName("lane_off")); }
	bHeldLane = bHolds;
	CheckEdge(DeltaSeconds);
	if (!Clamped && !CheckNose(Now.Climb < -0.3 || Now.bHardDrop, DeltaSeconds)) { CheckTuck(); }
	if (In.bDark && !Clamped) { CheckLedge(); }
	ShowDamage(DeltaSeconds);
	LeaveTrail(DeltaSeconds);
	Sound(In);
	Show(DeltaSeconds);
	ShowLine();
	// Between a dark chute and the open air the eye must be quick, or all is white for a moment
	Camera->PostProcessSettings.bOverride_AutoExposureSpeedUp = Camera->PostProcessSettings.bOverride_AutoExposureSpeedDown = bRidden;
	Camera->PostProcessSettings.AutoExposureSpeedUp = Camera->PostProcessSettings.AutoExposureSpeedDown = TubeEye;
	// By day nobody would see them higher up
	Lamps->SetVisibility(HasLightsOn() && IsInTheDark());
	const double Reach = Model->State.Place.Z < SumpTopM ? LampsSmogM : LampsM;
	Lamps->SetAttenuationRadius(Reach * LampFadesX * CabUnits::CmPerM);
	Lamps->SetRelativeLocation(FVector(Model->Numbers().SizeM.X / 2 * CabUnits::CmPerM, 0, 0));
	if (!Lamps->IsVisible()) { return; }
	// They dip in front of a wall, or it would be nothing but white
	const FVector Eye = Lamps->GetComponentLocation();
	// In a chute the walls are so near that even a dim lamp makes them white, and it has lamps of its own
	const double Share = !bRidden ? 1 : Ride.IsAlong() ? TubeLamps : 0;
	// Indoors, with a floor and a ceiling close by, there is light already
	auto IsClosed = [&](double Up) { FHitResult Any; return GetWorld()->LineTraceSingleByObjectType(Any, Eye, Eye + FVector(0, 0, Up * LampsRoomM * CabUnits::CmPerM), FCollisionObjectQueryParams(ECC_WorldStatic)); };
	const double Indoors = !bRidden && IsClosed(1) && IsClosed(-1) ? LampsRoom : 1;
	// Also for what stands beside the way, such as the frame of a door that is open
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	Solid.AddObjectTypesToQuery(ECC_PhysicsBody);
	double NearM = LampsDipM;
	for (const double Aside : { -LampsAside, 0.0, LampsAside })
	{
		FHitResult Wall;
		const FVector Ahead = Lamps->GetComponentQuat().RotateVector(FRotator(0, Aside, 0).Vector());
		if (GetWorld()->LineTraceSingleByObjectType(Wall, Eye, Eye + Ahead * LampsDipM * CabUnits::CmPerM, Solid, FCollisionQueryParams(SCENE_QUERY_STAT(CabLamps), false, this))) { NearM = FMath::Min(NearM, Wall.Distance / CabUnits::CmPerM); }
	}
	if (bRidden) { LampsNow = FMath::Min(LampsNow, Share); } // At once, or they would flash as they come on
	LampsNow = FMath::FInterpTo(LampsNow, FMath::Clamp(FMath::Pow(NearM / LampsDipM, 2.1), 0.01, 1.0) * Share * Indoors, GetWorld()->GetDeltaSeconds(), 8.0);
	Lamps->SetIntensity(LampCandelas * LampsNow);
}

void ACabPawn::Feel(double Seconds)
{
	if (Model->State.bBoosting && !Hurt->IsWrecked()) { Shakes.Hold("boost"); }
	const FVector2D Now = Shakes.Step(Seconds) * ShakesTimes;
	ACabPlayerController* Player = Cast<ACabPlayerController>(GetController());
	// Whoever flies with keys may have a controller lying on the table
	const bool bHeld = Player && Player->Cab() && Player->Cab()->LastDevice() == ECabDevice::Gamepad;
	auto Turn = [&](uint64& Motor, double Much, bool bHeavy)
	{
		if (Much > 0.01 && bHeld)
		{
			const EDynamicForceFeedbackAction::Type Does = Motor ? EDynamicForceFeedbackAction::Update : EDynamicForceFeedbackAction::Start;
			Motor = Player->PlayDynamicForceFeedback(Much, -1, bHeavy, !bHeavy, bHeavy, !bHeavy, Does, Motor);
		}
		else if (Motor)
		{
			if (Player) { Player->PlayDynamicForceFeedback(0, 0, bHeavy, !bHeavy, bHeavy, !bHeavy, EDynamicForceFeedbackAction::Stop, Motor); }
			Motor = 0;
		}
	};
	Turn(HeavyMotor, Now.X, true);
	Turn(LightMotor, Now.Y, false);
}

void ACabPawn::Sound(const FCabFlightInput& In)
{
	FCabEngineAsk Ask;
	Ask.Speed = Model->State.Velocity().Size() / FMath::Max(1.0, Model->Numbers().TopMs);
	Ask.Push = FMath::Clamp(FMath::Max3(In.Accelerate, FMath::Max(0.0, In.Climb) * 0.8, FMath::Abs(In.Tilt) * 0.4), 0.0, 1.0);
	Ask.bBoost = Model->State.bBoosting;
	Ask.bDark = bDark;
	Ask.Health = Hurt->Health();
	Engine.Feed(1, [&](TArrayView<int16> Out) { EngineVoice.Make(Out, Ask); });
}

void ACabPawn::FlyOneStep(const FCabFlightInput& Input)
{
	FCabFlightInput Helped = Input;
	if (StopHelp) { StopHelp(Model->State, Model->Numbers(), Helped); }
	bLifted = Helped.LiftMs != 0;
	bRidden = bTucks && Tube && Tube(Model->State.Place, Model->State.Velocity().Size(), bOnNose, InTube) && Ride.Step(InTube, RideNumbers, bOnNose, Model->Numbers().StepS, Model->State, Helped);
	if (!bRidden) { Ride.Leave(); Ride.Rest(Helped); }
	Helped.bDead = CabDeadZones::At(Model->State.Place) != nullptr;
	Helped.bSmog = CabSmog::In(Model->State.Place);
	Helped.Grid = CabEdge::Grid(Model->State.Place);
	const double WasPitch = Model->State.Pitch;
	const FVector WantM = Model->Step(Helped);
	if (bRidden && Ride.IsAlong())
	{
		// As steep as the pipe, whatever it does to its speed
		const double Slope = FMath::RadiansToDegrees(FMath::Asin(InTube.Way.Z)) * (FVector::DotProduct(InTube.Way, Dir(Model->State.Nose)) < 0 ? -1 : 1);
		Model->State.Pitch = CabFlight::Ease(WasPitch, Slope, Model->Numbers().StepS, 0.1);
	}
	Hurt->Pass(Model->Numbers().StepS);
	SetActorRotation(FRotator(0, ToUnrealYaw(Model->State.Nose), 0));
	FVector Delta = CabUnits::ToUnreal(bLed ? FVector(0, 0, WantM.Z) : WantM);
	bool bScraped = false;
	// A hit takes the rest of the step along the surface, so a glancing cab slides instead of stopping
	for (int32 Try = 0; Try < 3 && !Delta.IsNearlyZero(0.01); ++Try)
	{
		FHitResult Hit;
		AddActorWorldOffset(Delta, true, &Hit);
		if (!Hit.bBlockingHit) { break; }
		if (Hit.bStartPenetrating)
		{
			// Something moved into the cab. Out again, the shortest way
			SetActorLocation(GetActorLocation() + Hit.Normal * (Hit.PenetrationDepth + 1));
		}
		bScraped |= Meet(Hit.Normal, Hit.GetActor(), Hit.GetComponent(), bScraped);
		Model->State.Drawn = FVector::VectorPlaneProject(Model->State.Drawn, ToData(Hit.Normal));
		Delta = CabUnits::ToUnreal((Model->State.Velocity() + Model->State.Drawn) * Model->Numbers().StepS * (1 - Hit.Time));
	}
	Model->Moved(CabUnits::FromUnreal(GetActorLocation()));
}

bool ACabPawn::Meet(const FVector& Normal, AActor* Whose, UPrimitiveComponent* Part, bool bAlreadyScraped)
{
	bTouchedOutside |= CabEdge::OutM(Model->State.Place) > CabEdge::Numbers().NoneM;
	ICabObstacle* Other = Cast<ICabObstacle>(Whose);
	const FVector Moving = Other ? Other->VelocityOf(Part) : FVector::ZeroVector;
	const FName Kind = Other ? Other->KindOf(Part) : FName("building");
	const FVector& Mine = Model->Numbers().SizeM;
	const double Weight = Mine.X * Mine.Y * Mine.Z, Theirs = Other ? Other->WeightOf(Part) : 0;
	const double Share = Theirs > 0 ? Weight / (Weight + Theirs) : 0;
	const FCabFlightHit Result = Model->Hit(ToData(Normal), Moving, Share);
	if (Other && Result.IntoKmh > 0) { Other->WasHit(Part, *this, -ToData(Normal) * Result.IntoKmh / 3.6 * Model->Load().Ram, Share, Result.bCrash); }
	if (Result.bCrash)
	{
		if (!Hurt->IsCrashing()) { ++CrashCount; }
		const ECabArea Area = AreaOf(Normal);
		const double Lost = Hurt->Crash(Result.IntoKmh, Area, Theirs > 0);
		if (Lost > 0) { SinceHurtS = 0; }
		UE_LOG(LogCabFlight, Log, TEXT("Crash %d at %.0f km/h into a %s, on the %s. Health %.0f. At %s, facing %s, %s"), CrashCount, Result.IntoKmh, *Kind.ToString(), CabDamage::Name(Area), Hurt->Health(), *Model->State.Place.ToCompactString(), *ToData(Normal).ToCompactString(), *GetNameSafe(Part));
		const double Hard = FMath::Clamp(Result.IntoKmh / 200, 0.0, 1.0);
		if (SinceKnockS > 0.15)
		{
			SinceKnockS = 0;
			const FVector Half = Model->Numbers().SizeM / 2;
			Fumes->Knock(CabUnits::FromUnreal(GetActorLocation()) - ToData(Normal) * FMath::Min(Half.X, Half.Y), ToData(Normal), Model->State.Velocity(), Hard);
			CabHorn::Thud(this, GetActorLocation(), Hard);
			Shakes.Tap("crash", 0.35 + 0.65 * Hard, -FVector::DotProduct(GetActorRightVector(), Normal));
		}
		OnCrash.Broadcast(this, { Kind, Whose, true, Result.IntoKmh, Lost, Area });
		return false;
	}
	if (Result.IntoKmh <= 0) { return false; }
	if (Result.IntoKmh > 3) { Shakes.Tap("scrape", 1, -FVector::DotProduct(GetActorRightVector(), Normal)); }
	// However many surfaces it touches in one step
	if (!bAlreadyScraped && Hurt->Scrape(Model->Numbers().StepS, Model->State.Velocity().Size() * 3.6, AreaOf(Normal)) > 0) { SinceHurtS = 0; }
	return true;
}

// ---- The wall clamp. docs/gameplay/cabs-and-garage.md, Rank rewards.

// The nearest thing beside the cab, and where the cab would touch it.
bool ACabPawn::FindClamp(FHitResult& Out, FVector& OutPlace) const
{
	if (!Model) { return false; }
	const FVector From = GetActorLocation();
	const double Within = ClampWithinM * CabUnits::CmPerM;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabClamp), false, this);
	double Best = Within + 1;
	for (int32 i = 0; i < 8; ++i)
	{
		FHitResult Hit;
		const FVector Way = GetActorQuat().RotateVector(FVector::ForwardVector.RotateAngleAxis(i * 45, FVector::UpVector));
		if (!GetWorld()->SweepSingleByChannel(Hit, From, From + Way * Within, GetActorQuat(), ECC_Pawn, Box->GetCollisionShape(), Params)) { continue; }
		// Something upright, and not another player
		if (FMath::Abs(Hit.Normal.Z) > 0.5 || Hit.bStartPenetrating || Hit.Distance >= Best || Cast<ACabPawn>(Hit.GetActor()) || !Hit.GetComponent()) { continue; }
		const ICabObstacle* Other = Cast<ICabObstacle>(Hit.GetActor());
		const FVector Theirs = Other ? Other->VelocityOf(Hit.GetComponent()) : FVector::ZeroVector;
		if ((Model->State.Velocity() - Theirs).Size() > ClampMostMs) { continue; }
		Best = Hit.Distance;
		Out = Hit;
		OutPlace = Hit.Location + Hit.Normal * 5;
	}
	return Best <= Within;
}

bool ACabPawn::CanClamp() const
{
	if (Clamped) { return !Clamped->bLetsGo; }
	FHitResult Hit;
	FVector Place;
	return !bExploded && FindClamp(Hit, Place);
}

bool ACabPawn::Clamp(double ReleaseS)
{
	if (Clamped)
	{
		if (Clamped->bLetsGo) { return false; }
		Clamped->bLetsGo = true;
		return true;
	}
	FHitResult Hit;
	FVector Place;
	if (bExploded || !FindClamp(Hit, Place)) { return false; }
	SetActorLocation(Place);
	FClamped Made;
	Made.To = Hit.GetComponent();
	Made.At = GetActorTransform().GetRelativeTransform(Hit.GetComponent()->GetComponentTransform());
	Made.Last = Place;
	Made.ReleaseS = Made.LeftS = ReleaseS;
	Clamped = Made;
	Line.Reset();
	Model->State.Speed = Model->State.Rise = 0;
	Model->State.bBoosting = Model->State.bDropping = Model->State.bCatching = false;
	Shakes.Tap("lane_on");
	CabHorn::Thud(this, Place, 0.1);
	UE_LOG(LogCabFlight, Log, TEXT("Clamped to %s"), *GetNameSafe(Hit.GetActor()));
	return true;
}

// Every frame while it holds: the cab goes wherever that goes, dark and still.
void ACabPawn::Hang(FCabFlightInput& In, double Seconds)
{
	const UPrimitiveComponent* To = Clamped->To.Get();
	const FTransform Now = To ? Clamped->At * To->GetComponentTransform() : GetActorTransform();
	// Traffic uses its bodies again somewhere else
	if (!To || !To->IsCollisionEnabled() || FVector::Dist(Now.GetLocation(), Clamped->Last) > FMath::Max(600.0, 20000 * Seconds)) { Unclamp(); return; }
	Clamped->Last = Now.GetLocation();
	const bool bAsks = In.Accelerate > 0.5 || In.bBoost || In.Climb > 0.5 || In.Brake > 0.5;
	Clamped->bHandsOff |= !bAsks;
	Clamped->bLetsGo |= bAsks && Clamped->bHandsOff;
	const double Yaw = Now.Rotator().Yaw;
	SetActorLocationAndRotation(Now.GetLocation(), FRotator(0, Yaw, 0));
	FCabFlightState& S = Model->State;
	S.Place = CabUnits::FromUnreal(Now.GetLocation());
	S.Nose = S.Travel = FMath::UnwindDegrees(-Yaw);
	S.Speed = S.Rise = 0;
	S.Drawn = FVector::ZeroVector;
	S.bPerched = true;
	S.Roll = S.Pitch = 0;
	const double Refill = Model->Numbers().BoostRefillSeconds;
	if (Refill > 0) { Model->AddBoost(Model->Numbers().BoostSeconds / Refill * Seconds); }
	In = FCabFlightInput();
	In.bDark = true;
	if (Clamped->bLetsGo && (Clamped->LeftS -= Seconds) <= 0) { Unclamp(); }
}

void ACabPawn::Unclamp()
{
	const UPrimitiveComponent* To = Clamped->To.Get();
	const ICabObstacle* Other = To ? Cast<ICabObstacle>(To->GetOwner()) : nullptr;
	const FVector Theirs = Other ? Other->VelocityOf(To) : FVector::ZeroVector;
	FCabFlightState& S = Model->State;
	const double Turn = FMath::DegreesToRadians(S.Nose);
	// It goes on as fast as what carried it
	S.Speed = FMath::Max(0.0, Theirs.X * FMath::Cos(Turn) + Theirs.Y * FMath::Sin(Turn));
	S.bPerched = false;
	Clamped.Reset();
	Pointer.Reset(S);
	Shakes.Tap("lane_off");
}

void ACabPawn::CheckRunInto()
{
	// The cab's own moves only meet what is ahead of them, and a cab that stands still does not move at all
	TArray<FOverlapResult> Found;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabRunInto), false, this);
	GetWorld()->OverlapMultiByChannel(Found, Box->GetComponentLocation(), Box->GetComponentQuat(), ECC_Pawn, Box->GetCollisionShape(), Params);
	bool bMoved = false;
	for (const FOverlapResult& One : Found)
	{
		UPrimitiveComponent* Part = One.GetComponent();
		FMTDResult Out;
		if (!Part || !Cast<ICabObstacle>(One.GetActor()) || !Part->ComputePenetration(Out, Box->GetCollisionShape(), Box->GetComponentLocation(), Box->GetComponentQuat())) { continue; }
		// Pushed out of it, but never through a wall behind
		Box->IgnoreActorWhenMoving(One.GetActor(), true);
		AddActorWorldOffset(Out.Direction * (Out.Distance + 1), true);
		Box->IgnoreActorWhenMoving(One.GetActor(), false);
		Meet(Out.Direction, One.GetActor(), Part, false);
		bMoved = true;
	}
	if (bMoved) { Model->Moved(CabUnits::FromUnreal(GetActorLocation())); }
}

bool ACabPawn::CheckNose(bool bWantsDown, double DeltaSeconds)
{
	bLed = false;
	if (!bOnNose && Ride.IsAligning()) { Model->WantNose(false); return false; }
	const FCabFlightState& S = Model->State;
	const FCabFlightNumbers& N = Model->Numbers();
	if (bOnSide || S.Tuck > 0.1 || (!bOnNose && ((S.Rise > -2 && !bWantsDown) || !bTucks))) { Model->WantNose(false); return false; }
	UWorld* World = GetWorld();
	const FVector Flat = N.SizeM * CabUnits::CmPerM / 2, Down(Flat.Z, Flat.Y, Flat.X), From = GetActorLocation();
	const FQuat Facing = GetActorQuat();
	const FVector Along = Facing.GetForwardVector() * (Flat.X - Flat.Z);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabNose), false, this);
	auto Free = [&](const FVector& Extent, const FVector& Move) { return !World->OverlapBlockingTestByChannel(From + Move, Facing, ECC_Pawn, FCollisionShape::MakeBox(Extent), Params); };
	auto Shape = [&](bool bNose, const FVector& Move)
	{
		bOnNose = bNose;
		if (!Move.IsZero())
		{
			SetActorLocation(From + Move);
			Model->Moved(CabUnits::FromUnreal(GetActorLocation()));
		}
		Size();
	};
	if (bRidden && Ride.IsInside())
	{
		// The ride keeps it in the middle. A cab that is level in there, as after an explosion, would only wedge itself between the walls
		if (!bOnNose)
		{
			Shape(true, CabUnits::ToUnreal(InTube.Middle) - From);
			Model->State.Pitch = -90;
		}
		Model->WantNose(true);
		return true;
	}
	const FVector Up(0, 0, Flat.X - Flat.Z + 2);
	// A hole has an edge before the cab and one behind it. On a flat roof nose down does not help, and beside a wall it is not needed
	const FVector Way = S.Rise > -2 ? FVector(0, 0, -1) : CabUnits::ToUnreal(S.Velocity()).GetSafeNormal();
	// Far enough to be nose down in time, though it still falls faster and faster
	const double FarCm = Flat.X * 3 + S.Velocity().Size() * N.TuckLookAheadS * CabUnits::CmPerM;
	FHitResult Edge;
	// Only what faces up is the edge of a hole. Along a wall that leans there is none. The roof of whoever flies below is none either: behind others in a lift the cab tipped and levelled out five times a second
	auto Meets = [&](const FVector& Aside) { return World->SweepSingleByChannel(Edge, From + Aside, From + Aside + Way * FarCm, Facing, ECC_Pawn, FCollisionShape::MakeBox(Flat), Params) && Edge.ImpactNormal.Z > 0.35 && !Cast<ICabObstacle>(Edge.GetActor()); };
	// A little higher, or a cab that lies on the edge would begin inside of it
	const FVector Lift(0, 0, 60);
	bool bHole = Meets(Along + Lift) && Meets(-Along + Lift) && Meets(FVector::ZeroVector);
	// Nobody meets it in the very middle, so it may move over by as much as it gets shorter
	const FVector Aside = Facing.GetRightVector() * (Flat.X - Flat.Z);
	FVector Over = FVector::ZeroVector;
	auto Fits = [&](const FVector& Move) { return !World->SweepTestByChannel(From + Move, From + Move + Way * (Edge.Distance + Flat.X * 1.2), Facing, ECC_Pawn, FCollisionShape::MakeBox(Down * FVector(1.1, 1.1, 0.2)), Params); };
	if (bHole)
	{
		bHole = false;
		for (const double Much : { 0.0, 0.25, 0.5, 0.75, 1.0 })
		{
			for (const FVector& Move : { Along * Much, Along * -Much, Aside * Much, Aside * -Much, (Along + Aside) * Much, (Along - Aside) * Much, (Aside - Along) * Much, (Along + Aside) * -Much })
			{
				if (!bHole && Fits(Move)) { bHole = true; Over = Move; }
			}
		}
	}
	if (bOnNose)
	{
		// Out of the hole, or not in it after all: level as soon as it fits, also moved over a little
		for (const FVector& Move : { FVector::ZeroVector, Along, -Along })
		{
			if (!bHole && !(bRidden && Ride.IsEntering()) && Free(Flat * 1.1, Move)) { Shape(false, Move); Model->WantNose(false); return false; }
		}
		// Walls on both sides lead it to the middle, so nobody has to steer in there
		FVector Middle = FVector::ZeroVector;
		for (const FVector& Side : { Facing.GetForwardVector(), Facing.GetRightVector() })
		{
			FHitResult One, Other;
			const FVector Reach = Side * Flat.X * 2;
			if (World->LineTraceSingleByChannel(One, From, From + Reach, ECC_Pawn, Params) && World->LineTraceSingleByChannel(Other, From, From - Reach, ECC_Pawn, Params)) 
			{
				Middle += Side * (One.Distance - Other.Distance) / 2;
				bLed = true;
			}
		}
		if (!Middle.IsNearlyZero(1))
		{
			SetActorLocation(From + Middle * FMath::Min(1.0, N.ChuteLeads * DeltaSeconds), true);
			Model->Moved(CabUnits::FromUnreal(GetActorLocation()));
		}
		return true;
	}
	Model->WantNose(bHole);
	if (!bHole) { return false; }
	if (S.Pitch < -55)
	{
		for (const FVector& Move : { Over, Over + Up }) { if (Free(Down, Move)) { Shape(true, Move); break; } }
	}
	return true;
}

void ACabPawn::CheckTuck()
{
	UWorld* World = GetWorld();
	const FCabFlightNumbers& N = Model->Numbers();
	const FVector Half = N.SizeM * CabUnits::CmPerM / 2;
	const FQuat Facing = GetActorQuat();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabTuck), false, this);
	const FVector From = GetActorLocation();
	const double AheadM = FMath::Max(Half.X * 2 / CabUnits::CmPerM, FMath::Abs(Model->State.Speed) * N.TuckLookAheadS);
	const FVector To = From + Facing.GetForwardVector() * AheadM * CabUnits::CmPerM * (Model->State.Speed < 0 ? -1 : 1);
	auto Blocked = [&](const FVector& Extent, const FVector& End)
	{
		return World->SweepTestByChannel(From, End, Facing, ECC_Pawn, FCollisionShape::MakeBox(Extent), Params);
	};
	const FVector Flat = Half, OnSide(Half.X, Half.Z, Half.Y);
	// Where it can change its shape: here, or moved over by as much as it grows
	const double Grows = FMath::Abs(Half.Y - Half.Z) + 2;
	const FVector Moves[] = { FVector::ZeroVector, Facing.GetRightVector() * Grows, Facing.GetRightVector() * -Grows, FVector(0, 0, Grows), FVector(0, 0, -Grows) };
	auto Room = [&](const FVector& Extent) -> const FVector*
	{
		for (const FVector& Move : Moves) { if (!World->OverlapBlockingTestByChannel(From + Move, Facing, ECC_Pawn, FCollisionShape::MakeBox(Extent), Params)) { return &Move; } }
		return nullptr;
	};
	// Line up with a gap too narrow to fit flat, and the cab rolls onto its side by itself
	// A gap has something on both sides. Beside a single wall the cab stays flat
	const FVector Aside = Facing.GetRightVector() * FMath::Max(0.0, Half.Y - Half.Z);
	auto BlockedAside = [&](const FVector& Shift) { return World->SweepTestByChannel(From + Shift, To + Shift, Facing, ECC_Pawn, FCollisionShape::MakeBox(Flat), Params); };
	bGapAhead = Blocked(Flat, To) && !Blocked(OnSide, To) && BlockedAside(Aside) && BlockedAside(-Aside);
	// Once on its side, it stays there until there is room to level out, whoever tilted it
	Model->WantTuck((bGapAhead && bTucks) || (bOnSide && !Room(Flat)));
	const bool bNow = Model->State.Tuck > 0.5;
	if (bNow == bOnSide) { return; }
	if (const FVector* Move = Room(bNow ? OnSide : Flat))
	{
		bOnSide = bNow;
		if (!Move->IsZero())
		{
			SetActorLocation(From + *Move);
			Model->Moved(CabUnits::FromUnreal(GetActorLocation()));
		}
		Size();
	}
	else { Model->State.Tuck = bOnSide ? 0.51 : 0.49; }
}

void ACabPawn::CheckLedge()
{
	const FCabFlightNumbers& N = Model->Numbers();
	const double HalfHeightCm = (bOnSide ? N.SizeM.Y : N.SizeM.Z) * CabUnits::CmPerM / 2;
	FHitResult Below;
	const FVector From = GetActorLocation();
	const FVector To = From - FVector(0, 0, HalfHeightCm + N.PerchWithinM * CabUnits::CmPerM);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabLedge), false, this);
	if (GetWorld()->LineTraceSingleByChannel(Below, From, To, ECC_Pawn, Params))
	{
		Model->LedgeBelow((Below.Distance - HalfHeightCm) / CabUnits::CmPerM);
	}
}

FCabFlightState ACabPawn::Blended()
{
	FCabFlightState S = Model->State;
	SeenAt = GetActorLocation();
	const double StepS = Model->Numbers().StepS;
	// Further than it can fly in one step: somebody put it there
	if (!LastStep || StepS <= 0 || FVector::Dist(BeforeAt, SeenAt) > (FMath::Max(LastStep->Velocity().Size(), S.Velocity().Size()) * StepS * 2 + 0.5) * CabUnits::CmPerM) { return S; }
	const double Share = FMath::Clamp(Carry / StepS, 0.0, 1.0);
	SeenAt = FMath::Lerp(BeforeAt, SeenAt, Share);
	S.Nose = FMath::UnwindDegrees(LastStep->Nose + CabFlight::TurnBetween(LastStep->Nose, S.Nose) * Share);
	for (double FCabFlightState::* Each : { &FCabFlightState::Pitch, &FCabFlightState::Roll, &FCabFlightState::Tuck, &FCabFlightState::Speed, &FCabFlightState::Rise, &FCabFlightState::Crush })
	{
		S.*Each = FMath::Lerp((*LastStep).*Each, S.*Each, Share);
	}
	return S;
}

void ACabPawn::Show(float DeltaSeconds)
{
	const FCabFlightState S = Blended();
	// Leaning and tucking are shown on the body only, so they never change what the cab bumps into
	const double TuckRoll = S.Tuck * 90 * S.TuckSide;
	Look->SetRelativeRotation(FRotator(S.Pitch, ToUnrealYaw(S.Nose) - ToUnrealYaw(Model->State.Nose), S.Roll * (1 - S.Tuck) + TuckRoll));
	// So is crumpling. The side that hit stays against what it hit
	const FVector Into = GetActorQuat().UnrotateVector(-ToData(S.CrushOut));
	Look->SetRelativeScale3D(CabFlight::Crumpled(Into, S.Crush));
	Look->SetRelativeLocation(GetActorQuat().UnrotateVector(SeenAt - GetActorLocation()) + Into * S.Crush * FVector::DotProduct(Into.GetAbs(), Model->Numbers().SizeM * CabUnits::CmPerM / 2));

	const ACabPlayerController* Player = Cast<ACabPlayerController>(GetController());
	const FCabPlayerInput* Cab = Player ? Player->Cab() : nullptr;
	FVector2D LookAt = FVector2D::ZeroVector;
	bool bBehind = false;
	if (Cab)
	{
		const FVector2D Moved = Cab->Get("look").Value;
		// A stick is where it points. The mouse adds up, and comes back to the middle when it stops
		FVector2D& Held = MouseLook;
		if (bPointing)
		{
			// Keys can still look around, if this player gave them to it. The right stick has moved the pointer already
			Held = FVector2D::ZeroVector;
			LookAt = Cab->LastDevice() == ECabDevice::Keyboard ? Moved : FVector2D::ZeroVector;
		}
		else if (Cab->LastDevice() == ECabDevice::Keyboard)
		{
			Held = Moved.IsNearlyZero() ? FVector2D(CabFlight::Ease(Held.X, 0, DeltaSeconds, MouseLookBackS), CabFlight::Ease(Held.Y, 0, DeltaSeconds, MouseLookBackS))
				: FVector2D(FMath::Clamp(Held.X + Moved.X * MouseLookPerPixel, -1.0, 1.0), FMath::Clamp(Held.Y + Moved.Y * MouseLookPerPixel, -1.0, 1.0));
			LookAt = Held;
		}
		else { LookAt = Moved; }
		bBehind = Cab->Get("look_behind").bActive;
		// With the right stick held in, it looks wherever the stick is pushed. Away from you is ahead. A thumb that only presses it looks behind
		const FVector2D Push = bBehind && Cab->LastDevice() == ECabDevice::Gamepad ? Cab->Get("look").Push * FVector2D(1, Cab->StickIsUpsideDown() ? -1 : 1) : FVector2D::ZeroVector;
		const double To = Push.Size() > PointNumbers.StickLooksFrom ? FMath::RadiansToDegrees(FMath::Atan2(-Push.X, Push.Y)) : 180;
		TurnedDeg = bWasBehind ? TurnedDeg + CabFlight::TurnBetween(TurnedDeg, To) * (1 - FMath::Exp(-DeltaSeconds / FMath::Max(0.001, CameraNumbers.FollowS))) : To;
	}

	FCabCameraAim Want = FCabCameraAim::For(S, Model->Numbers(), CameraAsSet, LookAt, bBehind ? TurnedDeg : 0, bPointing ? &Pointer : nullptr);
	// Nose down in a chute there is no room behind the cab, so it looks down from above
	if (bOnNose && !bBehind)
	{
		Want.Offset = Dir(S.Nose) * -0.5 + FVector(0, 0, CameraNumbers.ChuteAboveM);
		Want.Pitch = -88;
	}
	// In a pipe it stays behind the cab along the pipe, which may be steep
	else if (bRidden && Ride.IsAlong() && !bBehind && LookAt.IsNearlyZero())
	{
		const FVector Along = InTube.Way * (FVector::DotProduct(InTube.Way, Dir(S.Nose)) < 0 ? -1 : 1);
		Want.Offset = Along * -TubeBackM + FVector(0, 0, TubeUpM);
		Want.Pitch = FMath::RadiansToDegrees(FMath::Asin(Along.Z));
	}
	// Under a sloping ceiling there is no room behind and above the cab, and it swings lower. Over a sloping floor higher
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CabCamera), false, this);
	const FCollisionShape Ball = FCollisionShape::MakeSphere(CameraNumbers.ProbeM * CabUnits::CmPerM);
	const FVector Cab3 = SeenAt;
	const double Level = FMath::RadiansToDegrees(FMath::Atan2(Want.Offset.Z, Want.Offset.Size2D()));
	auto Swung = [&](double Deg)
	{
		const double To = FMath::DegreesToRadians(FMath::Clamp(Level + Deg, -60.0, 75.0));
		return Want.Offset.GetSafeNormal2D() * Want.Offset.Size() * FMath::Cos(To) + FVector(0, 0, Want.Offset.Size() * FMath::Sin(To));
	};
	double Swing = 0;
	if (!bOnNose && !bRidden && !bBehind && Want.Offset.Size2D() > 1)
	{
		Swing = CabFlight::SwingCamera([&](double Deg)
		{
			FHitResult Hit;
			return GetWorld()->SweepSingleByChannel(Hit, Cab3, Cab3 + CabUnits::ToUnreal(Swung(Deg)), FQuat::Identity, ECC_Camera, Ball, Params) ? double(Hit.Time) : 1.0;
		});
	}
	CameraSwing = CabFlight::Ease(CameraSwing, Swing, DeltaSeconds, CameraNumbers.SwingS);
	if (FMath::Abs(CameraSwing) > 0.05 && !bOnNose && !bRidden && !bBehind) { Want.Offset = Swung(CameraSwing); Want.Pitch = FMath::Clamp(Want.Pitch - CameraSwing, -80.0, 60.0); }
	// There and back at once, or it would swing through the cab
	if (!bAimed || bBehind || bWasBehind) { Aimed = Want; bAimed = true; }
	else
	{
		const double F = CameraNumbers.FollowS;
		Aimed.Offset = FMath::Lerp(Aimed.Offset, Want.Offset, 1 - FMath::Exp(-DeltaSeconds / FMath::Max(0.001, F)));
		Aimed.Yaw += CabFlight::TurnBetween(Aimed.Yaw, Want.Yaw) * (1 - FMath::Exp(-DeltaSeconds / FMath::Max(0.001, F)));
		Aimed.Pitch = CabFlight::Ease(Aimed.Pitch, Want.Pitch, DeltaSeconds, F);
		Aimed.Roll = CabFlight::Ease(Aimed.Roll, Want.Roll, DeltaSeconds, F);
		Aimed.ViewDeg = CabFlight::Ease(Aimed.ViewDeg, Want.ViewDeg, DeltaSeconds, F * 3);
	}

	bWasBehind = bBehind;

	// Never through a wall: the camera stops where a small ball from the cab would
	FVector Place = Cab3 + CabUnits::ToUnreal(Aimed.Offset);
	FHitResult Wall;
	if (GetWorld()->SweepSingleByChannel(Wall, Cab3, Place, FQuat::Identity, ECC_Camera, Ball, Params))
	{
		Place = Wall.Location;
	}
	Camera->SetWorldLocationAndRotation(Place, FRotator(Aimed.Pitch, ToUnrealYaw(Aimed.Yaw), Aimed.Roll));
	Camera->SetFieldOfView(Aimed.ViewDeg);
}

TOptional<FVector> ACabPawn::PointsAt() const
{
	const ACabPlayerController* Player = Cast<ACabPlayerController>(GetController());
	const FCabPlayerInput* Cab = Player ? Player->Cab() : nullptr;
	if (!bPointing || !Model || !Cab || Player->IsInScreen() || Cab->Get("look_behind").bActive) { return {}; }
	// In a hard drop only the heading counts, so the mark stays at the height of the view
	const double Up = FMath::DegreesToRadians(Model->State.bDropping || Model->State.bCatching ? Aimed.Pitch : Pointer.Pitch);
	const FVector Way = Dir(Pointer.Heading) * FMath::Cos(Up) + FVector(0, 0, FMath::Sin(Up));
	return SeenAt + CabUnits::ToUnreal(Way * MarkAheadM);
}

namespace
{
	// A small ring where the player points, in their own part of the screen
	class SCabPointMark : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabPointMark) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const ACabPawn* InCab)
		{
			Cab = InCab;
			SetCanTick(false);
			ForceVolatile(true);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const ACabPawn* Me = Cab.Get();
			const APlayerController* Player = Me ? Cast<APlayerController>(Me->GetController()) : nullptr;
			if (Me && Me->HasSteadyDot())
			{
				// In the middle of the picture, whatever the cab does
				const FVector2D Size(Geometry.GetLocalSize());
				const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
				for (const auto& [Wide, Colour] : { TPair<double, FLinearColor>(8, FLinearColor(0, 0, 0, 0.6f)), TPair<double, FLinearColor>(4, FLinearColor::White) })
				{
					FSlateDrawElement::MakeBox(Out, Layer++, Geometry.ToPaintGeometry(FVector2D(Wide, Wide), FSlateLayoutTransform(Size / 2 - FVector2D(Wide, Wide) / 2)), White, ESlateDrawEffect::None, Colour);
				}
			}
			const TOptional<FVector> Place = Me ? Me->PointsAt() : TOptional<FVector>();
			FVector2D Pixel;
			int32 Wide = 0, High = 0;
			if (Player) { Player->GetViewportSize(Wide, High); }
			const ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
			if (!Place || !Local || Wide <= 0 || High <= 0 || !Player->ProjectWorldLocationToScreen(*Place, Pixel, true)) { return Layer; }
			// GetViewportSize is the whole window, and a player may have only a part of it
			const FVector2D Part(Wide * Local->Size.X, High * Local->Size.Y);
			const FVector2D Middle = Pixel / Part * FVector2D(Geometry.GetLocalSize());
			TArray<FVector2D> Ring;
			for (int32 i = 0; i <= MarkSides; ++i)
			{
				const FVector Way = Dir(360.0 * i / MarkSides);
				Ring.Add(Middle + FVector2D(Way.X, Way.Y) * MarkRadius);
			}
			// Dark behind light, so it can be seen against sky and towers
			FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Ring, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.6f), true, 5.f);
			FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), Ring, ESlateDrawEffect::None, FLinearColor::White, true, 2.f);
			return Layer + 1;
		}

	private:
		TWeakObjectPtr<const ACabPawn> Cab;
	};
}

// Speed, floor and boost, in the player's own part of the screen. A first draft of the in-flight display.
void ACabPawn::ShowReadout()
{
	const APlayerController* Player = Cast<APlayerController>(GetController());
	ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	if (Readout || !Local || !Local->ViewportClient || !FSlateApplication::IsInitialized()) { return; }
	const TWeakObjectPtr<ACabPawn> Weak(this);
	auto Words = [Weak](const TCHAR* Id, const TCHAR* Name, TFunction<int32(const FCabFlightState&)> Value)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 22)).ShadowOffset(FVector2D(2, 2)).Text_Lambda([Weak, Id, Name, Value]
		{
			const ACabPawn* Me = Weak.Get();
			if (!Me || !Me->Model) { return FText::GetEmpty(); }
			const TSharedRef<const FCabContent> Content = FCabContent::Current();
			return FText::FromString(Content->Fill(Content->Text(Id).Get(FString()), { { Name, FString::FromInt(Value(Me->Model->State)) } }));
		});
	};
	// White underneath. Unreal's own bar is blue, and would mix with our colours
	static const FProgressBarStyle BarStyle = FProgressBarStyle()
		.SetBackgroundImage(FSlateColorBrush(FLinearColor(0.f, 0.f, 0.f, 0.6f)))
		.SetFillImage(FSlateColorBrush(FLinearColor::White));
	const TSharedRef<SWidget> Numbers = SNew(SBox).HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(32.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 0.f, 10.f, 18.f)[ACabPlayerController::Part(Local, "part_damage", SNew(SCabDamageOutline, this))]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
		[
			ACabPlayerController::Part(Local, "part_floor", SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).ShadowOffset(FVector2D(1, 1)).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.8f))
				.Text_Lambda([Weak] { return FText::FromString(FCabContent::Current()->Text(Weak.IsValid() && Weak->HasLightsOn() ? TEXT("flight.lights_on") : TEXT("flight.lights_off")).Get(FString())); }))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)[ACabPlayerController::Part(Local, "part_floor", Words(TEXT("flight.floor"), TEXT("floor"), [](const FCabFlightState& S) { return FMath::FloorToInt(S.Place.Z / CabUnits::FloorM); }))]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 8.f, 0.f, 0.f)
		[
			ACabPlayerController::Part(Local, "part_boost", SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 10.f, 0.f)
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ShadowOffset(FVector2D(1, 1)).Text_Lambda([Weak]
				{
					// Said in words too, so that colour is not the only sign
					const FCabFlightModel* Flight = Weak.IsValid() ? Weak->Model.Get() : nullptr;
					const bool bWaits = Flight && !Flight->State.bBoosting && Flight->State.BoostLeftS < Flight->Numbers().BoostMinSeconds;
					return FText::FromString(FCabContent::Current()->Text(Weak.IsValid() && Weak->bInLane && Flight && !Flight->State.bBoosting && Flight->State.BoostLeftS < Flight->Numbers().BoostSeconds ? TEXT("flight.recharging_lane") : bWaits ? TEXT("flight.recharging") : TEXT("flight.boost")).Get(FString()));
				})
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(240.f).HeightOverride(20.f)
				[
					SNew(SProgressBar).Style(&BarStyle).Percent_Lambda([Weak]
					{
						const ACabPawn* Me = Weak.Get();
						return Me && Me->Model && Me->Model->Numbers().BoostSeconds > 0 ? TOptional<float>(Me->Model->State.BoostLeftS / Me->Model->Numbers().BoostSeconds) : TOptional<float>(0.f);
					})
					.FillColorAndOpacity_Lambda([Weak]() -> FSlateColor
					{
						// Orange while it burns, grey while there is too little to start one, blue when there is enough
						const FCabFlightModel* Flight = Weak.IsValid() ? Weak->Model.Get() : nullptr;
						if (!Flight) { return FLinearColor::Gray; }
						if (Flight->State.bBoosting) { return FLinearColor(1.f, 0.35f, 0.02f); }
						return Flight->State.BoostLeftS < Flight->Numbers().BoostMinSeconds ? FLinearColor(0.35f, 0.38f, 0.42f) : FLinearColor(0.05f, 0.5f, 1.f);
					})
				]
			])
		]
	];
	// Speed is what a driver looks at most, so it is large, in the middle under the cab
	const TSharedRef<SWidget> Speed = SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, FCabContent::Current()->Tuning(TEXT("speedometer.above_edge")).Get(0))
	[
		SNew(SCabSpeedometer, this)
	];
	Readout = SNew(SOverlay).Visibility(ACabPlayerController::HudSeen(Local))
		+ SOverlay::Slot()[SNew(SCabPointMark, this)]
		+ SOverlay::Slot()[ACabPlayerController::Part(Local, "part_speed", Speed)]
		+ SOverlay::Slot()[Numbers];
	Local->ViewportClient->AddViewportWidgetForPlayer(Local, Readout.ToSharedRef(), 10);
	ReadoutFor = Local;
}

void ACabPawn::HideReadout()
{
	ULocalPlayer* Local = ReadoutFor.Get();
	if (Readout && Local && Local->ViewportClient) { Local->ViewportClient->RemoveViewportWidgetForPlayer(Local, Readout.ToSharedRef()); }
	Readout.Reset();
}
