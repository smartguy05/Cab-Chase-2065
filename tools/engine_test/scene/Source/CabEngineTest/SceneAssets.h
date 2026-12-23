#pragma once

#include "CoreMinimal.h"

// Names and sizes shared by the asset generator and the game.
namespace CabTest
{
	// Every tower piece is made at this size, in metres, and stretched to fit its place.
	inline const FVector PieceSize(160, 160, 87.5);

	inline constexpr int32 PaintCount = 8;

	inline FString AssetPath(const TCHAR* Folder, const FString& Name)
	{
		return FString::Printf(TEXT("/Game/Generated/%s/%s.%s"), Folder, *Name, *Name);
	}

	inline FString TowerPath(int32 Asset) { return AssetPath(TEXT("Towers"), FString::Printf(TEXT("SM_Tower_%02d"), Asset)); }
	inline FString SimplePath(int32 Asset) { return AssetPath(TEXT("Simple"), FString::Printf(TEXT("SM_Simple_%02d"), Asset)); }
	inline FString OutlinePath() { return AssetPath(TEXT("Simple"), TEXT("SM_Outline")); }
	inline FString CabPath() { return AssetPath(TEXT("Cars"), TEXT("SM_Cab")); }
	inline FString SimpleCabPath() { return AssetPath(TEXT("Cars"), TEXT("SM_CabSimple")); }

	// For vehicles that come in many colours. In the order of FVehicleCar::Paint.
	inline const FLinearColor Paints[PaintCount] = {
		{0.75f, 0.35f, 0.02f}, {0.03f, 0.12f, 0.35f}, {0.45f, 0.03f, 0.03f}, {0.35f, 0.38f, 0.40f},
		{0.02f, 0.22f, 0.20f}, {0.70f, 0.68f, 0.60f}, {0.09f, 0.02f, 0.16f}, {0.10f, 0.20f, 0.03f},
	};
	inline constexpr int32 PaintData = 4; // Own data of a vehicle: a paint, and how much of it covers the model's own

	// The look that -Effects=on adds.
	inline constexpr double WallSkin = 3;      // Walls stand this far inside a tower piece, before it is stretched
	inline constexpr double LinkLength = 80;   // Walkways and cables are made this long
	inline constexpr double WalkwayWidth = 4;
	inline constexpr double CableSag = 4.3;
	inline constexpr int32 MarkerPlaces = 12;  // Districts on lane markers, three for each layer from the Shade up
	inline constexpr int32 SignLooks = 8;      // Words on small signs

	inline FString LookPath(const FString& Name) { return AssetPath(TEXT("Look"), Name); }
	// Every vehicle but the simple car has its own name. Those without a far model have none with bSimple.
	inline FString VehiclePath(const TCHAR* Name, bool bSimple) { return LookPath(FString(TEXT("SM_Vehicle_")) + Name + (bSimple ? TEXT("_simple") : TEXT(""))); }
	inline FString LightPath() { return LookPath(TEXT("MPC_Light")); }

	// What lane markers look like in the Shade, the Middles, the Glassline and the Halo.
	inline const FLinearColor MarkerColours[] = {{1.00f, 0.38f, 0.08f}, {0.12f, 1.00f, 0.55f}, {0.15f, 0.75f, 1.00f}, {0.75f, 0.88f, 1.00f}};

	inline FString DetailPath(int32 Kind) { return LookPath(FString::Printf(TEXT("SM_Detail_%d"), Kind)); }

	// The light each advert gives, and the colours of the stand-in pictures. In the order of PictureList.
	inline const FLinearColor PictureColours[] = {
		{1.00f, 0.62f, 0.18f}, {1.00f, 0.80f, 0.50f}, {0.25f, 0.80f, 1.00f}, {0.95f, 0.45f, 0.90f}, {0.35f, 0.75f, 0.90f},
		{1.00f, 0.18f, 0.14f}, {1.00f, 0.33f, 0.08f}, {1.00f, 0.55f, 0.15f}, {0.20f, 0.35f, 1.00f},
		{1.00f, 0.45f, 0.10f}, {0.45f, 0.95f, 0.70f}, {0.45f, 0.75f, 1.00f}, {1.00f, 0.20f, 0.08f}, {0.45f, 1.00f, 0.25f}, {0.10f, 0.85f, 0.85f},
	};

	// The light of small signs. The sign material has the same list.
	inline const FLinearColor NeonColours[] = {
		{1.00f, 0.05f, 0.30f}, {0.05f, 0.70f, 1.00f}, {1.00f, 0.32f, 0.03f}, {0.15f, 1.00f, 0.35f}, {0.60f, 0.12f, 1.00f}, {1.00f, 0.85f, 0.25f},
	};

	inline FString GroundPath() { return AssetPath(TEXT("Materials"), TEXT("MI_Ground")); }
}
