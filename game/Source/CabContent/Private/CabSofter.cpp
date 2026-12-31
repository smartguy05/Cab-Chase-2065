#include "CabSofter.h"

namespace { bool bLights = false; }

bool CabSofter::Lights() { return bLights; }
void CabSofter::SetLights(bool bSofter) { bLights = bSofter; }
