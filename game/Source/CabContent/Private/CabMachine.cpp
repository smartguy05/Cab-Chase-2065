#include "CabMachine.h"

#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include <cstdio>
#include <cstring>

bool CabMachine::IsSteamDeck()
{
	static const bool bIs = []
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("CabDeck"))) { return true; }
		// Steam says so, also to a Windows game. Without Steam, as in its desktop mode, the board does: Jupiter has the first screen, Galileo the OLED
		if (FPlatformMisc::GetEnvironmentVariable(TEXT("SteamDeck")) == TEXT("1")) { return true; }
#if PLATFORM_LINUX
		char Board[64] = {};
		if (FILE* File = fopen("/sys/class/dmi/id/board_name", "r"))
		{
			if (!fgets(Board, sizeof(Board), File)) { Board[0] = 0; }
			fclose(File);
		}
		if (!strncmp(Board, "Jupiter", 7) || !strncmp(Board, "Galileo", 7)) { return true; }
#endif
		return false;
	}();
	return bIs;
}
