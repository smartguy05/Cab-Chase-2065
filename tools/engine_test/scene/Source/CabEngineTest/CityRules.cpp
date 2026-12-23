#include "CityRules.h"

#include "Chance.h"
#include "Dom/JsonObject.h"
#include "Lanes.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Templates/Sorting.h"
#include "VehicleRules.h"

namespace CabTest
{
	namespace
	{
		constexpr double KmhToMps = 1.0 / 3.6;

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

			// How far above or below its centre the loop is, this far along it.
			double Height(double Travelled) const { return LoopRise * FMath::Sin(UE_DOUBLE_TWO_PI * Travelled / Length); }

			// Halfway along each side it swings out this far, close to the towers.
			static double Swing(const FSettings& S) { return FMath::Max(0.0, S.CanyonMin / 2 - 2 * S.TowerClearanceMin); }
		};

		// The middles of the loops: busy, then the first and second player of split screen, who fly west
		// and east of the Drop at different heights.
		constexpr int32 LoopCount = 3;
		FVector LoopCentre(int32 Which, const FSettings& S)
		{
			switch (Which)
			{
			case 0: return FVector(0, 0, S.BusyHeight > 0 ? S.BusyHeight : S.CityHeight / 2);
			case 1: return FVector(-SplitBlocksAside * S.BlockSize.X, 0, 0.35 * S.CityHeight);
			default: return FVector(SplitBlocksAside * S.BlockSize.X, 0, 0.6 * S.CityHeight);
			}
		}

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

			const double Out = Loop.Radius + FLoop::Swing(S) * FMath::Square(FMath::Sin(UE_DOUBLE_PI * Along / (Straight + Loop.Bend)));
			const double Forward = Loop.Radius + OnStraight + Out * FMath::Sin(Angle);
			const double Inward = Loop.Radius - Out * FMath::Cos(Angle);

			const double HalfX = LoopBlocks * S.BlockSize.X / 2;
			const double HalfY = LoopBlocks * S.BlockSize.Y / 2;
			const double Height = Loop.Height(Travelled);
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
			int32 Turn = 0;
		};

		FPlace Repeat(double Value, double Middle, double Period)
		{
			const double Turn = FMath::FloorToDouble((Middle - Value) / Period + 0.5);
			return {Value + Turn * Period, int32(Turn)};
		}

		// Within Reach of the viewer, or a little further where that would be outside the city.
		FPlace Around(double Value, double Viewer, double Reach, double Low, double High)
		{
			return Repeat(Value, FMath::Clamp(Viewer, Low + Reach, High - Reach), 2 * Reach);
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

		// ---- Traffic lanes ----
		// All the cars in one lane fly at one speed, so they never meet. Every axis has its own levels.

		constexpr double LaneSpacing = 22.4; // From the middle of one vehicle to the next, at least: the longest one and 10 m

		bool LaneIsClear(int32 Along, int32 Line, int32 Lane, double Height, const FSettings& S)
		{
			if (Lanes::IsFreightWay(Along, Line, Height, S))
			{
				return false;
			}
			const FVector& Size = Lanes::LargestVehicle();
			FVector Middle(0, 0, Height);
			Middle[1 - Along] = Line * S.BlockSize[1 - Along] + Lanes::Aside(Lane, Along, Line, Height, S);
			FVector Half = FVector(Size.Y, Size.Y, Size.Z) / 2;
			Half[Along] = S.CityHalfWidth;
			return !NearAFlight(FBox(Middle - Half, Middle + Half), 1, S);
		}

		// Cars whose own lane is closed are guests in the same lane of another level: the next one up, the
		// next one down, and so on. Each of these flies in its own gap between the cars that belong there.
		// Those from three levels away share a gap with those from two levels away on the other side: both
		// at once would need nine closed levels around the open one.
		constexpr struct { int32 Step; int32 Gap; } Guests[] = {{0, 0}, {1, 1}, {-1, 2}, {2, 3}, {-2, 4}, {3, 4}, {-3, 3}};
		constexpr int32 GuestGaps = 5;
		constexpr int32 LastGuest = UE_ARRAY_COUNT(Guests) - 1;

		// Puts Index 0 to Count - 1 in another order, so that the first few are already spread out.
		int32 Shuffle(int32 Index, int32 Count, uint32 Shift)
		{
			int32 Step = FMath::Max(1, FMath::RoundToInt32(Count * 0.618));
			while (FMath::GreatestCommonDivisor(Step, Count) != 1)
			{
				++Step;
			}
			return int32((int64(Index) * Step + Shift) % Count);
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
			bool bMayBeMissing = false;
		};

		int32 VehicleNamed(const FString& Name)
		{
			for (int32 I = 0; I < VehicleCount; ++I)
			{
				if (!Name.IsEmpty() && Name == VehicleInfo(EVehicle(I)).Name)
				{
					return I;
				}
			}
			return INDEX_NONE;
		}

		bool ReadGiantWays(const FJsonObject& Json, FSettings& S, FString& Error)
		{
			if (!Json.HasField(TEXT("giant_ways")))
			{
				return true;
			}
			const TArray<TSharedPtr<FJsonValue>>* Ways = nullptr;
			if (!Json.TryGetArrayField(TEXT("giant_ways"), Ways))
			{
				Error = TEXT("giant_ways must be a list");
				return false;
			}
			for (const TSharedPtr<FJsonValue>& Value : *Ways)
			{
				const TSharedPtr<FJsonObject>* Way = nullptr;
				FGiantWay Out;
				FString Name;
				if (!Value->TryGetObject(Way) || !(*Way)->TryGetStringField(TEXT("giant"), Name) || !(*Way)->TryGetNumberField(TEXT("canyon"), Out.Line)
					|| !(*Way)->TryGetNumberField(TEXT("height_m"), Out.Height) || !(*Way)->TryGetNumberField(TEXT("start_x_m"), Out.Start) || !(*Way)->TryGetBoolField(TEXT("deck"), Out.bOnDeck))
				{
					Error = TEXT("giant_ways: each one needs giant, canyon, height_m, start_x_m and deck");
					return false;
				}
				Out.Vehicle = VehicleNamed(Name);
				if (Out.Vehicle < FirstGiant)
				{
					Error = FString::Printf(TEXT("giant_ways: %s is not a giant"), *Name);
					return false;
				}
				S.GiantWays.Add(Out);
			}
			return true;
		}

		bool ReadMix(const FJsonObject& Json, FSettings& S, FString& Error)
		{
			const TSharedPtr<FJsonObject>* Mix = nullptr;
			if (!Json.HasField(TEXT("traffic_mix")))
			{
				return true;
			}
			if (!Json.TryGetObjectField(TEXT("traffic_mix"), Mix))
			{
				Error = TEXT("traffic_mix must be an object");
				return false;
			}
			for (const auto& Pair : (*Mix)->Values)
			{
				const FString Name(*Pair.Key);
				const int32 Vehicle = VehicleNamed(Name);
				double Part = -1;
				if (Vehicle <= int32(EVehicle::Cab) || Vehicle >= FirstGiant || !Pair.Value->TryGetNumber(Part) || Part < 0 || Part > 1)
				{
					Error = FString::Printf(TEXT("traffic_mix: %s must be a vehicle for lanes, with a part from 0 to 1"), *Name);
					return false;
				}
				S.Mix[Vehicle] = Part;
			}
			return true;
		}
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
			{TEXT("busy_height_m"), &S.BusyHeight, nullptr, 1, 10000, true},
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
			{TEXT("middles_cabs"), &S.MiddlesCabs, nullptr, 0, 1, true},
			{TEXT("other_cabs"), &S.OtherCabs, nullptr, 0, 1, true},
			{TEXT("giant_speed_kmh"), &S.GiantSpeedKmh, nullptr, 1, 200, true},
			{TEXT("desktop_giants"), nullptr, &S.DesktopGiants, 0, 10, true},
			{TEXT("deck_giants"), nullptr, &S.DeckGiants, 0, 10, true},
			{TEXT("giant_clear_side_m"), &S.GiantClearSide, nullptr, 0, 100, true},
			{TEXT("giant_clear_above_m"), &S.GiantClearAbove, nullptr, 0, 100, true},
			{TEXT("giant_drones"), nullptr, &S.GiantDrones, 0, PadCount, true},
			{TEXT("giant_trip_m"), &S.GiantTrip, nullptr, 1000, 100000, true},
		};
		for (const FKey& Key : Keys)
		{
			const TSharedPtr<FJsonValue> Value = Json->TryGetField(Key.Name);
			if (!Value && Key.bMayBeMissing)
			{
				continue;
			}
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

		if (!ReadGiantWays(*Json, S, Error) || !ReadMix(*Json, S, Error))
		{
			return false;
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
			{S.BusyHeight == 0 || (S.BusyHeight > 2 * LoopRise && S.BusyHeight < S.CityHeight - 2 * LoopRise), TEXT("busy_height_m does not keep the flight inside the city")},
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
			return LoopCamera(Time, LoopCentre(Player == 0 ? 1 : 2, Settings), Settings);
		default:
			return LoopCamera(Time, LoopCentre(0, Settings), Settings);
		}
	}

	bool NearAFlight(const FBox& Box, double Clearance, const FSettings& Settings)
	{
		// The cab is ahead of the camera and below it. Its half diagonal is 3 m. On a bend it is up to
		// 2 m further out than the camera was at the same place.
		const double Ahead = Settings.CameraBack + CabSize.Size() / 2;
		const double Aside = CabSize.Size2D() / 2 + 1 + Clearance;
		const double Below = Settings.CameraUp + CabSize.Z + Clearance;
		const double Above = 1 + Clearance;

		const FLoop Loop(Settings);
		const double Swing = FLoop::Swing(Settings);
		const double Cut = Loop.Radius * (1 - UE_DOUBLE_INV_SQRT_2); // How far the middle of a bend is from both canyons' middles
		for (int32 Which = 0; Which < LoopCount; ++Which)
		{
			const FVector Centre = LoopCentre(Which, Settings);
			if (Box.Min.Z > Centre.Z + LoopRise + Above || Box.Max.Z < Centre.Z - LoopRise - Below)
			{
				continue;
			}
			for (int32 Side = 0; Side < 4; ++Side)
			{
				// The box as this side sees it: Forward from the corner where it starts, and Inward from
				// the middle of its canyon towards the middle of the loop. See LoopPosition.
				const int32 Along = Side % 2;
				const double Way = Side < 2 ? 1 : -1;
				const double In = Side == 0 || Side == 3 ? 1 : -1;
				const double HalfAlong = LoopBlocks * Settings.BlockSize[Along] / 2;
				const double HalfAcross = LoopBlocks * Settings.BlockSize[1 - Along] / 2;
				const auto Seen = [](double A, double B, double Sign, double From) { return FDoubleRange(FMath::Min(A * Sign, B * Sign) + From, FMath::Max(A * Sign, B * Sign) + From); };
				const FDoubleRange Forward = Seen(Box.Min[Along] - Centre[Along], Box.Max[Along] - Centre[Along], Way, HalfAlong);
				const FDoubleRange Inward = Seen(Box.Min[1 - Along] - Centre[1 - Along], Box.Max[1 - Along] - Centre[1 - Along], In, HalfAcross);

				const double Straight = Loop.Straight[Along];
				const double Start = Side / 2 * (Loop.Straight[0] + Loop.Straight[1]) + Along * Loop.Straight[0] + Side * Loop.Bend; // Travelled at the middle of the corner
				const double Bend = Loop.Bend / 2;
				const auto Meets = [&](double From, double To, double Outer, double Inner, double FromHeight, double ToHeight)
				{
					// The height only rises or only falls along one side, so its ends are its limits.
					return Forward.GetUpperBoundValue() > From - Clearance && Forward.GetLowerBoundValue() < To + Ahead + Clearance
						&& Inward.GetUpperBoundValue() > Outer - Aside && Inward.GetLowerBoundValue() < Inner + Aside
						&& Box.Max.Z > Centre.Z + FMath::Min(FromHeight, ToHeight) - Below && Box.Min.Z < Centre.Z + FMath::Max(FromHeight, ToHeight) + Above;
				};
				const auto OnStraight = [&](double Place) { return Loop.Height(Start + Bend + FMath::Clamp(Place - Loop.Radius, 0.0, Straight)); };
				const double End = Loop.Radius + Straight;
				if (Meets(Cut, Loop.Radius, 0, Cut, Loop.Height(Start), Loop.Height(Start + Bend))
					|| Meets(Loop.Radius, End, -Swing, 0, OnStraight(Forward.GetLowerBoundValue() - Ahead - Clearance), OnStraight(Forward.GetUpperBoundValue() + Clearance))
					|| Meets(End, End + Loop.Radius - Cut, 0, Cut + Ahead, Loop.Height(Start + Bend + Straight), Loop.Height(Start + 2 * Bend + Straight)))
				{
					return true;
				}
			}
		}
		return false;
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
		// Each car is one place in one lane, and no two cars share a place. Lanes, not chance, keep
		// them apart, so this needs no list of the other cars.
		const double Edge = Settings.CityHalfWidth;
		const double Top = Settings.CityHeight;
		const double Near = Settings.NearTraffic;
		const FVector& P = Viewer.Position;
		const uint32 Shift = Hash({Settings.Seed}) >> 1;

		int32 Along = 0; // The axis it flies along
		int32 Line = 0;  // Which canyon, counted in blocks from the middle of the city
		int32 Lane = 0;
		int32 Guest = 0;
		double Speed = 0;
		FPlace Forward;
		FPlace Height;
		if (Index < Counts.Near)
		{
			// The canyon the viewer is in, in a box that fits in the range for any viewer in a canyon.
			const double HalfCanyon = Settings.CanyonMax / 2;
			const double Reach = FMath::Sqrt(FMath::Max(1.0, FMath::Square(Near) - FMath::Square(HalfCanyon + 0.45 * Settings.CanyonMin)));
			const double ReachAlong = FMath::Sqrt(1 - 0.4 * 0.4) * Reach;
			const int32 Levels = FMath::Max(1, 2 * FMath::FloorToInt32(0.4 * Reach / LaneLevelGap));
			const int32 InEachLane = FMath::DivideAndRoundUp(Counts.Near, Levels * Lanes::LanesAcross);
			const int32 Slot = Shuffle(Index, Levels * Lanes::LanesAcross * InEachLane, Shift);
			const int32 OwnLevel = Slot / Lanes::LanesAcross % Levels;
			Lane = Slot % Lanes::LanesAcross;

			const int32 NearestLine[] = {FMath::RoundToInt32(P.X / Settings.BlockSize.X), FMath::RoundToInt32(P.Y / Settings.BlockSize.Y)};
			const double FromLine[] = {FMath::Abs(P.X - NearestLine[0] * Settings.BlockSize.X), FMath::Abs(P.Y - NearestLine[1] * Settings.BlockSize.Y)};
			int32 Level = OwnLevel;
			for (Guest = 0;; ++Guest)
			{
				Level = (OwnLevel + Guests[Guest].Step + Levels) % Levels;
				// Where two canyons cross, the levels change over at different moments.
				Along = Level % 2;
				if (FromLine[1 - Along] > FChance({Settings.Seed, 1, Level}).Next() * HalfCanyon && FromLine[Along] <= HalfCanyon)
				{
					Along = 1 - Along;
				}
				Line = NearestLine[1 - Along];
				Height = Around(FirstLaneLevel + Level * LaneLevelGap, P.Z, Levels * LaneLevelGap / 2, 0, Top);
				if (Guest == LastGuest || LaneIsClear(Along, Line, Lane, Height.At, Settings))
				{
					break;
				}
			}

			FChance Chance({Settings.Seed, 2, Level, Lane});
			Speed = Lanes::WayOf(Lane) * KmhToMps * Chance.Between(Settings.TrafficMinSpeedKmh, Settings.TrafficMaxSpeedKmh);
			const double Place = (Slot / (Lanes::LanesAcross * Levels) + double(Guests[Guest].Gap) / GuestGaps) / InEachLane;
			Forward = Around((Chance.Next() + Place) * 2 * ReachAlong + Speed * Time, P[Along], ReachAlong, -Edge, Edge);
		}
		else
		{
			// Two kinds of car fill the outer range evenly: four fifths are ahead or behind, and the
			// rest are above or below. They use the three nearest canyons in each direction. There are
			// places for 1300 and 800 of them, and more cars than that would share.
			constexpr double LevelsApart = 2 * LaneLevelGap; // From one level to the next in the same direction
			constexpr int32 Lines = 3;
			constexpr int32 AboveShare = 5;
			const int32 Far = Index - Counts.Near;
			const bool bAbove = Far % AboveShare == 0;
			const double ReachAlong = 0.7 * Settings.SimpleTraffic;
			const int32 Levels = FMath::Max(1, FMath::FloorToInt32((bAbove ? 0.5 * Settings.SimpleTraffic - Near : 0.5 * Settings.SimpleTraffic) / LevelsApart));
			int32 Slot = Shuffle(bAbove ? Far / AboveShare : Far - Far / AboveShare - 1, 2 * 2 * Lanes::LanesAcross * Lines * Levels, Shift);
			const bool bSide = Slot % 2 == 1;
			const double Side = bSide ? 1 : -1;
			Slot /= 2;

			Along = Slot % 2;
			Lane = Slot / 2 % Lanes::LanesAcross;
			const int32 LineSlot = Slot / (2 * Lanes::LanesAcross) % Lines;
			const int32 OwnLevel = Slot / (2 * Lanes::LanesAcross * Lines);
			Line = FMath::RoundToInt32(Repeat(LineSlot, P[1 - Along] / Settings.BlockSize[1 - Along], Lines).At);
			int32 Level = OwnLevel;
			for (Guest = 0;; ++Guest)
			{
				Level = ((OwnLevel + Guests[Guest].Step) % Levels + Levels) % Levels;
				const double LevelHeight = FirstLaneLevel + Along * LaneLevelGap + Level * LevelsApart;
				Height = bAbove ? Beyond(LevelHeight, P.Z, Near, Near + Levels * LevelsApart, Side, 0, Top) : Around(LevelHeight, P.Z, Levels * LevelsApart / 2, 0, Top);
				if (Guest == LastGuest || !Lanes::IsFreightWay(Along, Line, Height.At, Settings))
				{
					break;
				}
			}

			// Both sides belong to one lane, because at the edge of the city both may be on one side.
			FChance Chance({Settings.Seed, bAbove ? 3 : 4, Slot + (Level - OwnLevel) * 2 * Lanes::LanesAcross * Lines});
			Speed = Lanes::WayOf(Lane) * KmhToMps * Chance.Between(Settings.TrafficMinSpeedKmh, Settings.TrafficMaxSpeedKmh);
			const double Start = Chance.Next() + (bSide ? 0.5 : 0) + 0.5 * Guests[Guest].Gap / GuestGaps;
			if (bAbove)
			{
				Forward = Around(Start * 2 * Near + Speed * Time, P[Along], Near, -Edge, Edge);
			}
			else
			{
				const double Inner = Near + LaneSpacing; // Clear of those above and below, which may be in the same lane
				Forward = Beyond(Start * (ReachAlong - Inner) + Speed * Time, P[Along], Inner, ReachAlong, Side, -Edge, Edge);
			}
		}

		FTrafficCar Car;
		Car.Position[Along] = Forward.At;
		Car.Position[1 - Along] = Line * Settings.BlockSize[1 - Along] + Lanes::Aside(Lane, Along, Line, Height.At, Settings);
		Car.Position.Z = Height.At;
		Car.Velocity[Along] = Speed;
		Car.Trip = int32(Hash({Along, Line, Forward.Turn, Height.Turn, Guest}));
		return Car;
	}

	// ---- Lanes ----

	const FVector& Lanes::LargestVehicle()
	{
		static const FVector Largest = []
		{
			FVector Size = FVector::ZeroVector;
			for (int32 I = 0; I < FirstGiant; ++I)
			{
				Size = Size.ComponentMax(VehicleInfo(EVehicle(I)).Size);
			}
			return Size;
		}();
		return Largest;
	}

	double Lanes::Aside(int32 Lane, int32 Along, int32 Line, double Height, const FSettings& S)
	{
		const double Half = S.CanyonMin / 2;
		for (int32 Which = 0; Which < LoopCount; ++Which)
		{
			// A flying loop fills the middle and the outer side of its canyons, so all the lanes there
			// are on the inner side.
			const FVector Centre = LoopCentre(Which, S);
			const int32 FromCentre = Line - FMath::RoundToInt32(Centre[1 - Along] / S.BlockSize[1 - Along]);
			if (FMath::Abs(FromCentre) == LoopBlocks / 2 && FMath::Abs(Height - Centre.Z) < LoopRise + LaneLevelGap)
			{
				return (FromCentre > 0 ? -1 : 1) * Half * (0.25 + 0.2 * Lane);
			}
		}
		return WayOf(Lane) * Half * (Lane % 2 ? 0.8 : 1.0 / 3);
	}

	bool Lanes::IsFreightWay(int32 Along, int32 Line, double Height, const FSettings& S)
	{
		constexpr double Air = 2.1; // Between a giant and the traffic above and below it
		for (const FGiantWay& Way : S.GiantWays)
		{
			if ((Along != 0 || Line == Way.Line) && FMath::Abs(Height - Way.Height) < (VehicleInfo(EVehicle(Way.Vehicle)).Size.Z + LargestVehicle().Z) / 2 + Air)
			{
				return true;
			}
		}
		return false;
	}

	bool Lanes::InGiantsAir(const FBox& Box, const FSettings& S)
	{
		for (const FGiantWay& Way : S.GiantWays)
		{
			const FVector& Size = VehicleInfo(EVehicle(Way.Vehicle)).Size;
			const double Middle = Way.Line * S.BlockSize.Y;
			const double Side = Size.Y / 2 + S.GiantClearSide;
			const double Above = Size.Z / 2 + S.GiantClearAbove;
			if (Box.Min.Y < Middle + Side && Box.Max.Y > Middle - Side && Box.Min.Z < Way.Height + Above && Box.Max.Z > Way.Height - Above)
			{
				return true;
			}
		}
		return false;
	}
}
