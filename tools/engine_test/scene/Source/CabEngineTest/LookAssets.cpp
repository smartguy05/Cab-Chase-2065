#include "LookAssets.h"

#if WITH_EDITOR

#include "DressRules.h"
#include "Engine/Texture2DArray.h"
#include "GenerateTools.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/MaterialExpressionCameraVectorWS.h"
#include "Materials/MaterialExpressionDepthFade.h"
#include "Materials/MaterialExpressionPixelDepth.h"
#include "Materials/MaterialExpressionTextureObject.h"
#include "VehicleRules.h"

THIRD_PARTY_INCLUDES_START
#include <ft2build.h>
#include FT_FREETYPE_H
THIRD_PARTY_INCLUDES_END

using namespace CabGenerate;

namespace
{
	// ---- Words ----
	// Business names and slogans are from content/billboards.json, content/script/radio.csv and
	// content/radio.json, and the districts are from content/map/districts.json. The words
	// are kept apart from the pictures, as distances to the edge of each letter, so they stay sharp.

	const TCHAR* const Names[PictureCount] = {
		TEXT("ASCENDANT LIFT"), TEXT("HALO HEIGHTS HOMES"), TEXT("GLEAM"), TEXT("LATHER AND LIGHT"), TEXT("SOFT LANDING INSURANCE"),
		TEXT("UPWARD ACADEMY"), TEXT("UNCLE BAO'S NOODLES"), TEXT("LAST CALL CABS"), TEXT("AIRSPACE CONSTABULARY"),
		TEXT("KRILL! KRILL! KRILL!"), TEXT("GENTLY USED LIMBS"), TEXT("SECOND SKY"), TEXT("BIG DROP LOTTO"), TEXT("MADAME STATIC"), TEXT("WINDUP AND SONS PETS"),
	};
	const TCHAR* const Slogans[PictureCount] = {
		TEXT("Holding you up since 2078. Go on. Look down. That's us."),
		TEXT("Sunlight. Remember it? Now by the hour."),
		TEXT("Three smiles, thirty floors high. One of them is a wall."),
		TEXT("Feeling grey? That's the rain."),
		TEXT("It's a long way down, and we've done the maths."),
		TEXT("Our graduates have risen an average of eleven floors."),
		TEXT("Hot! Wet! Mostly noodles!"),
		TEXT("Any hour, any floor, any reason. Cash."),
		TEXT("See something? Say something. See nothing? Say that too."),
		TEXT("They were having a lovely day."),
		TEXT("One careful owner. Mostly."),
		TEXT("The window you can't afford, on the wall you can."),
		TEXT("Somebody has to win. Relax, it isn't you."),
		TEXT("I saw you coming. So did the cameras."),
		TEXT("Loves you until the spring runs out."),
	};
	const TCHAR* const SignWords[SignLooks] = {
		TEXT("NOODLES"), TEXT("BAR"), TEXT("OPEN"), TEXT("REPAIRS"), TEXT("HOTEL"), TEXT("PAWN"), TEXT("TEA"), TEXT("24 HOURS"),
	};

	// For lane markers: three in each layer that has them, from the Shade up. The Halo has only two districts.
	const TCHAR* const Districts[MarkerPlaces] = {
		TEXT("PIPEWORKS"), TEXT("LANTERN ROW"), TEXT("THE SLANT"), TEXT("NOODLE HEIGHTS"), TEXT("TANGLE MARKET"), TEXT("TRAMWAY CROSS"),
		TEXT("LEDGER ROW"), TEXT("BILLBOARD GORGE"), TEXT("ASCENDANT PLAZA"), TEXT("CROWN TERRACE"), TEXT("THE AVIARY"), TEXT("CROWN TERRACE"),
	};
	const TCHAR* const SpeedLimit = TEXT("110"); // docs/gameplay/traffic-police-and-gps.md

	constexpr int32 WordsWide = 2048;
	constexpr int32 WordsHigh = 128;
	constexpr int32 WordsMargin = 10;
	constexpr double WordsSpread = 8; // Pixels from the edge of a letter to the end of the range
	constexpr int32 TaxiRow = 2 * PictureCount + 2 * SignLooks;
	constexpr int32 PlaceRow = TaxiRow + 1;
	constexpr int32 LimitRow = PlaceRow + MarkerPlaces;
	constexpr int32 WordRows = LimitRow + 1;

	struct FWords
	{
		UTexture2DArray* Texture = nullptr;
		FString Sizes; // Shader code: for each row, how much of its width and height the letters fill
	};

	// White letters on black. Stacked puts them below each other.
	struct FMask
	{
		int32 Width = 0;
		int32 Height = 0;
		TArray<uint8> Pixels;
	};

	FMask DrawWords(FT_Face Font, const FString& Text, bool bStacked)
	{
		constexpr int32 Size = 200;
		constexpr int32 Gap = 16;
		FT_Set_Pixel_Sizes(Font, 0, Size);
		FMask Mask;
		Mask.Width = bStacked ? Size : Text.Len() * Size + Size;
		Mask.Height = bStacked ? Text.Len() * Size : 2 * Size;
		Mask.Pixels.SetNumZeroed(Mask.Width * Mask.Height);
		int32 Pen = Gap;
		FIntRect Used(MAX_int32, MAX_int32, 0, 0);
		for (const TCHAR Letter : Text)
		{
			if (FT_Load_Char(Font, Letter, FT_LOAD_RENDER))
			{
				continue;
			}
			const FT_GlyphSlot Glyph = Font->glyph;
			const FT_Bitmap& Bitmap = Glyph->bitmap;
			const int32 Left = bStacked ? (Size - int32(Bitmap.width)) / 2 : Pen + Glyph->bitmap_left;
			const int32 Top = bStacked ? Pen : Size + Size / 4 - Glyph->bitmap_top;
			for (int32 Y = 0; Y < int32(Bitmap.rows); ++Y)
			{
				for (int32 X = 0; X < int32(Bitmap.width); ++X)
				{
					if (Bitmap.buffer[Y * Bitmap.pitch + X] > 127 && Mask.Width > Left + X && Mask.Height > Top + Y && Left + X >= 0 && Top + Y >= 0)
					{
						Mask.Pixels[(Top + Y) * Mask.Width + Left + X] = 1;
						Used.Include(FIntPoint(Left + X, Top + Y));
					}
				}
			}
			Pen += bStacked ? (Bitmap.rows ? int32(Bitmap.rows) + 2 * Gap : Size / 3) : int32(Glyph->advance.x >> 6);
		}
		// Keep only the part with letters. A stacked word is laid on its side.
		FMask Cut;
		const FIntPoint Part(Used.Width() + 1, Used.Height() + 1);
		Cut.Width = bStacked ? Part.Y : Part.X;
		Cut.Height = bStacked ? Part.X : Part.Y;
		Cut.Pixels.SetNumZeroed(Cut.Width * Cut.Height);
		for (int32 Y = 0; Y < Part.Y; ++Y)
		{
			for (int32 X = 0; X < Part.X; ++X)
			{
				Cut.Pixels[bStacked ? X * Cut.Width + Y : Y * Cut.Width + X] = Mask.Pixels[(Used.Min.Y + Y) * Mask.Width + Used.Min.X + X];
			}
		}
		return Cut;
	}

	// Black is far outside a letter, middle grey is its edge and white is far inside.
	FVector2f AddWords(const FMask& Mask, uint8* Row)
	{
		const double Scale = FMath::Max(double(Mask.Width) / (WordsWide - 2 * WordsMargin), double(Mask.Height) / (WordsHigh - 2 * WordsMargin));
		const int32 Reach = FMath::CeilToInt32(WordsSpread * Scale);
		ParallelFor(WordsHigh, [&](int32 Y)
		{
			for (int32 X = 0; X < WordsWide; ++X)
			{
				const double AtX = (X + 0.5 - WordsMargin) * Scale;
				const double AtY = (Y + 0.5 - WordsHigh / 2.0) * Scale + Mask.Height / 2.0;
				const int32 IX = FMath::FloorToInt32(AtX);
				const int32 IY = FMath::FloorToInt32(AtY);
				const auto Inside = [&](int32 PX, int32 PY) { return PX >= 0 && PY >= 0 && PX < Mask.Width && PY < Mask.Height && Mask.Pixels[PY * Mask.Width + PX] > 0; };
				const bool bInside = Inside(IX, IY);
				double Nearest = FMath::Square(double(Reach));
				for (int32 DY = -Reach; DY <= Reach; ++DY)
				{
					for (int32 DX = -Reach; DX <= Reach; ++DX)
					{
						const double Away = DX * DX + DY * DY;
						if (Away < Nearest && Inside(IX + DX, IY + DY) != bInside)
						{
							Nearest = Away;
						}
					}
				}
				const double Distance = FMath::Sqrt(Nearest) / Scale / WordsSpread;
				Row[Y * WordsWide + X] = uint8(FMath::Clamp(FMath::RoundToInt32((0.5 + (bInside ? 0.5 : -0.5) * Distance) * 255), 0, 255));
			}
		});
		return FVector2f(float(Mask.Width / Scale / WordsWide), float(Mask.Height / Scale / WordsHigh));
	}

	UTexture2DArray* SaveArray(const FString& Path, int32 Wide, int32 High, int32 Count, ETextureSourceFormat Format, const TArray64<uint8>& Data, TextureCompressionSettings Compression, bool bSRGB)
	{
		UTexture2DArray* Texture = NewAsset<UTexture2DArray>(Path);
		Texture->PreEditChange(nullptr);
		Texture->Source.Init(Wide, High, Count, 1, Format, Data.GetData());
		Texture->CompressionSettings = Compression;
		Texture->SRGB = bSRGB;
		Texture->AddressX = Texture->AddressY = TA_Clamp;
		Texture->MipGenSettings = TMGS_SimpleAverage;
		Texture->LODGroup = TEXTUREGROUP_World;
		Texture->PostEditChange();
		ContentHash = FCrc::MemCrc32(Data.GetData(), int32(Data.Num()), ContentHash);
		return Texture;
	}

	bool MakeWords(FWords& Out)
	{
		FT_Library Library;
		FT_Face Heavy, Plain;
		const FString Fonts = FPaths::EngineContentDir() / TEXT("Slate/Fonts/");
		if (FT_Init_FreeType(&Library) || FT_New_Face(Library, TCHAR_TO_UTF8(*(Fonts + TEXT("Roboto-Black.ttf"))), 0, &Heavy)
			|| FT_New_Face(Library, TCHAR_TO_UTF8(*(Fonts + TEXT("Roboto-Bold.ttf"))), 0, &Plain))
		{
			UE_LOG(LogCabGenerate, Error, TEXT("CabTest error: cannot read the fonts in %s"), *Fonts);
			return false;
		}
		TArray64<uint8> Data;
		Data.SetNumZeroed(int64(WordsWide) * WordsHigh * WordRows);
		TArray<FString> Sizes;
		const auto Add = [&](FT_Face Font, const TCHAR* Text, bool bStacked)
		{
			const FVector2f Size = AddWords(DrawWords(Font, Text, bStacked), Data.GetData() + int64(WordsWide) * WordsHigh * Sizes.Num());
			Sizes.Add(FString::Printf(TEXT("float2(%.5f,%.5f)"), Size.X, Size.Y));
		};
		for (const TCHAR* Text : Names) { Add(Heavy, Text, false); }
		for (const TCHAR* Text : Slogans) { Add(Plain, Text, false); }
		for (const TCHAR* Text : SignWords) { Add(Plain, Text, false); }
		for (const TCHAR* Text : SignWords) { Add(Plain, Text, true); }
		Add(Heavy, TEXT("TAXI"), false);
		for (const TCHAR* Text : Districts) { Add(Plain, Text, false); }
		Add(Heavy, SpeedLimit, false);
		FT_Done_FreeType(Library);
		Out.Texture = SaveArray(LookPath(TEXT("T_Words")), WordsWide, WordsHigh, WordRows, TSF_G8, Data, TC_Grayscale, false);
		Out.Sizes = FString::Printf(TEXT("static const float2 Sizes[%d] = {%s};\n"), WordRows, *FString::Join(Sizes, TEXT(",")));
		return true;
	}

	// ---- Pictures ----

	UTexture2DArray* MakePictures(const FString& Folder)
	{
		constexpr int32 Size = 1024;
		TArray64<uint8> Data;
		for (int32 I = 0; I < PictureCount; ++I)
		{
			FImage Picture;
			if (Folder.IsEmpty())
			{
				// A stand-in: a plain colour with a few big round shapes.
				Picture.Init(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
				const TArrayView64<FColor> Pixels = Picture.AsBGRA8();
				const FLinearColor Colour = PictureColours[I];
				ParallelFor(Size, [&](int32 Y)
				{
					for (int32 X = 0; X < Size; ++X)
					{
						const FVector2f At(float(X) / Size, float(Y) / Size);
						float Light = 0.12f + 0.35f * (1 - At.Y);
						for (int32 Shape = 0; Shape < 4; ++Shape)
						{
							const FVector2f Centre(0.15f + 0.7f * Grain(I, Shape, 5), 0.1f + 0.5f * Grain(I, Shape, 6));
							const float Radius = 0.08f + 0.2f * Grain(I, Shape, 7);
							Light += 0.45f * (1 - FMath::SmoothStep(Radius - 0.01f, Radius, (At - Centre).Size()));
						}
						Pixels[int64(Y) * Size + X] = (Colour * Light).GetClamped().ToFColor(true);
					}
				});
			}
			else
			{
				const FString File = Folder / PictureList[I].Name / TEXT("ad.png");
				FImage Loaded;
				if (!FImageUtils::LoadImage(*File, Loaded))
				{
					UE_LOG(LogCabGenerate, Error, TEXT("CabTest error: cannot read the picture %s"), *File);
					return nullptr;
				}
				FImageCore::ResizeImageAllocDest(Loaded, Picture, Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
			}
			Data.Append(Picture.RawData);
		}
		return SaveArray(LookPath(TEXT("T_Pictures")), Size, Size, PictureCount, TSF_BGRA8, Data, TC_BC7, true);
	}

	// ---- Materials ----

	UMaterialExpression* TextureNode(UMaterial* M, UTexture* Texture, EMaterialSamplerType Type)
	{
		auto* Result = Node<UMaterialExpressionTextureObject>(M);
		Result->Texture = Texture;
		Result->SamplerType = Type;
		return Result;
	}

	UMaterial* GlowMaterial(const TCHAR* Name, EBlendMode Blend)
	{
		UMaterial* M = NewAsset<UMaterial>(LookPath(Name));
		M->SetShadingModel(MSM_Unlit);
		M->BlendMode = Blend;
		return M;
	}

	void FinishLook(UMaterial* M)
	{
		UMaterialEditingLibrary::SetBaseMaterialUsage(M, MATUSAGE_InstancedStaticMeshes);
		UMaterialEditingLibrary::RecompileMaterial(M);
	}

	// Shared by boards, signs and their glow, so that they flicker together.
	const TCHAR* const Flicker = TEXT(R"(
struct F
{
	float Hash(float X) { return frac(sin(X * 127.1 + 11.7) * 43758.5453); }
	// 0 is dead, 1 works and 2 works badly
	float Light(float State, float Seed, float Clock)
	{
		if (State < 0.5) return 0;
		if (State < 1.5) return 1 - 0.05 * Hash(floor(Clock * 24) + Seed);
		float Slow = Hash(floor(Clock * 1.3 + Seed * 7) + Seed * 31);
		float Fast = Hash(floor(Clock * 17) + Seed * 53);
		return Slow < 0.35 ? 0.06 : Slow < 0.7 ? 0.25 + 0.75 * step(0.45, Fast) : 0.8;
	}
};
F f;
)");

	// Own data: 0 picture, 1 state, 2 seed, 3 whether it moves, 4 width and 5 height in metres.
	UMaterial* MakeBoardMaterial(UTexture2DArray* Pictures, const FWords& Words)
	{
		UMaterial* M = GlowMaterial(TEXT("M_Board"), BLEND_Opaque);
		M->bHasPixelAnimation = true;
		const FString Text = FString(Flicker) + Words.Sizes + FString::Printf(TEXT("static const int SloganRow = %d;\n"), PictureCount) + TEXT(R"(
float2 Dx = ddx(UV), Dy = ddy(UV);
float2 Metres = float2(Wide, High);
float T = (Moves > 0.5 ? Clock : 0) + Seed * 60;

// Now and then the picture tears sideways for a moment
float Tick = floor(T * 2.5);
float Glitch = Moves * step(State > 1.5 ? 0.75 : 0.955, f.Hash(Tick));
float Band = floor(UV.y * 22);
float Tear = Glitch * (f.Hash(Band + Tick * 3) - 0.5) * 0.3 * step(0.5, f.Hash(Band * 7 + Tick));

// Slow zoom and drift
float Zoom = 1.09 + 0.07 * sin(T * 0.45);
float2 At = (UV + float2(Tear, 0) - 0.5) / Zoom + 0.5 + 0.022 * float2(sin(T * 0.31), cos(T * 0.23));

// Close up the picture is made of round lamps
float Pitch = clamp(High / 170, 0.07, 0.4);
float2 Cells = Metres / Pitch;
float Lamps = saturate(2.2 - 6 * max(length(Dx * Cells), length(Dy * Cells)));
float2 Near = (floor(At * Cells) + 0.5) / Cells;
float2 Where = lerp(At, Near, Lamps);
float Split = Glitch * 0.02;
float3 C;
C.r = Pictures.SampleGrad(PicturesSampler, float3(Where + float2(Split, 0), Picture), Dx, Dy).r;
C.g = Pictures.SampleGrad(PicturesSampler, float3(Where, Picture), Dx, Dy).g;
C.b = Pictures.SampleGrad(PicturesSampler, float3(Where - float2(Split, 0), Picture), Dx, Dy).b;
C *= lerp(1, 1.7 * smoothstep(0.52, 0.3, length(frac(At * Cells) - 0.5)), Lamps);

// Scan lines, and a bright bar that rolls down
float Lines = saturate(1.6 - 4 * length(float2(Dx.y, Dy.y)) * 110);
C *= 1 - 0.28 * Lines * step(0.5, frac(UV.y * 110));
C *= 1 + 0.35 * exp(-pow((frac(UV.y - T * 0.16) - 0.5) * 16, 2)) * Moves;
if (State > 1.5) C *= f.Hash(dot(floor(UV * float2(5, 7)), float2(1, 17)) + Seed) < 0.3 ? 0.04 : 1; // Broken panels

// The name, in the space the picture leaves for it
int Row = int(Picture + 0.5);
float2 Size = Sizes[Row];
float Aspect = Size.x * 2048 / (Size.y * 128);
float2 Box = float2(0.88 * Wide, 0.88 * Wide / Aspect);
Box *= min(1, 0.13 * High / Box.y);
float2 In = (UV * Metres - float2(0.5 * Wide, 0.8 * High)) / Box + 0.5;
float2 InDx = Dx * Metres / Box * Size, InDy = Dy * Metres / Box * Size;
float Dark = saturate((UV.y - 0.66) * 9) * 0.6;
C *= 1 - Dark;
if (all(abs(In - 0.5) < float2(0.52, 0.75)))
{
	float D = Words.SampleGrad(WordsSampler, float3(10.0 / 2048 + In.x * Size.x, 0.5 + (In.y - 0.5) * Size.y, Row), InDx, InDy).r;
	float Soft = clamp(0.5 * max(length(InDx * float2(128, 8)), length(InDy * float2(128, 8))), 0.02, 0.4);
	C = lerp(C, 0, saturate((D - 0.2) / 0.3) * 0.8);
	C = lerp(C, float3(1, 0.97, 0.9), smoothstep(0.5 - Soft, 0.5 + Soft, D));
}

// The slogan scrolls along a dark strip at the bottom
if (UV.y > 0.89 && UV.y < 0.975)
{
	Row += SloganRow;
	Size = Sizes[Row];
	float Tall = 0.055 * High;
	float Long = Tall * Size.x * 2048 / (Size.y * 128);
	float Every = max(Long + 0.4 * Wide, 1.1 * Wide);
	float X = UV.x * Wide + T * (0.05 * High + 0.4);
	X = X - floor(X / Every) * Every;
	float2 S = float2(X / Long, (UV.y * High - 0.9325 * High) / Tall + 0.5);
	float2 SDx = Dx * Metres / float2(Long, Tall) * Size, SDy = Dy * Metres / float2(Long, Tall) * Size;
	float D = all(abs(S - 0.5) < float2(0.51, 0.75)) ? Words.SampleGrad(WordsSampler, float3(10.0 / 2048 + S.x * Size.x, 0.5 + (S.y - 0.5) * Size.y, Row), SDx, SDy).r : 0;
	float Soft = clamp(0.5 * max(length(SDx * float2(128, 8)), length(SDy * float2(128, 8))), 0.02, 0.4);
	C = lerp(C * 0.05, float3(1, 0.62, 0.12), smoothstep(0.5 - Soft, 0.5 + Soft, D));
}
float Edge = min(min(UV.x, 1 - UV.x) * Wide, min(UV.y, 1 - UV.y) * High);
C *= smoothstep(0, 0.12, Edge);
return C * Glow * f.Light(State, Seed, Clock) + 0.004;
)");
		auto* Result = Code(M, CMOT_Float3, Text, {
			{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("Picture"), Own(M, 0)}, {TEXT("State"), Own(M, 1, 1)}, {TEXT("Seed"), Own(M, 2)}, {TEXT("Moves"), Own(M, 3)},
			{TEXT("Wide"), Own(M, 4, 10)}, {TEXT("High"), Own(M, 5, 10)}, {TEXT("Clock"), Number(M, TEXT("Clock"), 0)}, {TEXT("Glow"), Number(M, TEXT("Glow"), 5)},
			{TEXT("Pictures"), TextureNode(M, Pictures, SAMPLERTYPE_Color)}, {TEXT("Words"), TextureNode(M, Words.Texture, SAMPLERTYPE_LinearGrayscale)}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		FinishLook(M);
		return M;
	}

	// Neon: a word or a row of arrows inside a bent tube. The same own data as a board, but 0 is the look and 3 is the colour.
	UMaterial* MakeSignMaterial(const FWords& Words)
	{
		UMaterial* M = GlowMaterial(TEXT("M_Sign"), BLEND_Opaque);
		M->bHasPixelAnimation = true;
		FString Colours;
		for (const FLinearColor& Colour : NeonColours)
		{
			Colours += FString::Printf(TEXT("%sfloat3(%.3f,%.3f,%.3f)"), Colours.IsEmpty() ? TEXT("") : TEXT(","), Colour.R, Colour.G, Colour.B);
		}
		const FString Text = FString(Flicker) + Words.Sizes + FString::Printf(TEXT("static const float3 Neon[%d] = {%s};\n"), int32(UE_ARRAY_COUNT(NeonColours)), *Colours) + FString::Printf(TEXT("static const int WordRow = %d, WordCount = %d;\n"), 2 * PictureCount, SignLooks) + TEXT(R"(
float2 P = UV, Metres = float2(Wide, High);
bool Stands = High > Wide;
if (Stands) { P = P.yx; Metres = Metres.yx; } // Work along the long side
float2 Dx = ddx(P) * Metres, Dy = ddy(P) * Metres;
float Pixel = max(length(Dx), length(Dy)); // Metres
int Look = int(Picture + 0.5);
int Colour = int(Tint + 0.5);
float3 Main = Neon[Colour % 6], Other = Neon[(Colour + 1 + Look % 4) % 6];
float2 M = P * Metres;

// The tube round the edge
float Thin = 0.035 * Metres.y + 0.015;
float In = min(min(M.x, Metres.x - M.x), min(M.y, Metres.y - M.y)) - 0.1 * Metres.y;
float Tube = smoothstep(Thin + Pixel, Thin, abs(In)) + 0.22 * exp(-abs(In) / (0.09 * Metres.y));
float3 C = Other * Tube;

float3 Inner = 0;
if (f.Hash(Seed * 9 + 3) < 0.78)
{
	int Row = WordRow + Look % WordCount + (Stands ? WordCount : 0);
	float2 Size = Sizes[Row];
	float Aspect = Size.x * 2048 / (Size.y * 128);
	float2 Box = float2(0.62 * Metres.y * Aspect, 0.62 * Metres.y);
	Box *= min(1, (Metres.x - 0.36 * Metres.y) / Box.x);
	float2 S = (M - 0.5 * Metres) / Box + 0.5;
	if (all(abs(S - 0.5) < float2(0.51, 0.8)))
	{
		float D = Words.SampleGrad(WordsSampler, float3(10.0 / 2048 + S.x * Size.x, 0.5 + (S.y - 0.5) * Size.y, Row), Dx / Box * Size, Dy / Box * Size).r;
		float Soft = clamp(4 * Pixel / Box.y * Size.y, 0.03, 0.4);
		Inner = Main * (smoothstep(0.5 - Soft, 0.5 + Soft, D) + 0.35 * D * D) + 0.35 * smoothstep(0.7, 1, D);
	}
}
else
{
	// Arrows that run along the sign
	float X = M.x / Metres.y * 1.6 - abs(P.y - 0.5) * 1.1;
	float Arrow = smoothstep(0.12, 0.06, abs(frac(X) - 0.5)) * step(abs(P.y - 0.5), 0.3) * step(0.25 * Metres.y, In + 0.1 * Metres.y);
	Inner = Main * Arrow * (0.2 + 0.8 * step(0.66, frac(floor(X) / 3 - Clock * 1.4 + Seed)));
}
return (C + Inner) * Glow * f.Light(State, Seed, Clock) + float3(0.006, 0.006, 0.007);
)");
		auto* Result = Code(M, CMOT_Float3, Text, {
			{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("Picture"), Own(M, 0)}, {TEXT("State"), Own(M, 1, 1)}, {TEXT("Seed"), Own(M, 2)}, {TEXT("Tint"), Own(M, 3)},
			{TEXT("Wide"), Own(M, 4, 1)}, {TEXT("High"), Own(M, 5, 2)}, {TEXT("Clock"), Number(M, TEXT("Clock"), 0)}, {TEXT("Glow"), Number(M, TEXT("Glow"), 10)},
			{TEXT("Words"), TextureNode(M, Words.Texture, SAMPLERTYPE_LinearGrayscale)}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		FinishLook(M);
		return M;
	}

	// How much of a lane marker shows from a distance: the same as MarkerFade.
	const TCHAR* const MarkerCode = TEXT(R"(
float Shown = (1 - smoothstep(0.6 * FadeIn, FadeIn, Depth)) * f.Light(State, Seed, Clock);
)");

	// One bar of light of a lane marker. Light is only added, so it never hides what is behind it. Own
	// data: 0 to 2 colour, 3 state, 4 seed, 5 where it is in the wave that runs along the lane, or -1.
	UMaterial* MakeMarkerMaterial()
	{
		UMaterial* M = GlowMaterial(TEXT("M_Marker"), BLEND_Additive);
		auto* Result = Code(M, CMOT_Float3, FString(Flicker) + MarkerCode + TEXT(R"(
float Pulse = Phase < 0 ? 1 : 0.12 + 0.88 * pow(0.5 + 0.5 * cos(6.2831853 * (Clock / Every - Phase)), 3);
return float3(R, G, B) * Shown * Pulse;
)"), {{TEXT("R"), Own(M, 0)}, {TEXT("G"), Own(M, 1)}, {TEXT("B"), Own(M, 2)}, {TEXT("State"), Own(M, 3, 1)}, {TEXT("Seed"), Own(M, 4)}, {TEXT("Phase"), Own(M, 5, -1)},
			{TEXT("Depth"), Node<UMaterialExpressionPixelDepth>(M)}, {TEXT("FadeIn"), Number(M, TEXT("FadeIn"), 30000)}, {TEXT("Every"), Number(M, TEXT("Every"), 2)}, {TEXT("Clock"), Number(M, TEXT("Clock"), 0)}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		FinishLook(M);
		return M;
	}

	// The words of a lane marker. Own data: 0 to 2 colour, 3 state, 4 seed, 5 the district, 6 width and
	// 7 height in metres, 8 whether it is a gate with the speed limit or a board with an arrow.
	UMaterial* MakeMarkerSignMaterial(const FWords& Words)
	{
		UMaterial* M = GlowMaterial(TEXT("M_MarkerSign"), BLEND_Additive);
		auto* Result = Code(M, CMOT_Float3, FString(Flicker) + MarkerCode + Words.Sizes + FString::Printf(TEXT("static const int PlaceRow = %d, LimitRow = %d;\n"), PlaceRow, LimitRow) + TEXT(R"(
float2 Metres = float2(Wide, High);
float2 M = UV * Metres;
float2 Dx = ddx(M), Dy = ddy(M);
float Pixel = max(length(Dx), length(Dy));
float Bright = 0.04;
float Edge = min(min(M.x, Wide - M.x), min(M.y, High - M.y));
Bright += Gate > 0.5 ? 0 : smoothstep(0.05 + Pixel, 0.05, Edge);
// The district, then the speed limit or an arrow. A gate has them side by side
float2 Middle[2] = {Gate > 0.5 ? float2(0.62, 0.5) : float2(0.5, 0.26), Gate > 0.5 ? float2(0.14, 0.5) : float2(0.5, 0.68)};
float2 Room[2] = {Gate > 0.5 ? float2(0.66, 0.8) : float2(0.9, 0.3), Gate > 0.5 ? float2(0.24, 0.8) : float2(0.9, 0.4)};
for (int I = 0; I < 2; ++I)
{
	float2 Away = M - Middle[I] * Metres;
	if (I == 1 && Gate < 0.5)
	{
		// Straight on, left or right
		float Turn = floor(f.Hash(Seed * 5 + 2) * 3);
		float2 A = Turn < 0.5 ? float2(Away.x, Away.y) : Turn < 1.5 ? float2(Away.y, Away.x) : float2(Away.y, -Away.x);
		A /= 0.42 * High;
		float Head = max(abs(A.x) * 0.9 + A.y - 0.05, -0.5 - A.y) ;
		Head = max(abs(A.x) - 0.45 * saturate((A.y + 0.5) / 0.45), max(-0.5 - A.y, A.y + 0.05));
		float Shaft = max(abs(A.x) - 0.12, max(-0.1 - A.y, A.y - 0.5));
		Bright += smoothstep(0.03 + Pixel, 0, min(Head, Shaft));
		continue;
	}
	int Row = I == 0 ? PlaceRow + int(Place + 0.5) : LimitRow;
	float2 Size = Sizes[Row];
	float Aspect = Size.x * 2048 / (Size.y * 128);
	float2 Box = float2(Room[I].y * High * Aspect, Room[I].y * High);
	Box *= min(1, Room[I].x * Wide / Box.x);
	float2 S = Away / Box + 0.5;
	if (all(abs(S - 0.5) < float2(0.51, 0.7)))
	{
		float D = Words.SampleGrad(WordsSampler, float3(10.0 / 2048 + S.x * Size.x, 0.5 + (S.y - 0.5) * Size.y, Row), Dx / Box * Size, Dy / Box * Size).r;
		float Soft = clamp(4 * Pixel / Box.y * Size.y, 0.03, 0.4);
		Bright += smoothstep(0.5 - Soft, 0.5 + Soft, D);
	}
}
return float3(R, G, B) * Shown * Bright;
)"), {{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("R"), Own(M, 0)}, {TEXT("G"), Own(M, 1)}, {TEXT("B"), Own(M, 2)}, {TEXT("State"), Own(M, 3, 1)}, {TEXT("Seed"), Own(M, 4)}, {TEXT("Place"), Own(M, 5)},
			{TEXT("Wide"), Own(M, 6, 4)}, {TEXT("High"), Own(M, 7, 2)}, {TEXT("Gate"), Own(M, 8)}, {TEXT("Depth"), Node<UMaterialExpressionPixelDepth>(M)}, {TEXT("FadeIn"), Number(M, TEXT("FadeIn"), 30000)},
			{TEXT("Clock"), Number(M, TEXT("Clock"), 0)}, {TEXT("Words"), TextureNode(M, Words.Texture, SAMPLERTYPE_LinearGrayscale)}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		FinishLook(M);
		return M;
	}

	// The soft light around an advert in fog. It is light that has bounced, so it goes further through the
	// fog than anyone can see, and it has its own fading. Own data: 0 to 2 colour, 3 state, 4 seed, 5 how much it fades each metre.
	UMaterial* MakeHaloMaterial()
	{
		UMaterial* M = GlowMaterial(TEXT("M_Halo"), BLEND_Additive);
		M->bUseTranslucencyVertexFog = false;
		auto* Result = Code(M, CMOT_Float3, FString(Flicker) + TEXT(R"(
float2 P = (UV - 0.5) * 2;
float Soft = saturate(1 - length(P));
return float3(R, G, B) * Soft * Soft * (0.4 + 0.6 * Soft) * f.Light(State, Seed, Clock) * exp(-Fades * Depth / 100) * saturate(Depth / 800);
)"), {{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("R"), Own(M, 0)}, {TEXT("G"), Own(M, 1)}, {TEXT("B"), Own(M, 2)}, {TEXT("State"), Own(M, 3, 1)}, {TEXT("Seed"), Own(M, 4)}, {TEXT("Fades"), Own(M, 5)}, {TEXT("Depth"), Node<UMaterialExpressionPixelDepth>(M)}, {TEXT("Clock"), Number(M, TEXT("Clock"), 0)}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		FinishLook(M);
		return M;
	}

	// A beam of light in fog: a cone that is brightest near the lamp and along its middle. Own data: 0 to 2 colour.
	UMaterial* MakeBeamMaterial()
	{
		UMaterial* M = GlowMaterial(TEXT("M_Beam"), BLEND_Additive);
		auto* Fade = Node<UMaterialExpressionDepthFade>(M);
		Fade->FadeDistanceDefault = 300;
		auto* Result = Code(M, CMOT_Float3, TEXT(R"(
float Across = abs(dot(normalize(Normal), normalize(View)));
float Along = 1 - UV.y; // 0 at the lamp
float Soft = pow(saturate(Across * 1.15), 2.2);
return float3(R, G, B) * Soft * pow(1 - Along, 1.6) / (0.12 + Along * 2.2) * saturate(Along * 40) * Fade;
)"), {{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("Normal"), Node<UMaterialExpressionPixelNormalWS>(M)}, {TEXT("View"), Node<UMaterialExpressionCameraVectorWS>(M)},
			{TEXT("R"), Own(M, 0)}, {TEXT("G"), Own(M, 1)}, {TEXT("B"), Own(M, 2)}, {TEXT("Fade"), Fade}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		FinishLook(M);
		return M;
	}

	// A puff of stirred smog. Own data: 0 strength, 1 age from 0 to 1, 2 seed, 3 how fast it curls, 4 to 6 light on it.
	UMaterial* MakePuffMaterial(UTexture2D* Noise)
	{
		UMaterial* M = GlowMaterial(TEXT("M_Puff"), BLEND_Translucent);
		auto* Fade = Node<UMaterialExpressionDepthFade>(M);
		Fade->FadeDistanceDefault = 150;
		auto* Result = Code(M, CMOT_Float4, TEXT(R"(
float2 P = (UV - 0.5) * 2;
float Far = length(P);
// Wind the noise up like a curl. It opens as the puff gets old.
float Turn = Seed * 40 + Curl * (2.6 * (1 - Far) + 5 * Age);
float2 Q = float2(P.x * cos(Turn) - P.y * sin(Turn), P.x * sin(Turn) + P.y * cos(Turn));
float2 N = Noise.Sample(NoiseSampler, Q * 0.3 + 0.5 + 0.17 * float2(sin(Seed * 91), cos(Seed * 57))).rg;
float Streak = saturate((N.r - 0.36) * 3.4);
float Edge = saturate(1 - Far);
float A = saturate(Edge * 2) * Edge * Streak * Strength * Fade;
float3 C = View.PreExposure > 0 ? float3(R, G, B) * (0.55 + 1.5 * N.g * Streak) : 0;
return float4(C, A);
)"), {{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("Strength"), Own(M, 0)}, {TEXT("Age"), Own(M, 1)}, {TEXT("Seed"), Own(M, 2)}, {TEXT("Curl"), Own(M, 3)},
			{TEXT("R"), Own(M, 4)}, {TEXT("G"), Own(M, 5)}, {TEXT("B"), Own(M, 6)}, {TEXT("Fade"), Fade}, {TEXT("Noise"), TextureNode(M, Noise, SAMPLERTYPE_LinearColor)}});
		auto* Colour = Node<UMaterialExpressionComponentMask>(M);
		Colour->R = Colour->G = Colour->B = true;
		Colour->A = false;
		Join(Result, TEXT(""), Colour, TEXT(""));
		auto* Alpha = Node<UMaterialExpressionComponentMask>(M);
		Alpha->R = Alpha->G = Alpha->B = false;
		Alpha->A = true;
		Join(Result, TEXT(""), Alpha, TEXT(""));
		Join(Colour, TEXT(""), MP_EmissiveColor);
		Join(Alpha, TEXT(""), MP_Opacity);
		FinishLook(M);
		return M;
	}

	UMaterial* MakeRoofSignMaterial(const FWords& Words)
	{
		UMaterial* M = GlowMaterial(TEXT("M_RoofSign"), BLEND_Opaque);
		auto* Result = Code(M, CMOT_Float3, Words.Sizes + FString::Printf(TEXT(R"(
float2 Size = Sizes[%d];
float2 S = (UV - 0.5) / float2(0.8, 0.72) + 0.5;
float D = all(abs(S - 0.5) < 0.6) ? Words.Sample(WordsSampler, float3(10.0 / 2048 + S.x * Size.x, 0.5 + (S.y - 0.5) * Size.y, %d)).r : 0;
float Edge = smoothstep(0, 0.07, min(min(UV.x, 1 - UV.x) * 3, min(UV.y, 1 - UV.y)));
return lerp(float3(1, 0.62, 0.05) * Glow, float3(0.02, 0.01, 0), smoothstep(0.42, 0.55, D)) * (0.3 + 0.7 * Edge);
)"), TaxiRow, TaxiRow), {{TEXT("UV"), Node<UMaterialExpressionTextureCoordinate>(M)}, {TEXT("Glow"), Number(M, TEXT("Glow"), 7)}, {TEXT("Words"), TextureNode(M, Words.Texture, SAMPLERTYPE_LinearGrayscale)}});
		Join(Result, TEXT(""), MP_EmissiveColor);
		Finish(M);
		return M;
	}

	// ---- Shapes ----

	// A pipe or hose through some points. Four sides make a beam.
	void Hose(FMeshMaker& Mesh, const TArray<FVector>& Points, double Radius, int32 Sides = 8)
	{
		TArray<FVector> Ring, Before;
		FVector Side = FVector::ZeroVector;
		for (int32 I = 0; I < Points.Num(); ++I)
		{
			const FVector Along = (Points[FMath::Min(I + 1, Points.Num() - 1)] - Points[FMath::Max(I - 1, 0)]).GetSafeNormal();
			Side = I == 0 ? Along.Cross(FMath::Abs(Along.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector) : Side - Along * Side.Dot(Along);
			Side.Normalize();
			const FVector Up = Side.Cross(Along);
			Before = MoveTemp(Ring);
			Ring.Reset();
			for (int32 S = 0; S <= Sides; ++S)
			{
				const double Angle = UE_DOUBLE_TWO_PI * (S + 0.5) / Sides;
				Ring.Add(Side * FMath::Cos(Angle) + Up * FMath::Sin(Angle));
			}
			for (int32 S = 0; S < Sides && I > 0; ++S)
			{
				const FVector& A = Points[I - 1];
				const FVector& B = Points[I];
				const float U0 = (Pipe % 4 + 0.1f + 0.8f * S / Sides) / 4;
				const float U1 = (Pipe % 4 + 0.1f + 0.8f * (S + 1) / Sides) / 4;
				const float V0 = (Pipe / 4 + 0.1f) / 4.f;
				const float V1 = (Pipe / 4 + 0.9f) / 4.f;
				const FVector Flat = Before[S] + Before[S + 1];
				const bool bBeam = Sides == 4;
				Mesh.Quad({A + Before[S] * Radius, A + Before[S + 1] * Radius, B + Ring[S + 1] * Radius, B + Ring[S] * Radius},
					{bBeam ? Flat : Before[S], bBeam ? Flat : Before[S + 1], bBeam ? Flat : Ring[S + 1], bBeam ? Flat : Ring[S]},
					{FVector2f(U0, V0), FVector2f(U1, V0), FVector2f(U1, V1), FVector2f(U0, V1)});
			}
		}
	}

	// A flat round plate that faces along Out.
	void Disc(FMeshMaker& Mesh, const FVector& Centre, const FVector& Out, double Radius, int32 Sides = 16)
	{
		const FVector A = Out.Cross(FMath::Abs(Out.Z) < 0.9 ? FVector::UpVector : FVector::ForwardVector).GetSafeNormal();
		const FVector B = Out.Cross(A);
		for (int32 I = 0; I < Sides; I += 2)
		{
			const auto At = [&](int32 Step) { const double Angle = UE_DOUBLE_TWO_PI * Step / Sides; return Centre + (A * FMath::Cos(Angle) + B * FMath::Sin(Angle)) * Radius; };
			const FVector2f UV((Panel0 % 4 + 0.5f) / 4, (Panel0 / 4 + 0.5f) / 4);
			Mesh.Quad({Centre, At(I), At(I + 1), At(I + 2)}, {Out, Out, Out, Out}, {UV, UV + FVector2f(0.1f, 0), UV + FVector2f(0.1f, 0.1f), UV + FVector2f(0, 0.1f)});
		}
	}

	// A drum along Out, from Centre.
	void Drum(FMeshMaker& Mesh, const FVector& Centre, const FVector& Out, double Radius, double Length, int32 Sides = 16)
	{
		Hose(Mesh, {Centre, Centre + Out * Length}, Radius, Sides);
		Disc(Mesh, Centre + Out * Length, Out, Radius, Sides);
		Disc(Mesh, Centre, -Out, Radius, Sides);
	}

	// ---- Building detail ----

	struct FDetailMaterials
	{
		UMaterialInterface* Wall;
		UMaterialInterface* Lamp;
		UMaterialInterface* Back; // A soft light behind a large shape, so that its outline shows
		UMaterialInterface* Cloth[3];
	};

	void Railing(FMeshMaker& Mesh, const FFace& F, double U0, double U1, double V, double Depth)
	{
		Mesh.Block(F, U0, V + 1.0, U1, V + 1.1, Depth - 0.1, Depth, Rail);
		Mesh.Block(F, U0, V + 0.5, U1, V + 0.55, Depth - 0.08, Depth - 0.02, Rail);
		const int32 Posts = FMath::Max(1, FMath::RoundToInt32((U1 - U0) / 1.2));
		for (int32 I = 0; I <= Posts; ++I)
		{
			const double U = FMath::Lerp(U0, U1 - 0.07, double(I) / Posts);
			Mesh.Block(F, U, V, U + 0.07, V + 1.0, Depth - 0.09, Depth - 0.01, Rail);
		}
	}

	void Fan(FMeshMaker& Mesh, const FFace& F, double U, double V, double Depth, double Radius)
	{
		TArray<FVector> Round;
		for (int32 I = 0; I <= 20; ++I)
		{
			const double Angle = UE_DOUBLE_TWO_PI * I / 20;
			Round.Add(F.At(U + Radius * FMath::Cos(Angle), V + Radius * FMath::Sin(Angle), Depth));
		}
		Hose(Mesh, Round, Radius * 0.09, 6);
		Drum(Mesh, F.At(U, V, Depth - 0.4), F.Out, Radius * 0.2, 0.4, 10);
		for (int32 I = 0; I < 6; ++I)
		{
			const double A = UE_DOUBLE_TWO_PI * I / 6;
			const auto At = [&](double Angle, double Far, double Out) { return F.At(U + Far * FMath::Cos(Angle), V + Far * FMath::Sin(Angle), Depth - 0.3 + Out); };
			Mesh.Flat(At(A, Radius * 0.15, 0), At(A - 0.1, Radius * 0.92, 0), At(A + 0.5, Radius * 0.92, 0.25), At(A + 0.3, Radius * 0.15, 0.1), F.Out, Ledge);
		}
	}

	UStaticMesh* MakeDetail(EDetailKind Kind, FRandomStream& Random, const FDetailMaterials& M)
	{
		const FVector Size = DetailSizes[int32(Kind)];
		const double W = Size.X;
		const double H = Size.Y;
		const FFace F{FVector(0, -W / 2, 0), FVector(0, 1, 0), FVector(0, 0, 1), FVector(1, 0, 0)};
		FMeshMaker Mesh;
		const auto Between = [&](double A, double B) { return double(Random.FRandRange(float(A), float(B))); };
		Mesh.UseSlot(M.Wall);
		switch (Kind)
		{
		case EDetailKind::Pipes:
		{
			for (int32 I = 0; I < 7; ++I)
			{
				const double Radius = I == 2 ? 1.1 : Between(0.25, 0.65);
				const double U = 1.4 + I * (W - 2.8) / 6;
				const double Low = Between(0.8, 6);
				const double High = H - Between(0.8, 9);
				const double Out = Radius + 0.5;
				Mesh.UseSlot(I == 2 ? M.Cloth[2] : I == 5 ? M.Cloth[1] : M.Wall); // Two are painted
				Hose(Mesh, {F.At(U, Low, 0), F.At(U, Low, Out * 0.7), F.At(U, Low + Radius, Out), F.At(U, High - Radius, Out), F.At(U, High, Out * 0.7), F.At(U, High, 0)}, Radius, 12);
				Mesh.UseSlot(M.Wall);
				for (double V = Low + 3; V < High - 2; V += 5.5)
				{
					Mesh.Block(F, U - Radius - 0.12, V, U + Radius + 0.12, V + 0.4, 0, Out + Radius + 0.1, Rail);
				}
			}
			for (int32 I = 0; I < 3; ++I)
			{
				const double V = 8 + 11 * I + Between(-2, 2);
				Hose(Mesh, {F.At(0.3, V, 2.3), F.At(W * 0.45, V, 2.3), F.At(W * 0.55, V + 2.5, 2.3), F.At(W - 0.3, V + 2.5, 2.3)}, 0.3, 10);
				Mesh.Block(F, W * 0.5 - 1.2, V - 1.5, W * 0.5 + 1.2, V + 3.2, 0.3, 2.75, Panel0 + I);
				Drum(Mesh, F.At(W * 0.5, V + 0.8, 2.75), F.Out, 0.6, 0.2, 12);
				Mesh.UseSlot(M.Lamp);
				Mesh.Block(F, W * 0.5 - 1, V + 2.6, W * 0.5 + 1, V + 2.9, 2.75, 2.9, 0);
				Mesh.UseSlot(M.Wall);
			}
			break;
		}
		case EDetailKind::Balconies:
			for (int32 Row = 0; Row < 6; ++Row)
			{
				const double V = Row * 4;
				for (int32 I = 0; I < 2; ++I)
				{
					const double U0 = I * W / 2 + Between(0.1, 0.9);
					const double U1 = (I + 1) * W / 2 - Between(0.1, 0.9);
					const double Out = Between(1.9, 2.9);
					Mesh.Block(F, U0, V, U1, V + 0.3, 0, Out, Ledge);
					Railing(Mesh, F, U0, U1, V + 0.3, Out);
					Mesh.Panel(F, U0 + 0.7, V + 0.3, U0 + 3, V + 3.1, 0.12, Random.FRand() < 0.6f ? Lit0 + Random.RandHelper(LitCount) : Dark0 + Random.RandHelper(DarkCount));
					if (Random.FRand() < 0.6f)
					{
						// An awning
						Mesh.UseSlot(M.Cloth[Random.RandHelper(3)]);
						Mesh.Flat(F.At(U0, V + 3.6, 0), F.At(U1, V + 3.6, 0), F.At(U1, V + 2.9, Out), F.At(U0, V + 2.9, Out), F.Up + F.Out, Ledge);
						Mesh.Flat(F.At(U0, V + 3.58, 0), F.At(U1, V + 3.58, 0), F.At(U1, V + 2.88, Out), F.At(U0, V + 2.88, Out), -F.Up, Ledge);
						Mesh.UseSlot(M.Wall);
					}
					for (int32 Item = Random.RandRange(1, 4); Item > 0; --Item)
					{
						const double U = Between(U0 + 0.2, U1 - 1.2);
						const double D = Between(0.3, Out - 0.9);
						Mesh.Block(F, U, V + 0.3, U + Between(0.4, 1.1), V + 0.3 + Between(0.3, 1.3), D, D + Between(0.3, 0.7), Panel0 + Random.RandHelper(PanelCount));
					}
					if (Random.FRand() < 0.55f)
					{
						// Washing
						for (double U = U0 + 0.4; U < U1 - 0.9; U += 0.95)
						{
							Mesh.UseSlot(M.Cloth[Random.RandHelper(3)]);
							const double Low = V + Between(1.5, 2);
							Mesh.Block(F, U, Low, U + 0.7, V + 2.7, Out - 0.35, Out - 0.3, Ledge);
						}
						Mesh.UseSlot(M.Wall);
					}
					// A lamp under the floor above, that lights up the shape of the railing
					Mesh.UseSlot(M.Lamp);
					Mesh.Block(F, U0 + 0.3, V - 0.12, U0 + 1.9, V, Out - 0.35, Out - 0.2, 0);
					Mesh.UseSlot(M.Wall);
				}
			}
			break;
		case EDetailKind::Vents:
			Mesh.Block(F, 0.5, 0.5, W - 0.5, H - 0.5, 0, 1.5, Panel0);
			Mesh.Block(F, 0, 0, W, 0.7, 0, 2.2, Rail);
			Mesh.Block(F, 0, H - 0.7, W, H, 0, 2.2, Rail);
			Fan(Mesh, F, W * 0.27, H * 0.5, 2.3, 3.7);
			Fan(Mesh, F, W * 0.73, H * 0.62, 2.3, 2.9);
			for (int32 I = 0; I < 6; ++I)
			{
				Mesh.Block(F, W * 0.56, 1.2 + I * 0.5, W * 0.9, 1.45 + I * 0.5, 1.5, 2, Ledge);
			}
			Hose(Mesh, {F.At(W * 0.95, 0.7, 2), F.At(W * 0.95, H * 0.8, 2), F.At(W * 0.95, H * 0.9, 1.2), F.At(W * 0.95, H * 0.9, 0)}, 0.6, 12);
			Mesh.UseSlot(M.Back);
			Disc(Mesh, F.At(W * 0.27, H * 0.5, 1.55), F.Out, 3.5);
			Disc(Mesh, F.At(W * 0.73, H * 0.62, 1.55), F.Out, 2.7);
			Mesh.UseSlot(M.Lamp);
			Mesh.Block(F, W * 0.49, H * 0.1, W * 0.52, H * 0.35, 1.5, 1.7, 0);
			Mesh.Block(F, 0.6, H - 0.85, W - 0.6, H - 0.72, 2, 2.15, 0);
			break;
		case EDetailKind::Homes:
			for (int32 Row = 0; Row < 6; ++Row)
			{
				double U = Between(0, 0.8);
				while (U < W - 2.5)
				{
					const double Wide = FMath::Min(Between(3, 5.5), W - U);
					const double V = Row * 3.25 + Between(0, 0.3);
					const double Out = Between(1.1, 2.5);
					Mesh.Block(F, U, V, U + Wide - 0.15, V + 2.9, 0, Out, Panel0 + Random.RandHelper(PanelCount));
					Mesh.Block(F, U - 0.05, V + 2.8, U + Wide - 0.05, V + 3, 0, Out + 0.4, Ledge);
					const double Left = U + Between(0.3, 0.8);
					Mesh.Block(F, Left - 0.1, V + 0.7, Left + 1.7, V + 2.4, Out, Out + 0.08, Ledge);
					Mesh.Panel(F, Left, V + 0.8, Left + 1.6, V + 2.3, Out + 0.1, Random.FRand() < 0.75f ? Lit0 + Random.RandHelper(LitCount) : Dark0);
					if (Wide > 3.8)
					{
						Mesh.Panel(F, Left + 2, V + 0.1, Left + 2.8, V + 2.2, Out + 0.05, Random.FRand() < 0.4f ? Lit0 + 1 : Rail);
					}
					if (Random.FRand() < 0.5f)
					{
						Mesh.Block(F, U + 0.4, V + 0.05, U + 1.4, V + 0.6, Out, Out + 0.45, Rail);
					}
					if (Random.FRand() < 0.35f)
					{
						Mesh.UseSlot(M.Cloth[Random.RandHelper(3)]);
						Mesh.Block(F, U + 0.3, V + 1.2, U + 0.9, V + 2.5, Out + 0.35, Out + 0.4, Ledge);
						Mesh.UseSlot(M.Wall);
					}
					U += Wide;
				}
			}
			for (int32 I = 0; I < 5; ++I)
			{
				const double U = Between(1, W - 1);
				Hose(Mesh, {F.At(U, 0.2, 2.6), F.At(U, Between(6, 12), 2.6), F.At(U + 0.8, Between(13, 15), 2.6), F.At(U + 0.8, H - 0.3, 2.6)}, 0.12, 6);
			}
			break;
		case EDetailKind::Ribs:
			for (int32 I = 0; I < 3; ++I)
			{
				const double U = 0.3 + I * (W - 1.8) / 2;
				Mesh.Block(F, U, 0, U + 1.2, H, 0, 2.9, Panel0 + I);
				Mesh.Block(F, U - 0.25, H * 0.3, U + 1.45, H * 0.3 + 1.2, 0, 3, Rail);
				Mesh.Block(F, U - 0.25, H * 0.75, U + 1.45, H * 0.75 + 1.2, 0, 3, Rail);
			}
			for (double V = 2; V < H - 9; V += 9)
			{
				Hose(Mesh, {F.At(1.5, V, 1.6), F.At(W / 2, V + 8, 1.6)}, 0.35, 4);
				Hose(Mesh, {F.At(W - 1.5, V, 1.6), F.At(W / 2, V + 8, 1.6)}, 0.35, 4);
				Mesh.Block(F, 1.4, V + 8, W - 1.4, V + 8.7, 0, 1.9, Ledge);
				// Light on the wall behind the beams
				Mesh.UseSlot(M.Back);
				Mesh.Block(F, 1.6, V + 7.2, W - 1.6, V + 7.6, 0.1, 0.4, 0);
				Mesh.UseSlot(M.Wall);
			}
			break;
		case EDetailKind::Ledge:
		{
			const double D = Size.Z;
			Railing(Mesh, F, 0, W, 0, D - 0.1);
			// A tank, a shack with a light on, masts and crates
			const FVector Tank = F.At(0.6, 1.7, 1.7);
			Drum(Mesh, Tank, F.Right, 1.15, 4.2, 16);
			Mesh.Block(F, 1.2, 0, 1.6, 1, 0.9, 2.5, Rail);
			Mesh.Block(F, 3.9, 0, 4.3, 1, 0.9, 2.5, Rail);
			Hose(Mesh, {F.At(4.8, 1.7, 1.7), F.At(5.8, 1.7, 1.7), F.At(5.9, 0.6, 1.7), F.At(7, 0.4, 1.7)}, 0.18, 8);
			Mesh.Block(F, 7.2, 0, 10.8, 2.7, 0.3, 3, Panel0 + 1);
			Mesh.Block(F, 7, 2.7, 11, 2.9, 0.1, 3.4, Ledge);
			Mesh.Panel(F, 7.6, 0.9, 9, 2.2, 3.03, Lit0 + 2);
			Mesh.Panel(F, 9.5, 0.1, 10.4, 2.2, 3.03, Rail);
			for (int32 I = 0; I < 3; ++I)
			{
				const double U = 11.5 + I * 0.8;
				const double High = Between(3, 4.9);
				Hose(Mesh, {F.At(U, 0, 1 + 0.6 * I), F.At(U, High, 1 + 0.6 * I)}, 0.06, 4);
				Mesh.Block(F, U - 0.5, High * 0.8, U + 0.5, High * 0.8 + 0.06, 0.97 + 0.6 * I, 1.03 + 0.6 * I, Rail);
				Mesh.Block(F, 11.2 + I * 0.8, 0, 11.8 + I * 0.8, 0.8, 2.2, 2.9, Panel0 + I);
			}
			Mesh.UseSlot(M.Lamp);
			Mesh.Block(F, 10.9, 2.2, 11.05, 2.6, 2.9, 3.1, 0);
			Mesh.Block(F, 0.3, 0.02, W - 0.3, 0.12, D - 0.1, D - 0.02, 0); // Along the edge
			break;
		}
		}
		UE_LOG(LogCabGenerate, Display, TEXT("Detail %d: %d triangles"), int32(Kind), Mesh.Triangles());
		return Mesh.Finish(DetailPath(int32(Kind)));
	}

	// Along x from 0, with its floor at z = 0.
	UStaticMesh* MakeWalkway(const FDetailMaterials& M)
	{
		constexpr double L = LinkLength;
		constexpr double W = WalkwayWidth;
		FMeshMaker Mesh;
		Mesh.UseSlot(M.Wall);
		const FFace Top{FVector(0, -W / 2, 0), FVector(1, 0, 0), FVector(0, 1, 0), FVector(0, 0, 1)};
		constexpr int32 Bays = 10;
		for (int32 I = 0; I < Bays; ++I)
		{
			const double X0 = I * L / Bays;
			const double X1 = (I + 1) * L / Bays;
			Mesh.Block(Top, X0, 0, X1, W, 0.05, 0.45, Ledge);
			Mesh.Flat(Top.At(X0, 0, 0.05), Top.At(X1, 0, 0.05), Top.At(X1, W, 0.05), Top.At(X0, W, 0.05), -Top.Out, Rail);
			for (const double Side : {-1.0, 1.0})
			{
				const FFace Wall{FVector(0, Side * (W / 2 - 0.15), 0), FVector(1, 0, 0), FVector(0, 0, 1), FVector(0, Side, 0)};
				Mesh.Block(Wall, X0, 1.35, X1, 1.5, -0.08, 0.1, Rail);
				Mesh.Block(Wall, X0, 0.45, X0 + 0.25, 2.9, -0.12, 0.12, Rail);
				Hose(Mesh, {Wall.At(X0, 0.45, 0), Wall.At((X0 + X1) / 2, 1.4, 0), Wall.At(X1, 0.45, 0)}, 0.07, 4);
				Mesh.Panel(Wall, X0 + 0.25, 0.45, X1, 0.95, 0.02, Panel0 + I % PanelCount);
			}
			if (I % 3 != 2)
			{
				Mesh.Block(Top, X0, 0, X1, W, 2.75, 2.95, Roof);
				Mesh.Flat(Top.At(X0, 0, 2.75), Top.At(X1, 0, 2.75), Top.At(X1, W, 2.75), Top.At(X0, W, 2.75), -Top.Out, Rail);
			}
			Mesh.UseSlot(M.Lamp);
			Mesh.Block(Top, X0 + 3, W / 2 - 0.1, X0 + 5, W / 2 + 0.1, 2.65, 2.74, 0);
			Mesh.Flat(Top.At(X0 + 3, W / 2 - 0.1, 2.65), Top.At(X0 + 5, W / 2 - 0.1, 2.65), Top.At(X0 + 5, W / 2 + 0.1, 2.65), Top.At(X0 + 3, W / 2 + 0.1, 2.65), -Top.Out, 0);
			Mesh.UseSlot(M.Wall);
		}
		return Mesh.Finish(LookPath(TEXT("SM_Walkway")));
	}

	// Along x from 0. Its ends are at z = 0 and it hangs down to CableSag.
	UStaticMesh* MakeCable(FRandomStream& Random, const FDetailMaterials& M)
	{
		FMeshMaker Mesh;
		Mesh.UseSlot(M.Wall);
		const auto Hang = [](double Part, double Sag) { return -Sag * 4 * Part * (1 - Part); };
		for (int32 I = 0; I < 3; ++I)
		{
			TArray<FVector> Points;
			const double Sag = CableSag * (0.6 + 0.16 * I);
			for (int32 Step = 0; Step <= 24; ++Step)
			{
				const double Part = Step / 24.0;
				Points.Add(FVector(Part * LinkLength, (I - 1) * 0.18, Hang(Part, Sag) - 0.05));
			}
			Hose(Mesh, Points, 0.07 + 0.03 * I, 6);
		}
		// Lamps and rags along the lowest one
		for (int32 I = 1; I < 20; ++I)
		{
			const double Part = I / 20.0;
			const FVector At(Part * LinkLength, 0, Hang(Part, CableSag * 0.6) - 0.1);
			if (I % 3 == 0)
			{
				Mesh.UseSlot(M.Lamp);
				Mesh.Pebble(At - FVector(0, 0, 0.35), FVector(0.22, 0.22, 0.28), 0.9, 8, 6);
			}
			else
			{
				Mesh.UseSlot(M.Cloth[Random.RandHelper(3)]);
				const FFace F{At, FVector(1, 0, 0), FVector(0, 0, 1), FVector(0, 1, 0)};
				Mesh.Block(F, 0, -Random.FRandRange(0.6f, 1.2f), 1.1, 0, -0.03, 0.03, Ledge);
				Mesh.Block({At, FVector(-1, 0, 0), FVector(0, 0, 1), FVector(0, -1, 0)}, -1.1, -1, 0, 0, -0.03, 0.03, Ledge);
			}
		}
		return Mesh.Finish(LookPath(TEXT("SM_Cable")));
	}

	// ---- Adverts, beams and puffs ----

	// Faces +x. One metre wide and high, to be stretched, with 0.6 m of real thickness. Seen from the
	// front, the picture starts at the left, which is +y.
	void Screen(FMeshMaker& Mesh, double Half, double Front)
	{
		const FVector Out(1, 0, 0);
		Mesh.Quad({FVector(Front, Half, -Half), FVector(Front, -Half, -Half), FVector(Front, -Half, Half), FVector(Front, Half, Half)}, {Out, Out, Out, Out},
			{FVector2f(0, 1), FVector2f(1, 1), FVector2f(1, 0), FVector2f(0, 0)});
	}

	UStaticMesh* MakeAdvert(const TCHAR* Name, UMaterialInterface* Front, UMaterialInterface* Metal, double Thickness, double ToWall)
	{
		FMeshMaker Mesh;
		Mesh.UseSlot(Front);
		Screen(Mesh, 0.5, Thickness / 2);
		Mesh.UseSlot(Metal);
		const FFace F{FVector(0, -0.5, -0.5), FVector(0, 1, 0), FVector(0, 0, 1), FVector(1, 0, 0)};
		const double T = Thickness / 2;
		const FFace Back{FVector(0, 0.5, -0.5), FVector(0, -1, 0), FVector(0, 0, 1), FVector(-1, 0, 0)};
		Mesh.Block(Back, 0, 0, 1, 1, -T + 0.01, T, Rail);
		// A frame round the screen, and struts to the wall behind
		for (const double At : {-0.008, 0.996})
		{
			Mesh.Block(F, At, -0.008, At + 0.012, 1.008, -T, T + 0.12, Rail);
			Mesh.Block(F, -0.008, At, 1.008, At + 0.012, -T, T + 0.12, Rail);
		}
		for (const double U : {0.12, 0.5, 0.86})
		{
			for (const double V : {0.12, 0.84})
			{
				Mesh.Block(Back, U, V, U + 0.02, V + 0.02, T, T + ToWall, Rail);
			}
		}
		return Mesh.Finish(LookPath(Name), false);
	}

	// One metre in every direction, to be stretched.
	UStaticMesh* MakeBar(UMaterialInterface* Material)
	{
		FMeshMaker Mesh;
		Mesh.UseSlot(Material);
		for (int32 Side = 0; Side < 6; ++Side)
		{
			FVector Out(0, 0, 0), A(0, 0, 0);
			Out[Side / 2] = Side % 2 ? 0.5 : -0.5;
			A[(Side / 2 + 1) % 3] = 0.5;
			const FVector B = FVector::CrossProduct(Out, A) * 2;
			Mesh.Quad({Out - A - B, Out + A - B, Out + A + B, Out - A + B}, {Out, Out, Out, Out}, {FVector2f(0, 1), FVector2f(1, 1), FVector2f(1, 0), FVector2f(0, 0)});
		}
		return Mesh.Finish(LookPath(TEXT("SM_Marker")), false);
	}

	UStaticMesh* MakeCard(const TCHAR* Name, UMaterialInterface* Material)
	{
		FMeshMaker Mesh;
		Mesh.UseSlot(Material);
		Screen(Mesh, 0.5, 0);
		return Mesh.Finish(LookPath(Name), false);
	}

	// From the origin along +x. One metre long and one metre in radius at the end.
	UStaticMesh* MakeBeam(UMaterialInterface* Material)
	{
		constexpr int32 Sides = 64;
		FMeshMaker Mesh;
		Mesh.UseSlot(Material);
		for (int32 I = 0; I < Sides; ++I)
		{
			const auto Around = [](int32 Step) { const double Angle = UE_DOUBLE_TWO_PI * Step / Sides; return FVector(0, FMath::Cos(Angle), FMath::Sin(Angle)); };
			const FVector A = Around(I);
			const FVector B = Around(I + 1);
			const FVector X(1, 0, 0);
			Mesh.Quad({A * 0.001, B * 0.001, X + B, X + A}, {A, B, B, A}, {FVector2f(0, 1), FVector2f(1, 1), FVector2f(1, 0), FVector2f(0, 0)});
		}
		return Mesh.Finish(LookPath(TEXT("SM_Beam")), false);
	}

	// ---- The cab and other vehicles ----

	// One slice of a body, from side to side. W0 is half its width at the bottom and W1 at the top.
	struct FSlice
	{
		double X, Z0, Z1, W0, W1;
	};

	void Loft(FMeshMaker& Mesh, const TArray<FSlice>& Slices, double Bevel)
	{
		const auto Corner = [&](const FSlice& S, int32 I)
		{
			const double Y[] = {-S.W0, -S.W1, -S.W1 + Bevel, S.W1 - Bevel, S.W1, S.W0, S.W0 - Bevel, -S.W0 + Bevel};
			const double Z[] = {S.Z0 + Bevel, S.Z1 - Bevel, S.Z1, S.Z1, S.Z1 - Bevel, S.Z0 + Bevel, S.Z0, S.Z0};
			return FVector(S.X, Y[I % 8], Z[I % 8]);
		};
		const auto Side = [&](const FVector& A, const FVector& B, const FVector& C, const FVector& D, const FVector& Outward)
		{
			FVector N = (C - A).Cross(D - B).GetSafeNormal();
			N = N.Dot(Outward) < 0 ? -N : N;
			const FVector Flat = N.GetAbs();
			const auto UV = [&](const FVector& P)
			{
				constexpr double Every = 2.6;
				return Flat.Z > Flat.X && Flat.Z > Flat.Y ? FVector2f(float(P.X / Every), float(P.Y / Every)) : Flat.Y > Flat.X ? FVector2f(float(P.X / Every), float(-P.Z / Every)) : FVector2f(float(P.Y / Every), float(-P.Z / Every));
			};
			Mesh.Quad({A, B, C, D}, {N, N, N, N}, {UV(A), UV(B), UV(C), UV(D)});
		};
		for (int32 S = 1; S < Slices.Num(); ++S)
		{
			const FVector Middle((Slices[S].X + Slices[S - 1].X) / 2, 0, (Slices[S].Z0 + Slices[S].Z1 + Slices[S - 1].Z0 + Slices[S - 1].Z1) / 4);
			for (int32 I = 0; I < 8; ++I)
			{
				const FVector A = Corner(Slices[S - 1], I), B = Corner(Slices[S - 1], I + 1), C = Corner(Slices[S], I + 1), D = Corner(Slices[S], I);
				Side(A, B, C, D, (A + B + C + D) / 4 - Middle);
			}
		}
		for (const bool bFront : {false, true})
		{
			const FSlice& S = bFront ? Slices.Last() : Slices[0];
			const FVector Out((bFront ? 1 : -1) * (Slices.Last().X > Slices[0].X ? 1 : -1), 0, 0);
			Side(Corner(S, 0), Corner(S, 1), Corner(S, 4), Corner(S, 5), Out);
			Side(Corner(S, 1), Corner(S, 2), Corner(S, 3), Corner(S, 4), Out);
			Side(Corner(S, 5), Corner(S, 6), Corner(S, 7), Corner(S, 0), Out);
		}
	}

	void Crate(FMeshMaker& Mesh, const FVector& Min, const FVector& Max, double Bevel = 0.02)
	{
		// Loft bevels one way only, so move it to where the box is.
		const double Middle = (Min.Y + Max.Y) / 2;
		const FVector Corners[2] = {Min, Max};
		if (FMath::IsNearlyZero(Middle))
		{
			Loft(Mesh, {{Min.X, Min.Z, Max.Z, Max.Y, Max.Y}, {Max.X, Min.Z, Max.Z, Max.Y, Max.Y}}, Bevel);
			return;
		}
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			for (int32 End = 0; End < 2; ++End)
			{
				FVector N = FVector::ZeroVector;
				N[Axis] = End ? 1 : -1;
				const int32 U = (Axis + 1) % 3;
				const int32 V = (Axis + 2) % 3;
				const auto At = [&](int32 A, int32 B) { FVector P; P[Axis] = Corners[End][Axis]; P[U] = Corners[A][U]; P[V] = Corners[B][V]; return P; };
				Mesh.Quad({At(0, 0), At(1, 0), At(1, 1), At(0, 1)}, {N, N, N, N},
					{FVector2f(0, 0), FVector2f(float(Max[U] - Min[U]) / 2.6f, 0), FVector2f(float(Max[U] - Min[U]) / 2.6f, float(Max[V] - Min[V]) / 2.6f), FVector2f(0, float(Max[V] - Min[V]) / 2.6f)});
			}
		}
	}

	struct FVanMaterials
	{
		UMaterialInterface* Paint;
		UMaterialInterface* Patch;
		UMaterialInterface* Dark;
		UMaterialInterface* Pipe;
		UMaterialInterface* Hose;
		UMaterialInterface* Glass;
		UMaterialInterface* White;
		UMaterialInterface* Red;
		UMaterialInterface* Blue;
		UMaterialInterface* Teal;
		UMaterialInterface* Sign;
	};

	enum class EVan : uint8 { Hackney, Traffic, Simple, Police };

	// As in the Last Call Cabs picture: a boxy van that flies, 5.2 m long, 2.4 m wide and 1.9 m high. It faces +x.
	UStaticMesh* MakeVan(const FString& Path, EVan Kind, const FVanMaterials& M, const FVector& Size = CabSize)
	{
		const bool bHackney = Kind == EVan::Hackney;
		const bool bSimple = Kind == EVan::Simple;
		FMeshMaker Mesh;
		Mesh.Stretch = Size / CabSize;
		Mesh.UseSlot(M.Paint);

		// The lower body, with a long flat bonnet, then the roof
		Loft(Mesh, {{-2.5, -0.42, 0.10, 0.92, 0.95}, {-2.38, -0.52, 0.18, 1.02, 1.04}, {0.95, -0.52, 0.17, 1.04, 1.04}, {1.2, -0.5, 0.13, 1.04, 1.0}, {2.38, -0.44, -0.02, 1.0, 0.94}, {2.46, -0.36, -0.08, 0.96, 0.9}}, 0.05);
		Loft(Mesh, {{-2.34, 0.55, 0.64, 0.92, 0.9}, {-2.2, 0.55, 0.70, 0.93, 0.9}, {0.1, 0.55, 0.70, 0.93, 0.9}, {0.42, 0.55, 0.62, 0.91, 0.88}}, 0.03);
		// Pillars, and a solid rear quarter with a small window at the back
		for (const double Y : {-1.0, 1.0})
		{
			Hose(Mesh, {FVector(1.12, Y * 0.98, 0.14), FVector(0.36, Y * 0.87, 0.6)}, 0.075, 4);
			Hose(Mesh, {FVector(0.1, Y * 1.0, 0.14), FVector(0.05, Y * 0.9, 0.6)}, 0.075, 4);
			Hose(Mesh, {FVector(-0.95, Y * 1.0, 0.14), FVector(-0.95, Y * 0.9, 0.6)}, 0.09, 4);
			Crate(Mesh, FVector(-2.36, FMath::Min(Y * 0.55, Y * 0.97), 0.14), FVector(-1.75, FMath::Max(Y * 0.55, Y * 0.97), 0.6));
			// Arches over the lifts
			for (const double X : {-1.65, 1.6})
			{
				Crate(Mesh, FVector(X - 0.62, FMath::Min(Y * 0.8, Y * 1.17), -0.38), FVector(X + 0.62, FMath::Max(Y * 0.8, Y * 1.17), -0.12));
			}
		}
		Crate(Mesh, FVector(-2.38, -0.6, 0.12), FVector(-2.3, 0.6, 0.24));

		Mesh.UseSlot(M.Glass);
		Loft(Mesh, {{-2.31, 0.12, 0.6, 0.93, 0.87}, {0.38, 0.12, 0.6, 0.97, 0.87}, {1.1, 0.10, 0.16, 0.97, 0.95}}, 0.02);

		// Lifts: heavy drums with a teal glow below, and two more that push from behind
		for (const double X : {-1.65, 1.6})
		{
			for (const double Y : {-0.8, 0.8})
			{
				Mesh.UseSlot(M.Dark);
				Drum(Mesh, FVector(X, Y, -0.4), FVector(0, 0, -1), 0.4, 0.22, bSimple ? 8 : 20);
				Drum(Mesh, FVector(X, Y, -0.6), FVector(0, 0, -1), 0.34, 0.26, bSimple ? 8 : 20);
				Mesh.UseSlot(M.Teal);
				Drum(Mesh, FVector(X, Y, -0.8), FVector(0, 0, -1), 0.27, 0.12, bSimple ? 8 : 20);
			}
		}
		for (const double Y : {-0.42, 0.42})
		{
			Mesh.UseSlot(M.Dark);
			Drum(Mesh, FVector(-2.3, Y, -0.34), FVector(-1, 0, 0), 0.23, 0.26, bSimple ? 8 : 18);
			Mesh.UseSlot(M.Teal);
			Disc(Mesh, FVector(-2.575, Y, -0.34), FVector(-1, 0, 0), 0.17, bSimple ? 8 : 18);
		}

		// Lamps
		for (const double Y : {-0.72, 0.72})
		{
			Mesh.UseSlot(M.Dark);
			Crate(Mesh, FVector(2.36, Y - 0.25, -0.33), FVector(2.49, Y + 0.25, -0.07));
			Mesh.UseSlot(M.White);
			Crate(Mesh, FVector(2.47, Y - 0.19, -0.29), FVector(2.52, Y + 0.19, -0.11));
			Mesh.UseSlot(M.Dark);
			Crate(Mesh, FVector(-2.54, Y * 1.15 - 0.17, -0.2), FVector(-2.4, Y * 1.15 + 0.17, 0.1));
			Mesh.UseSlot(M.Red);
			Crate(Mesh, FVector(-2.57, Y * 1.15 - 0.13, -0.12), FVector(-2.5, Y * 1.15 + 0.13, 0.05));
		}

		if (!bSimple)
		{
			Mesh.UseSlot(M.Dark);
			for (int32 I = 0; I < 4; ++I)
			{
				Crate(Mesh, FVector(2.42, -0.42, -0.32 + I * 0.07), FVector(2.5, 0.42, -0.28 + I * 0.07));
			}
			Crate(Mesh, FVector(-2.44, -0.95, -0.56), FVector(2.35, 0.95, -0.46)); // The frame below
			Crate(Mesh, FVector(-2.55, -0.24, -0.06), FVector(-2.44, 0.24, 0.08));  // Number plate holder
			for (const double Y : {-1.045, 1.045})
			{
				// Door lines and handles
				for (const double X : {-0.95, 0.1, 1.05})
				{
					Crate(Mesh, FVector(X - 0.012, FMath::Min(Y * 0.99, Y * 1.003), -0.45), FVector(X + 0.012, FMath::Max(Y * 0.99, Y * 1.003), 0.15));
				}
				Crate(Mesh, FVector(-0.2, FMath::Min(Y, Y * 1.03), 0.0), FVector(0.0, FMath::Max(Y, Y * 1.03), 0.04));
			}
		}

		if (Kind == EVan::Police)
		{
			Mesh.UseSlot(M.Dark);
			Crate(Mesh, FVector(-0.75, -0.75, 0.69), FVector(-0.35, 0.75, 0.74));
			Mesh.UseSlot(M.Red);
			Crate(Mesh, FVector(-0.72, -0.73, 0.74), FVector(-0.38, -0.08, 0.9));
			Mesh.UseSlot(M.Blue);
			Crate(Mesh, FVector(-0.72, 0.08, 0.74), FVector(-0.38, 0.73, 0.9));
		}

		if (bHackney)
		{
			// The big roof sign. Its words face forwards and back
			Mesh.UseSlot(M.Dark);
			Crate(Mesh, FVector(-0.72, -0.72, 0.68), FVector(-0.12, 0.72, 0.73));
			Mesh.UseSlot(M.Sign);
			for (const double Way : {-1.0, 1.0})
			{
				const double X = -0.42 + Way * 0.2;
				const double Lean = Way * 0.06;
				const FVector Out(Way, 0, 0.2);
				const double Left = Way * 0.66;
				Mesh.Quad({FVector(X + Lean, Left, 0.73), FVector(X + Lean, -Left, 0.73), FVector(X, -Left * 0.93, 0.95), FVector(X, Left * 0.93, 0.95)}, {Out, Out, Out, Out},
					{FVector2f(0, 1), FVector2f(1, 1), FVector2f(1, 0), FVector2f(0, 0)});
				Mesh.Quad({FVector(-0.68, Left, 0.73), FVector(-0.16, Left, 0.73), FVector(-0.22, Left * 0.93, 0.95), FVector(-0.62, Left * 0.93, 0.95)}, {FVector(0, Way, 0), FVector(0, Way, 0), FVector(0, Way, 0), FVector(0, Way, 0)},
					{FVector2f(0, 0.1f), FVector2f(0.1f, 0.1f), FVector2f(0.1f, 0.05f), FVector2f(0, 0.05f)});
			}
			Mesh.UseSlot(M.Dark);
			Crate(Mesh, FVector(-0.64, -0.63, 0.935), FVector(-0.2, 0.63, 0.955), 0.005);

			// Patches: plates that do not match, bolted on, and two strips of tape in a cross
			Mesh.UseSlot(M.Patch);
			Crate(Mesh, FVector(-2.53, 0.2, 0.12), FVector(-2.33, 0.62, 0.5));
			Crate(Mesh, FVector(-1.7, 1.0, -0.3), FVector(-1.05, 1.06, 0.12));
			Crate(Mesh, FVector(0.2, 1.0, -0.35), FVector(0.95, 1.06, 0.1));
			Crate(Mesh, FVector(-0.75, -1.06, -0.42), FVector(-0.05, -1.0, 0.0));
			Crate(Mesh, FVector(-1.7, -0.78, 0.69), FVector(-1.0, -0.1, 0.715));
			Crate(Mesh, FVector(1.3, 0.1, 0.06), FVector(1.8, 0.65, 0.12));
			Hose(Mesh, {FVector(1.15, 1.06, -0.3), FVector(1.45, 1.06, 0.02)}, 0.035, 4);
			Hose(Mesh, {FVector(1.15, 1.06, 0.02), FVector(1.45, 1.06, -0.3)}, 0.035, 4);
			// Machinery on the back of the roof
			Mesh.UseSlot(M.Dark);
			Crate(Mesh, FVector(-2.2, 0.15, 0.69), FVector(-1.6, 0.75, 0.88));
			Crate(Mesh, FVector(-2.1, -0.7, 0.69), FVector(-1.8, -0.35, 0.8));
			for (int32 I = 0; I < 4; ++I)
			{
				Crate(Mesh, FVector(-2.23, 0.2, 0.71 + I * 0.04), FVector(-2.19, 0.7, 0.73 + I * 0.04));
			}
			Hose(Mesh, {FVector(-1.5, 0.82, 0.68), FVector(-1.52, 0.82, 0.95)}, 0.012, 6);
			Hose(Mesh, {FVector(-2.25, -0.82, 0.6), FVector(-2.3, -0.82, 0.94)}, 0.012, 6);

			// Pipes outside: a bent bar at the front, one along each side, and exhausts up the back
			Mesh.UseSlot(M.Pipe);
			for (const double Z : {-0.3, -0.5})
			{
				Hose(Mesh, {FVector(1.95, -1.12, Z), FVector(2.4, -1.08, Z), FVector(2.57, -0.85, Z), FVector(2.58, 0.85, Z), FVector(2.4, 1.08, Z), FVector(1.95, 1.12, Z)}, 0.05, 10);
			}
			for (const double Y : {-0.45, 0.45})
			{
				Hose(Mesh, {FVector(2.58, Y, -0.24), FVector(2.6, Y, -0.4), FVector(2.5, Y, -0.6)}, 0.045, 8);
			}
			for (const double Y : {-1.0, 1.0})
			{
				Hose(Mesh, {FVector(-1.0, Y * 1.1, -0.5), FVector(0.95, Y * 1.1, -0.5), FVector(1.1, Y * 1.1, -0.4)}, 0.055, 10);
				Hose(Mesh, {FVector(-2.42, Y * 0.66, -0.42), FVector(-2.55, Y * 0.68, -0.3), FVector(-2.55, Y * 0.7, 0.3), FVector(-2.42, Y * 0.78, 0.55), FVector(-2.2, Y * 0.8, 0.72)}, 0.05, 10);
			}
			Hose(Mesh, {FVector(-2.5, -1.0, -0.52), FVector(-2.58, -0.8, -0.56), FVector(-2.58, 0.8, -0.56), FVector(-2.5, 1.0, -0.52)}, 0.05, 10);
			Mesh.UseSlot(M.Hose);
			Hose(Mesh, {FVector(-1.7, 0.7, 0.8), FVector(-1.45, 0.72, 0.86), FVector(-1.3, 0.86, 0.72), FVector(-1.35, 0.98, 0.4), FVector(-1.4, 1.04, 0.1)}, 0.04, 8);
			Hose(Mesh, {FVector(-2.45, 0.1, -0.2), FVector(-2.6, 0.05, -0.05), FVector(-2.56, -0.1, 0.12), FVector(-2.4, -0.3, 0.2)}, 0.035, 8);
			for (const double Y : {-1.0, 1.0})
			{
				Hose(Mesh, {FVector(1.0, Y * 1.03, -0.3), FVector(0.9, Y * 1.16, -0.5), FVector(1.15, Y * 1.12, -0.62)}, 0.035, 8);
			}
		}
		UE_LOG(LogCabGenerate, Display, TEXT("%s: %d triangles"), *FPackageName::ObjectPathToObjectName(Path), Mesh.Triangles());
		return Mesh.Finish(Path);
	}

	// Yellow paint with chips, scratches, rust and shallow dents.
	FTextures MakeCabPaint(uint32 Seed)
	{
		constexpr int32 Size = 1024;
		return MakeTextures(TEXT("Look"), TEXT("CabPaint"), Size, [&](int32 X, int32 Y)
		{
			const float U = float(X) / Size;
			const float V = float(Y) / Size;
			FPixel P;
			const float Dirt = Cloud(U * 5, V * 5, Seed);
			const float Chip = FMath::SmoothStep(0.60f, 0.63f, Cloud(U * 26, V * 26, Seed + 9) * 0.6f + Cloud(U * 6, V * 6, Seed + 17) * 0.45f);
			const float Scratch = FMath::SmoothStep(0.70f, 0.74f, Cloud(U * 9 + V * 3, V * 90, Seed + 40));
			const float Streak = FMath::SmoothStep(0.5f, 0.75f, Cloud(U * 40, V * 2, Seed + 77));
			const float Seam = FMath::Max(Line(U + 0.13f, 0.5f, 0.004f), Line(V + 0.2f, 0.5f, 0.004f));
			FLinearColor Paint(0.80f, 0.43f, 0.012f);
			Paint *= 0.55f + 0.75f * Dirt;
			Paint = FMath::Lerp(Paint, FLinearColor(0.10f, 0.055f, 0.02f), 0.45f * Streak * (1 - Dirt));
			const FLinearColor Bare = Dirt > 0.5f ? FLinearColor(0.22f, 0.22f, 0.21f) : FLinearColor(0.15f, 0.05f, 0.018f);
			P.Colour = FMath::Lerp(Paint, Bare, FMath::Max(Chip, 0.6f * Scratch)) * (1 - 0.8f * Seam);
			P.Rough = FMath::Lerp(0.32f + 0.2f * Dirt, 0.7f, Chip);
			P.Metal = 0.3f * Chip;
			P.Height = 9 * Cloud(U * 3, V * 3, Seed + 3) - 0.8f * Chip - 1.5f * Seam; // The first part is the dents
			return P;
		});
	}

	// ---- Vehicles from files ----

	// One vehicle from its file, or null if the file cannot be read. Everything gets its colour from the
	// file. Height is how much of it is below the middle.
	UStaticMesh* MakeModel(const FString& File, const TCHAR* Name, bool bSimple, UMaterial* Vehicle, UMaterialInterface* Sign, double Height, double Glow, TFunctionRef<void(UObject*)> Keep)
	{
		FGlbModel Model;
		FString Error;
		if (!ReadGlb(File, Model, Error))
		{
			UE_LOG(LogCabGenerate, Error, TEXT("CabTest error: %s"), *Error);
			return nullptr;
		}
		FMeshMaker Mesh;
		for (const FGlbPart& Part : Model.Parts)
		{
			// The game writes on the roof sign. The models leave it blank
			const bool bSign = Part.Material == TEXT("glow_sign");
			UMaterialInterface* Material = Sign;
			if (!bSign)
			{
				FFinish Finish;
				Finish.Colour = Part.Colour;
				// The packs are not equally bright. A stronger lamp would turn white and lose its colour
				constexpr float Most = 8;
				Finish.Glow = Part.Glow * float(Glow);
				Finish.Glow *= Most / FMath::Max(Most, Finish.Glow.GetMax());
				Finish.Rough = Part.Rough;
				Finish.Metal = Part.Metal;
				Finish.bPainted = Part.Material == TEXT("paint_main");
				auto* Own = VehicleInstance(LookPath(FString::Printf(TEXT("MI_%s%s_%s"), Name, bSimple ? TEXT("_simple") : TEXT(""), *Part.Material)), Vehicle, Finish);
				Keep(Own);
				Material = Own;
			}
			Mesh.UseSlot(Material);
			Mesh.Model(Part, -Height / 2, bSign);
		}
		UE_LOG(LogCabGenerate, Display, TEXT("%s%s: %d triangles"), Name, bSimple ? TEXT(" from far away") : TEXT(""), Mesh.Triangles());
		return Mesh.Finish(VehiclePath(Name, bSimple));
	}
}

bool MakeLookAssets(const FString& Pictures, const FString& Vehicles, double VehicleGlow, int32 Seed, int32 TextureSize, int32 TowerLayers, UMaterial* City, UMaterial* Plain, UMaterial* Vehicle, TFunctionRef<void(UObject*)> KeepAsset)
{
	const auto Keep = [&](auto* Asset) { KeepAsset(Asset); return Asset; };
	const auto KeepTextures = [&](const FTextures& T) { Keep(T.Colour); Keep(T.Normal); Keep(T.Surface); return T; };
	const auto Colour = [&](const TCHAR* Name, FLinearColor Value, float Rough, float Metal, float Glow) { return Keep(PlainInstance(LookPath(Name), Plain, Value, Rough, Metal, Glow)); };

	UTexture2DArray* Boards = MakePictures(Pictures);
	FWords Words;
	if (!Boards || !MakeWords(Words))
	{
		return false;
	}
	Keep(Boards);
	Keep(Words.Texture);

	// Building detail in two states: rusty for the lower layers and clean for the upper ones
	FRandomStream Random(Seed + 501);
	const FLook Low = LookFor(1, TowerLayers / 4, TowerLayers, Random);
	const FLook High = LookFor(0, TowerLayers - 1, TowerLayers, Random);
	constexpr float WindowGlow = 5;
	FDetailMaterials Detail;
	Detail.Wall = Keep(TexturedInstance(LookPath(TEXT("MI_DetailLow")), City, KeepTextures(MakeTowerTextures(TEXT("DetailLow"), TextureSize, Mix(Seed + 502), Low)), WindowGlow, 2));
	Keep(TexturedInstance(LookPath(TEXT("MI_DetailHigh")), City, KeepTextures(MakeTowerTextures(TEXT("DetailHigh"), TextureSize, Mix(Seed + 503), High)), WindowGlow, 2));
	Detail.Lamp = Colour(TEXT("MI_Lamp"), FLinearColor(1, 0.6f, 0.22f), 0.4f, 0, 12);
	Detail.Back = Colour(TEXT("MI_BackLight"), FLinearColor(1, 0.42f, 0.12f), 0.6f, 0, 2.5f);
	Detail.Cloth[0] = Colour(TEXT("MI_Cloth0"), FLinearColor(0.35f, 0.05f, 0.05f), 0.9f, 0, 0);
	Detail.Cloth[1] = Colour(TEXT("MI_Cloth1"), FLinearColor(0.05f, 0.22f, 0.25f), 0.9f, 0, 0);
	Detail.Cloth[2] = Colour(TEXT("MI_Cloth2"), FLinearColor(0.5f, 0.42f, 0.28f), 0.9f, 0, 0);
	for (int32 Kind = 0; Kind < DetailKindCount; ++Kind)
	{
		Keep(MakeDetail(EDetailKind(Kind), Random, Detail));
	}
	Keep(MakeWalkway(Detail));
	Keep(MakeCable(Random, Detail));
	// For the light strips built into the towers: dead, or dimmer than in the plain scene, so that the adverts stand out
	Colour(TEXT("MI_StripDead"), FLinearColor(0.03f, 0.03f, 0.035f), 0.5f, 0.3f, 0);
	for (int32 I = 0; I < UE_ARRAY_COUNT(NeonColours); ++I)
	{
		Colour(*FString::Printf(TEXT("MI_Strip_%d"), I), NeonColours[I], 0.5f, 0, 2.5f);
	}

	UMaterialInterface* Metal = Colour(TEXT("MI_Frame"), FLinearColor(0.035f, 0.036f, 0.04f), 0.45f, 0.7f, 0);
	Keep(MakeAdvert(TEXT("SM_Board"), Keep(MakeBoardMaterial(Boards, Words)), Metal, 0.6, 3.6));
	Keep(MakeAdvert(TEXT("SM_Sign"), Keep(MakeSignMaterial(Words)), Metal, 0.3, 3.6));
	Keep(MakeBar(Keep(MakeMarkerMaterial())));
	Keep(MakeCard(TEXT("SM_MarkerSign"), Keep(MakeMarkerSignMaterial(Words))));
	Keep(MakeCard(TEXT("SM_Halo"), Keep(MakeHaloMaterial())));
	Keep(MakeBeam(Keep(MakeBeamMaterial())));

	constexpr int32 NoiseSize = 512;
	TArray<FColor> Noise;
	Noise.SetNumUninitialized(NoiseSize * NoiseSize);
	ParallelFor(NoiseSize, [&](int32 Y)
	{
		for (int32 X = 0; X < NoiseSize; ++X)
		{
			const float U = float(X) / NoiseSize;
			const float V = float(Y) / NoiseSize;
			const auto Byte = [](float Value) { return uint8(FMath::Clamp(FMath::RoundToInt32(Value * 255), 0, 255)); };
			const float Bend = Cloud(U * 4, V * 4, Seed + 601);
			Noise[Y * NoiseSize + X] = FColor(Byte(Cloud(U * 7 + Bend * 2.5f, V * 7 - Bend * 2, Seed + 602)), Byte(Cloud(U * 5 - Bend, V * 5 + Bend, Seed + 603)), 0);
		}
	});
	UTexture2D* NoiseTexture = Keep(SaveTexture(LookPath(TEXT("T_Noise")), NoiseSize, Noise, TC_BC7, false));
	Keep(MakeCard(TEXT("SM_Puff"), Keep(MakePuffMaterial(NoiseTexture))));

	FVanMaterials Van;
	UMaterialInstanceConstant* CabPaint = TexturedInstance(LookPath(TEXT("MI_CabPaint")), City, KeepTextures(MakeCabPaint(Mix(Seed + 604))), 0);
	UMaterialEditingLibrary::SetMaterialInstanceScalarParameterValue(CabPaint, TEXT("Rain"), 0.05f);
	UMaterialEditingLibrary::UpdateMaterialInstance(CabPaint);
	Van.Paint = Keep(CabPaint);
	Van.Patch = Colour(TEXT("MI_Patch"), FLinearColor(0.19f, 0.19f, 0.2f), 0.5f, 0.5f, 0);
	Van.Dark = Colour(TEXT("MI_VanDark"), FLinearColor(0.03f, 0.03f, 0.033f), 0.5f, 0.6f, 0);
	Van.Pipe = Colour(TEXT("MI_VanPipe"), FLinearColor(0.22f, 0.085f, 0.04f), 0.45f, 0.7f, 0);
	Van.Hose = Colour(TEXT("MI_VanHose"), FLinearColor(0.55f, 0.1f, 0.02f), 0.5f, 0, 0);
	Van.Glass = Colour(TEXT("MI_VanGlass"), FLinearColor(0.008f, 0.012f, 0.014f), 0.06f, 0, 0);
	Van.White = Colour(TEXT("MI_VanWhite"), FLinearColor(1, 0.75f, 0.35f), 0.3f, 0, 40);
	Van.Red = Colour(TEXT("MI_VanRed"), FLinearColor(1, 0.02f, 0.01f), 0.3f, 0, 6);
	Van.Blue = Colour(TEXT("MI_VanBlue"), FLinearColor(0.02f, 0.12f, 1), 0.3f, 0, 30);
	Van.Teal = Colour(TEXT("MI_VanTeal"), FLinearColor(0.01f, 0.8f, 0.62f), 0.3f, 0, 5);
	Van.Sign = Keep(MakeRoofSignMaterial(Words));
	UMaterialInterface* Yellow = Van.Paint;
	Van.Paint = Colour(TEXT("MI_PolicePaint"), FLinearColor(0.02f, 0.05f, 0.2f), 0.25f, 0.4f, 0);
	Keep(MakeVan(LookPath(TEXT("SM_Police")), EVan::Police, Van));
	FFinish Painted;
	Painted.Colour = Paints[0]; // For one that gets no paint from the game
	Painted.Rough = 0.3;
	Painted.Metal = 0.4;
	Painted.bPainted = true;
	UMaterialInterface* AnyPaint = Keep(VehicleInstance(LookPath(TEXT("MI_VanPaint")), Vehicle, Painted));
	Van.Paint = AnyPaint;
	Keep(MakeVan(LookPath(TEXT("SM_Van")), EVan::Traffic, Van));
	Keep(MakeVan(LookPath(TEXT("SM_VanSimple")), EVan::Simple, Van));

	// The rest have models. Without its file, a vehicle is one of the shapes above at its own size
	int32 Models = 0;
	int32 Missing = 0;
	for (int32 Kind = int32(EVehicle::Cab); Kind < VehicleCount; ++Kind)
	{
		const FVehicleInfo& Info = VehicleInfo(EVehicle(Kind));
		const bool bCab = EVehicle(Kind) == EVehicle::Cab;
		Van.Paint = bCab ? Yellow : AnyPaint;
		for (const bool bSimple : {false, true})
		{
			const FString File = Vehicles.IsEmpty() ? FString() : VehicleFile(EVehicle(Kind), bSimple, Vehicles);
			if (!File.IsEmpty() && FPaths::FileExists(File))
			{
				UStaticMesh* Mesh = MakeModel(File, Info.Name, bSimple, Vehicle, Van.Sign, Info.Size.Z, VehicleGlow, KeepAsset);
				if (!Mesh)
				{
					return false;
				}
				Keep(Mesh);
				++Models;
				continue;
			}
			if (!File.IsEmpty())
			{
				UE_LOG(LogCabGenerate, Warning, TEXT("There is no %s, so a simple shape is used"), *FPaths::GetCleanFilename(File));
				++Missing;
			}
			Keep(MakeVan(VehiclePath(Info.Name, bSimple), bSimple ? EVan::Simple : bCab ? EVan::Hackney : EVan::Traffic, Van, Info.Size));
		}
	}
	UE_LOG(LogCabGenerate, Display, TEXT("CabTest vehicles: %d models, %d of their files missing"), Models, Missing);
	return true;
}

#endif
