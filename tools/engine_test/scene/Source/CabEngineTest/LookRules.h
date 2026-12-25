#pragma once

#include "SceneRules.h"

// How the city looks: fog, smog trails, adverts, lights, walkways and cables. Only the rules, so
// that they can be tested without a screen. Metres and seconds, as in CityRules.h. The same settings
// always give the same answers. The scene must draw what these say, not numbers of its own.
namespace CabTest
{
	// How many adverts one wall of a block gets, before those with no room are left out, and how many
	// of them are broken.
	struct FAdverts
	{
		double Boards = 0;  // Video billboards
		double Signs = 0;   // Small signs and neon
		double Dead = 0;    // Part of them, from 0 to 1
		double Flicker = 0; // Part of them, from 0 to 1. Not dead
	};

	// The state of the lane markers of one layer. The Sump has none.
	struct FMarkerState
	{
		double Dead = 0;    // Part of them, from 0 to 1
		double Flicker = 0; // Part of them, from 0 to 1. Not dead
		double Crooked = 0; // Part of them, from 0 to 1
		double Glow = 0;    // How bright a working one is, where 1 is the brightest
		double Width = 0;   // Of an edge light, in metres
	};

	// Numbers for the look. They are in the same Config/scene.json; the key is in the comment.
	struct FLookSettings
	{
		double FloorHeight = 0;       // floor_height_m
		double SumpTopFloor = 0;      // sump_top_floor
		double ShadeTopFloor = 0;     // shade_top_floor
		double MiddlesTopFloor = 0;   // middles_top_floor
		double GlasslineTopFloor = 0; // glassline_top_floor

		double MiddlesView = 0;       // middles_bottom_view_m: how far you can see there. See the table in docs/world/city.md
		double ShadeView = 0;         // shade_bottom_view_m
		double SumpView = 0;          // sump_view_m: half way up the Sump
		double SmogEdge = 0;          // smog_edge_m: how quickly the smog closes in below the top of the Sump
		double ViewEnd = 0;           // view_end_part: you can see as far as this part of the light still arrives

		// Worked out from those by LoadLookSettings.
		double FogAtSumpTop = 0;      // For each metre, as in FogDensity
		double FogFade = 0;           // The fog is 2.7 times thinner every time you climb this many metres
		double ExtraSmog = 0;         // What the Sump has on top of that

		double SwirlLeast = 0;        // swirl_least: at swirl_start_kmh, where 1 is the most
		double SwirlStartKmh = 0;     // swirl_start_kmh
		double SwirlFullKmh = 0;      // swirl_full_kmh
		double Trail = 0;             // trail_s

		double GorgeX = 0;            // gorge_x_m: its middle
		double GorgeY = 0;            // gorge_y_m
		double GorgeSizeX = 0;        // gorge_size_x_m
		double GorgeSizeY = 0;        // gorge_size_y_m
		double GorgeBottomFloor = 0;  // gorge_bottom_floor
		double GorgeTopFloor = 0;     // gorge_top_floor

		double BoardMoves = 0;        // board_moves_m
		double BoardMin = 0;          // board_min_m: heights
		double BoardMax = 0;          // board_max_m
		double GlasslineBoardMax = 0; // glassline_board_max_m
		double GiantMin = 0;          // giant_board_min_m: every wall in the Gorge has one if it fits
		double GiantMax = 0;          // giant_board_max_m
		double SignMin = 0;           // sign_min_m: the short side
		double SignMax = 0;           // sign_max_m: the long side
		FAdverts SumpAdverts;         // sump_boards, sump_signs, sump_dead, sump_flicker
		FAdverts ShadeAdverts;        // shade_ and so on
		FAdverts MiddlesAdverts;      // middles_ and so on
		FAdverts GlasslineAdverts;    // glassline_boards, glassline_signs
		FAdverts GorgeAdverts;        // gorge_boards, gorge_signs

		int32 LinksMost = 0;          // links_most: across one canyon in the height of one block
		double LinksChance = 0;       // links_chance: for each of those, below the Glassline
		double GlasslineLinks = 0;    // glassline_links_chance

		int32 Searchlights = 0;       // searchlight_count
		double SearchlightBeam = 0;   // searchlight_beam_deg: the whole width of the beam
		double SearchlightReach = 0;  // searchlight_reach_m: in smog
		double SearchlightSweep = 0;  // searchlight_sweep_deg: to each side
		double SearchlightDown = 0;   // searchlight_down_deg: below level
		double SearchlightTime = 0;   // searchlight_sweep_s: there and back
		double Headlight = 0;         // headlight_m
		double HeadlightSmog = 0;     // headlight_smog_m

		double MarkerEdgeEvery = 0;   // marker_edge_every_m
		double MarkerArrowEvery = 0;  // marker_arrow_every_m
		double MarkerSignBefore = 0;  // marker_sign_before_m: from the middle of the junction
		double MarkerFadeIn = 0;      // marker_fade_in_m
		double MarkerPulse = 0;       // marker_pulse_s
		int32 MarkerLevels = 0;       // marker_every_levels: one level in this many has markers, in each direction
		FMarkerState Markers[4];      // shade_markers_dead, _flicker, _crooked, _glow and _width_m, then middles_, glassline_ and halo_
	};

	// Works like LoadSettings: the error names the key.
	CABENGINETEST_API bool LoadLookSettings(const FString& Path, FLookSettings& Out, FString& Error);

	// ---- Layers ----

	enum class ELayer : uint8 { Sump, Shade, Middles, Glassline, Halo };

	// An edge belongs to the layer above it.
	CABENGINETEST_API ELayer LayerAt(double Height, const FLookSettings& Look);

	// Billboard Gorge is the one part of the Glassline where adverts are allowed.
	CABENGINETEST_API bool InGorge(const FVector& Position, const FLookSettings& Look);

	// ---- Fog ----

	// How much light the fog takes from each metre of a line of sight, as in exp(-density * metres).
	CABENGINETEST_API double FogDensity(double Height, const FLookSettings& Look);

	// The average of that on a straight line between two heights.
	CABENGINETEST_API double AverageFog(double From, double To, const FLookSettings& Look);

	// How much of something at one end is seen from the other, from 0 to 1.
	CABENGINETEST_API double SeenThrough(const FVector& From, const FVector& To, const FLookSettings& Look);

	// The numbers to give to Unreal's height fog, in its own units, so that it draws what SeenThrough
	// says. Height is in metres. Smog is its second layer. All the viewers share one fog, so it is
	// right for each of them at their own height.
	struct FDrawnFog
	{
		double Height = 0;
		double Density = 0;
		double Falloff = 0;
		double SmogDensity = 0;
		double SmogFalloff = 0;
	};

	CABENGINETEST_API FDrawnFog FogToDraw(double Lowest, double Highest, const FLookSettings& Look);

	// Plain is the scene without the new effects. Cheap still hides the ground.
	enum class EFogKind : uint8 { Plain, Cheap, Volumetric };

	CABENGINETEST_API EFogKind FogKindFor(EQuality Quality, bool bEffects);

	// ---- Smog trails ----

	// How strongly something at this speed stirs the smog, from 0 to 1.
	CABENGINETEST_API double SwirlStrength(double SpeedKmh, const FLookSettings& Look);

	// What is left of that this many seconds after it went past.
	CABENGINETEST_API double TrailStrength(double SpeedKmh, double Age, const FLookSettings& Look);

	// ---- Adverts ----

	inline constexpr int32 PictureCount = 15;

	struct FPicture
	{
		const TCHAR* Name; // Its folder
		double Shape;      // Its width divided by its height
	};

	inline constexpr FPicture PictureList[PictureCount] = {
		{TEXT("ascendant"), 2.0 / 3}, {TEXT("halo_heights"), 1.5}, {TEXT("gleam"), 2.0 / 3},
		{TEXT("lather_light"), 2.0 / 3}, {TEXT("soft_landing"), 1.5}, {TEXT("upward_academy"), 2.0 / 3},
		{TEXT("uncle_bao"), 1.5}, {TEXT("last_call_v2"), 1.5}, {TEXT("constabulary"), 1.5},
		{TEXT("krill"), 2.0 / 3}, {TEXT("limbs"), 1.5}, {TEXT("second_sky"), 1.5}, {TEXT("big_drop"), 1.5},
		{TEXT("madame_static"), 2.0 / 3}, {TEXT("clockwork_pets"), 1.5},
	};

	// One flat advert.
	struct FBoard
	{
		FBox Box = FBox(ForceInit);              // All of it, with its thickness
		FVector Facing = FVector::ForwardVector; // The way its front looks: along x or y, length 1
		int32 Picture = 0;                       // 0 to PictureCount - 1. For a small sign, only a choice of look
		bool bDead = false;                      // No light at all
		bool bFlickers = false;                  // Works badly
	};

	// The video billboards of one block, and its small signs and neon. All of each one is inside its
	// block, fixed to a tower of that block. A billboard has the shape of its picture, and never the
	// same picture as a neighbour that faces the same way: one within 20 m, or within the height of the
	// lower of the two, or of the higher one if both are giants. Ask once when the block loads, not every frame.
	// Giants is what GorgeGiants gives. The scene asks for that once. Without it, it is worked out each time.
	CABENGINETEST_API TArray<FBoard> BoardsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look, const TArray<FBoard>& Giants);
	CABENGINETEST_API TArray<FBoard> BoardsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look);

	// All the giant boards of the Billboard Gorge. Their pictures are chosen together, so that the same
	// one is seldom in view twice.
	CABENGINETEST_API TArray<FBoard> GorgeGiants(const FSettings& Settings, const FLookSettings& Look);
	CABENGINETEST_API TArray<FBoard> SignsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look);

	// Whether a video billboard moves or holds a still picture. A distance equal to the limit is
	// near, and is measured to the nearest point of the board. A dead one never moves.
	CABENGINETEST_API bool BoardMoves(const FBoard& Board, const TArray<FViewer>& Viewers, const FLookSettings& Look);

	// ---- Lights ----

	// Where a police searchlight points. Forward is the way its vehicle flies. Length 1.
	CABENGINETEST_API FVector SearchlightDirection(int32 Index, double Time, const FVector& Forward, const FLookSettings& Look);

	// How far the cab's headlights light what is ahead at this height.
	CABENGINETEST_API double HeadlightReach(double Height, const FLookSettings& Look);

	// ---- Walkways and cables ----

	// Something that crosses a canyon from one tower to another.
	struct FLink
	{
		FVector From = FVector::ZeroVector; // Where it meets each tower
		FVector To = FVector::ZeroVector;
		FBox Box = FBox(ForceInit);         // All of it, with the sag of a cable
		bool bCable = false;                // If not, it is a walkway or a bridge
	};

	// The links that start in this block. Their height is inside the block, but they may end in the
	// next one. Ask once when the block loads, not every frame.
	CABENGINETEST_API TArray<FLink> LinksIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look);
}
