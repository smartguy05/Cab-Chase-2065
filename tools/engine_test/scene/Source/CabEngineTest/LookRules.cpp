#include "LookRules.h"

#include "Chance.h"
#include "Lanes.h"

namespace CabTest
{
	namespace
	{
		FBox BoxOf(const FTower& Tower) { return FBox(Tower.Centre - Tower.Size / 2, Tower.Centre + Tower.Size / 2); }

		// True if they are less than Gap apart.
		bool Close(const FBox& A, const FBox& B, double Gap)
		{
			return A.ExpandBy(Gap).Intersect(B);
		}

		bool InShaft(const FBox& Box, const FSettings& S)
		{
			return Box.ComputeSquaredDistanceToPoint(FVector(0, 0, Box.Min.Z)) < FMath::Square(S.DropShaftWidth / 2);
		}

		// ---- Fog ----

		double SumpTop(const FLookSettings& L) { return L.SumpTopFloor * L.FloorHeight; }

		// How far a height is above the middle of the edge of the smog, in widths of that edge. The edge
		// is a little below the top of the Sump, so that the bottom of the Shade is still clear of it.
		double AboveSmog(double Height, const FLookSettings& L) { return (Height - SumpTop(L)) / L.SmogEdge + 2.5; }

		// The fog of the whole city, and what the Sump has on top of it.
		double CityFog(double Height, const FLookSettings& L) { return L.FogAtSumpTop * FMath::Exp(-(Height - SumpTop(L)) / L.FogFade); }
		double ExtraSmog(double Height, const FLookSettings& L) { return L.ExtraSmog / (1 + FMath::Exp(AboveSmog(Height, L))); }

		// All the fog from a fixed height up to this one, straight up. Only differences mean anything.
		double FogUpTo(double Height, const FLookSettings& L)
		{
			return -L.FogFade * CityFog(Height, L) - L.ExtraSmog * L.SmogEdge * FMath::Loge(1 + FMath::Exp(-AboveSmog(Height, L)));
		}

		// ---- Adverts ----

		FAdverts AdvertsAt(const FVector& Position, const FLookSettings& L)
		{
			switch (LayerAt(Position.Z, L))
			{
			case ELayer::Sump: return L.SumpAdverts;
			case ELayer::Shade: return L.ShadeAdverts;
			case ELayer::Middles: return L.MiddlesAdverts;
			case ELayer::Glassline: return InGorge(Position, L) ? L.GorgeAdverts : L.GlasslineAdverts;
			default: return {};
			}
		}

		// ---- Walkways and cables ----

		// Where links may be. Billboards and signs keep clear of all of these, even of those that LinksIn
		// leaves out, so that nothing on the walls moves when a giant gets a new way.
		TArray<FLink> LinkPlaces(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look)
		{
			constexpr double Clear = 0.4; // From the simple cars above and below. LinksIn makes room for higher ones
			constexpr double WalkwayHeight = 3;
			constexpr double Margin = 8; // From the corners of both towers
			const double Room = LaneLevelGap - CabSize.Z - 2 * Clear;

			TArray<FLink> Links;
			const TArray<FTower> Own = TowersIn(Block, Settings);
			const double Low = Block.Z * Settings.BlockSize.Z;
			if (Own.IsEmpty() || Look.LinksMost == 0 || LayerAt(Low, Look) == ELayer::Halo)
			{
				return Links;
			}
			const double LowestGap = FirstLaneLevel + CabSize.Z / 2 + Clear;
			const int32 FirstGap = FMath::CeilToInt32((Low - LowestGap) / LaneLevelGap);
			const int32 Gaps = FMath::FloorToInt32((Low + Settings.BlockSize.Z - Room - LowestGap) / LaneLevelGap) - FirstGap + 1;
			for (int32 Axis = 0; Axis < 2; ++Axis)
			{
				const int32 Side = 1 - Axis;
				const TArray<FTower> Next = TowersIn({Block.X + Side, Block.Y + Axis, Block.Z}, Settings);
				for (int32 I = 0; I < Look.LinksMost; ++I)
				{
					// Each has its own part of the block's height.
					FChance Chance({Settings.Seed, 13, Block.X, Block.Y, Block.Z, Axis, I});
					const double Luck = Chance.Next();
					const int32 Gap = FirstGap + FMath::FloorToInt32((I + Chance.Next()) * Gaps / Look.LinksMost);
					FLink Link;
					Link.bCable = Chance.Next() < 0.5;
					const double HalfWidth = Link.bCable ? 0.3 : Chance.Between(1, 3);
					const double Place = Chance.Next();
					const double Bottom = LowestGap + Gap * LaneLevelGap;
					const double Top = Bottom + (Link.bCable ? Room : WalkwayHeight);
					const ELayer Layer = LayerAt(Top, Look);
					if (Luck >= (Layer < ELayer::Glassline ? Look.LinksChance : Layer == ELayer::Glassline ? Look.GlasslineLinks : 0))
					{
						continue;
					}

					// Both ends must meet one whole piece of a tower.
					const auto Beside = [&](const FTower& Tower) { return Tower.Centre.Z - Tower.Size.Z / 2 <= Bottom && Tower.Centre.Z + Tower.Size.Z / 2 >= Top; };
					const FTower* Start = Own.FindByPredicate(Beside);
					const FTower* End = Next.FindByPredicate(Beside);
					if (!Start || !End)
					{
						continue;
					}
					const FBox A = BoxOf(*Start);
					const FBox B = BoxOf(*End);
					const double From = FMath::Max(A.Min[Side], B.Min[Side]) + Margin + HalfWidth;
					const double To = FMath::Min(A.Max[Side], B.Max[Side]) - Margin - HalfWidth;
					if (From > To)
					{
						continue;
					}
					Link.From[Axis] = A.Max[Axis];
					Link.To[Axis] = B.Min[Axis];
					Link.From[Side] = Link.To[Side] = FMath::Lerp(From, To, Place);
					Link.From.Z = Link.To.Z = Link.bCable ? Top : Bottom; // A cable hangs down from its ends
					FVector Half = FVector::ZeroVector;
					Half[Side] = HalfWidth;
					Link.Box = FBox(FVector(Link.From.X, Link.From.Y, Bottom) - Half, FVector(Link.To.X, Link.To.Y, Top) + Half);
					if (!InShaft(Link.Box, Settings) && !NearAFlight(Link.Box, Settings.TowerClearanceMin, Settings))
					{
						Links.Add(Link);
					}
				}
			}
			return Links;
		}

		// The shape of a place is chosen first, as if there were nine pictures: five wide and four tall. So
		// new pictures never move a board. ChoosePictures gives each place its business.
		constexpr int32 ShapeCount = 9;
		constexpr double Tall = 2.0 / 3;
		constexpr double Broad = 1.5;
		double ShapeOf(int32 Place) { return Place == 0 || Place == 2 || Place == 3 || Place == 5 ? Tall : Broad; }

		// The space for adverts in one block: its towers, what is in the way, and what is taken already.
		struct FWalls
		{
			const FLookSettings& Look;
			FBox Block;
			TArray<FBox, TInlineAllocator<2>> Towers;
			TArray<FLink> Links;
			TArray<FBoard> Boards;
			TArray<FBoard> Signs;

			FWalls(const FBlock& At, const FSettings& S, const FLookSettings& L) : Look(L)
			{
				const FVector Low = FVector(At.X, At.Y, At.Z) * S.BlockSize;
				Block = FBox(Low, Low + S.BlockSize);
				if (Low.Z >= L.GlasslineTopFloor * L.FloorHeight)
				{
					return; // None in the Halo
				}
				for (const FTower& Tower : TowersIn(At, S))
				{
					Towers.Add(BoxOf(Tower));
				}
				if (!Towers.IsEmpty())
				{
					// The links that end here belong to the blocks to the west and the south.
					Links = LinkPlaces(At, S, L);
					Links.Append(LinkPlaces({At.X - 1, At.Y, At.Z}, S, L));
					Links.Append(LinkPlaces({At.X, At.Y - 1, At.Z}, S, L));
				}
			}

			static bool Covers(const FBoard& A, const FBox& B, const FVector& Facing)
			{
				// One in front of another also counts, even if they do not touch.
				const int32 Across = Facing.X == 0 ? 0 : 1;
				constexpr double Gap = 0.3;
				return A.Facing == Facing && A.Box.Min[Across] < B.Max[Across] + Gap && B.Min[Across] < A.Box.Max[Across] + Gap
					&& A.Box.Min.Z < B.Max.Z + Gap && B.Min.Z < A.Box.Max.Z + Gap;
			}

			// Finds a place on one wall. False if this place is not free.
			bool Place(int32 Wall, double Width, double Height, double Thickness, double Across, double Up, FBoard& Out) const
			{
				constexpr double Margin = 1;
				constexpr double Bracket = 0.2; // Between the wall and its back
				const int32 Axis = Wall / 2;
				const int32 Side = 1 - Axis;
				const bool bHigh = Wall % 2 == 1;

				// The tower is made of two pieces, and one stands further out than the other. Whatever is
				// next to both hangs on the outer one.
				double From = -MAX_dbl, To = MAX_dbl;
				for (const FBox& Tower : Towers)
				{
					From = FMath::Max(From, Tower.Min[Side] + Margin);
					To = FMath::Min(To, Tower.Max[Side] - Margin);
				}
				const double Low = Block.Min.Z + Margin;
				const double High = FMath::Min(Block.Max.Z, Look.GlasslineTopFloor * Look.FloorHeight) - Margin;
				if (Width > To - From || Height > High - Low)
				{
					return false;
				}
				FVector Min, Max;
				Min[Side] = FMath::Lerp(From, To - Width, Across);
				Max[Side] = Min[Side] + Width;
				Min.Z = FMath::Lerp(Low, High - Height, Up);
				Max.Z = Min.Z + Height;
				double Outer = bHigh ? -MAX_dbl : MAX_dbl;
				for (const FBox& Tower : Towers)
				{
					if (Tower.Min.Z < Max.Z && Tower.Max.Z > Min.Z)
					{
						Outer = bHigh ? FMath::Max(Outer, Tower.Max[Axis]) : FMath::Min(Outer, Tower.Min[Axis]);
					}
				}
				Min[Axis] = bHigh ? Outer + Bracket : Outer - Bracket - Thickness;
				Max[Axis] = Min[Axis] + Thickness;
				Out.Box = FBox(Min, Max);
				Out.Facing = FVector::ZeroVector;
				Out.Facing[Axis] = bHigh ? 1 : -1;

				const auto Taken = [&](const FBoard& Other) { return Covers(Other, Out.Box, Out.Facing); };
				return !Boards.ContainsByPredicate(Taken) && !Signs.ContainsByPredicate(Taken)
					&& !Links.ContainsByPredicate([&](const FLink& Link) { return Close(Link.Box, Out.Box, 0.5); });
			}

			static void Break(FBoard& Board, const FAdverts& Here, FChance& Chance)
			{
				const double Luck = Chance.Next();
				Board.bDead = Luck < Here.Dead;
				Board.bFlickers = !Board.bDead && Luck < Here.Dead + Here.Flicker;
			}

			// Tries places all over each wall. The layer at each place decides how often one is used, so
			// the number changes in the right place even inside a block.
			template <typename SizeType>
			void Fill(TArray<FBoard>& Out, double FAdverts::* Count, double Thickness, FChance& Chance, SizeType Size)
			{
				double Most = 0;
				for (const FAdverts* Adverts : {&Look.SumpAdverts, &Look.ShadeAdverts, &Look.MiddlesAdverts, &Look.GlasslineAdverts, &Look.GorgeAdverts})
				{
					Most = FMath::Max(Most, Adverts->*Count);
				}
				const int32 Tries = 4 * FMath::CeilToInt32(Most);
				for (int32 Try = 0; Try < Tries; ++Try)
				{
					FBoard Board;
					Board.Picture = int32(Chance.Next() * ShapeCount);
					const FVector2D Wide = Size(Board.Picture);
					const double Across = Chance.Next();
					const double Up = Chance.Next();
					const double Wanted = Chance.Next();
					if (!Place(Try % 4, Wide.X, Wide.Y, Thickness, Across, Up, Board))
					{
						continue;
					}
					const FVector Middle = Board.Box.GetCenter();
					const FAdverts Here = AdvertsAt(Middle, Look);
					if (Wanted * Tries >= 4 * (Here.*Count))
					{
						continue;
					}
					if (LayerAt(Middle.Z, Look) == ELayer::Glassline && !InGorge(Middle, Look) && Wide.Y > Look.GlasslineBoardMax)
					{
						continue; // Only small, polite ones
					}
					Break(Board, Here, Chance);
					Out.Add(Board);
				}
			}

			static constexpr double BoardThickness = 0.6;

			// The giants of the Gorge go first, while there is room.
			void AddGiants(FChance& Chance)
			{
				if (Towers.IsEmpty())
				{
					return;
				}
				for (int32 Wall = 0; Wall < 4; ++Wall)
				{
					FBoard Giant;
					Giant.Picture = int32(Chance.Next() * ShapeCount);
					const double Height = Chance.Between(Look.GiantMin, Look.GiantMax);
					const double Across = Chance.Next();
					const double Up = Chance.Next();
					if (Place(Wall, Height * ShapeOf(Giant.Picture), Height, BoardThickness, Across, Up, Giant) && InGorge(Giant.Box.GetCenter(), Look))
					{
						Break(Giant, Look.GorgeAdverts, Chance);
						Boards.Add(Giant);
					}
				}
			}

			static FChance ChanceOf(const FBlock& At, const FSettings& S) { return FChance({S.Seed, 11, At.X, At.Y, At.Z}); }

			// Returns how many of them are giants. Those come first.
			int32 AddBoards(const FBlock& At, const FSettings& S)
			{
				if (Towers.IsEmpty())
				{
					return 0;
				}
				FChance Chance = ChanceOf(At, S);
				AddGiants(Chance);
				const int32 Giants = Boards.Num();
				Fill(Boards, &FAdverts::Boards, BoardThickness, Chance, [&](int32 Picture)
				{
					// Most are small.
					const double Height = FMath::Lerp(Look.BoardMin, Look.BoardMax, FMath::Square(Chance.Next()));
					return FVector2D(Height * ShapeOf(Picture), Height);
				});
				return Giants;
			}

			void AddSigns(const FBlock& At, const FSettings& S)
			{
				if (Towers.IsEmpty())
				{
					return;
				}
				FChance Chance({S.Seed, 12, At.X, At.Y, At.Z});
				Fill(Signs, &FAdverts::Signs, 0.3, Chance, [&](int32)
				{
					const double Short = Look.SignMin * Chance.Between(1, 2);
					const double Long = FMath::Max(Short, Look.SignMax * Chance.Between(0.3, 1));
					return Chance.Next() < 0.5 ? FVector2D(Short, Long) : FVector2D(Long, Short); // Hanging or lying
				});
			}
		};
	}

	namespace
	{
		// Boards that look the same way may not show the same business if the gap between them is this or less.
		// Large boards look like neighbours from further away. Two giants count from as far as the higher one is high.
		double NeighbourGap(const FBoard& A, const FBoard& B, const FLookSettings& L)
		{
			const double One = A.Box.GetSize().Z, Two = B.Box.GetSize().Z;
			const double Lower = FMath::Min(One, Two);
			return FMath::Max(20.0, Lower >= L.GiantMin ? FMath::Max(One, Two) : Lower) + 0.1;
		}

		bool AreNeighbours(const FBoard& A, const FBoard& B, const FLookSettings& L)
		{
			return A.Facing == B.Facing && FVector::Max(FVector::Max(A.Box.Min - B.Box.Max, B.Box.Min - A.Box.Max), FVector::ZeroVector).SizeSquared() <= FMath::Square(NeighbourGap(A, B, L));
		}

		constexpr double Street = 150; // Wider than any canyon
		constexpr double FarApart = 500; // Further apart, two boards are not both large in one picture

		FBox GorgeBox(const FLookSettings& L)
		{
			const FVector Middle(L.GorgeX, L.GorgeY, (L.GorgeBottomFloor + L.GorgeTopFloor) * L.FloorHeight / 2);
			const FVector Half(L.GorgeSizeX / 2, L.GorgeSizeY / 2, (L.GorgeTopFloor - L.GorgeBottomFloor) * L.FloorHeight / 2);
			return FBox(Middle - Half, Middle + Half);
		}

		// How bad it is if these two show the same business. More than 1000 for neighbours, and for others less the further apart.
		double SamePictureCost(const FBoard& A, const FBoard& B, const FLookSettings& L)
		{
			const FVector Away = B.Box.GetCenter() - A.Box.GetCenter();
			const double Distance = FMath::Max(1.0, Away.Size());
			const double Ahead = A.Facing.Dot(Away); // How far B is in front of A
			if (Distance > FarApart || (A.Facing == -B.Facing && (Ahead < 0 || Ahead > Street)))
			{
				return 0; // Nobody can see both at once
			}
			// On the walls of one street they are easily seen together. Others show behind corners.
			const double Together = A.Facing.Dot(B.Facing) != 0 && FMath::Abs(Ahead) <= Street ? 1 : 0.5;
			return Together * FMath::Pow(100 / Distance, 1.5) + (AreNeighbours(A, B, L) ? 1000 : 0);
		}

		// 0 or 1. Each half has as many tall and as many wide pictures as the other, or one more.
		int32 HalfOf(int32 Picture)
		{
			int32 Before = 0;
			for (int32 I = 0; I < Picture; ++I)
			{
				Before += PictureList[I].Shape == PictureList[Picture].Shape;
			}
			return Before & 1;
		}

		// One of the pictures of this shape that cost least. All of those have the same chance.
		int32 Cheapest(const double (&Costs)[PictureCount], double Shape, double Pick)
		{
			TArray<int32, TInlineAllocator<PictureCount>> Best;
			for (int32 Picture = 0; Picture < PictureCount; ++Picture)
			{
				if (PictureList[Picture].Shape != Shape)
				{
					continue;
				}
				if (!Best.IsEmpty() && Costs[Picture] < Costs[Best[0]])
				{
					Best.Reset();
				}
				if (Best.IsEmpty() || Costs[Picture] == Costs[Best[0]])
				{
					Best.Add(Picture);
				}
			}
			return Best[int32(Pick * Best.Num())];
		}

		// The first ones are giants and have their picture already. For the rest, Picture is still the place's
		// shape when this is called. The two sides of a street are next to each other in the grid, so they
		// prefer different halves of the pictures. Then the same business is seldom on both sides at once.
		void ChoosePictures(TArray<FBoard>& Boards, int32 Giants, const TArray<FBoard>& Others, const TArray<FBoard>& AllGiants, const FBlock& Block, const FSettings& S, const FLookSettings& L)
		{
			constexpr double Neighbour = 1000;
			TArray<FBoard> Near; // Most blocks have no giants near them
			if (!Boards.IsEmpty())
			{
				const FBox Around = FBox(FVector(Block.X, Block.Y, Block.Z) * S.BlockSize, FVector(Block.X + 1, Block.Y + 1, Block.Z + 1) * S.BlockSize).ExpandBy(FarApart);
				Near = AllGiants.FilterByPredicate([&](const FBoard& Giant) { return Around.IsInside(Giant.Box.GetCenter()); });
			}
			FChance Chance({S.Seed, 14, Block.X, Block.Y, Block.Z});
			for (int32 I = 0; I < Boards.Num(); ++I)
			{
				const double Pick = Chance.Next();
				if (I < Giants)
				{
					continue;
				}
				FBoard& Board = Boards[I];
				double Costs[PictureCount];
				for (int32 Picture = 0; Picture < PictureCount; ++Picture)
				{
					Costs[Picture] = HalfOf(Picture) == ((Block.X + Block.Y) & 1) ? 0 : 0.1;
				}
				for (int32 J = Giants; J < I; ++J)
				{
					Costs[Boards[J].Picture] += AreNeighbours(Board, Boards[J], L) ? Neighbour : 0;
				}
				for (const FBoard& Other : Others)
				{
					Costs[Other.Picture] += AreNeighbours(Board, Other, L) ? Neighbour : 0;
				}
				// A small board does not stand out beside a giant further away.
				const bool bLarge = Board.Box.GetSize().Z >= L.BoardMax / 2;
				for (const FBoard& Giant : Near)
				{
					Costs[Giant.Picture] += bLarge ? SamePictureCost(Board, Giant, L) : AreNeighbours(Board, Giant, L) ? Neighbour : 0;
				}
				Board.Picture = Cheapest(Costs, ShapeOf(Board.Picture), Pick);
			}
		}
	}

	bool LoadLookSettings(const FString& Path, FLookSettings& Out, FString& Error)
	{
		FLookSettings L;
		TArray<FNumberKey> Keys = {
			{TEXT("floor_height_m"), &L.FloorHeight, nullptr, 1, 100},
			{TEXT("sump_top_floor"), &L.SumpTopFloor, nullptr, 0, 10000},
			{TEXT("shade_top_floor"), &L.ShadeTopFloor, nullptr, 0, 10000},
			{TEXT("middles_top_floor"), &L.MiddlesTopFloor, nullptr, 0, 10000},
			{TEXT("glassline_top_floor"), &L.GlasslineTopFloor, nullptr, 0, 10000},
			{TEXT("middles_bottom_view_m"), &L.MiddlesView, nullptr, 1, 100000},
			{TEXT("shade_bottom_view_m"), &L.ShadeView, nullptr, 1, 100000},
			{TEXT("sump_view_m"), &L.SumpView, nullptr, 1, 100000},
			{TEXT("smog_edge_m"), &L.SmogEdge, nullptr, 20, 1000},
			{TEXT("view_end_part"), &L.ViewEnd, nullptr, 0.001, 0.5},
			{TEXT("swirl_least"), &L.SwirlLeast, nullptr, 0, 1},
			{TEXT("swirl_start_kmh"), &L.SwirlStartKmh, nullptr, 0, 2000},
			{TEXT("swirl_full_kmh"), &L.SwirlFullKmh, nullptr, 0, 2000},
			{TEXT("trail_s"), &L.Trail, nullptr, 0.1, 60},
			{TEXT("gorge_x_m"), &L.GorgeX, nullptr, -10000, 10000},
			{TEXT("gorge_y_m"), &L.GorgeY, nullptr, -10000, 10000},
			{TEXT("gorge_size_x_m"), &L.GorgeSizeX, nullptr, 0, 10000},
			{TEXT("gorge_size_y_m"), &L.GorgeSizeY, nullptr, 0, 10000},
			{TEXT("gorge_bottom_floor"), &L.GorgeBottomFloor, nullptr, 0, 10000},
			{TEXT("gorge_top_floor"), &L.GorgeTopFloor, nullptr, 0, 10000},
			{TEXT("board_moves_m"), &L.BoardMoves, nullptr, 0, 10000},
			{TEXT("board_min_m"), &L.BoardMin, nullptr, 1, 1000},
			{TEXT("board_max_m"), &L.BoardMax, nullptr, 1, 1000},
			{TEXT("glassline_board_max_m"), &L.GlasslineBoardMax, nullptr, 0, 1000},
			{TEXT("giant_board_min_m"), &L.GiantMin, nullptr, 1, 1000},
			{TEXT("giant_board_max_m"), &L.GiantMax, nullptr, 1, 1000},
			{TEXT("sign_min_m"), &L.SignMin, nullptr, 0.5, 100},
			{TEXT("sign_max_m"), &L.SignMax, nullptr, 0.5, 100},
			{TEXT("sump_boards"), &L.SumpAdverts.Boards, nullptr, 0, 1000},
			{TEXT("sump_signs"), &L.SumpAdverts.Signs, nullptr, 0, 1000},
			{TEXT("sump_dead"), &L.SumpAdverts.Dead, nullptr, 0, 1},
			{TEXT("sump_flicker"), &L.SumpAdverts.Flicker, nullptr, 0, 1},
			{TEXT("shade_boards"), &L.ShadeAdverts.Boards, nullptr, 0, 1000},
			{TEXT("shade_signs"), &L.ShadeAdverts.Signs, nullptr, 0, 1000},
			{TEXT("shade_dead"), &L.ShadeAdverts.Dead, nullptr, 0, 1},
			{TEXT("shade_flicker"), &L.ShadeAdverts.Flicker, nullptr, 0, 1},
			{TEXT("middles_boards"), &L.MiddlesAdverts.Boards, nullptr, 0, 1000},
			{TEXT("middles_signs"), &L.MiddlesAdverts.Signs, nullptr, 0, 1000},
			{TEXT("middles_dead"), &L.MiddlesAdverts.Dead, nullptr, 0, 1},
			{TEXT("middles_flicker"), &L.MiddlesAdverts.Flicker, nullptr, 0, 1},
			{TEXT("glassline_boards"), &L.GlasslineAdverts.Boards, nullptr, 0, 1000},
			{TEXT("glassline_signs"), &L.GlasslineAdverts.Signs, nullptr, 0, 1000},
			{TEXT("gorge_boards"), &L.GorgeAdverts.Boards, nullptr, 0, 1000},
			{TEXT("gorge_signs"), &L.GorgeAdverts.Signs, nullptr, 0, 1000},
			{TEXT("links_most"), nullptr, &L.LinksMost, 0, 10},
			{TEXT("links_chance"), &L.LinksChance, nullptr, 0, 1},
			{TEXT("glassline_links_chance"), &L.GlasslineLinks, nullptr, 0, 1},
			{TEXT("searchlight_count"), nullptr, &L.Searchlights, 0, 100},
			{TEXT("searchlight_beam_deg"), &L.SearchlightBeam, nullptr, 1, 90},
			{TEXT("searchlight_reach_m"), &L.SearchlightReach, nullptr, 0, 10000},
			{TEXT("searchlight_sweep_deg"), &L.SearchlightSweep, nullptr, 0, 90},
			{TEXT("searchlight_down_deg"), &L.SearchlightDown, nullptr, 0, 90},
			{TEXT("searchlight_sweep_s"), &L.SearchlightTime, nullptr, 0.1, 3600},
			{TEXT("headlight_m"), &L.Headlight, nullptr, 0, 10000},
			{TEXT("headlight_smog_m"), &L.HeadlightSmog, nullptr, 0, 10000},
			{TEXT("marker_edge_every_m"), &L.MarkerEdgeEvery, nullptr, 5, 1000},
			{TEXT("marker_arrow_every_m"), &L.MarkerArrowEvery, nullptr, 5, 1000},
			{TEXT("marker_sign_before_m"), &L.MarkerSignBefore, nullptr, 0, 1000},
			{TEXT("marker_fade_in_m"), &L.MarkerFadeIn, nullptr, 10, 10000},
			{TEXT("marker_pulse_s"), &L.MarkerPulse, nullptr, 0.1, 60},
			{TEXT("marker_every_levels"), nullptr, &L.MarkerLevels, 1, 100},
		};
		const TCHAR* const MarkerNames[4][5] = {
			{TEXT("shade_markers_dead"), TEXT("shade_markers_flicker"), TEXT("shade_markers_crooked"), TEXT("shade_markers_glow"), TEXT("shade_markers_width_m")},
			{TEXT("middles_markers_dead"), TEXT("middles_markers_flicker"), TEXT("middles_markers_crooked"), TEXT("middles_markers_glow"), TEXT("middles_markers_width_m")},
			{TEXT("glassline_markers_dead"), TEXT("glassline_markers_flicker"), TEXT("glassline_markers_crooked"), TEXT("glassline_markers_glow"), TEXT("glassline_markers_width_m")},
			{TEXT("halo_markers_dead"), TEXT("halo_markers_flicker"), TEXT("halo_markers_crooked"), TEXT("halo_markers_glow"), TEXT("halo_markers_width_m")},
		};
		for (int32 Layer = 0; Layer < 4; ++Layer)
		{
			FMarkerState& State = L.Markers[Layer];
			Keys.Add({MarkerNames[Layer][0], &State.Dead, nullptr, 0, 1});
			Keys.Add({MarkerNames[Layer][1], &State.Flicker, nullptr, 0, 1});
			Keys.Add({MarkerNames[Layer][2], &State.Crooked, nullptr, 0, 1});
			Keys.Add({MarkerNames[Layer][3], &State.Glow, nullptr, 0, 1});
			Keys.Add({MarkerNames[Layer][4], &State.Width, nullptr, 0.01, 0.3});
		}
		if (!ReadNumbers(Path, Keys, Error))
		{
			return false;
		}
		const struct { bool bGood; const TCHAR* Problem; } Rules[] = {
			{L.SumpTopFloor < L.ShadeTopFloor && L.ShadeTopFloor < L.MiddlesTopFloor && L.MiddlesTopFloor < L.GlasslineTopFloor,
				TEXT("sump_top_floor, shade_top_floor, middles_top_floor and glassline_top_floor must each be above the one before")},
			{L.ShadeView < L.MiddlesView, TEXT("middles_bottom_view_m must be above shade_bottom_view_m")},
			{L.SwirlStartKmh < L.SwirlFullKmh, TEXT("swirl_full_kmh must be above swirl_start_kmh")},
			{L.GorgeBottomFloor < L.GorgeTopFloor, TEXT("gorge_top_floor must be above gorge_bottom_floor")},
			{L.BoardMin <= L.BoardMax && L.GiantMin <= L.GiantMax && L.SignMin <= L.SignMax, TEXT("board_max_m, giant_board_max_m and sign_max_m must not be below their _min_m")},
		};
		for (const auto& Rule : Rules)
		{
			if (!Rule.bGood)
			{
				Error = Rule.Problem;
				return false;
			}
		}
		const double Thickness = -FMath::Loge(L.ViewEnd); // Of all the fog as far as you can see
		L.FogAtSumpTop = Thickness / L.ShadeView;
		L.FogFade = (L.ShadeTopFloor - L.SumpTopFloor) * L.FloorHeight / FMath::Loge(L.MiddlesView / L.ShadeView);
		L.ExtraSmog = Thickness / L.SumpView - CityFog(SumpTop(L) / 2, L);
		if (L.ExtraSmog <= 0)
		{
			Error = TEXT("sump_view_m must be shorter, so that the smog is thicker than the fog above it");
			return false;
		}
		Out = L;
		return true;
	}

	// ---- Layers ----

	ELayer LayerAt(double Height, const FLookSettings& Look)
	{
		const double Tops[] = {Look.SumpTopFloor, Look.ShadeTopFloor, Look.MiddlesTopFloor, Look.GlasslineTopFloor};
		int32 Layer = 0;
		while (Layer < 4 && Height >= Tops[Layer] * Look.FloorHeight)
		{
			++Layer;
		}
		return ELayer(Layer);
	}

	bool InGorge(const FVector& Position, const FLookSettings& Look)
	{
		return FMath::Abs(Position.X - Look.GorgeX) <= Look.GorgeSizeX / 2 && FMath::Abs(Position.Y - Look.GorgeY) <= Look.GorgeSizeY / 2
			&& Position.Z >= Look.GorgeBottomFloor * Look.FloorHeight && Position.Z <= Look.GorgeTopFloor * Look.FloorHeight;
	}

	// ---- Fog ----

	double FogDensity(double Height, const FLookSettings& Look)
	{
		return CityFog(Height, Look) + ExtraSmog(Height, Look);
	}

	double AverageFog(double From, double To, const FLookSettings& Look)
	{
		const double Rise = FMath::Abs(To - From);
		return Rise < 0.01 ? FogDensity((From + To) / 2, Look) : FMath::Abs(FogUpTo(To, Look) - FogUpTo(From, Look)) / Rise;
	}

	double SeenThrough(const FVector& From, const FVector& To, const FLookSettings& Look)
	{
		return FMath::Exp(-AverageFog(From.Z, To.Z, Look) * FVector::Distance(From, To));
	}

	FDrawnFog FogToDraw(double Lowest, double Highest, const FLookSettings& Look)
	{
		// These turn our units into Unreal's: see HeightFogCommon.ush, where it is exp2 of a sum in centimetres.
		constexpr double PerMetre = UE_LN2 * UE_LN2 / 10;
		constexpr double Steepness = 10 / UE_LN2;

		// The fog has its density at its own height and gets thinner upwards for ever. That height is only
		// a place to measure from, but it must follow the cameras: Unreal treats a camera more than 655 m
		// above it as if it were only 655 m above, and would put a veil over everything near.
		FDrawnFog Fog;
		Fog.Height = Highest;
		Fog.Density = CityFog(Highest, Look) / PerMetre;
		Fog.Falloff = Steepness / Look.FogFade;

		// In the Sump the extra smog is even, but Unreal can only draw fog that thickens at one rate. So
		// it gets the rate at the camera, or the one that is right for both the lowest and the highest.
		constexpr double Nothing = 1e-12; // For each metre
		const double Low = FMath::Max(Nothing, ExtraSmog(Lowest, Look));
		const double High = FMath::Max(Nothing, ExtraSmog(Highest, Look));
		if (Low > Nothing)
		{
			const double Rate = Highest - Lowest > 1 ? FMath::Loge(Low / High) / (Highest - Lowest) : (1 - ExtraSmog(Lowest, Look) / Look.ExtraSmog) / Look.SmogEdge;
			Fog.SmogDensity = High / PerMetre;
			Fog.SmogFalloff = Steepness * Rate;
		}
		return Fog;
	}

	EFogKind FogKindFor(EQuality Quality, bool bEffects)
	{
		return !bEffects ? EFogKind::Plain : Quality == EQuality::Low ? EFogKind::Cheap : EFogKind::Volumetric;
	}

	// ---- Smog trails ----

	double SwirlStrength(double SpeedKmh, const FLookSettings& Look)
	{
		if (SpeedKmh < Look.SwirlStartKmh)
		{
			return Look.SwirlLeast * FMath::Max(0.0, SpeedKmh) / Look.SwirlStartKmh;
		}
		return FMath::Lerp(Look.SwirlLeast, 1.0, FMath::Min(1.0, (SpeedKmh - Look.SwirlStartKmh) / (Look.SwirlFullKmh - Look.SwirlStartKmh)));
	}

	double TrailStrength(double SpeedKmh, double Age, const FLookSettings& Look)
	{
		return Age < 0 || Age >= Look.Trail ? 0 : SwirlStrength(SpeedKmh, Look) * (1 - Age / Look.Trail);
	}

	// ---- Adverts ----

	TArray<FBoard> GorgeGiants(const FSettings& Settings, const FLookSettings& Look)
	{
		TArray<FBoard> Giants;
		const FBox Gorge = GorgeBox(Look);
		const FBlock From = BlockAt(Gorge.Min, Settings), To = BlockAt(Gorge.Max, Settings);
		for (int32 X = From.X; X <= To.X; ++X)
		{
			for (int32 Y = From.Y; Y <= To.Y; ++Y)
			{
				for (int32 Z = From.Z; Z <= To.Z; ++Z)
				{
					FWalls Walls({X, Y, Z}, Settings, Look);
					FChance Chance = FWalls::ChanceOf({X, Y, Z}, Settings);
					Walls.AddGiants(Chance);
					Giants.Append(Walls.Boards);
				}
			}
		}
		// Each chooses the best picture beside those that chose before it. Then all choose again a few times,
		// now that the others are known.
		constexpr int32 Rounds = 6;
		TArray<double> Shapes;
		for (const FBoard& Giant : Giants)
		{
			Shapes.Add(ShapeOf(Giant.Picture));
		}
		FChance Chance({Settings.Seed, 15});
		for (int32 Round = 0; Round < Rounds; ++Round)
		{
			for (int32 I = 0; I < Giants.Num(); ++I)
			{
				double Costs[PictureCount] = {};
				for (int32 J = 0; J < (Round == 0 ? I : Giants.Num()); ++J)
				{
					Costs[Giants[J].Picture] += I == J ? 0 : SamePictureCost(Giants[I], Giants[J], Look);
				}
				Giants[I].Picture = Cheapest(Costs, Shapes[I], Chance.Next());
			}
		}
		return Giants;
	}

	TArray<FBoard> BoardsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look, const TArray<FBoard>& Giants)
	{
		const auto Choose = [&](const FBlock& At, const TArray<FBoard>& Others)
		{
			FWalls Walls(At, Settings, Look);
			const int32 Count = Walls.AddBoards(At, Settings);
			for (int32 I = 0; I < Count; ++I)
			{
				const FBoard* Known = Giants.FindByPredicate([&](const FBoard& Giant) { return Giant.Box == Walls.Boards[I].Box; });
				check(Known);
				Walls.Boards[I].Picture = Known->Picture;
			}
			ChoosePictures(Walls.Boards, Count, Others, Giants, At, Settings, Look);
			return MoveTemp(Walls.Boards);
		};
		// Blocks of even height choose first, and those between them keep clear of what these chose. Only
		// the blocks above and below can have a board near one of these that faces the same way, apart from
		// the giants, which have all chosen before.
		TArray<FBoard> Others;
		if (Block.Z % 2 != 0)
		{
			for (const int32 Step : {-1, 1})
			{
				Others.Append(Choose({Block.X, Block.Y, Block.Z + Step}, {}));
			}
		}
		return Choose(Block, Others);
	}

	TArray<FBoard> BoardsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look)
	{
		// Far from the Gorge no giant matters, so there is no need to work them out.
		const FBox Around = FBox(FVector(Block.X, Block.Y, Block.Z - 1) * Settings.BlockSize, FVector(Block.X + 1, Block.Y + 1, Block.Z + 2) * Settings.BlockSize).ExpandBy(FarApart);
		return BoardsIn(Block, Settings, Look, Around.Intersect(GorgeBox(Look)) ? GorgeGiants(Settings, Look) : TArray<FBoard>());
	}

	TArray<FBoard> SignsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look)
	{
		// The signs fill the space that the billboards leave.
		FWalls Walls(Block, Settings, Look);
		Walls.AddBoards(Block, Settings);
		Walls.AddSigns(Block, Settings);
		return MoveTemp(Walls.Signs);
	}

	bool BoardMoves(const FBoard& Board, const TArray<FViewer>& Viewers, const FLookSettings& Look)
	{
		return !Board.bDead && Viewers.ContainsByPredicate([&](const FViewer& Viewer)
		{
			return Board.Box.ComputeSquaredDistanceToPoint(Viewer.Position) <= FMath::Square(Look.BoardMoves);
		});
	}

	// ---- Lights ----

	FVector SearchlightDirection(int32 Index, double Time, const FVector& Forward, const FLookSettings& Look)
	{
		// Each light is at another point of its sweep. Steps of 0.618 never repeat.
		const double Side = FMath::DegreesToRadians(Look.SearchlightSweep) * FMath::Sin(UE_DOUBLE_TWO_PI * (Time / Look.SearchlightTime + 0.618 * Index));
		const double Down = FMath::DegreesToRadians(Look.SearchlightDown);
		const FVector Ahead = Forward.GetSafeNormal2D();
		const FVector Right(-Ahead.Y, Ahead.X, 0);
		return (Ahead * FMath::Cos(Side) + Right * FMath::Sin(Side)) * FMath::Cos(Down) - FVector(0, 0, FMath::Sin(Down));
	}

	double HeadlightReach(double Height, const FLookSettings& Look)
	{
		const double Floor = Height / Look.FloorHeight;
		return FMath::GetMappedRangeValueClamped(FVector2D(Look.SumpTopFloor, Look.ShadeTopFloor), FVector2D(Look.HeadlightSmog, Look.Headlight), Floor);
	}
	// ---- Walkways and cables ----

	TArray<FLink> LinksIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look)
	{
		// In the middle between two levels of traffic, clear of the highest vehicles of both.
		constexpr double WalkwayHeight = 2.85;
		const double Clear = Lanes::LargestVehicle().Z / 2 + 0.08;
		const double Raise = Clear - (CabSize.Z / 2 + 0.4); // From LinkPlaces. Adverts stay 0.5 m away from there, so there is room

		TArray<FLink> Links = LinkPlaces(Block, Settings, Look);
		for (FLink& Link : Links)
		{
			Link.Box.Min.Z += Raise;
			Link.Box.Max.Z = Link.Box.Min.Z + (Link.bCable ? LaneLevelGap - 2 * Clear : WalkwayHeight);
			Link.From.Z = Link.To.Z = Link.bCable ? Link.Box.Max.Z : Link.Box.Min.Z;
		}
		Links.RemoveAll([&](const FLink& Link)
		{
			return Lanes::InGiantsAir(Link.Box, Settings) || NearAFlight(Link.Box, Settings.TowerClearanceMin, Settings);
		});
		return Links;
	}
}
