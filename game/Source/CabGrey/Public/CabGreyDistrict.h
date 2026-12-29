#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CabGreyDistrict.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// One plain box of a grey district, in data measurements: x east, y north, z up, in metres.
struct FCabGreyBlock
{
	FVector Centre = FVector::ZeroVector;
	FVector Half = FVector::ZeroVector;
	double Yaw = 0; // Degrees from east towards north
	FName Kind;     // tower, wall, cover, ledge, landmark or pinch
};

// A real model that stands in the grey district, such as a landmark. Metres.
struct FCabGreySolid
{
	FVector Low = FVector::ZeroVector, High = FVector::ZeroVector; // x to the right, y to the back, z up, from the model
};

struct FCabGreyModel
{
	FName Id; // Its mesh is /Game/Places/<Id>/SM_<Id>
	FVector Place = FVector::ZeroVector;
	double Yaw = 0; // Degrees from east towards north
	TArray<FCabGreySolid> Solids; // What cabs bump into. If there are none, the model itself
	bool bSolid = true;           // False for what stands inside the solids of another
};

// A district made by tools/grey_district from the map, to fly in before any real building exists. Step 2.2 to 2.6.
struct CABGREY_API FCabGreyDistrict
{
	FString Id;
	TArray<FCabGreyBlock> Blocks;
	TArray<FCabGreyModel> Models;
	FVector Start = FVector::ZeroVector;
	double StartHeading = 0; // Degrees from east towards north

	// False, with the reason, if the file is missing or not what tools/grey_district makes.
	static bool Read(const FString& Json, FCabGreyDistrict& Out, FString& OutProblem);

	// The one the game flies in now, beside the game in Grey/. Read once.
	static const FCabGreyDistrict* Current();
	// Every other block of the city, in plain rows from tools/grey_district/city.py. False if there is no such file.
	static bool ReadCity(const FString& Json, TArray<FCabGreyBlock>& Out, FString& OutProblem);
	static FString Folder();

	// Where each player starts, side by side, so that nobody starts inside somebody else. Metres.
	FVector StartFor(int32 PlayerIndex) const;
};

// Puts a grey district in the world as plain boxes that cabs crash into, with a sky to see them by.
UCLASS()
class CABGREY_API ACabGreyTowers : public AActor
{
	GENERATED_BODY()

public:
	ACabGreyTowers();

	void Build(const FCabGreyDistrict& District);
	int32 Count() const;
	const TArray<TObjectPtr<UStaticMeshComponent>>& Models() const { return Standing; }
	virtual void Tick(float DeltaSeconds) override;

	// The transform of one box in Unreal's measurements. The cube is Unreal's own, 1 metre across.
	static FTransform Place(const FCabGreyBlock& Block);

private:
	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> ByKind;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Standing;
	// Lamps with a bad contact, such as the handle of the Ladle
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Flickering;
	TArray<float> FlickerPower;
};
