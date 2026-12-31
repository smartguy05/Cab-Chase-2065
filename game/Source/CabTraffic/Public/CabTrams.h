#pragma once

#include "CabObstacle.h"
#include "CabAir.h"
#include "CabVoices.h"
#include "GameFramework/Actor.h"
#include "CabTrams.generated.h"

class UBoxComponent;
class UCabFumes;
class UInstancedStaticMeshComponent;

// Two of the six tram lines of the map, joined through the Star. Outside it there is one track, so the trams that come from both ends
// must meet in the Star, where there are two. docs/gameplay/traffic-police-and-gps.md, Trams.
struct CABTRAFFIC_API FCabTramLine
{
	TArray<int32> Names;
	TArray<FVector> Rails[2]; // Data measurements. The right rail for whoever goes from the first point to the last, and the left one
	double StepM = 0;
	int32 Star = 0;           // The point in the middle of the Star
	double HalfS = 0;         // From one meeting in the Star to the next
	TArray<double> Times[2];  // For each end, the seconds from the Star to each point

	void Plan(double SpeedMs, double StarMs, double StarHalfM, double FasterMs2, double BendMs2, double StopS, double TrainM);
	// Group is 0 or 1. Gives how far its middle is along the line, which way it goes, 1 or -1, and how fast
	double At(double ClockS, int32 Group, double& OutWay, double& OutMs) const;
	FVector Where(double AlongM, double Way, FVector& OutFacing) const;
	// Whether the group brakes now, as a part of how hard it ever does
	double Brakes(double ClockS, int32 Group, double FasterMs2) const;
	// Whether it rings since then: as it sets off from an end, and so many metres before the Star
	bool Rings(double WasS, double ClockS, int32 Group, double BeforeM) const;
	double LengthM() const { return (Rails[0].Num() - 1) * StepM; }
};

struct CABTRAFFIC_API FCabTramTracks
{
	FVector Star = FVector::ZeroVector;
	double StarYaw = 0;
	TArray<FCabTramLine> Lines;
	struct FRail { FVector Middle; double Yaw = 0, Pitch = 0, LongM = 0; };
	TArray<FRail> Rails, Wires; // A wire starts at its Middle
	FRail Broken; // The torn end of Line 9

	static bool Read(FCabTramTracks& Out, FString& OutProblem);
};

UCLASS()
class CABTRAFFIC_API ACabTrams : public AActor, public ICabObstacle
{
	GENERATED_BODY()

public:
	ACabTrams();
	bool Start(FString& OutProblem);
	void Fly(double ClockS);
	// Between two that pass each other
	// Between the two lowest rails, where one waits for two trams to pass
	FVector WaitingPlace() const;
	bool IsBetween(const FVector& PlaceM) const;
	int32 Count() const { return Tracks.Lines.Num() * 2 * Together; }

	virtual FVector VelocityOf(const UPrimitiveComponent* Part) const override;
	virtual FName KindOf(const UPrimitiveComponent* Part) const override { return "giant"; }

private:
	FCabTramTracks Tracks;
	int32 Together = 0;
	double ApartM = 0, HangM = 0, HeardM = 0;
	FVector SizeM = FVector::OneVector, Middle = FVector::ZeroVector;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Trams;
	// The nearest are solid
	UPROPERTY()
	TArray<TObjectPtr<UBoxComponent>> Boxes;
	TArray<FVector> BoxVelocity;
	FCabPassers Heard;
	// Bell, brakes and sparks of those that are near
	struct { double BellBeforeM = 0, WarnS = 0, WarnAgainS = 0, SparksPerS = 0, SparksSeenM = 0, FasterMs2 = 0; } Loud;
	double LastS = -1, SparksOwed = 0;
	TArray<double> WarnedS;
	double BesideM = 0;
	FCabBrakeVoice Squeal;
	FCabLoop Brake;
	UPROPERTY()
	TObjectPtr<UCabFumes> Sparks;
};
