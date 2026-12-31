#pragma once

#include "Components/SceneComponent.h"
#include "CabEcho.generated.h"

class FCabRouteNetwork;
class UInstancedStaticMeshComponent;
struct FCabHidePlace;

// A frame of light around one opening. Data metres.
struct FCabEchoFrame
{
	enum EWhat { Way, Garage, Hide, Kinds };
	FVector Place = FVector::ZeroVector;
	FVector Out = FVector::ZeroVector; // What it faces. Zero to face whoever looks
	double WideM = 0, HighM = 0;
	EWhat What = Way;

	// Every alley, street and tunnel that is on no GPS, every garage to fly into, and every hiding place.
	static TArray<FCabEchoFrame> All(const FCabRouteNetwork& Network, const TArray<FCabHidePlace>& Hides);
};

// The Echo map: outlines the openings near one cab, for its own player only. docs/gameplay/cabs-and-garage.md, Rank rewards.
UCLASS()
class UCabEcho : public USceneComponent
{
	GENERATED_BODY()

public:
	TArray<FCabEchoFrame> Frames;
	void Show(const FVector& Cab, double WithinM, double Seconds);

private:
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Bars; // One for each kind
	double WaitS = 0;
};
