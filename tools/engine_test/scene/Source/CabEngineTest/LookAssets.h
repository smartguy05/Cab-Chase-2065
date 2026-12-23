#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"

class UMaterial;

// The assets that -Effects=on adds: billboards, signs, building detail, walkways, cables, the cab and
// other vehicles, lane markers, beams and smoke. Vehicles is a folder with the vehicle packs: see
// VehicleFile. If it is empty or a file is not there, simple shapes are made. Pictures is a folder with NAME/ad.png for each name in PictureList.
// If it is empty, plain coloured stand-ins are made. False if a picture, a vehicle or the font cannot be read.
bool MakeLookAssets(const FString& Pictures, const FString& Vehicles, double VehicleGlow, int32 Seed, int32 TextureSize, int32 TowerLayers, UMaterial* City, UMaterial* Plain, UMaterial* Vehicle, TFunctionRef<void(UObject*)> Keep);

#endif
