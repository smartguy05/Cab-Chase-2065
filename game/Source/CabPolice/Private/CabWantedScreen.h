#pragma once

#include "Templates/SharedPointer.h"

class SWidget;
class UCabWanted;

namespace CabWantedScreen
{
	// The Heat ring, the wanted poster, what the police are doing and the ring of being boxed in, for one player.
	TSharedRef<SWidget> Make(const UCabWanted* For);
}
