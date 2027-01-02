#pragma once

#include "CabAutoDriver.h"
#include "CabDebugMenu.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CabDebugGame.generated.h"

class SCabDebugScreen;
class SWidget;
class ULocalPlayer;
struct FInputKeyEventArgs;

// Joins the debug menu to the running game: one menu for each player on this computer, drawn in that player's part of the
// screen. Every key passes through here before the game sees it. Players are known by their platform user, which stays the
// same when somebody else leaves.
UCLASS()
class UCabDebugHost : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	FCabDebugRegistry& Commands() { return *Registry; }
	// Null for a player who is not here.
	const FCabDebugMenu* Menu(int32 Player) const { const FMine* Mine = Menus.Find(Player); return Mine ? Mine->Menu.Get() : nullptr; }

	// What the menu gets from CabContent, without a game.
	static FCabDebugSources ContentSources();

private:
	struct FMine
	{
		TSharedPtr<FCabDebugMenu> Menu;
		TSharedPtr<SCabDebugScreen> Drawn;
		TSharedPtr<SWidget> Hint; // Which button starts a chase
	};
	TMap<int32, FMine> Menus;
	TSharedPtr<FCabDebugRegistry> Registry;
	FCabDebugFrameTimes Times;
	double LastFrame = 0;
	double PoolLookedAt = 0;
	double SlowSaidAt = 0;
	int64 MostPoolMb = -100;
	TSet<FString> ScreenSaid;
	void WatchScreen(double Now);
	TArray<FString> Lines; // Of -CabScript, not done yet
	double WaitS = 0;
	FCabAutoDriver Auto; // Flies while a script says so
	bool bAuto = false;
	TArray<double> FilmMs; // Every frame since the script last asked
	FVector FilmParts = FVector::ZeroVector; // Of the game, of drawing and of the graphics card, together
	TMap<FKey, float> Held; // Axes of the gamepad that a script holds
	FTSTicker::FDelegateHandle Ticker;
	FDelegateHandle Activation;

	ULocalPlayer* FindPlayer(int32 Player) const;
	void AddFlightCommands();
	void Joined(ULocalPlayer* Local);
	void Left(ULocalPlayer* Local);
	bool OnKey(FInputKeyEventArgs& Args);
	bool OnAxis(FInputKeyEventArgs& Args, float& Delta, float& DeltaTime, int32& Samples);
	bool EveryFrame(float);
	void RunScript(double Seconds);
	void LetGo();
	void Show(ULocalPlayer& Local, FMine& Mine);
	void Hide(ULocalPlayer* Local, FMine& Mine);
	void HideHint(ULocalPlayer* Local, FMine& Mine);
	void ShowHint(ULocalPlayer& Local, FMine& Mine);
};
