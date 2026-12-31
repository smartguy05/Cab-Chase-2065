#pragma once

#include "CabListScreen.h"
#include "CabPlayerInput.h"
#include "CabShopScreen.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CabInputGame.generated.h"

class FCabContent;
class FCabPauseMenu;
class FCabRemapScreen;
class SCabPauseScreen;
class SCabRemapScreen;
class UInputAction;
class UInputMappingContext;

// What all the players of a running game share: the actions, and everybody's choices in one file.
UCLASS()
class CABINPUT_API UCabInputHost : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// False if even our own content cannot be used. Then nothing can be controlled, and the log says why.
	bool IsReady() const { return Settings.IsValid(); }
	const FCabControls& Controls() const { return Actions; }
	FCabControlSettings& Choices() { return *Settings; }

	// Empty if it worked. Otherwise ready to show.
	FString Save() const;
	// Reads the choices from another place, and saves them there from now on. For tests.
	void UseFile(const FString& Path);
	// Something to tell the player about the file, once. Empty if there is nothing.
	FString TakeMessage() { return MoveTemp(Message); }

	// The actions, words and numbers in Content.
	static bool ReadControls(const FCabContent& Content, FCabControls& Out, FString& OutProblem);

private:
	FCabControls Actions;
	TUniquePtr<FCabControlSettings> Settings; // Points at Actions
	FString File;
	FString Message;
};

// One player on this computer, with their own buttons and their own Remap controls screen.
UCLASS()
class CABINPUT_API ACabPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	// What this player is doing. Null for a player who is not on this computer.
	const FCabPlayerInput* Cab() const { return Input.Get(); }
	// What started and ended in this frame.
	const TArray<FCabInputEvent>& CabEvents() const { return Events; }

	// Stops the game for everybody in it, and shows this player's pause screen.
	void OpenPauseScreen(bool bControllerGone = false);
	void ClosePauseScreen();
	FCabPauseMenu* PauseMenu() const { return Pausing.Get(); }
	// Does what was chosen on the pause screen, if anything was.
	void PauseChosen();
	// Shows what this player has done, in place of the pause screen. Whoever knows it says so here, and opens pause again afterwards.
	FSimpleDelegate OnProgress;
	FSimpleDelegate OnHelp; // How to fly
	FSimpleDelegate OnTitle; // Saves, and goes back to the title screen
	FSimpleDelegate OnMap; // The same for the city map
	// The player's own buttons for an action, on both devices.
	TSet<FKey> KeysOf(FName Action) const;
	// A screen has this player's keys.
	bool IsInScreen() const { return Pausing.IsValid() || Rules.IsValid() || Listing.IsValid() || Shopping.IsValid() || OwnDrawn.IsValid(); }

	// Stops the game for everybody in it and shows this page. Chosen gets the row, or FCabListMenu::Back. The page stays until
	// another one is opened or CloseList is called. False if another screen is open.
	bool OpenList(const FCabListPage& Page, TFunction<void(int32)> InChosen);
	// The game goes on at once.
	void CloseList();
	FCabListMenu* ListMenu() const { return Listing.Get(); }
	void ListChosen();

	// The same for a page beside something on show. Chosen hears of everything the player does there, and may open the next page
	// over this one. False if another screen is open.
	bool OpenShop(const FCabShopPage& Page, TFunction<void(const FCabShopChoice&)> InChosen);
	void CloseShop();
	FCabShopMenu* ShopMenu() const { return Shopping.Get(); }
	void ShopChosen();
	// Hidden while that player looks at something on show, for whatever stands on their part of the screen.
	static TAttribute<EVisibility> HudSeen(const ULocalPlayer* Local);

	// The same for a screen that somebody else draws. It takes every key while it is open. LetGo is called when keys may have come up
	// without a word, as with a gamepad that was unplugged. Without bStops the game goes on behind it. False if another screen is open.
	bool OpenOwn(const TSharedRef<SWidget>& Screen, const FSimpleDelegate& LetGo, bool bStops = true);
	void CloseOwn();

	void OpenRemapScreen();
	void CloseRemapScreen();
	// The rules of the open screen, or null.
	FCabRemapScreen* RemapScreen() const { return Rules.Get(); }

protected:
	virtual void ReceivedPlayer() override;
	virtual void PostProcessInput(const float DeltaTime, const bool bGamePaused) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY()
	TObjectPtr<UInputMappingContext> Mapping; // Keeps its actions alive

	TMap<FKey, UInputAction*> Keys;
	TMap<FKey, float> Before;
	TUniquePtr<FCabPlayerInput> Input;
	TArray<FCabInputEvent> Events;
	TSharedPtr<FCabRemapScreen> Rules;
	TSharedPtr<SCabRemapScreen> Drawn;
	TSharedPtr<FCabPauseMenu> Pausing;
	TSharedPtr<SCabPauseScreen> PauseDrawn;
	TSharedPtr<FCabListMenu> Listing;
	TSharedPtr<SWidget> ListDrawn;
	TFunction<void(int32)> OnListChosen;
	TSharedPtr<FCabShopMenu> Shopping;
	TSharedPtr<SCabShopScreen> ShopDrawn;
	TFunction<void(const FCabShopChoice&)> OnShopChosen;
	TSharedPtr<SWidget> OwnDrawn;
	FSimpleDelegate OwnLetGo;
	bool bBackToPause = false; // Remap controls was opened from there

	UCabInputHost* Host() const;
	int32 PlayerIndex() const;
	void UseChoices();
	void ShowScreen(const TSharedRef<SWidget>& Screen);
	void HideScreen(const TSharedPtr<SWidget>& Screen);
	bool HasTheMouse() const;

	UFUNCTION()
	void DeviceChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId Device);
};
