#pragma once

#include "Templates/SharedPointer.h"

class SWidget;
class UCabNavigator;

namespace CabTurnSign
{
	// What the GPS wants next as a symbol. The small one stands beside its words.
	// The big one is only for turning round, above the cab, for as long as the way leads back.
	TSharedRef<SWidget> Make(const UCabNavigator* For, bool bBig);
}
