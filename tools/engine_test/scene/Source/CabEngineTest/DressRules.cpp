#include "DressRules.h"

#include "Chance.h"

namespace CabTest
{
	bool LoadDressSettings(const FString& Path, FDressSettings& Out, FString& Error)
	{
		FDressSettings D;
		TArray<FNumberKey> Keys = {
			{TEXT("gorge_homes"), &D.GorgeHomes, nullptr, 0, 100},
			{TEXT("sun_height_deg"), &D.SunHeight, nullptr, -10, 90},
			{TEXT("exposure_low_ev"), &D.ExposureLow, nullptr, -10, 20},
			{TEXT("exposure_high_ev"), &D.ExposureHigh, nullptr, -10, 20},
			{TEXT("motion_blur"), &D.MotionBlur, nullptr, 0, 1},
			{TEXT("fog_volume_m"), &D.FogVolume, nullptr, 10, 5000},
			{TEXT("fog_grid_pixels"), nullptr, &D.FogGridPixels, 4, 64},
			{TEXT("fog_grid_slices"), nullptr, &D.FogGridSlices, 16, 256},
			{TEXT("hidden_part"), &D.Hidden, nullptr, 1e-12, 1},
			{TEXT("board_reach_m"), &D.BoardReach, nullptr, 0, 10000},
			{TEXT("dress_blocks_per_frame"), nullptr, &D.BlocksPerFrame, 1, 1000},
			{TEXT("dress_blocks_per_s"), nullptr, &D.BlocksPerSecond, 1, 100000},
			{TEXT("dress_look_every_s"), &D.PlanEvery, nullptr, 0, 10},
			{TEXT("board_glow"), &D.BoardGlow, nullptr, 0, 1000},
			{TEXT("sign_glow"), &D.SignGlow, nullptr, 0, 1000},
			{TEXT("halo_glow"), &D.Halo, nullptr, 0, 1000},
			{TEXT("halo_fade"), &D.HaloFade, nullptr, 0, 1},
			{TEXT("advert_lights"), nullptr, &D.AdvertLights, 0, 200},
			{TEXT("advert_light_cd"), &D.AdvertPower, nullptr, 0, 1e6},
			{TEXT("advert_light_most_cd"), &D.AdvertPowerMost, nullptr, 0, 1e8},
			{TEXT("headlight_cd"), &D.HeadlightPower, nullptr, 0, 1e6},
			{TEXT("headlight_deg"), &D.HeadlightAngle, nullptr, 1, 160},
			{TEXT("roof_sign_cd"), &D.RoofSignPower, nullptr, 0, 1e6},
			{TEXT("searchlight_cd"), &D.SearchlightPower, nullptr, 0, 1e6},
			{TEXT("lamp_fog"), &D.LampFog, nullptr, 0, 100},
			{TEXT("beam_glow"), &D.Beam, nullptr, 0, 100},
			{TEXT("trim_light"), &D.TrimLight, nullptr, 0, 100},
			{TEXT("wall_lamps"), &D.WallLamps, nullptr, 0, 100},
			{TEXT("marker_light"), &D.MarkerLight, nullptr, 0, 1000},
			{TEXT("marker_thick_times"), &D.MarkerThick, nullptr, 1, 5},
			{TEXT("vehicle_glow"), &D.VehicleGlow, nullptr, 0, 100},
			{TEXT("vehicle_light"), &D.VehicleLight, nullptr, 0, 100},
			{TEXT("giant_full_m"), &D.GiantFull, nullptr, 0, 10000},
			{TEXT("low_sun"), &D.LowSun, nullptr, 0, 1},
			{TEXT("low_sky"), &D.LowSky, nullptr, 0, 1},
			{TEXT("low_trim_light"), &D.LowTrimLight, nullptr, 0, 100},
			{TEXT("wisps"), nullptr, &D.Wisps, 0, 500},
			{TEXT("trail_puffs"), nullptr, &D.TrailPuffs, 0, 500},
			{TEXT("trail_cars"), nullptr, &D.TrailCars, 0, 100},
			{TEXT("car_puffs"), nullptr, &D.CarPuffs, 0, 100},
			{TEXT("puff_m"), &D.PuffSize, nullptr, 0.1, 100},
			{TEXT("puff_growth_mps"), &D.PuffGrowth, nullptr, 0, 100},
			{TEXT("puff_strength"), &D.PuffStrength, nullptr, 0, 1},
		};
		const TCHAR* const MoodNames[5][5] = {
			{TEXT("sump_fog_red"), TEXT("sump_fog_green"), TEXT("sump_fog_blue"), TEXT("sump_daylight"), TEXT("sump_details")},
			{TEXT("shade_fog_red"), TEXT("shade_fog_green"), TEXT("shade_fog_blue"), TEXT("shade_daylight"), TEXT("shade_details")},
			{TEXT("middles_fog_red"), TEXT("middles_fog_green"), TEXT("middles_fog_blue"), TEXT("middles_daylight"), TEXT("middles_details")},
			{TEXT("glassline_fog_red"), TEXT("glassline_fog_green"), TEXT("glassline_fog_blue"), TEXT("glassline_daylight"), TEXT("glassline_details")},
			{TEXT("halo_fog_red"), TEXT("halo_fog_green"), TEXT("halo_fog_blue"), TEXT("halo_daylight"), TEXT("halo_details")},
		};
		for (int32 Layer = 0; Layer < 5; ++Layer)
		{
			FMood& Mood = D.Moods[Layer];
			Keys.Add({MoodNames[Layer][0], &Mood.Red, nullptr, 0, 100});
			Keys.Add({MoodNames[Layer][1], &Mood.Green, nullptr, 0, 100});
			Keys.Add({MoodNames[Layer][2], &Mood.Blue, nullptr, 0, 100});
			Keys.Add({MoodNames[Layer][3], &Mood.Daylight, nullptr, 0, 1});
			Keys.Add({MoodNames[Layer][4], &D.Details[Layer], nullptr, 0, 100});
		}
		if (!ReadNumbers(Path, Keys, Error))
		{
			return false;
		}
		Out = D;
		return true;
	}

	FMood MoodAt(double Height, const FLookSettings& Look, const FDressSettings& Dress)
	{
		const double Floors[] = {0, Look.SumpTopFloor, Look.ShadeTopFloor, Look.MiddlesTopFloor, Look.GlasslineTopFloor, 1000};
		const double Floor = Height / Look.FloorHeight;
		const auto Middle = [&](int32 Layer) { return (Floors[Layer] + Floors[Layer + 1]) / 2; };
		int32 Below = 0;
		while (Below < 3 && Floor > Middle(Below + 1))
		{
			++Below;
		}
		const double Part = FMath::Clamp((Floor - Middle(Below)) / (Middle(Below + 1) - Middle(Below)), 0.0, 1.0);
		const FMood& A = Dress.Moods[Below];
		const FMood& B = Dress.Moods[Below + 1];
		return {FMath::Lerp(A.Red, B.Red, Part), FMath::Lerp(A.Green, B.Green, Part), FMath::Lerp(A.Blue, B.Blue, Part), FMath::Lerp(A.Daylight, B.Daylight, Part)};
	}

	double Haze(double Height, const FLookSettings& Look)
	{
		// The air at the bottom of the Halo counts as clear. The square root, because a beam in thin fog
		// is seen through more of it.
		const double Clear = FogDensity(Look.GlasslineTopFloor * Look.FloorHeight, Look);
		const double Full = -FMath::Loge(Look.ViewEnd) / Look.SumpView;
		return FMath::Sqrt(FMath::Clamp((FogDensity(Height, Look) - Clear) / (Full - Clear), 0.0, 1.0));
	}

	TArray<FDetail> DetailsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look, const FDressSettings& Dress)
	{
		constexpr double Gap = 1.5;  // Between two details
		constexpr double Edge = 4.5; // From the corners of a tower, clear of the details round the corner
		TArray<FDetail> Details;
		const TArray<FTower> Towers = TowersIn(Block, Settings);
		FChance Chance({Settings.Seed, 21, Block.X, Block.Y, Block.Z});
		for (int32 Piece = 0; Piece < Towers.Num(); ++Piece)
		{
			const FBox Tower(Towers[Piece].Centre - Towers[Piece].Size / 2, Towers[Piece].Centre + Towers[Piece].Size / 2);
			for (int32 Wall = 0; Wall < 4; ++Wall)
			{
				const int32 Axis = Wall / 2;
				const int32 Side = 1 - Axis;
				const bool bHigh = Wall % 2 == 1;
				const double Face = bHigh ? Tower.Max[Axis] : Tower.Min[Axis];
				FVector Facing = FVector::ZeroVector;
				Facing[Axis] = bHigh ? 1 : -1;
				const double Width = Tower.Max[Side] - Tower.Min[Side];
				const double Height = Tower.Max.Z - Tower.Min.Z;
				const int32 First = Details.Num();

				// Depth is measured inwards from the outside of the tower.
				const auto Add = [&](EDetailKind Kind, const FVector& Size, double From, double Bottom)
				{
					FDetail Detail;
					Detail.Kind = Kind;
					Detail.Facing = Facing;
					FVector Min, Max;
					Min[Side] = From;
					Max[Side] = From + Size.X;
					Min[Axis] = bHigh ? Face - Size.Z : Face;
					Max[Axis] = Min[Axis] + Size.Z;
					Min.Z = Bottom;
					Max.Z = Bottom + Size.Y;
					Detail.Box = FBox(Min, Max);
					for (int32 I = First; I < Details.Num(); ++I)
					{
						if (Details[I].Box.ExpandBy(Gap).Intersect(Detail.Box))
						{
							return;
						}
					}
					Details.Add(Detail);
				};

				const FVector Middle((Tower.Min + Tower.Max) / 2);
				FVector OnWall = Middle;
				OnWall[Axis] = Face;
				const bool bGorge = InGorge(OnWall, Look);
				const double PerThousand = bGorge ? Dress.GorgeHomes : Dress.Details[int32(LayerAt(Middle.Z, Look))];
				const double Wanted = PerThousand * Width * Height / 1000;
				const int32 Count = int32(Wanted) + (Chance.Next() < FMath::Frac(Wanted));
				for (int32 I = 0; I < Count; ++I)
				{
					const double Luck = Chance.Next();
					const EDetailKind Kind = bGorge && Luck < 0.8 ? EDetailKind::Homes : EDetailKind(int32(Chance.Next() * int32(EDetailKind::Ledge)));
					FVector Size = DetailSizes[int32(Kind)] * Chance.Between(0.8, 1.2);
					Size.Z = DetailSizes[int32(Kind)].Z * Towers[Piece].Size[Axis] / 160; // As deep as the space in front of the wall. See PieceSize
					const double Across = Chance.Next();
					const double Up = Chance.Next();
					if (Size.X + 2 * Edge <= Width && Size.Y + 2 * Gap <= Height)
					{
						Add(Kind, Size, FMath::Lerp(Tower.Min[Side] + Edge, Tower.Max[Side] - Edge - Size.X, Across), FMath::Lerp(Tower.Min.Z + Gap, Tower.Max.Z - Gap - Size.Y, Up));
					}
				}

				// Where the piece above stands further back there is a ledge, with clutter on it.
				if (Piece == 0 && Towers.Num() > 1 && LayerAt(Tower.Max.Z, Look) < ELayer::Halo)
				{
					const double Above = Towers[1].Centre[Axis] + Facing[Axis] * Towers[1].Size[Axis] / 2;
					const double Ledge = (Face - Above) * Facing[Axis];
					const FVector& Native = DetailSizes[int32(EDetailKind::Ledge)];
					if (Ledge > Native.Z + 0.1)
					{
						for (double From = Tower.Min[Side] + Edge; From + Native.X * 1.2 + Edge < Tower.Max[Side]; From += Native.X * 1.2 + Gap)
						{
							const double Scale = Chance.Between(0.8, 1.2);
							if (Chance.Next() < 0.6)
							{
								Add(EDetailKind::Ledge, FVector(Native.X * Scale, FMath::Min(Native.Y * Scale, Towers[1].Size.Z), Native.Z), From, Tower.Max.Z);
							}
						}
					}
				}
			}
		}
		return Details;
	}

	TArray<FBlock> SeenBlocks(const TArray<FViewer>& Viewers, double Reach, const FSettings& Settings, const FLookSettings& Look, const FDressSettings& Dress)
	{
		TArray<FVector, TInlineAllocator<4>> Eyes;
		for (const FViewer& Viewer : Viewers)
		{
			Eyes.Add(Viewer.Position);
			if (Viewer.Velocity.Z < -Settings.TrafficMinSpeedKmh / 3.6)
			{
				Eyes.Add(Viewer.Position + Viewer.Velocity * Settings.LoadAhead / 2);
			}
		}
		const double Thickest = -FMath::Loge(Dress.Hidden); // Of all the fog in front of something that still shows
		struct FFound
		{
			double Away;
			FBlock Block;
		};
		TArray<FFound> Found;
		TSet<FBlock> Known;
		const int32 HalfX = FMath::RoundToInt32(Settings.CityHalfWidth / Settings.BlockSize.X);
		const int32 HalfY = FMath::RoundToInt32(Settings.CityHalfWidth / Settings.BlockSize.Y);
		const int32 Floors = FMath::RoundToInt32(Settings.CityHeight / Settings.BlockSize.Z);
		for (int32 E = 0; E < Eyes.Num(); ++E)
		{
			const FBlock From = BlockAt(Eyes[E] - Reach, Settings);
			const FBlock To = BlockAt(Eyes[E] + Reach, Settings);
			// The fog on the way is the same for every block of one height, so it is worked out only once.
			TArray<double, TInlineAllocator<16>> Fog;
			for (int32 Z = From.Z; Z <= To.Z; ++Z)
			{
				Fog.Add(AverageFog(Eyes[E].Z, FMath::Clamp(Eyes[E].Z, Z * Settings.BlockSize.Z, (Z + 1) * Settings.BlockSize.Z), Look));
			}
			for (int32 X = FMath::Max(From.X, -HalfX); X <= FMath::Min(To.X, HalfX - 1); ++X)
			{
				for (int32 Y = FMath::Max(From.Y, -HalfY); Y <= FMath::Min(To.Y, HalfY - 1); ++Y)
				{
					for (int32 Z = FMath::Max(From.Z, 0); Z <= FMath::Min(To.Z, Floors - 1); ++Z)
					{
						const FVector Low = FVector(X, Y, Z) * Settings.BlockSize;
						const FVector Nearest = FBox(Low, Low + Settings.BlockSize).GetClosestPointTo(Eyes[E]);
						const double Away = FVector::DistSquared(Nearest, Eyes[E]);
						if (Away > Reach * Reach)
						{
							continue;
						}
						if (Away * FMath::Square(Fog[Z - From.Z]) > FMath::Square(Thickest))
						{
							continue;
						}
						bool bKnown = false;
						if (Eyes.Num() > 1)
						{
							Known.Add({X, Y, Z}, &bKnown);
						}
						if (!bKnown)
						{
							Found.Add({Away, {X, Y, Z}});
						}
					}
				}
			}
		}
		Found.Sort([](const FFound& A, const FFound& B) { return A.Away < B.Away; });
		TArray<FBlock> Blocks;
		Blocks.Reserve(Found.Num());
		for (const FFound& F : Found)
		{
			Blocks.Add(F.Block);
		}
		return Blocks;
	}

	int32 BlocksToDress(double Since, const FDressSettings& Dress)
	{
		constexpr double Longest = 0.1; // After a longer stop, catching up at once would only make another one
		return FMath::Max(Dress.BlocksPerFrame, FMath::RoundToInt32(FMath::Clamp(Since, 0.0, Longest) * Dress.BlocksPerSecond));
	}

	bool StripsWork(int32 Asset, const FSettings& Settings, const FSceneSettings& Scene, const FLookSettings& Look)
	{
		const double Height = (Asset / Settings.TowerVariants + 0.5) * Settings.CityHeight / Scene.TowerLayers;
		const ELayer Layer = LayerAt(Height, Look);
		if (Layer >= ELayer::Glassline)
		{
			return false;
		}
		const double Dead = Layer == ELayer::Sump ? Look.SumpAdverts.Dead : Layer == ELayer::Shade ? Look.ShadeAdverts.Dead : Look.MiddlesAdverts.Dead;
		return FChance({Settings.Seed, 22, Asset}).Next() >= Dead;
	}
}
