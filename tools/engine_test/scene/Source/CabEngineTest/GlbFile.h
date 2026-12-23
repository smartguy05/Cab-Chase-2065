#pragma once

#include "CoreMinimal.h"

// Reads the vehicle models. They are .glb files made by the rules in docs/production/making-vehicles.md:
// one file with everything in it, and no textures, bones, cameras or moved parts.
namespace CabTest
{
	// All the triangles of one material, from every mesh in the file.
	struct FGlbPart
	{
		FString Material;
		TArray<FVector3f> Positions; // Metres, turned to Unreal's axes: x forward, y right, z up
		TArray<FVector3f> Normals;
		TArray<FLinearColor> Colours; // COLOR_0, or white. One for each position, like Normals
		TArray<int32> Triangles;      // Three for each, in the order that Unreal needs to see them from outside

		// The material itself. Glow is black if it gives no light, and may be more than 1.
		FLinearColor Colour = FLinearColor::White;
		FLinearColor Glow = FLinearColor::Black;
		double Metal = 1;
		double Rough = 1;
	};

	struct FGlbModel
	{
		TArray<FGlbPart> Parts;
	};

	// False if there is no such file, or if it is broken or has something this cannot read. Out is then
	// empty and Error says why, with the path. It never reads outside the file.
	CABENGINETEST_API bool ReadGlb(const FString& Path, FGlbModel& Out, FString& Error);
}
