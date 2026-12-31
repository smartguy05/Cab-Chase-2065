#pragma once

#include "CoreMinimal.h"

// The colours that say good, take care and bad. Everything that means one of these asks here, so that the setting for
// colour-blind colours changes them all. Like the lights, it belongs to the whole computer. docs/gameplay/screens.md, Settings.
namespace CabSignals
{
	CABCONTENT_API bool Clear();
	CABCONTENT_API void SetClear(bool bClear);
	CABCONTENT_API FLinearColor Good();
	CABCONTENT_API FLinearColor Fair();
	CABCONTENT_API FLinearColor Bad();
}
