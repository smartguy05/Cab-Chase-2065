#include "VehicleRules.h"

#include "Chance.h"
#include "SceneAssets.h"

namespace CabTest
{
	namespace
	{
		constexpr double KmhToMps = 1.0 / 3.6;

		enum : uint8 { InSump = 1, InShade = 2, InMiddles = 4, InGlassline = 8, InHalo = 16, Everywhere = 31 };

		struct FKind
		{
			FVehicleInfo Info;
			uint8 Layers;
		};

		// From each vehicle.json, where a size is width, height and length. In the order of EVehicle.
		const FKind Kinds[VehicleCount] = {
			{{TEXT(""), TEXT(""), CabSize}, Everywhere},
			{{TEXT(""), TEXT(""), CabSize}, Everywhere},
			{{TEXT("hackney"), TEXT("example"), CabSize}, Everywhere & ~InSump},
			{{TEXT("diadem"), TEXT("highline"), {7.09, 2.8, 1.91}}, InHalo},
			{{TEXT("lancet"), TEXT("highline"), {5.455, 3.08, 1.38}}, InGlassline},
			{{TEXT("vesper"), TEXT("highline"), {5.4, 3.34, 1.93}}, InGlassline},
			{{TEXT("pulse"), TEXT("civic"), {6.66, 2.74, 3.17}}, InShade | InMiddles | InGlassline},
			{{TEXT("baler"), TEXT("civic"), {9.61, 3.06, 3.54}}, InSump | InShade | InMiddles},
			{{TEXT("loop"), TEXT("civic"), {12.33, 2.99, 3.29}}, InMiddles | InGlassline},
			{{TEXT("deluge"), TEXT("civic"), {8.56, 3.17, 3.84}}, InShade | InMiddles | InGlassline},
			{{TEXT("gantry"), TEXT("civic"), {7.98, 2.96, 3.67}}, InSump | InShade | InMiddles},
			{{TEXT("skiff"), TEXT("freight"), {1.947, 1.177, 0.866}}, InShade | InMiddles | InGlassline},
			{{TEXT("quay"), TEXT("freight"), {48.49, 12.58, 14.24}}, InShade | InMiddles},
			{{TEXT("cistern"), TEXT("freight"), {38.49, 11.22, 12.19}}, InShade | InMiddles},
			{{TEXT("porter"), TEXT("freight"), {31.005, 9.24, 9.66}}, InMiddles | InGlassline},
			{{TEXT("apiary"), TEXT("freight"), {42.49, 13.84, 15.39}}, InMiddles | InGlassline},
			{{TEXT("ballast"), TEXT("freight"), {33.59, 12.05, 13.49}}, InShade | InMiddles},
		};

		// The same number for a whole trip, from 0 to 1.
		double Luck(const FTrafficCar& Car, int32 Index, int32 Which) { return FChance({Car.Trip, Index, Which}).Next(); }

		// ---- Delivery flights ----
		// One flight: straight out from the pad, over to a window, a short stop, and back the same way.
		// The six pads of one side take turns, so that only one drone at a time is close to the giant.

		constexpr double Turn = 6;        // Seconds between two that leave on one side
		constexpr double Round = 6 * Turn; // Every drone leaves once in this time
		constexpr double OffPad = 1.5;    // Seconds from the pad to clear air
		constexpr double Across = 5.5;    // Then to the window
		constexpr double Stop = 4;        // There
		constexpr double Flight = 2 * (OffPad + Across) + Stop;
		constexpr double ClearAir = 9.2;  // Metres from the middle of the giant
		constexpr double Heights[] = {-1.2, 3.6, -6, 6, -3.6, 1.2}; // Every pad has its own on the way, from the giant's middle

		double Ease(double Part) { Part = FMath::Clamp(Part, 0.0, 1.0); return Part * Part * (3 - 2 * Part); }
		double EaseSpeed(double Part) { return Part <= 0 || Part >= 1 ? 0 : 6 * Part * (1 - Part); }

		// A free place in front of a wall that the drone can stop at. Pad is where its pad is halfway through the stop.
		// Side is 1 for the north walls and -1 for the south ones.
		bool FindWindow(const FVector& Pad, double Middle, double Side, const FSettings& S, FVector& Out)
		{
			constexpr double Corner = 20;    // The way there cuts across, so it must not be near a corner
			constexpr double FromWall = 3.4; // From the middle of the drone
			constexpr double FromOuter = 2.3; // From the other piece of the tower, where a big advert can hang
			constexpr double Furthest = 5;
			for (const double Ahead : {0.0, 10.0, -10.0, 20.0, -20.0})
			{
				const FVector At(Pad.X + Ahead, Middle + Side, Pad.Z);
				const TArray<FTower> Towers = TowersIn(BlockAt(At, S), S);
				double Own = 0, Outer = MAX_dbl; // How far the walls are from the middle of the canyon
				bool bGood = false;
				for (const FTower& Tower : Towers)
				{
					const double Wall = FMath::Abs(Tower.Centre.Y - Middle) - Tower.Size.Y / 2;
					Outer = FMath::Min(Outer, Wall);
					if (FMath::Abs(Tower.Centre.Z - Pad.Z) <= Tower.Size.Z / 2 - 1 && FMath::Abs(Tower.Centre.X - At.X) <= Tower.Size.X / 2 - Corner)
					{
						Own = Wall;
						bGood = true;
					}
				}
				const double Away = FMath::Max(FromWall, Own - Outer + FromOuter);
				if (bGood && Away <= Furthest)
				{
					Out = FVector(At.X, Middle + Side * (Own - Away), Pad.Z);
					return true;
				}
			}
			return false;
		}
	}

	const FVehicleInfo& VehicleInfo(EVehicle Vehicle) { return Kinds[int32(Vehicle)].Info; }

	bool FliesIn(EVehicle Vehicle, ELayer Layer) { return (Kinds[int32(Vehicle)].Layers & 1 << int32(Layer)) != 0; }

	FString VehicleFile(EVehicle Vehicle, bool bSimple, const FString& Folder)
	{
		const FVehicleInfo& Info = VehicleInfo(Vehicle);
		if (*Info.Name == 0 || (Vehicle == EVehicle::Cab && bSimple))
		{
			return FString();
		}
		const FString File = Vehicle == EVehicle::Cab ? FString(TEXT("cab_hackney_body_v01")) : FString(Info.Name) + (bSimple ? TEXT("_simple") : TEXT(""));
		return Folder / Info.Pack / TEXT("vehicles") / Info.Name / File + TEXT(".glb");
	}

	FVehicleCar VehicleAt(int32 Index, double Time, const FViewer& Viewer, const FTrafficCounts& Counts, int32 Police, const FSettings& Settings, const FLookSettings& Look)
	{
		FVehicleCar Out;
		Out.Car = TrafficAt(Index, Time, Viewer, Counts, Settings);
		Out.Paint = int32(Luck(Out.Car, Index, 1) * PaintCount);
		if (Index < FMath::Min(Police, Counts.Near))
		{
			Out.Vehicle = EVehicle::Police;
			return Out;
		}
		// A lane never changes its height, so a car stays in its layer. The simple cars are what is left.
		const ELayer Layer = LayerAt(Out.Car.Position.Z, Look);
		double Left = Luck(Out.Car, Index, 2);
		for (int32 Kind = int32(EVehicle::Cab); Kind < FirstGiant; ++Kind)
		{
			if (!FliesIn(EVehicle(Kind), Layer))
			{
				continue;
			}
			Left -= Kind != int32(EVehicle::Cab) ? Settings.Mix[Kind] : Layer == ELayer::Middles ? Settings.MiddlesCabs : Settings.OtherCabs;
			if (Left < 0)
			{
				Out.Vehicle = EVehicle(Kind);
				break;
			}
		}
		return Out;
	}

	// ---- Giants ----

	TArray<FGiant> GiantsAt(double Time, EMachine Machine, const FSettings& Settings, const FLookSettings& Look)
	{
		TArray<FGiant> Giants;
		const bool bDeck = Machine == EMachine::SteamDeck;
		if ((bDeck ? Settings.DeckGiants : Settings.DesktopGiants) == 0 || Settings.GiantTrip <= 0)
		{
			return Giants;
		}
		const double Speed = Settings.GiantSpeedKmh * KmhToMps;
		for (const FGiantWay& Way : Settings.GiantWays)
		{
			if (!bDeck || Way.bOnDeck)
			{
				const double Trips = (Way.Start + Speed * Time) / Settings.GiantTrip + 0.5;
				FGiant& Giant = Giants.AddDefaulted_GetRef();
				Giant.Vehicle = EVehicle(Way.Vehicle);
				Giant.Trip = FMath::FloorToInt32(Trips);
				Giant.Position = FVector((FMath::Frac(Trips) - 0.5) * Settings.GiantTrip, Way.Line * Settings.BlockSize.Y, Way.Height);
				Giant.Velocity = FVector(Speed, 0, 0);
			}
		}
		return Giants;
	}

	// ---- Delivery drones ----

	FVector PadPlace(int32 Pad)
	{
		constexpr double First = -16.45, Apart = 6.45, Aside = 4.5198, Deck = 6.58; // tools/vehicles/freight/README.md
		const double Up = Deck - VehicleInfo(EVehicle::Apiary).Size.Z / 2 + VehicleInfo(EVehicle::Skiff).Size.Z / 2;
		return FVector(First + Pad % 6 * Apart, Pad < 6 ? Aside : -Aside, Up);
	}

	TArray<FDrone> DronesAt(double Time, const TArray<FGiant>& Giants, const FSettings& Settings, const FLookSettings& Look)
	{
		TArray<FDrone> Drones;
		for (int32 G = 0; G < Giants.Num(); ++G)
		{
			const FGiant& Giant = Giants[G];
			for (int32 Pad = 0; Giant.Vehicle == EVehicle::Apiary && Pad < Settings.GiantDrones; ++Pad)
			{
				// Giants fly east, so right is south to north here, as in Unreal: x forward and y right.
				const double Side = Pad < 6 ? 1 : -1;
				const FVector Out(0, Side, 0);
				const FVector Ahead(1, 0, 0);
				const FVector Place = PadPlace(Pad);
				FDrone& Drone = Drones.AddDefaulted_GetRef();
				Drone.Giant = G;
				Drone.Pad = Pad;
				Drone.Position = Giant.Position + Place;
				Drone.Velocity = Giant.Velocity;
				Drone.Facing = Out;
				Drone.bOnPad = true;

				const double Since = Time - Pad % 6 * Turn - (Pad < 6 ? 0 : Turn / 2);
				const double Now = Since - FMath::FloorToDouble(Since / Round) * Round;
				FVector Window;
				FVector Half = Drone.Position + Giant.Velocity * (Flight / 2 - Now);
				Half.Z = Giant.Position.Z + Heights[Pad % 6];
				if (Now <= 0 || Now >= Flight || !FindWindow(Half, Giant.Position.Y, Side, Settings, Window))
				{
					continue; // It waits for the next turn if there is no good window
				}
				Drone.bOnPad = false;
				const bool bBack = Now > Flight / 2;
				const double Way = bBack ? -1 : 1;
				const double Gone = bBack ? Flight - Now : Now; // As if it only flew out

				// First straight out, then along the canyon and to the wall. It is beside the window well before it is there.
				const double Clear = Side * ClearAir;
				const double Start = Gone / OffPad;
				const double Over = (Gone - OffPad) / Across;
				constexpr double Early = 0.8, Late = 0.15;
				const double Along = Ease(Over / Early);
				const double Near = Ease((Over - Late) / (1 - Late));
				const double AlongSpeed = Way * EaseSpeed(Over / Early) / Early / Across;
				const double NearSpeed = Way * EaseSpeed((Over - Late) / (1 - Late)) / (1 - Late) / Across;
				const double PadX = Drone.Position.X;
				const double OutY = FMath::Lerp(Place.Y, Clear, Ease(Start));
				const double OutSpeed = Way * (Clear - Place.Y) * EaseSpeed(Start) / OffPad;
				const double ToY = Window.Y - Giant.Position.Y - Clear;
				const double ToZ = Window.Z - Drone.Position.Z;
				Drone.Position = FVector(FMath::Lerp(PadX, Window.X, Along), Giant.Position.Y + OutY + ToY * Near, Drone.Position.Z + ToZ * Near);
				Drone.Velocity = FVector(Giant.Velocity.X * (1 - Along) + (Window.X - PadX) * AlongSpeed, OutSpeed + ToY * NearSpeed, ToZ * NearSpeed);

				// It looks where it goes in between, but at the window and on its pad it looks outwards.
				const double Turned = FMath::DegreesToRadians(bBack ? 150 : 50) * FMath::Square(FMath::Sin(UE_DOUBLE_PI * FMath::Clamp(Over, 0.0, 1.0)));
				Drone.Facing = Out * FMath::Cos(Turned) + Ahead * FMath::Sin(Turned);
			}
		}
		return Drones;
	}
}
