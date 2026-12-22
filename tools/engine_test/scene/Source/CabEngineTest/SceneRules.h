#pragma once

#include "CityRules.h"

// The parts of the scene that can be tested without a screen: reading the command line, waiting for
// the start, counting late blocks and choosing the exit code. Metres and seconds, as in CityRules.h.
namespace CabTest
{
	// Numbers only the scene needs. They are in the same Config/scene.json; the key is in the comment.
	struct FSceneSettings
	{
		int32 TowerLayers = 0;          // tower_layers: how many sets of tower pieces there are, by height
		int32 TexturePixels = 0;        // texture_px
		double Settle = 0;              // settle_s: how long everything must stay ready before recording
		double StartTimeout = 0;        // start_timeout_s
		int32 FullBlocksPerFrame = 0;   // full_blocks_per_frame
		int32 SimpleBlocksPerFrame = 0; // simple_blocks_per_frame
		int32 OutlineGroupBlocks = 0;   // outline_group_blocks: how many blocks wide, deep and high one group of outlines is
		double BusyRecord = 0;          // busy_record_s
		double SplitRecord = 0;         // split_record_s
		double SunTurn = 0;             // sun_turn_deg_per_s
	};

	// One number in scene.json, and where to put it.
	struct FNumberKey
	{
		const TCHAR* Name;
		double* Number; // One of these two is set
		int32* Whole;
		double Least;
		double Most;
	};

	// Reads them all. If one is missing or wrong it returns false, and the error names it.
	bool ReadNumbers(const FString& Path, TConstArrayView<FNumberKey> Keys, FString& Error);

	// Works like LoadSettings: the error names the key.
	CABENGINETEST_API bool LoadSceneSettings(const FString& Path, FSceneSettings& Out, FString& Error);

	// The exit codes of the game. A crash gives another one.
	enum class EExit : uint8 { Good = 0, BadOptions = 2, BadSetup = 3, NotReady = 4, RecordingFailed = 5, ClosedEarly = 6 };

	enum class EQuality : uint8 { Low, Medium, High };

	struct FRunOptions
	{
		EMode Mode = EMode::Busy;
		double Seconds = 0;
		EMachine Traffic = EMachine::Desktop;
		EQuality Quality = EQuality::Medium;
		double ShotAt = -1; // Take one picture this long after the start. Below 0 means none.
		double ShotEvery = -1; // Then take another one after each time as long as this. Below 0 means no more.
		int32 WindowX = 0;     // Unreal's own -ResX=N and -ResY=N, to check that the window is that big. 0 means not given.
		int32 WindowY = 0;
		bool bEffects = true; // Fog, smog trails, adverts, searchlights and building detail
	};

	// Unreal has its own -Seconds= switch, which quits the game that long after it starts. This gives
	// the same command line with ours under another name, so that only this scene sees it. A command
	// line without -CabTest= is not changed.
	CABENGINETEST_API FString HideSeconds(const FString& CommandLine);

	// Reads -CabTest=busy|drop|split, -Seconds=N, -Traffic=desktop|deck, -Quality=low|medium|high,
	// -ShotAt=N, -ShotEvery=N and -Effects=on|off. Only -CabTest is required. A wrong value is an error, never a silent default.
	CABENGINETEST_API bool ReadRunOptions(const FString& CommandLine, const FSettings& Settings, const FSceneSettings& Scene, FRunOptions& Out, FString& Error);

	// Which generated tower piece to use, from 0. Each layer of the city has its own set, so a long
	// fall keeps reading new ones from the drive.
	CABENGINETEST_API int32 AssetFor(const FTower& Tower, const FBlock& Block, const FSettings& Settings, const FSceneSettings& Scene);

	// Which group of outlines a block belongs to, from 0 to OutlineGroupCount - 1. When one outline
	// changes, Unreal works on its whole group again, so each group covers only a small cube of blocks.
	CABENGINETEST_API int32 OutlineGroupOf(const FBlock& Block, const FSettings& Settings, const FSceneSettings& Scene);
	CABENGINETEST_API int32 OutlineGroupCount(const FSettings& Settings, const FSceneSettings& Scene);

	// Every block of the city within full detail distance of any viewer, not counting the path ahead.
	CABENGINETEST_API TArray<FBlock> NearBlocks(const TArray<FViewer>& Viewers, const FSettings& Settings);

	// Decides when to start recording.
	class CABENGINETEST_API FStartWait
	{
	public:
		enum class EState : uint8 { Waiting, Ready, TimedOut };

		FStartWait(double InSettle, double InTimeout) : Settle(InSettle), Timeout(InTimeout) {}

		// Now counts from the first call for a new wait. Missing is how many blocks, shaders and other
		// things are not ready. Any missing thing starts the settling time again.
		EState Update(double Now, int32 Missing);

	private:
		double Settle;
		double Timeout;
		double Started = -1;
		double ReadySince = -1;
	};

	// Counts blocks near a camera that are not yet drawn at full detail.
	class CABENGINETEST_API FLateBlocks
	{
	public:
		// Call once a frame with the blocks that should be at full detail but are not.
		void Update(double Now, const TArray<FBlock>& Missing);

		int32 Times = 0;       // How often a block became late. The same block can be late again.
		int32 Frames = 0;      // Frames with at least one late block
		int32 MostAtOnce = 0;
		double Longest = 0;    // Seconds

		FString Summary() const;

		// The same numbers for adverts or building detail that a block near a camera did not have yet.
		FString Summary(const TCHAR* What) const;

	private:
		TMap<FBlock, double> Since;
	};

	struct FOutcome
	{
		EExit Exit = EExit::RecordingFailed;
		FString Line;
	};

	// Empty if the window has the size that was asked for, or none was. If not, the line to print: a
	// smaller picture is easier to draw, so such a recording is not fair.
	CABENGINETEST_API FString WindowProblem(int32 X, int32 Y, const FRunOptions& Options);

	// The last line to print. FileSize is below 0 if there is no file. BlockingLoads is how many
	// loads made the game wait during the recording.
	CABENGINETEST_API FOutcome RecordingOutcome(const FString& Path, int64 FileSize, int32 BlockingLoads);
}
