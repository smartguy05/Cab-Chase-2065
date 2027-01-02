#pragma once

#include "CabBuild.h"
#include "CabDamageModel.h"
#include "CabPointing.h"
#include "GameFramework/Pawn.h"
#include "CabHorn.h"
#include "CabAir.h"
#include "CabRumble.h"
#include "CabVoices.h"
#include "CabGrapple.h"
#include "CabTube.h"
#include "CabPawn.generated.h"

class UBoxComponent;
class UCabBlast;
class UCabFumes;
class UCabTrail;
class UCameraComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class ACabPawn;
class SWidget;
class ULocalPlayer;

// What the follow camera does in one frame, worked out without a world. docs/gameplay/flight-feel.md, Camera.
struct CABFLIGHT_API FCabCameraNumbers
{
	double BackM = 0;
	double UpM = 0;
	double LookDownDeg = 0; // Below where the cab goes, which puts the cab higher up on the screen
	double RollShare = 0;
	double ViewDeg = 0;
	double BoostViewDeg = 0;
	double DropBackM = 0;
	double TiltDeg = 0;
	double TiltLiftDeg = 0;  // The same for a cab on its side, which is taller
	double ClimbLiftDeg = 0; // How much higher on the screen the cab sits in a full climb
	double DropLookDownDeg = 0;
	double LookDeg = 0;
	double FollowS = 0;
	double SwingS = 0; // How fast it swings out of the way of a ceiling
	double ProbeM = 0;
	double ChuteAboveM = 0;
	// Around a cab on show in the garage
	double ShowRadii = 0;    // How far away, in times the size of the cab
	double ShowViewDeg = 0;
	double ShowAside = 0;    // How far to the right the cab stands, as a share of half the view
	double ShowFromDeg = 0;  // Where the camera begins, from the nose
	double ShowAboveDeg = 0;
	double ShowTurnDegS = 0;
	double ShowDragDeg = 0;  // For each pixel of the mouse
	double ShowLowestDeg = 0;
	double ShowHighestDeg = 0;
	double ShowExposure = 0; // In stops, darker below 0

	static bool Read(const FCabContent& Content, FCabCameraNumbers& Out, FString& OutProblem);
};

struct FCabCameraAim
{
	FVector Offset = FVector::ZeroVector; // From the cab, in data measurements
	double Yaw = 0;                       // Degrees from east towards north
	double Pitch = 0;                     // Up is positive
	double Roll = 0;
	double ViewDeg = 0;

	// Where the camera wants to be. Look is the right stick, from -1 to 1 each way.
	// With a pointer, it looks where the player points instead of ahead, and swings around the cab to keep it in view.
	static FCabCameraAim For(const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabCameraNumbers& Camera, FVector2D Look, double TurnedDeg, const FCabPointer* Pointer = nullptr); // TurnedDeg is how far round it looks: 0 ahead, 90 left, 180 behind
	// Swings the camera around the cab at once, as the mouse does. Degrees, left and up positive.
	void Swing(FVector2D Degrees);
};

DECLARE_MULTICAST_DELEGATE_OneParam(FCabPawnEvent, ACabPawn*);

// Something the cab flew into.
struct FCabPawnHit
{
	FName Kind;           // building, vehicle, police or giant
	TWeakObjectPtr<AActor> What;
	bool bCrash = false;  // Glancing hits only scrape
	double IntoKmh = 0;
	double Lost = 0;      // Percent of health
	ECabArea Area = ECabArea::Front;
};
DECLARE_MULTICAST_DELEGATE_TwoParams(FCabPawnHitEvent, ACabPawn*, const FCabPawnHit&);

// How fast to fly in the lane that a cab is in. flight-feel.md, Speed colours.
struct FCabSpeedSign
{
	double NowMs = 0;    // The most right here, on the way down to a curve ahead
	double SignMs = 0;   // The limit of the lane, or what the curve takes
	double NoticeX = 1;  // This many times NowMs is far too fast, and the police notice
	bool bCurve = false;
};

// One player's cab. It flies by FCabFlightModel, in steps of the same length, and bumps into whatever blocks it.
UCLASS()
class CABFLIGHT_API ACabPawn : public APawn
{
	GENERATED_BODY()

public:
	ACabPawn();

	// False, with the reason, if that cab cannot fly. The cab keeps its place and speed.
	bool UseCab(const FString& CabId, FString& OutProblem);
	// The same with its upgrades and accessories.
	bool UseCab(const FCabBuild& Build, FString& OutProblem);
	const FCabBuilt& Built() const { return BuiltNow; }
	const FCabBuild& Build() const { return BuildNow; }

	// Puts this cab on show instead, with the camera going around it while the game stands still. It changes looks only.
	// Null ends that.
	void ShowOff(const FCabBuild* Is);
	// All that anybody would see of the cab, for a picture of it. Which way it points, in Unreal's world.
	FTransform Portrait(TArray<UPrimitiveComponent*>& OutParts) const;
	bool IsOnShow() const { return OnShow.IsSet(); }

	const FCabFlightModel* Flight() const { return Model.Get(); }
	FCabFlightModel* Flight() { return Model.Get(); }
	const FCabDamageModel* Damage() const { return Hurt.Get(); }
	// For tests, the debug menu and whatever repairs or hurts the cab. Its looks follow in the next frame.
	FCabDamageModel* Damage() { return Hurt.Get(); }
	// The explosion has been looked at long enough. Whoever runs the game puts the cab back.
	FCabPawnEvent OnWreckOver;
	// Crashes only, not scrapes.
	FCabPawnHitEvent OnCrash;
	// Flew close past something fast. It gives some boost back.
	void NearMiss();
	// What this player feels in their controller. Anybody may add to it.
	FCabRumble& Rumble() { return Shakes; }
	bool bGapAhead = false; // Too narrow to fly through flat, and wide enough on its side
	// Leaves a thick trail for so many seconds.
	void Smoke(double ForS) { SmokeForS = ForS; }
	// The decoy sign flies off with the fake cab, and is back after the next refill
	void LoseSign(bool bGone);
	// The wall clamp: holds the cab to the nearest wall or vehicle beside it, engine off. The second call lets go, and so does flying on.
	bool CanClamp() const;
	bool Clamp(double ReleaseS);
	bool IsClamped() const { return Clamped.IsSet(); }
	// The grapple line. A miss takes that share of the speed. The second call lets go.
	bool CanGrapple(double ReachM) const;
	bool Grapple(double ReachM, double MissShare);
	void DropLine();
	bool HasLine() const { return Line.IsSet(); }
	const FCabGrapple* Rope() const { return Line ? &Line->Rope : nullptr; }
	double ClampShare() const { return !Clamped ? 0 : Clamped->bLetsGo ? Clamped->LeftS / FMath::Max(0.1, Clamped->ReleaseS) : 1; }
	int32 NearMisses() const { return NearMissCount; }
	// Flying along a lane, as whoever knows the lanes says. The boost comes back faster there.
	bool bInLane = false;
	// Changes what the player asks for in each step, as lane assist does. Pointer is null unless they fly with the mouse.
	// Gives whether it holds the cab
	TFunction<bool(const FCabFlightState&, const FCabFlightNumbers&, FCabFlightInput&, FCabPointer* Pointer, bool bMouseStill)> Assist;
	// Whoever knows where the cab should stop helps it to, after lane assist.
	TFunction<void(const FCabFlightState&, const FCabFlightNumbers&, FCabFlightInput&)> StopHelp;
	// Whoever knows the ways of the city tells where the cab is in a chute or a pipe. False outside of them. bOnNose is nose down in a chute
	TFunction<bool(const FVector& Place, double Ms, bool bOnNose, FCabTube& Out)> Tube;
	// Unset away from the lanes. Whoever knows the lanes keeps it right.
	TOptional<FCabSpeedSign> SpeedSign;
	bool IsInTube() const { return bRidden; } // Carried through a chute or a pipe
	bool IsCarried() const { return bRidden || bLifted; } // or up or down a lift
	bool FliesByPointing() const { return bPointing; }
	bool IsDark() const { return bDark; }
	// systems-reference.md, Headlights. Going dark turns them off too, and they come back as they were.
	bool HasLightsOn() const { return bLights && !bDark; }
	// The Shade and the Sump, at any time of day
	bool IsInTheDark() const;
	// Seconds since something last hurt it, for the damage outline.
	double SinceHurt() const { return SinceHurtS; }
	// False if this cab's model was not found, and Unreal's cube stands in.
	bool HasModel() const { return bHasModel; }
	// Flies by itself like this until it is cleared, for recordings and pictures.
	TOptional<FCabFlightInput> Script;
	int32 Crashes() const { return CrashCount; }
	bool IsHonking() const { return bHonks; }
	void ResetCrashes() { CrashCount = 0; }
	// Moves the cab without flying there, as the debug menu does. Metres.
	void PutAt(const FVector& Metres, double Heading);
	// What it is in, such as a lift, went this far, took it along and turned it. Unreal centimetres, and degrees to the left
	void TakeAlong(const FVector& Cm, double TurnDeg = 0);
	// Repaired, stopped, and where it was shortly before it exploded. False if something is in the way everywhere.
	bool PutBack();
	// Where the player points with the mouse or right stick, as a place far ahead in the world. None if nothing should be shown.
	TOptional<FVector> PointsAt() const;
	bool HasSteadyDot() const { return bDot && !OnShow; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PossessedBy(AController* NewController) override;

private:
	UPROPERTY()
	TObjectPtr<UBoxComponent> Box;
	UPROPERTY()
	TObjectPtr<USceneComponent> Look;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;
	// What an accessory puts round it. Null without
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Bubble;
	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> BubblePaint;
	double BubbleWas = 0, BubbleFlash = 0;
	void ShowBubble(double Seconds);
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Nose;
	// The cab's own model. Its damage shapes are switched on place by place
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> Skin;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Sign;
	UPROPERTY()
	TObjectPtr<class UTextRenderComponent> SignWords[2]; // In front and behind
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Gear; // What is fitted, as far as it can be seen
	TArray<FString> DressedWith;
	bool bSignGone = false;
	void FitGear(const FCabBuild& Is);
	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<UCabBlast> Blast;
	UPROPERTY()
	TObjectPtr<UCabFumes> Fumes;
	UPROPERTY()
	TObjectPtr<UCabTrail> Wake;
	UPROPERTY()
	TObjectPtr<UCabTrail> Stirred; // What it stirs up where old post lies
	UPROPERTY() TObjectPtr<UCabTrail> Sheets; // and in the linen chute
	void LeaveTrail(double Seconds);
	FVector WorstPlace() const;
	UPROPERTY()
	TObjectPtr<USpotLightComponent> Lamps;

	// Everything on the cab that glows, to brighten or go dark
	struct FGlow { TWeakObjectPtr<UMaterialInstanceDynamic> Paint; FName Slot; float Power = 1; };
	TArray<FGlow> Glows;

	TUniquePtr<FCabFlightModel> Model;
	TUniquePtr<FCabDamageModel> Hurt;
	FString CabNow;
	FCabBuild BuildNow;
	FCabBuilt BuiltNow;
	bool bHasModel = false;
	TOptional<FCabBuild> OnShow;
	FString DressedAs; // The cab whose model it wears
	double ShowTurn = 0;
	bool bFindShowTurn = false;
	double ShowAbove = 0;
	bool bBraking = false;
	bool bDark = false;
	bool bLights = true;
	double DarkBelowM = 0;
	double SumpTopM = 0;
	double ClampWithinM = 0, ClampMostMs = 0;
	double LampsM = 0, LampsSmogM = 0, LampsDipM = 0, LampsNow = 1, LampsRoom = 1, LampsRoomM = 0;
	double CameraSwing = 0; // In degrees up
	bool bHonks = false;
	double SmokeForS = 0;
	struct FClamped
	{
		TWeakObjectPtr<UPrimitiveComponent> To;
		FTransform At = FTransform::Identity; // From it
		FVector Last = FVector::ZeroVector;
		double ReleaseS = 0, LeftS = 0;
		bool bLetsGo = false, bHandsOff = false; // Whoever clamped at full throttle has to let go of that first
	};
	TOptional<FClamped> Clamped;
	struct FLine
	{
		FCabGrapple Rope;
		TWeakObjectPtr<UPrimitiveComponent> On; // Only what tows
		FVector Local = FVector::ZeroVector;
		bool bTaut = false;
	};
	TOptional<FLine> Line;
	bool WayRound(const FVector& Corner, double Side, double RopeM, double ClearM, double& OutHeading) const;
	double LastSteer = 0; // Right is positive
	double GrappleLeastM = 0, GrappleGapM = 0, GrappleClearM = 0, GrappleFromDeg = 0, GrappleMostDeg = 0, GrappleMostS = 0, GrappleTowM3 = 0, HookSizeX = 1;
	mutable double AskedAt = -1;
	mutable bool bCouldGrapple = false;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Cord;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Hook; // At the far end of it
	bool FindLine(double ReachM, FLine& Out) const;
	void HoldLine(const FCabFlightInput& In, double Seconds);
	void ShowLine();
	bool FindClamp(FHitResult& Out, FVector& OutPlace) const;
	void Hang(FCabFlightInput& In, double Seconds);
	void Unclamp();
	FCabHeldHorn Horn;
	FCabLoop Engine;
	FCabEngineVoice EngineVoice;
	void Sound(const FCabFlightInput& In);
	double ShownHealth = -1;
	double SinceHurtS = 1e6;
	double SinceKnockS = 1; // One crash is many small ones
	double WreckedForS = 0;
	bool bExploded = false;
	double OutsideS = 0;          // For how long it has been beyond the lift grid
	bool bTouchedOutside = false; // and it met something there
	void CheckEdge(double Seconds);
	struct FTrail { FVector Place; double Heading = 0; double At = 0; };
	TArray<FTrail> Trail; // Where it was in the last seconds, oldest first
	double TrailS = 0;
	double TrailClockS = 0;
	FCabCameraNumbers CameraNumbers;
	FCabCameraNumbers CameraAsSet; // The same as the player set it
	int32 SetAs = INDEX_NONE;      // What UseSettings used last
	bool bTucks = true, bDot = false;
	// What this player set about the camera, the flying help and how hard it is. Cheap unless something changed
	void UseSettings();
	FCabCameraAim Aimed;
	bool bAimed = false;
	bool bWasBehind = false;
	double TurnedDeg = 180; // While look behind is held
	double Carry = 0;
	// As it was before its last step. What the player sees lies between that and now, or the picture would jump from step to step
	TOptional<FCabFlightState> LastStep;
	FVector BeforeAt = FVector::ZeroVector, SeenAt = FVector::ZeroVector; // In Unreal's world
	FCabFlightState Blended();
	int32 CrashCount = 0;
	int32 NearMissCount = 0;
	double NearMissGivesS = 0;
	double LaneRefills = 1; // Times as fast
	bool bMouseStill = true;
	bool bBoostWaiting = false;
	TSharedPtr<SWidget> Readout;
	TWeakObjectPtr<ULocalPlayer> ReadoutFor;
	FVector2D MouseLook = FVector2D::ZeroVector;
	FCabPointNumbers PointNumbers;
	FCabPointer Pointer;
	bool bPointing = false;    // Flying with the mouse or the right stick in this frame
	bool bCanPoint = false;    // Its numbers were found
	bool bSteerKey = false;
	bool bClimbKey = false;

	FCabFlightInput ReadInput();
	void ReadPointer(double Seconds);
	void Explode();
	FCabRumble Shakes;
	uint64 HeavyMotor = 0, LightMotor = 0; // Unreal's own numbers for what is felt now
	FCabLoop Air; // The city round it
	FCabAirVoice AirVoice;
	double LayerTops[CabAir::Layers - 1] = {};
	double AirLoud = 0, AirBlendM = 0;
	double ShakesTimes = 1;                // What the player set
	bool bHeldLane = false;
	void Feel(double Seconds);
	void Unexplode();
	void Remember(double Seconds);
	void FlyOneStep(const FCabFlightInput& Input);
	// Whatever drove or flew into the cab hits it, also when the cab stands still.
	void CheckRunInto();
	// The cab meets a surface. Gives whether that was a scrape. A scrape that was already counted in this step does no more harm.
	bool Meet(const FVector& Normal, AActor* Whose, UPrimitiveComponent* Part, bool bAlreadyScraped);
	void CheckTuck();
	// The same for a hole in a floor that is too short for the cab: nose first. True while it does
	bool CheckNose(bool bWantsDown, double DeltaSeconds);
	bool bOnNose = false;
	// Chutes and pipes carry it. True in the steps in which they do
	FCabTubeRide Ride;
	FCabTubeNumbers RideNumbers;
	FCabTube InTube;
	bool bRidden = false;
	bool bLifted = false;
	double TubeLamps = 1, TubeEye = 3, TubeBackM = 0, TubeUpM = 0;
	bool bLed = false; // By the walls of a chute, so only down. The speed ahead waits for the way out
	bool bOnSide = false; // What it bumps into with. It changes only where there is room
	void CheckLedge();
	void Show(float DeltaSeconds);
	void Size();
	void Dress();
	UPROPERTY()
	TObjectPtr<class UPointLightComponent> UnderLight;
	void Paint(const FCabLook& Is);
	void WriteSign(const FCabBuild& Is);
	void ShowCase(double Seconds);
	void SeeNow();
	void ShowDamage(float DeltaSeconds);
	ECabArea AreaOf(const FVector& UnrealNormal) const;
	void ShowReadout();
	void HideReadout();
};
