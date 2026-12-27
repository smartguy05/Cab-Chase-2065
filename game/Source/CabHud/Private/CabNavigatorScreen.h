#pragma once

#include "Templates/SharedPointer.h"

class SWidget;
class UCabNavigator;

namespace CabNavigatorScreen
{
	// The mini-map with its height strip, the next turn, the GPS's words and the collision mark, for one player.
	TSharedRef<SWidget> Make(const UCabNavigator* For);
}
