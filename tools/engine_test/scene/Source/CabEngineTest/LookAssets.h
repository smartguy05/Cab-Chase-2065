#pragma once

#if WITH_EDITOR

#include "CoreMinimal.h"

class UMaterial;

// The assets that -Effects=on adds: billboards, signs, building detail, walkways, cables, the cab and
// other vehicles, beams and smoke. Pictures is a folder with NAME/ad.png for each name in PictureList.
// If it is empty, plain coloured stand-ins are made. False if a picture or the font cannot be read.
bool MakeLookAssets(const FString& Pictures, int32 Seed, int32 TextureSize, int32 TowerLayers, UMaterial* City, UMaterial* Plain, TFunctionRef<void(UObject*)> Keep);

#endif
