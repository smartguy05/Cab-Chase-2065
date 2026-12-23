#include "MarkerRules.h"

#include "Chance.h"
#include "Lanes.h"

namespace CabTest
{
	TArray<FMarker> MarkersIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look)
	{
		constexpr double DashLength = 4;
		constexpr double KnockedLength = 1.9; // A knocked dash is a broken one, short enough to turn in its place
		constexpr double HalfLane = 3;
		constexpr double SomeHave = 0.35;     // The part of the lanes with a gate or a sign at each junction
		constexpr double FromFlights = 2;
		TArray<FMarker> Markers;
		if (TowersIn(Block, Settings).IsEmpty())
		{
			return Markers;
		}

		const FVector Low = FVector(Block.X, Block.Y, Block.Z) * Settings.BlockSize;
		const double Junction = Settings.CanyonMin / 2; // The traffic of one canyon is always nearer to its middle than this
		TArray<FLink> Links;
		bool bLinks = false; // Asked for when they are needed
		const auto Free = [&](const FBox& Box)
		{
			if (!bLinks)
			{
				bLinks = true;
				for (const FBlock& From : {Block, FBlock{Block.X - 1, Block.Y, Block.Z}, FBlock{Block.X, Block.Y - 1, Block.Z}})
				{
					Links.Append(LinksIn(From, Settings, Look));
				}
			}
			return !Links.ContainsByPredicate([&](const FLink& Link) { return Link.Box.Intersect(Box); });
		};

		for (int32 Along = 0; Along < 2; ++Along)
		{
			const int32 Side = 1 - Along;
			const int32 OwnLine = Along == 0 ? Block.Y : Block.X;
			const double Length = Settings.BlockSize[Along];
			const int32 FirstLevel = FMath::CeilToInt32((Low.Z - FirstLaneLevel) / LaneLevelGap);
			for (int32 Level = FirstLevel; FirstLaneLevel + Level * LaneLevelGap < Low.Z + Settings.BlockSize.Z; ++Level)
			{
				// The far traffic along x has the even levels, and the traffic along y the odd ones.
				const double Height = FirstLaneLevel + Level * LaneLevelGap;
				if (Level % 2 != Along || Level / 2 % Look.MarkerLevels != (Along == 0 ? 0 : Look.MarkerLevels / 2) || LayerAt(Height, Look) == ELayer::Sump)
				{
					continue;
				}
				for (int32 Edge = 0; Edge < 2 * Lanes::LanesAcross; ++Edge)
				{
					// The canyons at both sides of this block, and only the lanes on this block's half of them.
					const int32 Lane = Edge % Lanes::LanesAcross;
					const int32 Line = OwnLine + Edge / Lanes::LanesAcross;
					const double Aside = Lanes::Aside(Lane, Along, Line, Height, Settings);
					if ((Aside > 0) != (Line == OwnLine) || Lanes::IsFreightWay(Along, Line, Height, Settings))
					{
						continue;
					}
					const double Middle = Line * Settings.BlockSize[Side] + Aside;
					const double Next = FMath::Abs(Lanes::Aside(Lane ^ 1, Along, Line, Height, Settings) - Aside);
					const double Half = FMath::Min(HalfLane, 0.45 * Next);
					const double Way = Lanes::WayOf(Lane);

					// Makes one marker, in its layer's state. Turned is the box it needs.
					const auto Make = [&](EMarker Kind, int32 Number, double At, double Across, double Up, FVector Size, FBox& Turned)
					{
						FMarker Marker;
						Marker.Kind = Kind;
						Marker.Position[Along] = At;
						Marker.Position[Side] = Middle + Across;
						Marker.Position.Z = Height + Up;
						Marker.Facing = FVector::ZeroVector;
						const FMarkerState& State = Look.Markers[int32(LayerAt(Marker.Position.Z, Look)) - 1];
						FChance Chance({Settings.Seed, 51, Along, Line, Lane, Level, Number, int32(Kind), Across > 0});
						const double Luck = Chance.Next();
						Marker.bDead = Luck < State.Dead;
						Marker.bFlickers = !Marker.bDead && Luck < State.Dead + State.Flicker;
						Marker.bCrooked = Chance.Next() < State.Crooked;
						double Angle = 0;
						if (Marker.bCrooked)
						{
							Angle = FMath::DegreesToRadians(Chance.Between(5, 30)) * (Chance.Next() < 0.5 ? -1 : 1);
						}
						if (Kind == EMarker::EdgeLight)
						{
							Size.Y = State.Width;
							Size.X = Marker.bCrooked ? KnockedLength : Size.X;
						}
						Marker.Facing[Along] = Way * FMath::Cos(Angle);
						Marker.Facing[Side] = FMath::Sin(Angle);
						Marker.Size = Size;
						FVector Room(Size.X, Size.Y, Size.Z);
						if (Marker.bCrooked)
						{
							Room.X = Room.Y = FMath::Max(Size.X, Size.Y);
						}
						FVector HalfRoom;
						HalfRoom[Along] = Room.X / 2;
						HalfRoom[Side] = Room.Y / 2;
						HalfRoom.Z = Room.Z / 2;
						Turned = FBox(Marker.Position - HalfRoom, Marker.Position + HalfRoom);
						return Marker;
					};
					const auto FromJunction = [&](double At) { return FMath::Abs(At - FMath::RoundToDouble(At / Length) * Length); };

					// Both edges, or none, so that a lane never has only one side.
					for (int32 I = FMath::CeilToInt32(Low[Along] / Look.MarkerEdgeEvery - 0.5); (I + 0.5) * Look.MarkerEdgeEvery < Low[Along] + Length; ++I)
					{
						const double At = (I + 0.5) * Look.MarkerEdgeEvery;
						if (FromJunction(At) < Junction + DashLength / 2)
						{
							continue;
						}
						FBox BoxA, BoxB;
						const FMarker A = Make(EMarker::EdgeLight, I, At, -Half, 0, FVector(DashLength, 0, 0.08), BoxA);
						const FMarker B = Make(EMarker::EdgeLight, I, At, Half, 0, FVector(DashLength, 0, 0.08), BoxB);
						if (!NearAFlight(BoxA + BoxB, FromFlights, Settings))
						{
							Markers.Add(A);
							Markers.Add(B);
						}
					}
					for (int32 I = FMath::CeilToInt32(Low[Along] / Look.MarkerArrowEvery - 0.5); (I + 0.5) * Look.MarkerArrowEvery < Low[Along] + Length; ++I)
					{
						const double At = (I + 0.5) * Look.MarkerArrowEvery;
						FBox Box;
						const FMarker Arrow = Make(EMarker::Arrow, I, At, 0, 0, FVector(2.2, 2.6, 0.9), Box);
						if (FromJunction(At) >= Junction && !NearAFlight(Box, FromFlights, Settings))
						{
							Markers.Add(Arrow);
						}
					}

					// After the junction that traffic leaves here, and before the one it comes to.
					FChance Some({Settings.Seed, 52, Along, Line, Lane, Level, Along == 0 ? Block.X : Block.Y});
					const double Behind = Way > 0 ? Low[Along] : Low[Along] + Length;
					FBox Box;
					if (Some.Next() < SomeHave)
					{
						const FMarker Gate = Make(EMarker::Gate, 0, Behind + Way * Length / 4, 0, 0, FVector(0.25, 2 * Half, 4.6), Box);
						if (Free(Box) && !NearAFlight(Box, FromFlights, Settings))
						{
							Markers.Add(Gate);
						}
					}
					if (Some.Next() < SomeHave)
					{
						const FMarker Sign = Make(EMarker::JunctionSign, 0, Behind + Way * (Length - Look.MarkerSignBefore), 0, 3.4, FVector(0.2, 4.4, 2.5), Box);
						if (Free(Box) && !NearAFlight(Box, FromFlights, Settings))
						{
							Markers.Add(Sign);
						}
					}
				}
			}
		}
		return Markers;
	}

	double MarkerGlow(ELayer Layer, const FLookSettings& Look)
	{
		return Layer == ELayer::Sump ? 0 : Look.Markers[int32(Layer) - 1].Glow;
	}

	double MarkerFade(double Distance, const FLookSettings& Look)
	{
		constexpr double AllThere = 0.6; // Of the distance where they first show
		return 1 - FMath::SmoothStep(AllThere * Look.MarkerFadeIn, Look.MarkerFadeIn, Distance);
	}

	double MarkerPulseAt(const FMarker& Arrow, double Time, const FLookSettings& Look)
	{
		if (Arrow.bDead)
		{
			return 0;
		}
		const FVector Way = FMath::Abs(Arrow.Facing.X) > FMath::Abs(Arrow.Facing.Y) ? FVector(FMath::Sign(Arrow.Facing.X), 0, 0) : FVector(0, FMath::Sign(Arrow.Facing.Y), 0);
		const double Part = Time / Look.MarkerPulse - Arrow.Position.Dot(Way) / (ArrowsInAWave * Look.MarkerArrowEvery);
		return FMath::Pow(0.5 + 0.5 * FMath::Cos(UE_DOUBLE_TWO_PI * Part), 3);
	}
}
