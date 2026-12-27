#pragma once

#include "GameFramework/GameModeBase.h"
#include "CabGameMode.generated.h"

// Says what a game is made of. Every player gets their own controller and their own cab, in the grey towers.
UCLASS()
class ACabGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACabGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;
};
