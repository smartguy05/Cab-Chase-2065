#include "CabGenerateCommandlet.h"

#if !WITH_EDITOR

int32 UCabGenerateCommandlet::Main(const FString&) { return 1; }

#else

#include "AssetCompilingManager.h"
#include "Async/ParallelFor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionSaturate.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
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

DEFINE_LOG_CATEGORY_STATIC(LogCabGenerate, Log, All);

namespace
{
	using namespace CabTest;

	// The content of everything made, as one number. Two runs must give the same one.
	uint32 ContentHash = 0;

	// ---- Saving ----

	template <typename T>
	T* NewAsset(const FString& Path)
	{
		UPackage* Package = CreatePackage(*FPackageName::ObjectPathToPackageName(Path));
		return NewObject<T>(Package, *FPackageName::ObjectPathToObjectName(Path), RF_Public | RF_Standalone);
	}

	bool Save(UObject* Asset)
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

	uint32 Mix(uint32 X)
	{
		X ^= X >> 16; X *= 0x7feb352du;
		X ^= X >> 15; X *= 0x846ca68bu;
		return X ^ (X >> 16);
	}

	float Grain(int32 X, int32 Y, uint32 Seed) { return Mix(uint32(X) * 73856093u ^ uint32(Y) * 19349663u ^ Seed) / 4294967296.0f; }

	float Smooth(float X, float Y, uint32 Seed)
	{
		const int32 IX = FMath::FloorToInt32(X);
		const int32 IY = FMath::FloorToInt32(Y);
		const float FX = FMath::SmoothStep(0.f, 1.f, X - IX);
		const float FY = FMath::SmoothStep(0.f, 1.f, Y - IY);
		return FMath::Lerp(FMath::Lerp(Grain(IX, IY, Seed), Grain(IX + 1, IY, Seed), FX), FMath::Lerp(Grain(IX, IY + 1, Seed), Grain(IX + 1, IY + 1, Seed), FX), FY);
	}

	float Cloud(float X, float Y, uint32 Seed)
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
	FLook LookFor(int32 Asset, int32 Layer, int32 Layers, FRandomStream& Random)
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

	float Line(float Value, float Every, float Width)
	{
		const float Away = FMath::Abs(FMath::Frac(Value / Every + 0.5f) - 0.5f) * Every;
		return 1 - FMath::SmoothStep(Width * 0.5f, Width, Away);
	}

	FPixel WindowPixel(float U, float V, bool bLit, uint32 Seed, const FLook& Look)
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

	FPixel WallPixel(float U, float V, int32 Cell, int32 X, int32 Y, uint32 Seed, const FLook& Look)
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

	UTexture2D* SaveTexture(const FString& Path, int32 Size, const TArray<FColor>& Pixels, TextureCompressionSettings Compression, bool bSRGB)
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
	FTextures MakeTextures(const TCHAR* Folder, const FString& Name, int32 Size, TFunctionRef<FPixel(int32, int32)> Draw)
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

	FTextures MakeTowerTextures(const FString& Name, int32 Size, uint32 Seed, const FLook& Look)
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

	FTextures MakeSimpleTextures(const FString& Name, uint32 Seed, const FLook& Look)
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
	T* Node(UMaterial* Material)
	{
		return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Material, T::StaticClass()));
	}

	void Join(UMaterialExpression* From, const TCHAR* Output, UMaterialExpression* To, const TCHAR* Input)
	{
		verifyf(UMaterialEditingLibrary::ConnectMaterialExpressions(From, Output, To, Input), TEXT("Cannot connect %s to %s"), *From->GetName(), *To->GetName());
	}

	void Join(UMaterialExpression* From, const TCHAR* Output, EMaterialProperty Property)
	{
		verifyf(UMaterialEditingLibrary::ConnectMaterialProperty(From, Output, Property), TEXT("Cannot connect %s"), *From->GetName());
	}

	UMaterialExpressionScalarParameter* Number(UMaterial* Material, const TCHAR* Name, float Default)
	{
		auto* Result = Node<UMaterialExpressionScalarParameter>(Material);
		Result->ParameterName = Name;
		Result->DefaultValue = Default;
		return Result;
	}

	UMaterialExpressionVectorParameter* Vector(UMaterial* Material, const TCHAR* Name, FLinearColor Default)
	{
		auto* Result = Node<UMaterialExpressionVectorParameter>(Material);
		Result->ParameterName = Name;
		Result->DefaultValue = Default;
		return Result;
	}

	UMaterialExpression* Times(UMaterial* Material, UMaterialExpression* A, const TCHAR* OutA, UMaterialExpression* B, const TCHAR* OutB)
	{
		auto* Result = Node<UMaterialExpressionMultiply>(Material);
		Join(A, OutA, Result, TEXT("A"));
		Join(B, OutB, Result, TEXT("B"));
		return Result;
	}

	UMaterialExpression* Blend(UMaterial* Material, UMaterialExpression* A, const TCHAR* OutA, float B, UMaterialExpression* Alpha)
	{
		auto* Result = Node<UMaterialExpressionLinearInterpolate>(Material);
		Join(A, OutA, Result, TEXT("A"));
		Result->ConstB = B;
		Join(Alpha, TEXT(""), Result, TEXT("Alpha"));
		return Result;
	}

	void Finish(UMaterial* Material)
	{
		UMaterialEditingLibrary::SetBaseMaterialUsage(Material, MATUSAGE_Nanite);
		UMaterialEditingLibrary::SetBaseMaterialUsage(Material, MATUSAGE_InstancedStaticMeshes);
		UMaterialEditingLibrary::RecompileMaterial(Material);
	}

	// Towers and the ground: textures, glowing windows, and flat tops that hold rain.
	UMaterial* MakeCityMaterial(const FTextures& Default)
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
		Join(Times(M, Times(M, Colour, TEXT("RGB"), Surface, TEXT("B")), TEXT(""), Number(M, TEXT("Glow"), 6), TEXT("")), TEXT(""), MP_EmissiveColor);
		Finish(M);
		return M;
	}

	// Cars, signs and lamps: one colour each.
	UMaterial* MakePlainMaterial()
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

	UMaterialInstanceConstant* Instance(const FString& Path, UMaterial* Parent)
	{
		auto* Result = NewAsset<UMaterialInstanceConstant>(Path);
		UMaterialEditingLibrary::SetMaterialInstanceParent(Result, Parent);
		return Result;
	}

	UMaterialInstanceConstant* TexturedInstance(const FString& Path, UMaterial* Parent, const FTextures& T, float Glow)
	{
		auto* Result = Instance(Path, Parent);
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Result, TEXT("Colour"), T.Colour);
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Result, TEXT("Normal"), T.Normal);
		UMaterialEditingLibrary::SetMaterialInstanceTextureParameterValue(Result, TEXT("Surface"), T.Surface);
		UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(Result, TEXT("Glow"), Glow);
		UMaterialEditingLibrary::UpdateMaterialInstance(Result);
		return Result;
	}

	UMaterialInstanceConstant* PlainInstance(const FString& Path, UMaterial* Parent, FLinearColor Colour, float Rough, float Metal, float Glow)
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
		void Quad(const FVector (&Corners)[4], const FVector (&Normals)[4], const FVector2f (&UVs)[4])
		{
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

		UStaticMesh* Finish(const FString& Path)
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
			Nanite.bEnabled = true;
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
		Mesh.UseSlot(M.Paint); // Slot 0, so that the game can change the colour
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
	FString Error;
	const FString File = FPaths::ProjectConfigDir() / TEXT("scene.json");
	if (!LoadSettings(File, Settings, Error) || !LoadSceneSettings(File, Scene, Error))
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
	FRandomStream Shared(Settings.Seed);
	const FLook Far = LookFor(0, Scene.TowerLayers / 2, Scene.TowerLayers, Shared);
	const FTextures FarTextures = KeepTextures(MakeSimpleTextures(TEXT("Outline"), Settings.Seed, Far));
	UMaterial* City = Keep(MakeCityMaterial(FarTextures));
	UMaterial* Plain = Keep(MakePlainMaterial());
	City->AddToRoot();
	Plain->AddToRoot();
	constexpr float WindowGlow = 5;
	Keep(MakeOutline(Keep(TexturedInstance(AssetPath(TEXT("Simple"), TEXT("MI_Outline")), City, FarTextures, WindowGlow))));
	Keep(PlainInstance(GroundPath(), Plain, FLinearColor(0.02f, 0.02f, 0.025f), 0.08f, 0, 0));

	const FLinearColor SignColours[] = {{1, 0.1f, 0.35f}, {0.05f, 0.7f, 1}, {1, 0.45f, 0.05f}, {0.2f, 1, 0.45f}, {0.6f, 0.2f, 1}};
	TArray<UMaterialInstanceConstant*> Signs;
	for (int32 I = 0; I < UE_ARRAY_COUNT(SignColours); ++I)
	{
		Signs.Add(Keep(PlainInstance(AssetPath(TEXT("Materials"), FString::Printf(TEXT("MI_Sign_%d"), I)), Plain, SignColours[I], 0.4f, 0, 14)));
		Signs.Last()->AddToRoot();
	}

	const FLinearColor Paints[PaintCount] = {{0.75f, 0.35f, 0.02f}, {0.03f, 0.12f, 0.35f}, {0.45f, 0.03f, 0.03f}, {0.35f, 0.38f, 0.4f}};
	FCarMaterials Car;
	const auto CarMaterial = [&](const TCHAR* Name, FLinearColor Colour, float Rough, float Metal, float Glow)
	{
		return Keep(PlainInstance(AssetPath(TEXT("Cars"), Name), Plain, Colour, Rough, Metal, Glow));
	};
	for (int32 I = PaintCount - 1; I >= 0; --I)
	{
		Car.Paint = CarMaterial(*FString::Printf(TEXT("MI_Paint_%d"), I), Paints[I], 0.18f, 0.4f, 0);
	}
	Car.Glass = CarMaterial(TEXT("MI_Glass"), FLinearColor(0.01f, 0.012f, 0.015f), 0.06f, 0, 0);
	Car.White = CarMaterial(TEXT("MI_LampWhite"), FLinearColor(1, 0.93f, 0.8f), 0.3f, 0, 60);
	Car.Red = CarMaterial(TEXT("MI_LampRed"), FLinearColor(1, 0.03f, 0.02f), 0.3f, 0, 40);
	Car.Lift = CarMaterial(TEXT("MI_Lift"), FLinearColor(0.1f, 0.6f, 1), 0.3f, 0, 25);
	Car.Roof = CarMaterial(TEXT("MI_RoofSign"), FLinearColor(1, 0.7f, 0.15f), 0.3f, 0, 15);
	Keep(MakeCab(CabPath(), Car, 6));
	Keep(MakeCab(SimpleCabPath(), Car, 1));
	SaveMade();

	for (int32 I = 0; I < Count && bGood; ++I)
	{
		FRandomStream Random(int32(Mix(uint32(Settings.Seed) + I * 7919)));
		const FLook Look = LookFor(I, I / Settings.TowerVariants, Scene.TowerLayers, Random);
		const FString Name = FString::Printf(TEXT("Tower_%02d"), I);
		const FString SimpleName = FString::Printf(TEXT("Simple_%02d"), I);
		UMaterialInterface* Sign = Signs[Random.RandHelper(Signs.Num())];
		const FTextures Textures = KeepTextures(MakeTowerTextures(Name, Scene.TexturePixels, Mix(Settings.Seed + I), Look));
		const FTextures SimpleTextures = KeepTextures(MakeSimpleTextures(SimpleName, Mix(Settings.Seed + I), Look));
		Keep(MakeTower(TowerPath(I), Random, Look, Keep(TexturedInstance(AssetPath(TEXT("Towers"), TEXT("MI_") + Name), City, Textures, WindowGlow)), Sign));
		Keep(MakeSimple(SimplePath(I), Random, Keep(TexturedInstance(AssetPath(TEXT("Simple"), TEXT("MI_") + SimpleName), City, SimpleTextures, WindowGlow)), Sign));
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
