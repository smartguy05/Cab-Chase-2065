#include "CityRules.h"

#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Templates/Sorting.h"
#include "Templates/TypeHash.h"

namespace CabTest
{
	namespace
	{
		constexpr double KmhToMps = 1.0 / 3.6;

		// ---- Chance ----

		uint32 Hash(std::initializer_list<int32> Values)
		{
			uint32 Result = 0;
			for (const int32 Value : Values)
			{
				Result = UE::Private::MurmurFinalize32(Result * 31 + uint32(Value) + 0x9e3779b9u);
			}
			return Result;
		}

		// A repeatable series of numbers. The same start always gives the same series.
		struct FChance
		{
			uint32 State;

			explicit FChance(std::initializer_list<int32> Values) : State(Hash(Values)) {}

			// From 0 up to, but not including, 1.
			double Next()
			{
				State += 0x9e3779b9u;
				return UE::Private::MurmurFinalize32(State) / 4294967296.0;
			}

			double Between(double Low, double High) { return Low + (High - Low) * Next(); }
		};

		// ---- The city's size in blocks ----

		struct FCitySize
		{
			int32 HalfX;
			int32 HalfY;
			int32 Floors;

			explicit FCitySize(const FSettings& S)
				: HalfX(FMath::FloorToInt32(S.CityHalfWidth / S.BlockSize.X))
				, HalfY(FMath::FloorToInt32(S.CityHalfWidth / S.BlockSize.Y))
				, Floors(FMath::FloorToInt32(S.CityHeight / S.BlockSize.Z))
			{
			}

			bool Contains(const FBlock& B) const
			{
				return B.X >= -HalfX && B.X < HalfX && B.Y >= -HalfY && B.Y < HalfY && B.Z >= 0 && B.Z < Floors;
			}
		};

		// ---- The flying loop, used by busy and split ----

		constexpr int32 LoopBlocks = 4;       // Each side of the loop is this many blocks long
		constexpr int32 SplitBlocksAside = 4; // How far each split loop is from the centre of the city
		constexpr double LoopRise = 40;       // It climbs and sinks this far, in metres

		// A rectangle with round corners, along the middles of canyons.
		struct FLoop
		{
			double Radius;
			double Bend;      // Length of one corner
			double Straight[2];
			double Length;
			double MeanSpeed;
			double MinSpeed;

			explicit FLoop(const FSettings& S)
				: Radius(S.CanyonMin)
				, Bend(UE_DOUBLE_HALF_PI * Radius)
				, Straight{LoopBlocks * S.BlockSize.X - 2 * Radius, LoopBlocks * S.BlockSize.Y - 2 * Radius}
				, Length(2 * (Straight[0] + Straight[1]) + 4 * Bend)
				, MeanSpeed(Length / S.BusyLoop)
				, MinSpeed(S.BusyMinSpeedKmh * KmhToMps)
			{
			}

			double MaxSpeed() const { return 2 * MeanSpeed - MinSpeed; }
		};

		FVector LoopPosition(double Time, const FVector& Centre, const FSettings& S)
		{
			const FLoop Loop(S);

			// Slowest in each corner and fastest halfway along each side.
			const double Turn = FMath::Frac(Time / S.BusyLoop);
			const double Wave = 4 * UE_DOUBLE_TWO_PI;
			const double Travelled = Loop.Length * Turn - (Loop.MeanSpeed - Loop.MinSpeed) * S.BusyLoop / Wave * FMath::Sin(Wave * Turn);

			// Each side runs from the middle of one corner to the middle of the next.
			double Along = FMath::Clamp(Travelled, 0.0, Loop.Length);
			int32 Side = 0;
			while (Side < 3 && Along >= Loop.Straight[Side % 2] + Loop.Bend)
			{
				Along -= Loop.Straight[Side % 2] + Loop.Bend;
				++Side;
			}
			const double Straight = Loop.Straight[Side % 2];
			const double OnStraight = FMath::Clamp(Along - Loop.Bend / 2, 0.0, Straight);
			const double Angle = (Along - Loop.Bend / 2 - OnStraight) / Loop.Radius; // -45 to 45 degrees, 0 on the straight

			// Halfway along each side it swings out, close to the towers.
			const double Swing = FMath::Max(0.0, S.CanyonMin / 2 - 2 * S.TowerClearanceMin);
			const double Out = Loop.Radius + Swing * FMath::Square(FMath::Sin(UE_DOUBLE_PI * Along / (Straight + Loop.Bend)));
			const double Forward = Loop.Radius + OnStraight + Out * FMath::Sin(Angle);
			const double Inward = Loop.Radius - Out * FMath::Cos(Angle);

			const double HalfX = LoopBlocks * S.BlockSize.X / 2;
			const double HalfY = LoopBlocks * S.BlockSize.Y / 2;
			const double Height = LoopRise * FMath::Sin(UE_DOUBLE_TWO_PI * Travelled / Loop.Length);
			switch (Side)
			{
			case 0: return Centre + FVector(-HalfX + Forward, -HalfY + Inward, Height);
			case 1: return Centre + FVector(HalfX - Inward, -HalfY + Forward, Height);
			case 2: return Centre + FVector(HalfX - Forward, HalfY - Inward, Height);
			default: return Centre + FVector(-HalfX + Inward, HalfY - Forward, Height);
			}
		}

		// The view widens above the normal top speed, and is widest halfway to full boost speed.
		double FovAt(double Speed, const FSettings& S)
		{
			const double Top = S.BusyTopSpeedKmh * KmhToMps;
			const double Boost = S.BoostSpeedKmh * KmhToMps;
			return FMath::Lerp(S.Fov, S.FovBoost, FMath::SmoothStep(Top, (Top + Boost) / 2, Speed));
		}

		FCamera LoopCamera(double Time, const FVector& Centre, const FSettings& S)
		{
			constexpr double Step = 1e-4;
			FCamera Camera;
			Camera.Position = LoopPosition(Time, Centre, S);
			Camera.Velocity = (LoopPosition(Time + Step, Centre, S) - LoopPosition(Time - Step, Centre, S)) / (2 * Step);
			Camera.Direction = Camera.Velocity.GetSafeNormal();
			Camera.Fov = FovAt(Camera.Velocity.Size(), S);
			return Camera;
		}

		FCamera DropCamera(double Time, const FSettings& S)
		{
			// Tilted a little, so that the towers going past fill more of the view than the ground.
			constexpr double TiltDegrees = 20;
			const double Now = FMath::Clamp(Time, 0.0, S.DropRecord);
			const double Gaining = FMath::Min(Now, S.DropAccelerate);
			const double Speed = S.DropSpeed * Gaining / S.DropAccelerate;
			const double Fallen = Speed * Gaining / 2 + S.DropSpeed * (Now - Gaining);

			FCamera Camera;
			Camera.Position = FVector(0, 0, S.DropStart - Fallen);
			Camera.Velocity = FVector(0, 0, Time > S.DropRecord ? 0 : -Speed); // It stops when the recording ends
			Camera.Direction = FVector(FMath::Sin(FMath::DegreesToRadians(TiltDegrees)), 0, -FMath::Cos(FMath::DegreesToRadians(TiltDegrees)));
			Camera.Fov = FovAt(Speed, S);
			return Camera;
		}

		// ---- Traffic places ----
		// Cars move through the world, not with the viewer. Each car stands for a row of cars that
		// repeats for ever, and the one in the row that is in range is used. Turn says which one.

		struct FPlace
		{
			double At = 0;
			double Direction = 1; // -1 if it was turned back at the edge of the city
			int32 Turn = 0;
		};

		FPlace Repeat(double Value, double Middle, double Period)
		{
			const double Turn = FMath::FloorToDouble((Middle - Value) / Period + 0.5);
			return {Value + Turn * Period, 1, int32(Turn)};
		}

		// A place outside the city is mirrored at its edge. That only ever brings it closer to a
		// viewer who is inside.
		double Mirror(double At, double Low, double High)
		{
			return At < Low ? 2 * Low - At : At > High ? 2 * High - At : At;
		}

		// Within Reach of the viewer.
		FPlace Around(double Value, double Viewer, double Reach, double Low, double High)
		{
			const FPlace Place = Repeat(Value, Viewer, 2 * Reach);
			const double Mirrored = Mirror(Place.At, Low, High);
			if (Mirrored != Place.At)
			{
				return {Mirrored, -1, int32(Hash({Place.Turn, Place.At < Low}))};
			}
			return Place;
		}

		// Between Inner and Outer from the viewer, on the side asked for if that is in the city.
		FPlace Beyond(double Value, double Viewer, double Inner, double Outer, double Side, double Low, double High)
		{
			FPlace Place = Repeat(Value, Viewer + Side * (Inner + Outer) / 2, Outer - Inner);
			if (Place.At < Low || Place.At > High)
			{
				Side = -Side;
				Place = Repeat(Value, Viewer + Side * (Inner + Outer) / 2, Outer - Inner);
			}
			Place.Turn = int32(Hash({Place.Turn, Side > 0}));
			return Place;
		}

		// ---- Loading ----

		// How far a stretch from From to To is from each block along one axis, squared.
		using FGaps = TArray<double, TInlineAllocator<64>>;

		FGaps GapsSquared(double From, double To, int32 First, int32 Count, double Size)
		{
			FGaps Gaps;
			for (int32 I = First; I < First + Count; ++I)
			{
				Gaps.Add(FMath::Square(FMath::Max3(I * Size - FMath::Max(From, To), FMath::Min(From, To) - (I + 1) * Size, 0.0)));
			}
			return Gaps;
		}

		// The nearest a moving point comes to a box in the next Seconds, squared. The distance to a
		// box first falls and then rises, so halving the time again and again finds the lowest point.
		double NearestSquared(const FBox& Box, const FViewer& Viewer, double Seconds)
		{
			double Early = 0;
			double Late = Seconds;
			for (int32 I = 0; I < 24; ++I)
			{
				const double Middle = (Early + Late) / 2;
				const FVector Point = Viewer.Position + Viewer.Velocity * Middle;
				const bool bLeaving = (Point - Box.GetClosestPointTo(Point)).Dot(Viewer.Velocity) > 0;
				(bLeaving ? Late : Early) = Middle;
			}
			return FMath::Min(Box.ComputeSquaredDistanceToPoint(Viewer.Position + Viewer.Velocity * Early),
				Box.ComputeSquaredDistanceToPoint(Viewer.Position + Viewer.Velocity * Late));
		}

		// ---- Settings ----

		struct FKey
		{
			const TCHAR* Name;
			double* Number; // One of these two is set
			int32* Whole;
			double Least;
			double Most;
		};
	}

	bool LoadSettings(const FString& Path, FSettings& Out, FString& Error)
	{
		Error.Reset();
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			Error = FString::Printf(TEXT("Cannot read %s"), *Path);
			return false;
		}
		TSharedPtr<FJsonObject> Json;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, Json) || !Json)
		{
			Error = FString::Printf(TEXT("%s is not valid JSON: %s"), *Path, *Reader->GetErrorMessage());
			return false;
		}

		FSettings S;
		const FKey Keys[] = {
			{TEXT("seed"), nullptr, &S.Seed, double(MIN_int32), double(MAX_int32)},
			{TEXT("city_half_width_m"), &S.CityHalfWidth, nullptr, 1, 10000},
			{TEXT("city_height_m"), &S.CityHeight, nullptr, 1, 10000},
			{TEXT("block_x_m"), &S.BlockSize.X, nullptr, 50, 1000},
			{TEXT("block_y_m"), &S.BlockSize.Y, nullptr, 50, 1000},
			{TEXT("block_z_m"), &S.BlockSize.Z, nullptr, 50, 1000},
			{TEXT("canyon_min_m"), &S.CanyonMin, nullptr, 10, 1000},
			{TEXT("canyon_max_m"), &S.CanyonMax, nullptr, 10, 1000},
			{TEXT("drop_shaft_width_m"), &S.DropShaftWidth, nullptr, 10, 1000},
			{TEXT("tower_variants"), nullptr, &S.TowerVariants, 1, 1000},
			{TEXT("full_detail_m"), &S.FullDetail, nullptr, 0, 10000},
			{TEXT("simple_detail_m"), &S.SimpleDetail, nullptr, 0, 10000},
			{TEXT("load_ahead_s"), &S.LoadAhead, nullptr, 0, 60},
			{TEXT("busy_min_speed_kmh"), &S.BusyMinSpeedKmh, nullptr, 1, 2000},
			{TEXT("busy_top_speed_kmh"), &S.BusyTopSpeedKmh, nullptr, 1, 2000},
			{TEXT("boost_speed_kmh"), &S.BoostSpeedKmh, nullptr, 1, 2000},
			{TEXT("busy_loop_s"), &S.BusyLoop, nullptr, 1, 3600},
			{TEXT("tower_clearance_min_m"), &S.TowerClearanceMin, nullptr, 0, 1000},
			{TEXT("tower_clearance_max_m"), &S.TowerClearanceMax, nullptr, 0, 1000},
			{TEXT("drop_start_m"), &S.DropStart, nullptr, 1, 10000},
			{TEXT("drop_speed_mps"), &S.DropSpeed, nullptr, 1, 1000},
			{TEXT("drop_accelerate_s"), &S.DropAccelerate, nullptr, 0.1, 60},
			{TEXT("drop_record_s"), &S.DropRecord, nullptr, 1, 3600},
			{TEXT("fov_deg"), &S.Fov, nullptr, 10, 170},
			{TEXT("fov_boost_deg"), &S.FovBoost, nullptr, 10, 170},
			{TEXT("camera_back_m"), &S.CameraBack, nullptr, 0, 100},
			{TEXT("camera_up_m"), &S.CameraUp, nullptr, 0, 100},
			{TEXT("camera_drop_back_m"), &S.CameraDropBack, nullptr, 0, 100},
			{TEXT("near_traffic_m"), &S.NearTraffic, nullptr, 1, 10000},
			{TEXT("simple_traffic_m"), &S.SimpleTraffic, nullptr, 1, 10000},
			{TEXT("traffic_min_speed_kmh"), &S.TrafficMinSpeedKmh, nullptr, 0, 2000},
			{TEXT("traffic_max_speed_kmh"), &S.TrafficMaxSpeedKmh, nullptr, 0, 2000},
			{TEXT("desktop_near_cars"), nullptr, &S.DesktopNearCars, 0, 100000},
			{TEXT("desktop_simple_cars"), nullptr, &S.DesktopSimpleCars, 0, 100000},
			{TEXT("deck_near_cars"), nullptr, &S.DeckNearCars, 0, 100000},
			{TEXT("deck_simple_cars"), nullptr, &S.DeckSimpleCars, 0, 100000},
		};
		for (const FKey& Key : Keys)
		{
			const TSharedPtr<FJsonValue> Value = Json->TryGetField(Key.Name);
			if (!Value)
			{
				Error = FString::Printf(TEXT("%s is missing"), Key.Name);
				return false;
			}
			if (Value->Type != EJson::Number)
			{
				Error = FString::Printf(TEXT("%s must be a number"), Key.Name);
				return false;
			}
			const double Number = Value->AsNumber();
			if (!(Number >= Key.Least && Number <= Key.Most))
			{
				Error = FString::Printf(TEXT("%s is %g, but must be from %g to %g"), Key.Name, Number, Key.Least, Key.Most);
				return false;
			}
			if (Key.Whole)
			{
				if (Number != FMath::FloorToDouble(Number))
				{
					Error = FString::Printf(TEXT("%s is %g, but must be a whole number"), Key.Name, Number);
					return false;
				}
				*Key.Whole = int32(Number);
			}
			else
			{
				*Key.Number = Number;
			}
		}

		// Values that only make sense together.
		const FLoop Loop(S);
		const double DropLength = S.DropSpeed * (S.DropRecord - S.DropAccelerate / 2);
		const auto IsWhole = [](double Number) { return FMath::IsNearlyEqual(Number, FMath::RoundToDouble(Number), 1e-6); };
		const struct { bool bGood; const TCHAR* Problem; } Rules[] = {
			{S.CanyonMin <= S.CanyonMax, TEXT("canyon_max_m must not be below canyon_min_m")},
			{S.FullDetail <= S.SimpleDetail, TEXT("simple_detail_m must not be below full_detail_m")},
			{S.BusyMinSpeedKmh <= S.BusyTopSpeedKmh, TEXT("busy_top_speed_kmh must not be below busy_min_speed_kmh")},
			{S.BusyTopSpeedKmh <= S.BoostSpeedKmh, TEXT("boost_speed_kmh must not be below busy_top_speed_kmh")},
			{S.TowerClearanceMin <= S.TowerClearanceMax, TEXT("tower_clearance_max_m must not be below tower_clearance_min_m")},
			{S.Fov <= S.FovBoost, TEXT("fov_boost_deg must not be below fov_deg")},
			{S.NearTraffic < S.SimpleTraffic, TEXT("simple_traffic_m must be above near_traffic_m")},
			{S.TrafficMinSpeedKmh <= S.TrafficMaxSpeedKmh, TEXT("traffic_max_speed_kmh must not be below traffic_min_speed_kmh")},
			{IsWhole(S.CityHeight / S.BlockSize.Z), TEXT("city_height_m must be a whole number of block_z_m")},
			{IsWhole(S.CityHalfWidth / S.BlockSize.X) && IsWhole(S.CityHalfWidth / S.BlockSize.Y), TEXT("city_half_width_m must be a whole number of block_x_m and block_y_m")},
			{S.CityHalfWidth > (SplitBlocksAside + LoopBlocks / 2) * S.BlockSize.GetMax(), TEXT("city_half_width_m is too small for the split-screen paths")},
			{S.CanyonMax < FMath::Min(S.BlockSize.X, S.BlockSize.Y), TEXT("canyon_max_m leaves no room for towers in block_x_m and block_y_m")},
			{S.DropShaftWidth <= S.CanyonMax * UE_DOUBLE_SQRT_2, TEXT("drop_shaft_width_m does not fit where two canyons of canyon_max_m cross")},
			{S.DropRecord > S.DropAccelerate && DropLength < S.DropStart && S.DropStart <= S.CityHeight, TEXT("drop_record_s, drop_speed_mps and drop_start_m do not keep the fall inside the city")},
			{Loop.MeanSpeed >= Loop.MinSpeed && Loop.MaxSpeed() <= S.BoostSpeedKmh * KmhToMps, TEXT("busy_loop_s needs speeds below busy_min_speed_kmh or above boost_speed_kmh")},
		};
		for (const auto& Rule : Rules)
		{
			if (!Rule.bGood)
			{
				Error = Rule.Problem;
				return false;
			}
		}
		Out = S;
		return true;
	}

	FBlock BlockAt(const FVector& Position, const FSettings& Settings)
	{
		const FVector Block = Position / Settings.BlockSize;
		return {FMath::FloorToInt32(Block.X), FMath::FloorToInt32(Block.Y), FMath::FloorToInt32(Block.Z)};
	}

	FString BlockName(const FBlock& Block)
	{
		return FString::Printf(TEXT("B_%+03d_%+03d_%02d"), Block.X, Block.Y, Block.Z);
	}

	TArray<FTower> TowersIn(const FBlock& Block, const FSettings& Settings)
	{
		if (!FCitySize(Settings).Contains(Block))
		{
			return {};
		}

		// Each side stands back from the edge of its column. Half of that is the same all the way up,
		// and the rest changes from piece to piece.
		const double Least = Settings.CanyonMin / 2;
		const double Most = Settings.CanyonMax / 2;
		const double Middle = (Least + Most) / 2;
		FChance Column({Settings.Seed, Block.X, Block.Y});
		double Back[4]; // West, south, east, north
		for (double& Side : Back)
		{
			Side = Column.Between(Least, Middle);
		}

		// The four towers round the Drop stand as far back as they may, to leave room for the shaft.
		const bool bAtDrop = (Block.X == 0 || Block.X == -1) && (Block.Y == 0 || Block.Y == -1);
		const int32 DropSideX = Block.X == 0 ? 0 : 2;
		const int32 DropSideY = Block.Y == 0 ? 1 : 3;

		FChance Chance({Settings.Seed, Block.X, Block.Y, Block.Z});
		const FVector Low = FVector(Block.X, Block.Y, Block.Z) * Settings.BlockSize;
		const double Split = Settings.BlockSize.Z * Chance.Between(0.3, 0.7);
		TArray<FTower> Towers;
		for (int32 Piece = 0; Piece < 2; ++Piece)
		{
			double Gap[4];
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const double Extra = Chance.Between(0, Most - Middle);
				Gap[Side] = bAtDrop && (Side == DropSideX || Side == DropSideY) ? Most : Back[Side] + Extra;
			}
			const FVector From = Low + FVector(Gap[0], Gap[1], Piece == 0 ? 0 : Split);
			const FVector To = Low + FVector(Settings.BlockSize.X - Gap[2], Settings.BlockSize.Y - Gap[3], Piece == 0 ? Split : Settings.BlockSize.Z);
			Towers.Add({(From + To) / 2, To - From, FMath::FloorToInt32(Chance.Next() * Settings.TowerVariants)});
		}
		return Towers;
	}

	TArray<FWantedBlock> WantedBlocks(const TArray<FViewer>& Viewers, const FSettings& Settings)
	{
		if (Viewers.IsEmpty())
		{
			return {};
		}

		// The order is one number for each block: detail, then distance in 1/1024 m, then whether it
		// is above the viewer. The lowest is the most urgent.
		constexpr uint32 DetailShift = 25;
		constexpr uint32 FurthestStep = (1u << 24) - 1;
		struct FEntry
		{
			uint32 Order;
			int32 Block;
		};
		const FCitySize City(Settings);
		const FVector Size = Settings.BlockSize;
		const int32 CountX = 2 * City.HalfX;
		const int32 CountY = 2 * City.HalfY;
		const int32 Count = CountX * CountY * City.Floors;
		const double Full = FMath::Square(Settings.FullDetail);
		const double Simple = FMath::Square(Settings.SimpleDetail);

		TArray<FEntry> Entries;
		Entries.SetNumUninitialized(Count);
		for (int32 V = 0; V < Viewers.Num(); ++V)
		{
			const FViewer& Viewer = Viewers[V];
			const FVector& P = Viewer.Position;
			const FVector End = P + Viewer.Velocity * Settings.LoadAhead;
			const bool bFalling = Viewer.Velocity.Z < 0;
			const FGaps GapX = GapsSquared(P.X, P.X, -City.HalfX, CountX, Size.X);
			const FGaps GapY = GapsSquared(P.Y, P.Y, -City.HalfY, CountY, Size.Y);
			const FGaps GapZ = GapsSquared(P.Z, P.Z, 0, City.Floors, Size.Z);
			// Never more than the real distance to the path, so most blocks need no closer look.
			const FGaps PathX = GapsSquared(P.X, End.X, -City.HalfX, CountX, Size.X);
			const FGaps PathY = GapsSquared(P.Y, End.Y, -City.HalfY, CountY, Size.Y);
			const FGaps PathZ = GapsSquared(P.Z, End.Z, 0, City.Floors, Size.Z);

			int32 I = 0;
			for (int32 X = 0; X < CountX; ++X)
			{
				for (int32 Y = 0; Y < CountY; ++Y)
				{
					for (int32 Z = 0; Z < City.Floors; ++Z, ++I)
					{
						const double Away = GapX[X] + GapY[Y] + GapZ[Z];
						EDetail Detail = Away <= Full ? EDetail::Full : Away <= Simple ? EDetail::Simple : EDetail::Outline;
						if (bFalling && Detail != EDetail::Full && PathX[X] + PathY[Y] + PathZ[Z] <= Full)
						{
							const FVector Low = FVector(X - City.HalfX, Y - City.HalfY, Z) * Size;
							if (NearestSquared(FBox(Low, Low + Size), Viewer, Settings.LoadAhead) <= Full)
							{
								Detail = EDetail::Full;
							}
						}
						const uint32 Step = uint32(FMath::Min(FMath::Sqrt(Away) * 1024, double(FurthestStep)));
						const uint32 Above = bFalling && Z * Size.Z > P.Z;
						uint32 Order = Step << 1 | Above;
						uint32 BestDetail = uint32(Detail);
						if (V > 0)
						{
							// Best detail and nearest distance, which may come from different viewers.
							const uint32 Before = Entries[I].Order;
							BestDetail = FMath::Min(BestDetail, Before >> DetailShift);
							Order = FMath::Min(Order, Before & ((1u << DetailShift) - 1));
						}
						Entries[I] = {BestDetail << DetailShift | Order, I};
					}
				}
			}
		}

		TArray<FEntry> Sorted;
		Sorted.SetNumUninitialized(Count);
		RadixSort32(Sorted.GetData(), Entries.GetData(), Count, [](const FEntry& Entry) { return Entry.Order; });

		TArray<FWantedBlock> Wanted;
		Wanted.Reserve(Count);
		for (const FEntry& Entry : Sorted)
		{
			const int32 Column = Entry.Block / City.Floors;
			Wanted.Add({{Column / CountY - City.HalfX, Column % CountY - City.HalfY, Entry.Block % City.Floors}, EDetail(Entry.Order >> DetailShift)});
		}
		return Wanted;
	}

	FCamera CameraAt(EMode Mode, double Time, int32 Player, const FSettings& Settings)
	{
		switch (Mode)
		{
		case EMode::Drop:
			return DropCamera(Time, Settings);
		case EMode::Split:
		{
			// Two separate loops, west and east of the Drop, at different heights.
			const double Side = Player == 0 ? -1 : 1;
			const double Height = Player == 0 ? 0.35 : 0.6;
			return LoopCamera(Time, FVector(Side * SplitBlocksAside * Settings.BlockSize.X, 0, Height * Settings.CityHeight), Settings);
		}
		default:
			return LoopCamera(Time, FVector(0, 0, Settings.CityHeight / 2), Settings);
		}
	}

	FTrafficCounts TrafficCounts(EMachine Machine, int32 ViewerCount, const FSettings& Settings)
	{
		const int32 Viewers = FMath::Max(1, ViewerCount);
		return Machine == EMachine::Desktop
			? FTrafficCounts{Settings.DesktopNearCars / Viewers, Settings.DesktopSimpleCars / Viewers}
			: FTrafficCounts{Settings.DeckNearCars / Viewers, Settings.DeckSimpleCars / Viewers};
	}

	FTrafficCar TrafficAt(int32 Index, double Time, const FViewer& Viewer, const FTrafficCounts& Counts, const FSettings& Settings)
	{
		// Cars fly level along canyons. Every canyon is clear for half its least width each side of
		// its middle, at every height, so a car that keeps to that never meets a tower.
		constexpr double WallGap = 2;
		constexpr int32 Lines = 3; // Simple cars use the three nearest canyons in each direction
		const double LaneReach = Settings.CanyonMin / 2 - WallGap;
		const double CityEdge = Settings.CityHalfWidth;
		const FVector& P = Viewer.Position;

		FChance Chance({Settings.Seed, Index});
		int32 Along = Chance.Next() < 0.5 ? 0 : 1; // The axis it flies along
		const double Way = Chance.Next() < 0.5 ? -1 : 1;
		const double Lane = Way * LaneReach * Chance.Next(); // Each direction has its own side
		const double Speed = Way * KmhToMps * Chance.Between(Settings.TrafficMinSpeedKmh, Settings.TrafficMaxSpeedKmh);
		const double Start = Chance.Next();
		const double StartHeight = Chance.Next();
		const double Choice = Chance.Next();
		const double Side = Chance.Next() < 0.5 ? -1 : 1;

		int32 Line;
		FPlace Forward;
		FPlace Height;
		if (Index < Counts.Near)
		{
			// The canyon the viewer is in. Where two cross, cars change over at different moments.
			const auto NearestLine = [&](int32 Axis) { return FMath::RoundToInt32(P[Axis] / Settings.BlockSize[Axis]); };
			const auto FromLine = [&](int32 Axis) { return FMath::Abs(P[Axis] - NearestLine(Axis) * Settings.BlockSize[Axis]); };
			const double HalfCanyon = Settings.CanyonMax / 2;
			if (FromLine(1 - Along) > Choice * HalfCanyon && FromLine(Along) <= HalfCanyon)
			{
				Along = 1 - Along;
			}
			Line = NearestLine(1 - Along);

			// A box that fits in the range for any viewer who is in a canyon.
			const double Reach = FMath::Sqrt(FMath::Max(1.0, FMath::Square(Settings.NearTraffic) - FMath::Square(HalfCanyon + LaneReach)));
			const double ReachUp = 0.4 * Reach;
			const double ReachAlong = FMath::Sqrt(1 - 0.4 * 0.4) * Reach;
			Forward = Around(Start * 2 * ReachAlong + Speed * Time, P[Along], ReachAlong, -CityEdge, CityEdge);
			Height = Around(StartHeight * 2 * ReachUp, P.Z, ReachUp, 0, Settings.CityHeight);
		}
		else
		{
			// A box that fits in the outer range, less a slice through the viewer as thick as the
			// inner range. Two kinds of car fill the rest evenly: those ahead or behind, and those
			// above or below.
			const double Inner = Settings.NearTraffic;
			const double ReachAlong = 0.7 * Settings.SimpleTraffic;
			const double ReachUp = 0.5 * Settings.SimpleTraffic;
			const double AheadShare = (ReachAlong - Inner) * ReachUp;
			const double AboveShare = Inner * (ReachUp - Inner);
			const double Across = Settings.BlockSize[1 - Along];
			Line = FMath::RoundToInt32(Repeat(FMath::FloorToDouble(Lines * Chance.Next()), P[1 - Along] / Across, Lines).At);
			if (Choice * (AheadShare + AboveShare) < AheadShare)
			{
				Forward = Beyond(Start * (ReachAlong - Inner) + Speed * Time, P[Along], Inner, ReachAlong, Side, -CityEdge, CityEdge);
				Height = Around(StartHeight * 2 * ReachUp, P.Z, ReachUp, 0, Settings.CityHeight);
			}
			else
			{
				Forward = Around(Start * 2 * Inner + Speed * Time, P[Along], Inner, -CityEdge, CityEdge);
				Height = Beyond(StartHeight * (ReachUp - Inner), P.Z, Inner, ReachUp, Side, 0, Settings.CityHeight);
			}
		}

		FTrafficCar Car;
		Car.Position[Along] = Forward.At;
		Car.Position[1 - Along] = Mirror(Line * Settings.BlockSize[1 - Along] + Lane, -CityEdge, CityEdge);
		Car.Position.Z = Height.At;
		Car.Velocity[Along] = Speed * Forward.Direction;
		Car.Trip = int32(Hash({Along, Line, Forward.Turn, Height.Turn}));
		return Car;
	}
}
