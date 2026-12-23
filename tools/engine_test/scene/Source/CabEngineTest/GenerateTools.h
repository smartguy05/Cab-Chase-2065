#pragma once

// What both parts of the asset generator share: saving, noise, textures, materials and meshes.

#if WITH_EDITOR

#include "Async/ParallelFor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "GlbFile.h"
#include "Materials/MaterialExpressionCollectionParameter.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionSaturate.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialParameterCollection.h"
#include "MeshDescription.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "SceneAssets.h"
#include "SceneRules.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCabGenerate, Log, All);

namespace CabGenerate
{
	using namespace CabTest;

	// The content of everything made, as one number. Two runs must give the same one.
	inline uint32 ContentHash = 0;

	// ---- Saving ----

	template <typename T>
	inline T* NewAsset(const FString& Path)
	{
		UPackage* Package = CreatePackage(*FPackageName::ObjectPathToPackageName(Path));
		return NewObject<T>(Package, *FPackageName::ObjectPathToObjectName(Path), RF_Public | RF_Standalone);
	}

	inline bool Save(UObject* Asset)
	{
		UPackage* Package = Asset->GetPackage();
		Package->MarkPackageDirty();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		if (!UPackage::SavePackage(Package, Asset, *File, Args))
		{
			UE_LOG(LogCabGenerate, Error, TEXT("Cannot save %s"), *File);
			return false;
		}
		return true;
	}

	// ---- Chance and noise ----

	inline uint32 Mix(uint32 X)
	{
		X ^= X >> 16; X *= 0x7feb352du;
		X ^= X >> 15; X *= 0x846ca68bu;
		return X ^ (X >> 16);
	}

	inline float Grain(int32 X, int32 Y, uint32 Seed) { return Mix(uint32(X) * 73856093u ^ uint32(Y) * 19349663u ^ Seed) / 4294967296.0f; }

	inline float Smooth(float X, float Y, uint32 Seed)
	{
		const int32 IX = FMath::FloorToInt32(X);
		const int32 IY = FMath::FloorToInt32(Y);
		const float FX = FMath::SmoothStep(0.f, 1.f, X - IX);
		const float FY = FMath::SmoothStep(0.f, 1.f, Y - IY);
		return FMath::Lerp(FMath::Lerp(Grain(IX, IY, Seed), Grain(IX + 1, IY, Seed), FX), FMath::Lerp(Grain(IX, IY + 1, Seed), Grain(IX + 1, IY + 1, Seed), FX), FY);
	}

	inline float Cloud(float X, float Y, uint32 Seed)
	{
		float Sum = 0;
		float Size = 0.5f;
		for (int32 Octave = 0; Octave < 5; ++Octave, X *= 2.03f, Y *= 2.03f, Size /= 2)
		{
			Sum += Size * Smooth(X, Y, Seed + Octave * 977);
		}
		return Sum;
	}

	// ---- Textures ----

	// Each tower texture is 4 x 4 pictures. Every flat piece of a tower shows part of one of them.
	enum ECell { Lit0 = 0, LitCount = 4, Dark0 = 4, DarkCount = 4, Panel0 = 8, PanelCount = 4, Ledge = 12, Rail = 13, Pipe = 14, Roof = 15 };

	struct FLook
	{
		FLinearColor Wall;
		FLinearColor Trim;
		FLinearColor Light[3];
		float Rust;
		float LitShare;
	};

	// Lower layers are rusty and dim. Higher ones are cleaner and brighter.
	inline FLook LookFor(int32 Asset, int32 Layer, int32 Layers, FRandomStream& Random)
	{
		const float Height = Layers > 1 ? float(Layer) / (Layers - 1) : 0.5f;
		FLook Look;
		const FLinearColor Low = FLinearColor::MakeFromHSV8(uint8(10 + Random.RandHelper(20)), 110, uint8(75 + Random.RandHelper(35)));
		const FLinearColor High = FLinearColor::MakeFromHSV8(uint8(135 + Random.RandHelper(35)), 60, uint8(120 + Random.RandHelper(50)));
		Look.Wall = FMath::Lerp(Low, High, FMath::Clamp(Height + Random.FRandRange(-0.25f, 0.25f), 0.f, 1.f));
		Look.Trim = Look.Wall * Random.FRandRange(0.35f, 0.7f);
		Look.Light[0] = FLinearColor(1.0f, 0.62f, 0.28f);
		Look.Light[1] = FLinearColor(0.45f, 0.85f, 1.0f);
		Look.Light[2] = Asset % 2 ? FLinearColor(1.0f, 0.30f, 0.65f) : FLinearColor(0.75f, 1.0f, 0.55f);
		Look.Rust = FMath::Lerp(0.8f, 0.15f, Height);
		Look.LitShare = FMath::Lerp(0.2f, 0.4f, Height);
		return Look;
	}

	struct FPixel
	{
		FLinearColor Colour = FLinearColor::Black;
		float Rough = 0.6f;
		float Metal = 0;
		float Glow = 0;
		float Height = 0;
	};

	inline float Line(float Value, float Every, float Width)
	{
		const float Away = FMath::Abs(FMath::Frac(Value / Every + 0.5f) - 0.5f) * Every;
		return 1 - FMath::SmoothStep(Width * 0.5f, Width, Away);
	}

	inline FPixel WindowPixel(float U, float V, bool bLit, uint32 Seed, const FLook& Look)
	{
		FPixel P;
		const float Frame = FMath::Max3(FMath::Max(Line(U, 1, 0.05f), Line(V, 1, 0.05f)), Line(U, Seed % 2 ? 0.5f : 0.334f, 0.018f), Line(V, 0.72f, 0.018f));
		if (Frame > 0.5f)
		{
			P.Colour = Look.Trim;
			P.Rough = 0.35f;
			P.Metal = 0.8f;
			P.Height = 1;
			return P;
		}
		// A room with a few dark shapes in it, or dark glass.
		const float Blind = Seed % 5 == 1 ? 0.45f + 0.55f * (FMath::Frac(V * 24) > 0.35f) : 1.f;
		float Shape = 1;
		for (uint32 I = 0; I < 5; ++I)
		{
			const float X = Grain(I, 1, Seed);
			const float W = 0.04f + 0.13f * Grain(I, 2, Seed);
			const float H = 0.15f + 0.45f * Grain(I, 3, Seed);
			if (FMath::Abs(U - X) < W && V > 1 - H)
			{
				Shape *= 0.3f;
			}
		}
		const FLinearColor Light = Look.Light[Mix(Seed) % 10 < 6 ? 0 : Mix(Seed) % 10 < 9 ? 1 : 2];
		const float Fall = FMath::Lerp(1.0f, 0.45f, V) * (0.85f + 0.3f * Cloud(U * 6, V * 6, Seed));
		P.Colour = bLit ? Light * (Fall * Shape * Blind) : FLinearColor(0.012f, 0.018f, 0.024f) * (0.6f + Shape);
		P.Glow = bLit ? 1 : 0;
		P.Rough = 0.07f + 0.1f * Cloud(U * 9, V * 9, Seed + 5);
		P.Metal = 0;
		return P;
	}

	inline FPixel WallPixel(float U, float V, int32 Cell, int32 X, int32 Y, uint32 Seed, const FLook& Look)
	{
		FPixel P;
		const float Mottle = Cloud(U * 7, V * 7, Seed);
		const float Rust = FMath::SmoothStep(0.5f, 0.72f, Cloud(U * 5, V * 2.2f, Seed + 31) + 0.25f * (Look.Rust - 0.5f)) * Look.Rust;
		// Water has run down the wall. Where it is still wet it shines.
		const float Wet = FMath::SmoothStep(0.52f, 0.66f, Cloud(U * 22, V * 0.9f, Seed + 63));
		float Seam = 0;
		P.Colour = Cell >= Ledge ? Look.Trim : Look.Wall;
		P.Metal = 0.25f;
		switch (Cell)
		{
		case Ledge: Seam = Line(U, 0.125f, 0.006f); P.Metal = 0.7f; break;
		case Rail: Seam = Line(U + V, 0.0625f, 0.012f); P.Metal = 0.8f; break;
		case Pipe: Seam = Line(V, 0.25f, 0.02f); P.Metal = 0.85f; break;
		case Roof: Seam = FMath::Max(Line(U, 0.2f, 0.008f), Line(V, 0.2f, 0.008f)); break;
		default:
			Seam = FMath::Max(Line(U, Cell % 2 ? 0.5f : 0.25f, 0.007f), Line(V, Cell % 3 ? 0.333f : 0.5f, 0.007f));
			// Bolts beside the seams
			Seam = FMath::Max(Seam, 1 - FMath::SmoothStep(0.004f, 0.009f, FVector2f(FMath::Frac(U * 8 + 0.5f) / 8 - 0.0625f, FMath::Frac(V * 8 + 0.5f) / 8 - 0.0625f).Size()));
			break;
		}
		const float Fine = Grain(X, Y, Seed + 7);
		P.Colour = FMath::Lerp(P.Colour * (0.55f + 0.7f * Mottle), FLinearColor(0.16f, 0.055f, 0.02f), Rust) * (0.92f + 0.16f * Fine) * (1 - 0.6f * Seam);
		P.Colour = P.Colour * (1 - 0.45f * Wet);
		P.Rough = FMath::Lerp(FMath::Clamp(0.5f + 0.35f * Mottle + 0.2f * Rust + 0.08f * Fine, 0.f, 1.f), 0.06f, Wet);
		P.Metal *= 1 - Rust;
		P.Height = 0.5f * Mottle + 0.35f * Rust + 0.04f * Fine - 1.2f * Seam;
		return P;
	}

	inline UTexture2D* SaveTexture(const FString& Path, int32 Size, const TArray<FColor>& Pixels, TextureCompressionSettings Compression, bool bSRGB)
	{
		UTexture2D* Texture = NewAsset<UTexture2D>(Path);
		Texture->PreEditChange(nullptr);
		Texture->Source.Init(Size, Size, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Pixels.GetData()));
		Texture->CompressionSettings = Compression;
		Texture->SRGB = bSRGB;
		Texture->LODGroup = Compression == TC_Normalmap ? TEXTUREGROUP_WorldNormalMap : TEXTUREGROUP_World;
		Texture->PostEditChange();
		ContentHash = FCrc::MemCrc32(Pixels.GetData(), Pixels.NumBytes(), ContentHash);
		return Texture;
	}

	struct FTextures
	{
		UTexture2D* Colour;
		UTexture2D* Normal;
		UTexture2D* Surface; // Red is roughness, green is metal, blue is glow
	};

	// Draw gives one pixel from its place, both in pixels and from 0 to 1.
	inline FTextures MakeTextures(const TCHAR* Folder, const FString& Name, int32 Size, TFunctionRef<FPixel(int32, int32)> Draw)
	{
		TArray<FColor> Colour, Normal, Surface;
		TArray<float> Height;
		const int32 Count = Size * Size;
		Colour.SetNumUninitialized(Count);
		Normal.SetNumUninitialized(Count);
		Surface.SetNumUninitialized(Count);
		Height.SetNumUninitialized(Count);
		const auto Byte = [](float Value) { return uint8(FMath::Clamp(FMath::RoundToInt32(Value * 255), 0, 255)); };
		ParallelFor(Size, [&](int32 Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const FPixel P = Draw(X, Y);
				const int32 I = Y * Size + X;
				Colour[I] = P.Colour.GetClamped().ToFColor(true);
				Surface[I] = FColor(Byte(P.Rough), Byte(P.Metal), Byte(P.Glow));
				Height[I] = P.Height;
			}
		});
		ParallelFor(Size, [&](int32 Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const auto At = [&](int32 AX, int32 AY) { return Height[((AY + Size) % Size) * Size + (AX + Size) % Size]; };
				const FVector3f N = FVector3f(At(X - 1, Y) - At(X + 1, Y), At(X, Y - 1) - At(X, Y + 1), 0.9f).GetSafeNormal();
				Normal[Y * Size + X] = FColor(Byte(N.X / 2 + 0.5f), Byte(N.Y / 2 + 0.5f), Byte(N.Z / 2 + 0.5f));
			}
		});
		return {SaveTexture(AssetPath(Folder, TEXT("T_") + Name + TEXT("_C")), Size, Colour, TC_BC7, true),
			SaveTexture(AssetPath(Folder, TEXT("T_") + Name + TEXT("_N")), Size, Normal, TC_Normalmap, false),
			SaveTexture(AssetPath(Folder, TEXT("T_") + Name + TEXT("_S")), Size, Surface, TC_BC7, false)};
	}

	inline FTextures MakeTowerTextures(const FString& Name, int32 Size, uint32 Seed, const FLook& Look)
	{
		const int32 Cell = Size / 4;
		return MakeTextures(TEXT("Towers"), Name, Size, [&, Cell](int32 X, int32 Y)
		{
			const int32 Which = FMath::Min(Y / Cell, 3) * 4 + FMath::Min(X / Cell, 3);
			const float U = (X % Cell + 0.5f) / Cell;
			const float V = (Y % Cell + 0.5f) / Cell;
			return Which < Panel0 ? WindowPixel(U, V, Which < Dark0, Mix(Seed + Which), Look) : WallPixel(U, V, Which, X, Y, Mix(Seed + Which), Look);
		});
	}

	// The simple towers have windows painted on: 16 across and 8 up.
	constexpr int32 SimpleAcross = 16;
	constexpr int32 SimpleUp = 8;

	inline FTextures MakeSimpleTextures(const FString& Name, uint32 Seed, const FLook& Look)
	{
		constexpr int32 Size = 512;
		return MakeTextures(TEXT("Simple"), Name, Size, [&](int32 X, int32 Y)
		{
			const float U = float(X) * SimpleAcross / Size;
			const float V = float(Y) * SimpleUp / Size;
			const float InU = FMath::Frac(U);
			const float InV = FMath::Frac(V);
			if (InU > 0.2f && InU < 0.8f && InV > 0.22f && InV < 0.78f)
			{
				const uint32 Window = Mix(Seed + int32(V) * SimpleAcross + int32(U));
				return WindowPixel((InU - 0.2f) / 0.6f, (InV - 0.22f) / 0.56f, Window % 1000 < Look.LitShare * 1000, Window, Look);
			}
			return WallPixel(float(X) / Size, float(Y) / Size, Panel0, X, Y, Seed, Look);
		});
	}

	// ---- Materials ----

	template <typename T>
	inline T* Node(UMaterial* Material)
	{
		return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Material, T::StaticClass()));
	}

	inline void Join(UMaterialExpression* From, const TCHAR* Output, UMaterialExpression* To, const TCHAR* Input)
	{
		verifyf(UMaterialEditingLibrary::ConnectMaterialExpressions(From, Output, To, Input), TEXT("Cannot connect %s to %s"), *From->GetName(), *To->GetName());
	}

	inline void Join(UMaterialExpression* From, const TCHAR* Output, EMaterialProperty Property)
	{
		verifyf(UMaterialEditingLibrary::ConnectMaterialProperty(From, Output, Property), TEXT("Cannot connect %s"), *From->GetName());
	}

	inline UMaterialExpressionScalarParameter* Number(UMaterial* Material, const TCHAR* Name, float Default)
	{
		auto* Result = Node<UMaterialExpressionScalarParameter>(Material);
		Result->ParameterName = Name;
		Result->DefaultValue = Default;
		return Result;
	}

	inline UMaterialExpressionVectorParameter* Vector(UMaterial* Material, const TCHAR* Name, FLinearColor Default)
	{
		auto* Result = Node<UMaterialExpressionVectorParameter>(Material);
		Result->ParameterName = Name;
		Result->DefaultValue = Default;
		return Result;
	}

	inline UMaterialExpression* Times(UMaterial* Material, UMaterialExpression* A, const TCHAR* OutA, UMaterialExpression* B, const TCHAR* OutB)
	{
		auto* Result = Node<UMaterialExpressionMultiply>(Material);
		Join(A, OutA, Result, TEXT("A"));
		Join(B, OutB, Result, TEXT("B"));
		return Result;
	}

	inline UMaterialExpression* Blend(UMaterial* Material, UMaterialExpression* A, const TCHAR* OutA, float B, UMaterialExpression* Alpha)
	{
		auto* Result = Node<UMaterialExpressionLinearInterpolate>(Material);
		Join(A, OutA, Result, TEXT("A"));
		Result->ConstB = B;
		Join(Alpha, TEXT(""), Result, TEXT("Alpha"));
		return Result;
	}

	struct FFrom
	{
		const TCHAR* Name;
		UMaterialExpression* Node;
	};

	// Shader code with named inputs.
	inline UMaterialExpressionCustom* Code(UMaterial* M, ECustomMaterialOutputType Type, const FString& Text, std::initializer_list<FFrom> Inputs)
	{
		auto* Result = Node<UMaterialExpressionCustom>(M);
		Result->Code = Text;
		Result->OutputType = Type;
		Result->Inputs.Reset();
		for (const FFrom& From : Inputs)
		{
			FCustomInput& Input = Result->Inputs.AddDefaulted_GetRef();
			Input.InputName = From.Name;
			Input.Input.Connect(0, From.Node);
		}
		Result->RebuildOutputs();
		return Result;
	}

	// A number that each instance of a mesh has for itself.
	inline UMaterialExpression* Own(UMaterial* M, int32 Index, float Default = 0)
	{
		auto* Result = Node<UMaterialExpressionPerInstanceCustomData>(M);
		Result->DataIndex = Index;
		Result->ConstDefaultValue = Default;
		return Result;
	}

	inline void Finish(UMaterial* Material)
	{
		UMaterialEditingLibrary::SetBaseMaterialUsage(Material, MATUSAGE_Nanite);
		UMaterialEditingLibrary::SetBaseMaterialUsage(Material, MATUSAGE_InstancedStaticMeshes);
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}

	// A number that the game can change for every material that uses it.
	inline UMaterialExpression* Shared(UMaterial* M, UMaterialParameterCollection* From, const TCHAR* Name)
	{
		auto* Result = Node<UMaterialExpressionCollectionParameter>(M);
		Result->Collection = From;
		Result->ParameterName = Name;
		Result->ParameterId = From->GetParameterId(Name);
		return Result;
	}

	// Towers and the ground: textures, glowing windows, and flat tops that hold rain.
	// Light gives the pipes, ledges and railings a little light of their own: see trim_light in scene.json.
	inline UMaterial* MakeCityMaterial(const FTextures& Default, UMaterialParameterCollection* Light)
	{
		UMaterial* M = NewAsset<UMaterial>(AssetPath(TEXT("Materials"), TEXT("M_City")));
		const auto Sample = [&](const TCHAR* Name, UTexture2D* Texture, EMaterialSamplerType Type)
		{
			auto* Result = Node<UMaterialExpressionTextureSampleParameter2D>(M);
			Result->ParameterName = Name;
			Result->Texture = Texture;
			Result->SamplerType = Type;
			return Result;
		};
		auto* Colour = Sample(TEXT("Colour"), Default.Colour, SAMPLERTYPE_Color);
		auto* Normal = Sample(TEXT("Normal"), Default.Normal, SAMPLERTYPE_Normal);
		auto* Surface = Sample(TEXT("Surface"), Default.Surface, SAMPLERTYPE_LinearColor);

		auto* Up = Node<UMaterialExpressionComponentMask>(M);
		Up->R = Up->G = Up->A = false;
		Up->B = true;
		Join(Node<UMaterialExpressionPixelNormalWS>(M), TEXT(""), Up, TEXT(""));
		auto* Facing = Node<UMaterialExpressionSaturate>(M);
		Join(Up, TEXT(""), Facing, TEXT(""));
		auto* Wet = Times(M, Facing, TEXT(""), Number(M, TEXT("Rain"), 0.9f), TEXT(""));

		Join(Blend(M, Colour, TEXT("RGB"), 0.02f, Wet), TEXT(""), MP_BaseColor);
		Join(Blend(M, Surface, TEXT("R"), 0.05f, Wet), TEXT(""), MP_Roughness);
		Join(Surface, TEXT("G"), MP_Metallic);
		Join(Normal, TEXT("RGB"), MP_Normal);
		auto* Windows = Times(M, Times(M, Colour, TEXT("RGB"), Surface, TEXT("B")), TEXT(""), Number(M, TEXT("Glow"), 6), TEXT(""));
		auto* TrimLight = Shared(M, Light, TEXT("TrimLight"));
		// The lowest row of the texture holds the trim. Trim is 0 where the texture is not such a set of
		// pictures, 1 for the towers, and 2 to light walls a little as well. The light comes from the city
		// below, so that every shape has a bright and a dark side. Wall lamps stand here and there and light
		// a pool of wall above them, so that a tower is more than a dark shape with windows.
		const FString Lamps = TEXT(R"(
float3 N = normalize(Normal);
float Below = 0.3 + 0.9 * saturate(0.4 - 0.7 * N.z) + 0.25 * abs(N.x);
float Row = step(0.75, frac(UV.y));
float3 Out = Windows + Colour * TrimLight * Below * (Trim > 1.5 ? 1.0 * Row + 0.22 : saturate(Trim) * Row);

float3 P = Place / 100;
float2 At = float2(abs(N.x) > abs(N.y) ? P.y : P.x, P.z) / float2(15, 31.5);
float2 Cell = floor(At);
float2 In = (At - Cell) * float2(15, 31.5);
float Chance = frac(sin(dot(Cell, float2(12.9898, 78.233)) + (abs(N.x) > abs(N.y) ? 3.1 : 0)) * 43758.5453);
float Wide = 1.6 + 0.35 * In.y;
float Pool = exp(-In.y / 8 - pow((In.x - 7.5) / Wide, 2)) * step(Chance, 0.36) * step(abs(N.z), 0.9) * saturate(In.y);
float3 Lamp = Chance < 0.22 ? float3(1, 0.6, 0.3) : Chance < 0.32 ? float3(0.45, 0.8, 1) : float3(1, 0.35, 0.6);
return Out + (Colour + 0.02) * Lamp * Pool * Below * WallLamps * (Trim > 1.5 ? 0.25 : saturate(Trim)); // The added detail is much paler than the towers
)");
		Join(Code(M, CMOT_Float3, Lamps,
			{{TEXT("Windows"), Windows}, {TEXT("Colour"), Colour}, {TEXT("TrimLight"), TrimLight}, {TEXT("WallLamps"), Shared(M, Light, TEXT("WallLamps"))}, {TEXT("Trim"), Number(M, TEXT("Trim"), 0)},
			{TEXT("Normal"), Node<UMaterialExpressionPixelNormalWS>(M)}, {TEXT("Place"), Node<UMaterialExpressionWorldPosition>(M)}, {TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}}), TEXT(""), MP_EmissiveColor);
		Finish(M);
		return M;
	}

	// Three numbers that the game can change for every tower and every vehicle at once. 0 until it does.
	inline UMaterialParameterCollection* MakeLight()
	{
		auto* Light = NewAsset<UMaterialParameterCollection>(LightPath());
		for (const TCHAR* Name : {TEXT("TrimLight"), TEXT("VehicleLight"), TEXT("WallLamps")})
		{
			FCollectionScalarParameter Part;
			Part.ParameterName = Name;
			Part.DefaultValue = 0;
			Part.Id = FGuid(0x43616254, 0x72696d4c, 0x69676874, Light->ScalarParameters.Num() + 1); // Always the same, so that every run makes the same set
			Light->ScalarParameters.Add(Part);
		}
		Light->PostEditChange();
		return Light;
	}

	// Every part of a vehicle: its own colour, times what is painted on the corners of the model. Where
	// Painted is 1, each vehicle can have its own paint: see PaintData.
	inline UMaterial* MakeVehicleMaterial(UMaterialParameterCollection* Light)
	{
		UMaterial* M = NewAsset<UMaterial>(AssetPath(TEXT("Materials"), TEXT("M_Vehicle")));
		auto* Colour = Code(M, CMOT_Float3, TEXT("return lerp(Colour.rgb * Corner.rgb, float3(R, G, B), Part * Painted);"),
			{{TEXT("Colour"), Vector(M, TEXT("Colour"), FLinearColor(0.5f, 0.5f, 0.5f))}, {TEXT("Corner"), Node<UMaterialExpressionVertexColor>(M)},
			{TEXT("R"), Own(M, 0)}, {TEXT("G"), Own(M, 1)}, {TEXT("B"), Own(M, 2)}, {TEXT("Part"), Own(M, 3)}, {TEXT("Painted"), Number(M, TEXT("Painted"), 0)}});
		Join(Colour, TEXT(""), MP_BaseColor);
		Join(Number(M, TEXT("Rough"), 0.25f), TEXT(""), MP_Roughness);
		Join(Number(M, TEXT("Metal"), 0), TEXT(""), MP_Metallic);
		// A little light of its own, so that a vehicle is not only a black shape against the city
		Join(Code(M, CMOT_Float3, TEXT("return Glow.rgb + Colour * Light;"), {{TEXT("Glow"), Vector(M, TEXT("Glow"), FLinearColor::Black)}, {TEXT("Colour"), Colour}, {TEXT("Light"), Shared(M, Light, TEXT("VehicleLight"))}}), TEXT(""), MP_EmissiveColor);
		Finish(M);
		return M;
	}

	struct FFinish
	{
		FLinearColor Colour = FLinearColor::White;
		FLinearColor Glow = FLinearColor::Black;
		double Rough = 0.5;
		double Metal = 0;
		bool bPainted = false;
	};

	// Cars, signs and lamps: one colour each.
	inline UMaterial* MakePlainMaterial()
	{
		UMaterial* M = NewAsset<UMaterial>(AssetPath(TEXT("Materials"), TEXT("M_Plain")));
		auto* Colour = Vector(M, TEXT("Colour"), FLinearColor(0.5f, 0.5f, 0.5f));
		Join(Colour, TEXT("RGB"), MP_BaseColor);
		Join(Number(M, TEXT("Rough"), 0.25f), TEXT(""), MP_Roughness);
		Join(Number(M, TEXT("Metal"), 0), TEXT(""), MP_Metallic);
		Join(Times(M, Colour, TEXT("RGB"), Number(M, TEXT("Glow"), 0), TEXT("")), TEXT(""), MP_EmissiveColor);
		Finish(M);
		return M;
	}

	inline UMaterialInstanceConstant* Instance(const FString& Path, UMaterial* Parent)
	{
		auto* Result = NewAsset<UMaterialInstanceConstant>(Path);
		UMaterialEditingLibrary::SetMaterialInstanceParent(Result, Parent);
		return Result;
	}

	inline UMaterialInstanceConstant* VehicleInstance(const FString& Path, UMaterial* Parent, const FFinish& F)
	{
		auto* Result = Instance(Path, Parent);
		UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Result, TEXT("Colour"), F.Colour);
		UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Result, TEXT("Glow"), F.Glow);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Rough"), float(F.Rough));
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Metal"), float(F.Metal));
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Painted"), F.bPainted ? 1 : 0);
		UMaterialEditingLibrary::UpdateMaterialInstance(Result);
		return Result;
	}

	inline UMaterialInstanceConstant* TexturedInstance(const FString& Path, UMaterial* Parent, const FTextures& T, float Glow, float Trim = 0)
	{
		auto* Result = Instance(Path, Parent);
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Result, TEXT("Colour"), T.Colour);
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Result, TEXT("Normal"), T.Normal);
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Result, TEXT("Surface"), T.Surface);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Glow"), Glow);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Trim"), Trim);
		UMaterialEditingLibrary::UpdateMaterialInstance(Result);
		return Result;
	}

	inline UMaterialInstanceConstant* PlainInstance(const FString& Path, UMaterial* Parent, FLinearColor Colour, float Rough, float Metal, float Glow)
	{
		auto* Result = Instance(Path, Parent);
		UMaterialEditingLibrary::SetMaterialInstanceVectorParameterValue(Result, TEXT("Colour"), Colour);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Rough"), Rough);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Metal"), Metal);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Glow"), Glow);
		UMaterialEditingLibrary::UpdateMaterialInstance(Result);
		return Result;
	}

	// ---- Meshes ----

	// One upright side of a box, or any flat frame: Right and Up lie in it and Out points away.
	struct FFace
	{
		FVector Origin;
		FVector Right;
		FVector Up;
		FVector Out;

		FVector At(double U, double V, double Depth) const { return Origin + Right * U + Up * V + Out * Depth; }
	};

	class FMeshMaker
	{
	public:
		FMeshMaker() : Attributes(Description)
		{
			Attributes.Register();
		}

		FVector Stretch = FVector::OneVector; // For everything that is added after this is set

		int32 Triangles() const { return Description.Triangles().Num(); }

		void UseSlot(UMaterialInterface* Material)
		{
			int32 Slot = Materials.IndexOfByKey(Material);
			if (Slot == INDEX_NONE)
			{
				Slot = Materials.Add(Material);
				Groups.Add(Description.CreatePolygonGroup());
				Attributes.GetPolygonGroupMaterialSlotNames()[Groups.Last()] = SlotName(Slot);
			}
			Group = Groups[Slot];
		}

		// Corners go round the edge, in metres. The order does not matter, because Normals decide which
		// side is the front.
		void Quad(const FVector (&Points)[4], const FVector (&Outs)[4], const FVector2f (&UVs)[4])
		{
			FVector Corners[4], Normals[4];
			for (int32 I = 0; I < 4; ++I)
			{
				Corners[I] = Points[I] * Stretch;
				Normals[I] = Outs[I] / Stretch;
			}
			FVertexInstanceID Ids[4];
			const FVector Along = Corners[1] - Corners[0];
			const FVector2f AlongUV = UVs[1] - UVs[0];
			const FVector Other = Corners[3] - Corners[0];
			const FVector2f OtherUV = UVs[3] - UVs[0];
			const float Area = AlongUV.X * OtherUV.Y - AlongUV.Y * OtherUV.X;
			const float Sign = Area < 0 ? -1 : 1;
			const FVector DirectionU = (Along * OtherUV.Y - Other * AlongUV.Y) * Sign;
			const FVector DirectionV = (Other * AlongUV.X - Along * OtherUV.X) * Sign;
			for (int32 I = 0; I < 4; ++I)
			{
				const FVertexID Vertex = Description.CreateVertex();
				Attributes.GetVertexPositions()[Vertex] = FVector3f(Corners[I] * 100);
				Ids[I] = Description.CreateVertexInstance(Vertex);
				const FVector N = Normals[I].GetSafeNormal();
				FVector T = (DirectionU - N * DirectionU.Dot(N)).GetSafeNormal();
				if (T.IsZero())
				{
					T = N.Cross(FMath::Abs(N.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal();
				}
				Attributes.GetVertexInstanceNormals()[Ids[I]] = FVector3f(N);
				Attributes.GetVertexInstanceTangents()[Ids[I]] = FVector3f(T);
				Attributes.GetVertexInstanceBinormalSigns()[Ids[I]] = N.Cross(T).Dot(DirectionV) < 0 ? -1.f : 1.f;
				Attributes.GetVertexInstanceUVs().Set(Ids[I], 0, UVs[I]);
				Hash = FCrc::MemCrc32(&Corners[I], sizeof(FVector), Hash);
				Hash = FCrc::MemCrc32(&UVs[I], sizeof(FVector2f), Hash);
			}
			const bool bFlip = (Corners[2] - Corners[0]).Cross(Corners[1] - Corners[0]).Dot(Normals[0] + Normals[1] + Normals[2]) < 0;
			Triangle(Corners, Ids, 0, 1, 2, bFlip);
			Triangle(Corners, Ids, 0, 2, 3, bFlip);
		}

		// One material of a model from a file, moved up by Up. With bWords, what faces forwards or back
		// shows a whole picture, for a roof sign.
		void Model(const FGlbPart& Part, double Up, bool bWords)
		{
			FBox3f Box(Part.Positions);
			TArray<FVertexInstanceID> Ids;
			for (int32 I = 0; I < Part.Positions.Num(); ++I)
			{
				const FVector3f& P = Part.Positions[I];
				const FVector3f N = Part.Normals[I].GetSafeNormal(UE_SMALL_NUMBER, FVector3f::UpVector);
				const FVertexID Vertex = Description.CreateVertex();
				Attributes.GetVertexPositions()[Vertex] = (P + FVector3f(0, 0, float(Up))) * 100;
				const FVertexInstanceID Id = Ids.Add_GetRef(Description.CreateVertexInstance(Vertex));
				Attributes.GetVertexInstanceNormals()[Id] = N;
				Attributes.GetVertexInstanceTangents()[Id] = N.Cross(FMath::Abs(N.Z) < 0.9f ? FVector3f::UpVector : FVector3f::ForwardVector).GetSafeNormal();
				Attributes.GetVertexInstanceBinormalSigns()[Id] = 1;
				// Unreal stores this as it stores a picture, but the shader gets the stored number. So undo that first.
				Attributes.GetVertexInstanceColors()[Id] = FVector4f(FLinearColor(Part.Colours[I].ToFColor(false)));
				FVector2f UV(0, 0);
				if (bWords && FMath::Abs(N.X) > 0.7f)
				{
					UV = FVector2f(0.5f - FMath::Sign(N.X) * (P.Y - Box.GetCenter().Y) / Box.GetSize().Y, (Box.Max.Z - P.Z) / Box.GetSize().Z);
				}
				Attributes.GetVertexInstanceUVs().Set(Id, 0, UV);
			}
			Hash = FCrc::MemCrc32(Part.Positions.GetData(), int32(Part.Positions.NumBytes()), Hash);
			Hash = FCrc::MemCrc32(Part.Colours.GetData(), int32(Part.Colours.NumBytes()), Hash);
			for (int32 I = 0; I + 2 < Part.Triangles.Num(); I += 3)
			{
				const int32 A = Part.Triangles[I], B = Part.Triangles[I + 1], C = Part.Triangles[I + 2];
				if ((Part.Positions[B] - Part.Positions[A]).Cross(Part.Positions[C] - Part.Positions[A]).SizeSquared() > 1e-12f)
				{
					Description.CreateTriangle(Group, {Ids[A], Ids[B], Ids[C]});
				}
			}
		}

		// Flat, showing part of one of the 16 pictures.
		void Flat(const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Normal, int32 Cell, FBox2f Part = FBox2f(FVector2f(0, 0), FVector2f(1, 1)))
		{
			// Stay a little inside the picture, so that its neighbours do not show from far away.
			const auto UV = [&](float U, float V)
			{
				return FVector2f((Cell % 4 + 0.02f + 0.96f * U) / 4, (Cell / 4 + 0.02f + 0.96f * V) / 4);
			};
			Quad({A, B, C, D}, {Normal, Normal, Normal, Normal},
				{UV(Part.Min.X, Part.Max.Y), UV(Part.Max.X, Part.Max.Y), UV(Part.Max.X, Part.Min.Y), UV(Part.Min.X, Part.Min.Y)});
		}

		void Panel(const FFace& F, double U0, double V0, double U1, double V1, double Depth, int32 Cell, FBox2f Part = FBox2f(FVector2f(0, 0), FVector2f(1, 1)))
		{
			Flat(F.At(U0, V0, Depth), F.At(U1, V0, Depth), F.At(U1, V1, Depth), F.At(U0, V1, Depth), F.Out, Cell, Part);
		}

		// A box standing on a face, without its hidden back.
		void Block(const FFace& F, double U0, double V0, double U1, double V1, double D0, double D1, int32 Cell)
		{
			Panel(F, U0, V0, U1, V1, D1, Cell);
			Flat(F.At(U0, V1, D0), F.At(U1, V1, D0), F.At(U1, V1, D1), F.At(U0, V1, D1), F.Up, Cell);
			Flat(F.At(U0, V0, D0), F.At(U1, V0, D0), F.At(U1, V0, D1), F.At(U0, V0, D1), -F.Up, Cell);
			Flat(F.At(U0, V0, D0), F.At(U0, V0, D1), F.At(U0, V1, D1), F.At(U0, V1, D0), -F.Right, Cell);
			Flat(F.At(U1, V0, D0), F.At(U1, V0, D1), F.At(U1, V1, D1), F.At(U1, V1, D0), F.Right, Cell);
		}

		// An upright pipe.
		void Tube(const FFace& F, double U, double V0, double V1, double Depth, double Radius)
		{
			constexpr int32 Sides = 10;
			for (int32 I = 0; I < Sides; ++I)
			{
				const auto Ring = [&](int32 Step)
				{
					const double Angle = UE_DOUBLE_TWO_PI * Step / Sides;
					return F.Right * FMath::Cos(Angle) + F.Out * FMath::Sin(Angle);
				};
				const FVector A = Ring(I);
				const FVector B = Ring(I + 1);
				const FVector Low = F.At(U, V0, Depth);
				const FVector High = F.At(U, V1, Depth);
				const float U0 = (Pipe % 4 + 0.1f + 0.8f * I / Sides) / 4;
				const float U1 = (Pipe % 4 + 0.1f + 0.8f * (I + 1) / Sides) / 4;
				const float Top = (Pipe / 4 + 0.05f) / 4.f;
				const float Bottom = (Pipe / 4 + 0.95f) / 4.f;
				Quad({Low + A * Radius, Low + B * Radius, High + B * Radius, High + A * Radius}, {A, B, B, A},
					{FVector2f(U0, Bottom), FVector2f(U1, Bottom), FVector2f(U1, Top), FVector2f(U0, Top)});
			}
		}

		// A smooth rounded shape. Lower Square values are more like a box.
		void Pebble(const FVector& Centre, const FVector& Radius, double Square, int32 Around, int32 Up)
		{
			const auto Bent = [](double Value, double Power) { return FMath::Sign(Value) * FMath::Pow(FMath::Abs(Value), Power); };
			const auto Direction = [&](int32 I, int32 J, double Power)
			{
				const double A = UE_DOUBLE_TWO_PI * I / Around;
				const double B = UE_DOUBLE_PI * (double(J) / Up - 0.5);
				return FVector(Bent(FMath::Cos(B), Power) * Bent(FMath::Cos(A), Power), Bent(FMath::Cos(B), Power) * Bent(FMath::Sin(A), Power), Bent(FMath::Sin(B), Power));
			};
			for (int32 I = 0; I < Around; ++I)
			{
				for (int32 J = 0; J < Up; ++J)
				{
					const int32 Steps[4][2] = {{I, J}, {I + 1, J}, {I + 1, J + 1}, {I, J + 1}};
					FVector Corners[4];
					FVector Normals[4];
					FVector2f UVs[4];
					for (int32 K = 0; K < 4; ++K)
					{
						Corners[K] = Centre + Radius * Direction(Steps[K][0], Steps[K][1], Square);
						Normals[K] = Direction(Steps[K][0], Steps[K][1], 2 - Square) / Radius;
						UVs[K] = FVector2f(float(Steps[K][0]) / Around, 1 - float(Steps[K][1]) / Up);
					}
					Quad(Corners, Normals, UVs);
				}
			}
		}

		UStaticMesh* Finish(const FString& Path, bool bNanite = true)
		{
			UStaticMesh* Mesh = NewAsset<UStaticMesh>(Path);
			TArray<FStaticMaterial> Slots;
			for (int32 I = 0; I < Materials.Num(); ++I)
			{
				Slots.Add(FStaticMaterial(Materials[I], SlotName(I), SlotName(I)));
			}
			Mesh->SetStaticMaterials(Slots);
			FStaticMeshSourceModel& Model = Mesh->AddSourceModel();
			Model.BuildSettings.bRecomputeNormals = false;
			Model.BuildSettings.bRecomputeTangents = false;
			Model.BuildSettings.bGenerateLightmapUVs = false;
			Model.BuildSettings.bRemoveDegenerates = true;
			FMeshNaniteSettings Nanite = Mesh->GetNaniteSettings();
			Nanite.bEnabled = bNanite;
			Mesh->SetNaniteSettings(Nanite);
			Mesh->CreateMeshDescription(0, MoveTemp(Description));
			Mesh->CommitMeshDescription(0);
			Mesh->SetLightingGuid();
			Mesh->CreateBodySetup();
			Mesh->GetBodySetup()->DefaultInstance.SetCollisionProfileName(TEXT("NoCollision"));
			Mesh->GetBodySetup()->bNeverNeedsCookedCollisionData = true;
			Mesh->PostEditChange();
			ContentHash = HashCombine(ContentHash, Hash);
			return Mesh;
		}

	private:
		static FName SlotName(int32 Slot) { return *FString::Printf(TEXT("Slot%d"), Slot); }

		void Triangle(const FVector (&Corners)[4], const FVertexInstanceID (&Ids)[4], int32 A, int32 B, int32 C, bool bFlip)
		{
			if ((Corners[B] - Corners[A]).Cross(Corners[C] - Corners[A]).SizeSquared() > 1e-12)
			{
				Description.CreateTriangle(Group, {Ids[A], Ids[bFlip ? C : B], Ids[bFlip ? B : C]});
			}
		}

		FMeshDescription Description;
		FStaticMeshAttributes Attributes;
		TArray<UMaterialInterface*> Materials;
		TArray<FPolygonGroupID> Groups;
		FPolygonGroupID Group = INDEX_NONE;
		uint32 Hash = 0;
	};
}

#endif
