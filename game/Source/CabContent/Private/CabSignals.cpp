#include "CabSignals.h"

namespace { bool bClearColours = false; }

bool CabSignals::Clear() { return bClearColours; }
void CabSignals::SetClear(bool bClear) { bClearColours = bClear; }

// Blue, pale yellow and dark orange differ in how light they are too, whichever cones are missing
FLinearColor CabSignals::Good() { return bClearColours ? FLinearColor(0.08f, 0.42f, 1.f) : FLinearColor(0.1f, 1.f, 0.25f); }
FLinearColor CabSignals::Fair() { return bClearColours ? FLinearColor(1.f, 0.9f, 0.35f) : FLinearColor(1.f, 0.8f, 0.02f); }
FLinearColor CabSignals::Bad() { return bClearColours ? FLinearColor(0.85f, 0.16f, 0.f) : FLinearColor(1.f, 0.06f, 0.04f); }
