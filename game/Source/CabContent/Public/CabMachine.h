#pragma once

#include "CoreMinimal.h"

// What the game runs on. docs/production/technical-plan.md, Speed budget.
namespace CabMachine
{
	// On a Steam Deck there is less traffic, and the settings start lighter. -CabDeck plays one on any computer.
	CABCONTENT_API bool IsSteamDeck();
}
