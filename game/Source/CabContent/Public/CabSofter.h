#pragma once

#include "CoreMinimal.h"

// Whether the player asked for softer flashing lights. It belongs to the whole computer, because everybody at one screen sees the
// same lights. The settings tell it, and whatever flashes asks. docs/gameplay/screens.md, Settings.
namespace CabSofter
{
	CABCONTENT_API bool Lights();
	CABCONTENT_API void SetLights(bool bSofter);
	// Seconds from one flash to the next, never less than a second when they are softer.
	inline double Every(double UsualS) { return Lights() ? FMath::Max(2.4, UsualS * 4) : UsualS; }
	// How bright a short flash may be.
	inline double Bright(double Usual) { return Lights() ? Usual * 0.12 : Usual; }
}
