#pragma once

#include "CabBlockLoader.h"
#include "CabCityLook.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Tasks/Task.h"
#include "CabGreyDistrict.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// One plain box of a grey district, in data measurements: x east, y north, z up, in metres.
namespace CabGreyTags
{
	inline const FName Crown = "crown"; // On what stands for the crowns of trees: it blocks sight and nothing else
}

struct FCabGreyBlock
{
	FVector Centre = FVector::ZeroVector;
	FVector Half = FVector::ZeroVector;
	double Yaw = 0; // Degrees from east towards north
	FName Kind;     // tower, wall, cover, ledge, landmark or pinch
	float Paint = -1; // Which colours it has, from 0 to 1. Below 0 its place decides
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
// What a cab can bump into is always there, all over the city, because the GPS and the police look for ways far from any player,
// and because a cab must never fall into a building that is not there yet. How it looks comes and goes with the players:
// the outline of everything large always, with windows and dirt in its material, small parts within simple_m,
// and what hangs on the walls within full_m. CabCityLook decides what that is.
UCLASS()
class CABGREY_API ACabGreyTowers : public AActor
{
	GENERATED_BODY()

public:
	ACabGreyTowers();

	void Build(const FCabGreyDistrict& District);
	int32 Count() const;
	const FCabBlockLoader* Loading() const { return Loader.Get(); }
	const FCabCityLook* Looks() const { return Look.Get(); }
	// The police take over a billboard, or give it back. The number is its place in Looks()->Billboards().
	void SetWanted(int32 Board, bool bOn);
	// What such boards show: the paint of the cab, which way each part of it faces, and where the light comes from in Unreal's world.
	void SetWantedPicture(UTexture* Paint, UTexture* Way, const FVector& Light);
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

	// ---- City loading
	struct FPiece
	{
		FName Kind;
		TArray<FTransform> Boxes;
		TArray<float> Data; // Four numbers for each, if it is a wall
	};
	TUniquePtr<FCabBlockLoader> Loader;
	FCabLoadNumbers Loads;
	TArray<TArray<FPiece>> Parts;
	TMap<int32, TArray<UInstancedStaticMeshComponent*>> Shown;
	// Used again, because making and throwing away parts all the time would make Unreal stop to tidy up
	UPROPERTY()
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Made;
	TMap<FName, TArray<UInstancedStaticMeshComponent*>> Spare;
	UPROPERTY()
	TMap<FName, TObjectPtr<UMaterialInterface>> Paints;
	TMap<TWeakObjectPtr<const APawn>, FVector> WereAt;
	double ThinkInS = 0;
	double SaidS = 0;
	// ---- What hangs on the walls
	using FPieces = TMap<FName, TArray<FTransform>>;
	TSharedPtr<const FCabCityLook> Look;
	TMap<int32, FBox> Details; // The parts that are made only when they are needed
	struct FMaking { int32 Part = INDEX_NONE; UE::Tasks::TTask<FPieces> Task; };
	TArray<FMaking> Making;
	TArray<TPair<int32, FPiece>> Ready; // Worked out, but not in the world yet
	TSet<FName> Missed;
	UPROPERTY()
	TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	UPROPERTY()
	TMap<FName, TObjectPtr<UInstancedStaticMeshComponent>> Boards;
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> WantedTable; // Since when the police use each billboard, below 0 for no more
	TArray<TPair<FName, int32>> BoardAt; // For each billboard, its sheets and its place among them
	UInstancedStaticMeshComponent* Show(int32 Part, const FPiece& Piece);
	void HangBoards();
	void GrowGreenery();
	int32 LoadedSince = 0, GoneSince = 0;
	double WorstMs = 0;

	void PlanLoading(const TArray<FCabGreyBlock>& All);
	void Think(double Seconds, const FVector* Only = nullptr);
	void Work(double MostMs);
	void Do(const FCabBlockLoader::FJob& Job);
};
