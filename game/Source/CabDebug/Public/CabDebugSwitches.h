#pragma once

#include "CabDebugSources.h"

// Switches that let a script check the data of a built game, even with -nullrhi:
//   -CabShowTuning=NAME   prints one tuning number and the pack it came from
//   -CabShowPacks         prints every pack with its state and messages
// Either one, or both, makes the game quit afterwards.
struct FCabDebugRequest
{
	bool bTuning = false;
	bool bPacks = false;
	FString Tuning;
	bool ShouldQuit() const { return bTuning || bPacks; }
};

struct FCabDebugAnswer
{
	// For the log, and always in English, so that scripts can look for them:
	//   CabDebug: tuning NAME = VALUE from PACK
	//   CabDebug: tuning NAME not found
	//   CabDebug: pack ID VERSION on        or "off", or "broken"
	//   CabDebug: pack ID says MESSAGE
	//   CabDebug: the packs could not be read
	// A version that could not be read is "?".
	// Line breaks inside a pack's own words become spaces, so a pack cannot fake a line.
	TArray<FString> Lines;
	// 0 if everything asked for was found. A broken pack is still 0, because the game goes on.
	int32 ExitCode = 0;
};

namespace CabDebug
{
	CABDEBUG_API FCabDebugRequest ReadSwitches(const TCHAR* CommandLine);
	CABDEBUG_API FCabDebugAnswer Answer(const FCabDebugRequest& Request, const FCabDebugSources& Sources);
}
