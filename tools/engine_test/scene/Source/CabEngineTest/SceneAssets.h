#pragma once

#include "CoreMinimal.h"

// Names and sizes shared by the asset generator and the game.
namespace CabTest
{
	// Every tower piece is made at this size, in metres, and stretched to fit its place.
	inline const FVector PieceSize(160, 160, 87.5);

	inline constexpr int32 PaintCount = 4;

	inline FString AssetPath(const TCHAR* Folder, const FString& Name)
	{
		return FString::Printf(TEXT("/Game/Generated/%s/%s.%s"), Folder, *Name, *Name);
	}

	inline FString TowerPath(int32 Asset) { return AssetPath(TEXT("Towers"), FString::Printf(TEXT("SM_Tower_%02d"), Asset)); }
	inline FString SimplePath(int32 Asset) { return AssetPath(TEXT("Simple"), FString::Printf(TEXT("SM_Simple_%02d"), Asset)); }
	inline FString OutlinePath() { return AssetPath(TEXT("Simple"), TEXT("SM_Outline")); }
	inline FString CabPath() { return AssetPath(TEXT("Cars"), TEXT("SM_Cab")); }
	inline FString SimpleCabPath() { return AssetPath(TEXT("Cars"), TEXT("SM_CabSimple")); }
	inline FString PaintPath(int32 Paint) { return AssetPath(TEXT("Cars"), FString::Printf(TEXT("MI_Paint_%d"), Paint)); }
	inline FString GroundPath() { return AssetPath(TEXT("Materials"), TEXT("MI_Ground")); }
}
