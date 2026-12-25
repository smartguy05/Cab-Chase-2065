#pragma once

#include "GameFramework/GameModeBase.h"
#include "CabGameMode.generated.h"

// Says what a game is made of. Every player gets their own controller.
UCLASS()
class ACabGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACabGameMode();
};
