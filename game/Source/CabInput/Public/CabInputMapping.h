#pragma once

#include "CabLayout.h"

class UInputAction;
class UInputMappingContext;

// Connects a player's choices to Unreal's Enhanced Input. Enhanced Input only says what each key reads.
// FCabPlayerInput does the rest, so give each action's value to its Raw.
namespace CabInputMapping
{
	// One Axis1D action for each key that either layout uses, and for Esc. OutActions says which is which.
	// The mapping keeps the actions alive, and the caller must keep the mapping. Make a new one for each player, and after each change.
	CABINPUT_API UInputMappingContext* Make(UObject* Outer, const FCabPlayerControls& Choices, TMap<FKey, UInputAction*>& OutActions);
}
