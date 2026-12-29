#pragma once

#include "Templates/SharedPointer.h"

class SWidget;
class UCabJobs;

namespace CabJobsScreen
{
	// The passenger's mood, the goal, the offer card and what people say, for one player.
	TSharedRef<SWidget> Make(const UCabJobs* For);
}
