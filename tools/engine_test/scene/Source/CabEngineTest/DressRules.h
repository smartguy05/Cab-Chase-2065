#pragma once

#include "LookRules.h"

// What the scene adds on top of LookRules.h: pipes, balconies and homes on the walls, clutter on the
// ledges, how much of all this is worth drawing, and how bright it is. Only rules, no engine objects.
// Metres and seconds, as in CityRules.h.
namespace CabTest
{
	// The mood of one layer: the colour of its fog, and how much sun and sky reach it, from 0 to 1.
	struct FMood
	{
		double Red = 0;
		double Green = 0;
		double Blue = 0;
		double Daylight = 0;
	};

	// Numbers for drawing the look. They are in the same Config/scene.json; the key is in the comment.
	struct FDressSettings
	{
		FMood Moods[5];                // sump_fog_red, _green, _blue, sump_daylight, then shade_, middles_, glassline_ and halo_
		double Details[5] = {};        // sump_details and so on: how many for each 1000 square metres of wall
		double GorgeHomes = 0;         // gorge_homes: small homes for each 1000 square metres of wall in Billboard Gorge

		double SunHeight = 0;          // sun_height_deg: above the horizon
		double ExposureLow = 0;        // exposure_low_ev: the darkest and the brightest place the eye gets used to
		double ExposureHigh = 0;       // exposure_high_ev
		double MotionBlur = 0;         // motion_blur
		double FogVolume = 0;          // fog_volume_m: how far away lamps still light the fog
		int32 FogGridPixels = 0;       // fog_grid_pixels, fog_grid_slices: how fine the lit fog is. 16 and 64 are what Unreal uses for high
		int32 FogGridSlices = 0;
		double Hidden = 0;             // hidden_part: light weaker than this, after the fog, is not worth drawing
		double BoardReach = 0;         // board_reach_m: billboards further away than this are not drawn
		int32 BlocksPerFrame = 0;      // dress_blocks_per_frame: signs and building detail count as two
		int32 BlocksPerSecond = 0;     // dress_blocks_per_s: more in one frame if the frames are slow, so that the city keeps up
		double PlanEvery = 0;          // dress_look_every_s: how often to look for blocks that came near

		double BoardGlow = 0;          // board_glow
		double SignGlow = 0;           // sign_glow
		double Halo = 0;               // halo_glow: the glow of a board in the thickest fog
		double HaloFade = 0;           // halo_fade: how much of the fog's strength works on that glow, from 0 to 1
		int32 AdvertLights = 0;        // advert_lights: the most boards that light their surroundings, for each view
		double AdvertPower = 0;        // advert_light_cd: for each square metre of board
		double AdvertPowerMost = 0;    // advert_light_most_cd: for one board
		double HeadlightPower = 0;     // headlight_cd
		double HeadlightAngle = 0;     // headlight_deg: the whole width of the beam
		double RoofSignPower = 0;      // roof_sign_cd: the light of the cab's own sign
		double SearchlightPower = 0;   // searchlight_cd
		double LampFog = 0;            // lamp_fog: how strongly lamps light the fog
		double Beam = 0;               // beam_glow

		double TrimLight = 0;          // trim_light: the light that pipes, railings and ledges give of their own, so that they show at night
		double WallLamps = 0;          // wall_lamps: how bright the pools of lamp light on the walls are
		double MarkerLight = 0;        // marker_light: how bright the brightest lane marker is
		double MarkerThick = 1;        // marker_thick_times: how much thicker the bars are drawn, so that they show from far away
		double VehicleGlow = 0;        // vehicle_glow: for the lamps of the vehicle models. Generate again after changing it
		double VehicleLight = 0;       // vehicle_light: the light that the paint of a vehicle gives of its own
		double GiantFull = 0;          // giant_full_m: giants further away than this have their simple shape

		// Low has no shadows, and the light of the sky does not get darker between the towers. So there is less of both.
		double LowSun = 0;             // low_sun: the part of the sun that is left on low
		double LowSky = 0;             // low_sky
		double LowTrimLight = 0;       // low_trim_light: used in place of trim_light

		int32 Wisps = 0;               // wisps: puffs of smog that stream past the cab
		int32 TrailPuffs = 0;          // trail_puffs: left behind the cab
		int32 TrailCars = 0;           // trail_cars: other cars near each camera with a trail
		int32 CarPuffs = 0;            // car_puffs: behind each of those
		double PuffSize = 0;           // puff_m: when it is new
		double PuffGrowth = 0;         // puff_growth_mps
		double PuffStrength = 0;       // puff_strength: in the thickest fog, from 0 to 1
	};

	// Works like LoadSettings: the error names the key.
	CABENGINETEST_API bool LoadDressSettings(const FString& Path, FDressSettings& Out, FString& Error);

	// Changes evenly from the middle of one layer to the middle of the next.
	CABENGINETEST_API FMood MoodAt(double Height, const FLookSettings& Look, const FDressSettings& Dress);

	// Fog that is thick enough to see a beam, a glow or a trail in: 1 in the Sump, and near 0 in clear air.
	CABENGINETEST_API double Haze(double Height, const FLookSettings& Look);

	// ---- Building detail ----

	enum class EDetailKind : uint8 { Pipes, Balconies, Vents, Homes, Ribs, Ledge };

	inline constexpr int32 DetailKindCount = 6;

	// How big each one is made: width, height and depth. The scene stretches them a little.
	inline const FVector DetailSizes[DetailKindCount] = {
		FVector(16, 40, 3), FVector(14, 24, 3), FVector(18, 14, 3), FVector(24, 20, 3), FVector(12, 50, 3), FVector(14, 5, 4),
	};

	struct FDetail
	{
		EDetailKind Kind = EDetailKind::Pipes;
		FBox Box = FBox(ForceInit);
		FVector Facing = FVector::ForwardVector; // Out of the wall, along x or y
	};

	// Everything stays inside the outer shape of its tower, or above a ledge of it, so nothing can
	// come nearer to a flight or the Drop than the tower does. Ask once when the block loads.
	CABENGINETEST_API TArray<FDetail> DetailsIn(const FBlock& Block, const FSettings& Settings, const FLookSettings& Look, const FDressSettings& Dress);

	// ---- What is worth drawing ----

	// Every block with a part that a viewer could still see through the fog and within Reach, nearest
	// first. A falling viewer also gets the blocks around the place they reach after half of LoadAhead.
	CABENGINETEST_API TArray<FBlock> SeenBlocks(const TArray<FViewer>& Viewers, double Reach, const FSettings& Settings, const FLookSettings& Look, const FDressSettings& Dress);

	// How many blocks to dress now, this many seconds after the last time.
	CABENGINETEST_API int32 BlocksToDress(double Since, const FDressSettings& Dress);

	// Whether the light strips that are built into a set of tower pieces work. The rich have none, and
	// most of those in the Sump are dead.
	CABENGINETEST_API bool StripsWork(int32 Asset, const FSettings& Settings, const FSceneSettings& Scene, const FLookSettings& Look);
}
