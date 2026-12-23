#include "CabGenerateCommandlet.h"

#if !WITH_EDITOR

int32 UCabGenerateCommandlet::Main(const FString&) { return 1; }

#else

#include "AssetCompilingManager.h"
#include "DressRules.h"
#include "GenerateTools.h"
#include "LookAssets.h"

DEFINE_LOG_CATEGORY(LogCabGenerate);

using namespace CabGenerate;

namespace
{
	constexpr double Skin = 3; // Walls stand this far inside the piece. Nothing sticks out further.

	TArray<FFace, TInlineAllocator<4>> Walls()
	{
		const double X = PieceSize.X / 2 - Skin;
		const double Z = -PieceSize.Z / 2;
		return {
			{FVector(X, -X, Z), FVector(0, 1, 0), FVector(0, 0, 1), FVector(1, 0, 0)},
			{FVector(X, X, Z), FVector(-1, 0, 0), FVector(0, 0, 1), FVector(0, 1, 0)},
			{FVector(-X, X, Z), FVector(0, -1, 0), FVector(0, 0, 1), FVector(-1, 0, 0)},
			{FVector(-X, -X, Z), FVector(1, 0, 0), FVector(0, 0, 1), FVector(0, -1, 0)},
		};
	}

	void Caps(FMeshMaker& Mesh)
	{
		const double X = PieceSize.X / 2 - Skin;
		constexpr int32 Tiles = 8;
		for (const double Side : {-1.0, 1.0})
		{
			const FFace Cap{FVector(-X, -X, Side * PieceSize.Z / 2), FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, 0, Side)};
			for (int32 I = 0; I < Tiles * Tiles; ++I)
			{
				const double Step = 2 * X / Tiles;
				Mesh.Panel(Cap, I % Tiles * Step, I / Tiles * Step, (I % Tiles + 1) * Step, (I / Tiles + 1) * Step, 0, Roof);
			}
		}
	}

	UStaticMesh* MakeTower(const FString& Path, FRandomStream& Random, const FLook& Look, UMaterialInterface* Wall, UMaterialInterface* Sign)
	{
		constexpr int32 Floors = 25;
		const double Floor = PieceSize.Z / Floors;
		const double Width = PieceSize.X - 2 * Skin;
		FMeshMaker Mesh;
		Mesh.UseSlot(Wall);
		Caps(Mesh);

		for (const FFace& F : Walls())
		{
			// Each wall is several upright bays, some set back. The corner bays are not, so that the
			// walls meet.
			const int32 Bays = Random.RandRange(6, 10);
			const double BayWidth = Width / Bays;
			double Before = 0;
			for (int32 Bay = 0; Bay < Bays; ++Bay)
			{
				const double From = Bay * BayWidth;
				const double Depth = Bay == 0 || Bay == Bays - 1 ? 0 : -Random.RandRange(0, 3) * 1.6;
				if (Depth != Before)
				{
					for (int32 Row = 0; Row < Floors; ++Row)
					{
						const FVector Facing = F.Right * (Depth < Before ? 1 : -1);
						Mesh.Flat(F.At(From, Row * Floor, Before), F.At(From, Row * Floor, Depth), F.At(From, (Row + 1) * Floor, Depth), F.At(From, (Row + 1) * Floor, Before), Facing, Panel0 + Row % PanelCount);
					}
				}
				Before = Depth;

				const int32 Kind = Random.RandHelper(10); // 0 is a service wall, 1 and 2 have balconies
				const int32 Columns = FMath::Max(3, FMath::RoundToInt32(BayWidth / Random.FRandRange(3.6f, 5.2f)));
				const double Column = BayWidth / Columns;
				const double Edge = Random.FRandRange(0.35f, 0.65f);
				const double Sill = Random.FRandRange(0.5f, 1.0f);
				const double Lintel = Random.FRandRange(0.3f, 0.6f);
				const double Recess = Random.FRandRange(0.25f, 0.7f);
				const int32 LedgeEvery = Random.RandRange(3, 7);
				for (int32 Row = 0; Row < Floors; ++Row)
				{
					const double V0 = Row * Floor;
					const double V1 = V0 + Floor;
					if (Kind == 0)
					{
						for (int32 I = 0; I < Columns; ++I)
						{
							Mesh.Panel(F, From + I * Column, V0, From + (I + 1) * Column, V1, Depth, Panel0 + (I + Row) % PanelCount);
							if (Random.RandHelper(5) == 0)
							{
								Mesh.Block(F, From + (I + 0.2) * Column, V0 + 0.8, From + (I + 0.8) * Column, V0 + 2.4, Depth, Depth + 1.1, Rail); // Machinery
							}
						}
						continue;
					}
					for (int32 I = 0; I < Columns; ++I)
					{
						const double U0 = From + I * Column;
						const double U1 = U0 + Column;
						const double A0 = U0 + Edge;
						const double A1 = U1 - Edge;
						const double B0 = V0 + Sill;
						const double B1 = V1 - Lintel;
						const int32 Cell = Panel0 + (Bay + Row / LedgeEvery) % PanelCount;
						const float PU0 = float(Edge / Column);
						const float PV0 = float(Lintel / Floor);
						const float PV1 = float(1 - Sill / Floor);
						Mesh.Panel(F, U0, V0, U1, B0, Depth, Cell, FBox2f(FVector2f(0, PV1), FVector2f(1, 1)));
						Mesh.Panel(F, U0, B1, U1, V1, Depth, Cell, FBox2f(FVector2f(0, 0), FVector2f(1, PV0)));
						Mesh.Panel(F, U0, B0, A0, B1, Depth, Cell, FBox2f(FVector2f(0, PV0), FVector2f(PU0, PV1)));
						Mesh.Panel(F, A1, B0, U1, B1, Depth, Cell, FBox2f(FVector2f(1 - PU0, PV0), FVector2f(1, PV1)));
						const double In = Depth - Recess;
						Mesh.Flat(F.At(A0, B0, Depth), F.At(A1, B0, Depth), F.At(A1, B0, In), F.At(A0, B0, In), F.Up, Ledge);
						Mesh.Flat(F.At(A0, B1, Depth), F.At(A1, B1, Depth), F.At(A1, B1, In), F.At(A0, B1, In), -F.Up, Ledge);
						Mesh.Flat(F.At(A0, B0, Depth), F.At(A0, B0, In), F.At(A0, B1, In), F.At(A0, B1, Depth), F.Right, Ledge);
						Mesh.Flat(F.At(A1, B0, Depth), F.At(A1, B0, In), F.At(A1, B1, In), F.At(A1, B1, Depth), -F.Right, Ledge);
						const bool bLit = Random.FRand() < Look.LitShare;
						Mesh.Panel(F, A0, B0, A1, B1, In, bLit ? Lit0 + Random.RandHelper(LitCount) : Dark0 + Random.RandHelper(DarkCount));
						if (Kind <= 2 && (Row + I) % 2 == 0)
						{
							const double Out = Depth + 1.7;
							Mesh.Block(F, U0 + 0.1, V0, U1 - 0.1, V0 + 0.2, Depth, Out, Ledge);
							Mesh.Block(F, U0 + 0.1, V0 + 1.1, U1 - 0.1, V0 + 1.2, Out - 0.1, Out, Rail);
							for (int32 Post = 0; Post < 2; ++Post)
							{
								const double At = FMath::Lerp(U0 + 0.1, U1 - 0.18, double(Post));
								Mesh.Block(F, At, V0 + 0.2, At + 0.08, V0 + 1.1, Out - 0.1, Out, Rail);
							}
						}
					}
					if (Row % LedgeEvery == LedgeEvery - 1)
					{
						Mesh.Block(F, From, V1 - 0.35, From + BayWidth, V1, Depth, Depth + 1.2, Ledge);
					}
				}
				for (int32 I = Random.RandHelper(Kind == 0 ? 6 : 3); I > 0; --I)
				{
					const double Radius = Random.FRandRange(0.15f, 0.5f);
					Mesh.Tube(F, From + BayWidth * Random.FRandRange(0.05f, 0.95f), 0, PieceSize.Z, Depth + Radius + 0.1, Radius);
				}
			}

			// Upright signs that light the street
			Mesh.UseSlot(Sign);
			for (int32 I = Random.RandRange(1, 3); I > 0; --I)
			{
				const double U = Width * Random.FRandRange(0.08f, 0.9f);
				const double V = PieceSize.Z * Random.FRandRange(0.05f, 0.6f);
				Mesh.Block(F, U, V, U + 0.6, V + Random.FRandRange(10.f, 28.f), 0, 2.6, 0);
			}
			Mesh.UseSlot(Wall);
		}
		UE_LOG(LogCabGenerate, Display, TEXT("%s: %d triangles"), *FPackageName::ObjectPathToObjectName(Path), Mesh.Triangles());
		return Mesh.Finish(Path);
	}

	// The same outside shape, with the windows painted on.
	UStaticMesh* MakeSimple(const FString& Path, FRandomStream& Random, UMaterialInterface* Wall, UMaterialInterface* Sign)
	{
		const double Width = PieceSize.X - 2 * Skin;
		const float AcrossU = float(Width / (3.3 * SimpleAcross));
		const float UpV = float(25.0 / SimpleUp);
		FMeshMaker Mesh;
		Mesh.UseSlot(Wall);
		Caps(Mesh);
		for (const FFace& F : Walls())
		{
			Mesh.Quad({F.At(0, 0, 0), F.At(Width, 0, 0), F.At(Width, PieceSize.Z, 0), F.At(0, PieceSize.Z, 0)}, {F.Out, F.Out, F.Out, F.Out},
				{FVector2f(0, UpV), FVector2f(AcrossU, UpV), FVector2f(AcrossU, 0), FVector2f(0, 0)});
			for (int32 Row = 1; Row <= 5; ++Row)
			{
				Mesh.Block(F, 0, Row * 17.5 - 0.35, Width, Row * 17.5, 0, 1.2, Roof);
			}
			for (int32 I = 0; I < 6; ++I)
			{
				const double U = Width * Random.FRandRange(0.03f, 0.94f);
				Mesh.Block(F, U, 0, U + 1.5, PieceSize.Z, 0, 1.5, Roof);
			}
			Mesh.UseSlot(Sign);
			const double U = Width * Random.FRandRange(0.08f, 0.9f);
			Mesh.Block(F, U, 20, U + 0.6, 40, 0, 2.6, 0);
			Mesh.UseSlot(Wall);
		}
		return Mesh.Finish(Path);
	}

	UStaticMesh* MakeOutline(UMaterialInterface* Wall)
	{
		const double Width = PieceSize.X - 2 * Skin;
		FMeshMaker Mesh;
		Mesh.UseSlot(Wall);
		Caps(Mesh);
		for (const FFace& F : Walls())
		{
			Mesh.Quad({F.At(0, 0, 0), F.At(Width, 0, 0), F.At(Width, PieceSize.Z, 0), F.At(0, PieceSize.Z, 0)}, {F.Out, F.Out, F.Out, F.Out},
				{FVector2f(0, 3), FVector2f(3, 3), FVector2f(3, 0), FVector2f(0, 0)});
		}
		return Mesh.Finish(OutlinePath());
	}

	struct FCarMaterials
	{
		UMaterialInterface* Paint;
		UMaterialInterface* Glass;
		UMaterialInterface* White;
		UMaterialInterface* Red;
		UMaterialInterface* Lift;
		UMaterialInterface* Roof;
	};

	// The Hackney's size: 5.2 m long, 2.4 m wide and 1.9 m high. It faces +x.
	UStaticMesh* MakeCab(const FString& Path, const FCarMaterials& M, int32 Detail)
	{
		FMeshMaker Mesh;
		Mesh.UseSlot(M.Paint);
		Mesh.Pebble(FVector(0, 0, -0.2), FVector(2.6, 1.05, 0.48), 0.45, 8 * Detail, 4 * Detail);
		Mesh.Pebble(FVector(-0.35, 0, 0.66), FVector(1.1, 0.8, 0.06), 0.5, 8 * Detail, 2 * Detail);
		Mesh.UseSlot(M.Glass);
		Mesh.Pebble(FVector(-0.3, 0, 0.3), FVector(1.5, 0.88, 0.4), 0.6, 8 * Detail, 4 * Detail);
		for (const double X : {-1.6, 1.6})
		{
			for (const double Y : {-0.95, 0.95})
			{
				Mesh.UseSlot(M.Glass);
				Mesh.Pebble(FVector(X, Y, -0.55), FVector(0.6, 0.25, 0.35), 0.7, 4 * Detail, 2 * Detail);
				Mesh.UseSlot(M.Lift);
				Mesh.Pebble(FVector(X, Y, -0.88), FVector(0.42, 0.16, 0.06), 0.7, 4 * Detail, 2 * Detail);
			}
		}
		for (const double Y : {-0.7, 0.7})
		{
			Mesh.UseSlot(M.White);
			Mesh.Pebble(FVector(2.5, Y, -0.15), FVector(0.1, 0.22, 0.09), 0.5, 4 * Detail, 2 * Detail);
			Mesh.UseSlot(M.Red);
			Mesh.Pebble(FVector(-2.5, Y, -0.1), FVector(0.1, 0.28, 0.08), 0.5, 4 * Detail, 2 * Detail);
		}
		Mesh.UseSlot(M.Roof);
		Mesh.Pebble(FVector(-0.3, 0, 0.83), FVector(0.16, 0.5, 0.11), 0.4, 4 * Detail, 2 * Detail);
		UE_LOG(LogCabGenerate, Display, TEXT("%s: %d triangles"), *FPackageName::ObjectPathToObjectName(Path), Mesh.Triangles());
		return Mesh.Finish(Path);
	}
}

int32 UCabGenerateCommandlet::Main(const FString& Params)
{
	FSettings Settings;
	FSceneSettings Scene;
	FLookSettings LookNumbers;
	FDressSettings Dress;
	FString Error;
	const FString File = FPaths::ProjectConfigDir() / TEXT("scene.json");
	if (!LoadSettings(File, Settings, Error) || !LoadSceneSettings(File, Scene, Error) || !LoadLookSettings(File, LookNumbers, Error) || !LoadDressSettings(File, Dress, Error))
	{
		UE_LOG(LogCabGenerate, Error, TEXT("CabTest error: %s"), *Error);
		return 1;
	}
	int32 Count = Scene.TowerLayers * Settings.TowerVariants;
	FParse::Value(*Params, TEXT("Count="), Count); // Fewer pieces, for a quick try

	bool bGood = true;
	TArray<UObject*> Made;
	const auto Keep = [&](auto* Asset)
	{
		Made.Add(Asset);
		return Asset;
	};
	const auto KeepTextures = [&](const FTextures& T)
	{
		Made.Append({T.Colour, T.Normal, T.Surface});
		return T;
	};
	const auto SaveMade = [&]
	{
		FAssetCompilingManager::Get().FinishAllCompilation();
		for (UObject* Asset : Made)
		{
			bGood &= Save(Asset);
			Asset->ClearFlags(RF_Standalone);
		}
		Made.Reset();
	};

	// Shared materials
	FRandomStream Chance(Settings.Seed);
	const FLook Far = LookFor(0, Scene.TowerLayers / 2, Scene.TowerLayers, Chance);
	const FTextures FarTextures = KeepTextures(MakeSimpleTextures(TEXT("Outline"), Settings.Seed, Far));
	UMaterialParameterCollection* Light = Keep(MakeLight());
	UMaterial* City = Keep(MakeCityMaterial(FarTextures, Light));
	UMaterial* Plain = Keep(MakePlainMaterial());
	UMaterial* Vehicle = Keep(MakeVehicleMaterial(Light));
	Light->AddToRoot();
	Vehicle->AddToRoot();
	City->AddToRoot();
	Plain->AddToRoot();
	constexpr float WindowGlow = 5;
	Keep(MakeOutline(Keep(TexturedInstance(AssetPath(TEXT("Simple"), TEXT("MI_Outline")), City, FarTextures, WindowGlow, 1))));
	Keep(PlainInstance(GroundPath(), Plain, FLinearColor(0.02f, 0.02f, 0.025f), 0.08f, 0, 0));

	const FLinearColor SignColours[] = {{1, 0.1f, 0.35f}, {0.05f, 0.7f, 1}, {1, 0.45f, 0.05f}, {0.2f, 1, 0.45f}, {0.6f, 0.2f, 1}};
	TArray<UMaterialInstanceConstant*> Signs;
	for (int32 I = 0; I < UE_ARRAY_COUNT(SignColours); ++I)
	{
		Signs.Add(Keep(PlainInstance(AssetPath(TEXT("Materials"), FString::Printf(TEXT("MI_Sign_%d"), I)), Plain, SignColours[I], 0.4f, 0, 14)));
		Signs.Last()->AddToRoot();
	}

	FCarMaterials Car;
	const auto CarMaterial = [&](const TCHAR* Name, FLinearColor Colour, float Rough, float Metal, float Glow)
	{
		return Keep(PlainInstance(AssetPath(TEXT("Cars"), Name), Plain, Colour, Rough, Metal, Glow));
	};
	FFinish Painted;
	Painted.Colour = Paints[0]; // For one that gets no paint from the game
	Painted.Rough = 0.18;
	Painted.Metal = 0.4;
	Painted.bPainted = true;
	Car.Paint = Keep(VehicleInstance(AssetPath(TEXT("Cars"), TEXT("MI_Paint")), Vehicle, Painted));
	Car.Glass = CarMaterial(TEXT("MI_Glass"), FLinearColor(0.01f, 0.012f, 0.015f), 0.06f, 0, 0);
	Car.White = CarMaterial(TEXT("MI_LampWhite"), FLinearColor(1, 0.93f, 0.8f), 0.3f, 0, 60);
	Car.Red = CarMaterial(TEXT("MI_LampRed"), FLinearColor(1, 0.03f, 0.02f), 0.3f, 0, 40);
	Car.Lift = CarMaterial(TEXT("MI_Lift"), FLinearColor(0.1f, 0.6f, 1), 0.3f, 0, 25);
	Car.Roof = CarMaterial(TEXT("MI_RoofSign"), FLinearColor(1, 0.7f, 0.15f), 0.3f, 0, 15);
	Keep(MakeCab(CabPath(), Car, 6));
	Keep(MakeCab(SimpleCabPath(), Car, 1));
	SaveMade();

	FString Pictures, Vehicles;
	FParse::Value(*Params, TEXT("Vehicles="), Vehicles);
	FParse::Value(*Params, TEXT("Pictures="), Pictures);
	if (!MakeLookAssets(Pictures, Vehicles, Dress.VehicleGlow, Settings.Seed, Scene.TexturePixels, Scene.TowerLayers, City, Plain, Vehicle, [&](UObject* Asset) { Made.Add(Asset); }))
	{
		return 1;
	}
	SaveMade();
	UE_LOG(LogCabGenerate, Display, TEXT("Adverts, building detail and vehicles are done. Pictures: %s"), Pictures.IsEmpty() ? TEXT("plain stand-ins") : *Pictures);

	for (int32 I = 0; I < Count && bGood; ++I)
	{
		FRandomStream Random(int32(Mix(uint32(Settings.Seed) + I * 7919)));
		const FLook Look = LookFor(I, I / Settings.TowerVariants, Scene.TowerLayers, Random);
		const FString Name = FString::Printf(TEXT("Tower_%02d"), I);
		const FString SimpleName = FString::Printf(TEXT("Simple_%02d"), I);
		UMaterialInterface* Sign = Signs[Random.RandHelper(Signs.Num())];
		const FTextures Textures = KeepTextures(MakeTowerTextures(Name, Scene.TexturePixels, Mix(Settings.Seed + I), Look));
		const FTextures SimpleTextures = KeepTextures(MakeSimpleTextures(SimpleName, Mix(Settings.Seed + I), Look));
		Keep(MakeTower(TowerPath(I), Random, Look, Keep(TexturedInstance(AssetPath(TEXT("Towers"), TEXT("MI_") + Name), City, Textures, WindowGlow, 1)), Sign));
		Keep(MakeSimple(SimplePath(I), Random, Keep(TexturedInstance(AssetPath(TEXT("Simple"), TEXT("MI_") + SimpleName), City, SimpleTextures, WindowGlow, 1)), Sign));
		if (I % 4 == 3 || I == Count - 1)
		{
			SaveMade();
			CollectGarbage(RF_NoFlags);
			UE_LOG(LogCabGenerate, Display, TEXT("%d of %d tower pieces are done"), I + 1, Count);
		}
	}
	UE_LOG(LogCabGenerate, Display, TEXT("CabTest assets: %d tower pieces, content %08x, %s"), Count, ContentHash, bGood ? TEXT("all saved") : TEXT("NOT all saved"));
	return bGood ? 0 : 1;
}

#endif
