#pragma once

#include "CabPauseScreen.h"
#include "CabListScreen.h"
#include "CabOptions.h"
#include "CabPlayerInput.h"
#include "CabShopScreen.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CabInputGame.generated.h"

class FCabContent;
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
	virtual void Deinitialize() override;

	// False if even our own content cannot be used. Then nothing can be controlled, and the log says why.
	bool IsReady() const { return Settings.IsValid(); }
	const FCabControls& Controls() const { return Actions; }
	FCabControlSettings& Choices() { return *Settings; }

	// Which player this is, 0 for the first: whose buttons, options and save they have. It stays theirs when somebody before them leaves,
	// and whoever joins next gets the free one.
	int32 SeatOf(const ULocalPlayer* Player) const;
	static int32 Seat(const ULocalPlayer* Player);

	// Empty if it worked. Otherwise ready to show.
	FString Save() const;
	// Reads the choices from another place, and saves them there from now on. For tests.
	void UseFile(const FString& Path);
	// What a player set, or how it starts. Empty if that player never set it.
	double Option(int32 Player, FName Id) const;
	TOptional<double> OptionSet(int32 Player, FName Id) const;
	// Works at once, and is saved.
	void SetOption(int32 Player, FName Id, double Value);
	void ResetOptions(int32 Player, FName Page);
	const FCabOptionList& OptionList() const { return Options; }
	// Goes up whenever anything is set.
	int32 OptionsVersion() const { return Version; }

	// Something to tell the player about the file, once. Empty if there is nothing.
	FString TakeMessage() { return MoveTemp(Message); }

	// The actions, words and numbers in Content.
	static bool ReadControls(const FCabContent& Content, FCabControls& Out, FString& OutProblem);

private:
	FCabControls Actions;
	TUniquePtr<FCabControlSettings> Settings; // Points at Actions
	FCabOptionList Options;
	int32 Version = 1;
	FDelegateHandle Resized, Loaded;
	TSharedPtr<class IInputProcessor> Ears; // For the sounds of every screen
	// Loudness and picture belong to the whole computer. Only what somebody set is touched
	void UseShared();
	void UseLoudness();
	void UseResolution();
	FString File;
	FString Message;
	mutable TArray<TWeakObjectPtr<const ULocalPlayer>> Seats;
};

// One player on this computer, with their own buttons and their own Remap controls screen.
UCLASS()
class CABINPUT_API ACabPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	int32 PlayerIndex() const; // 0 for the first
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
	FSimpleDelegate OnJobs; // The board
	FSimpleDelegate OnAgain; // The same job from the start
	FSimpleDelegate OnLeave; // Asks first
	TFunction<TOptional<FCabPauseJob>()> JobNow; // What they are doing, if it is a job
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
	// One part of the display, which that player can switch off. Id is its option on the page display_parts.
	static TSharedRef<SWidget> Part(const ULocalPlayer* Local, FName Id, const TSharedRef<SWidget>& Inside);
	static TSharedRef<SWidget> Part(const AActor* Cab, FName Id, const TSharedRef<SWidget>& Inside);
	// How large that player wants the small map. Never larger than usual in half a picture, where the speed is right beside it.
	static double MapTimes(const ULocalPlayer* Local);
	static const ULocalPlayer* LocalOf(const AActor* Cab);

	// The same for a screen that somebody else draws. It takes every key while it is open. LetGo is called when keys may have come up
	// without a word, as with a gamepad that was unplugged. Without bStops the game goes on behind it. False if another screen is open.
	bool OpenOwn(const TSharedRef<SWidget>& Screen, const FSimpleDelegate& LetGo, bool bStops = true);
	void CloseOwn();

	// The settings, over whatever stopped the game. Then runs when they are left, and may open another screen.
	void OpenSettings(TFunction<void()> Then);
	void OpenSettingsPage(FName Page, int32 Focus = 0);
	// What the player of this cab set for themselves, or how it starts for whoever has no player.
	static double OptionOf(const APawn* Pawn, FName Id);
	// Changes whenever OptionOf may give something else.
	static int32 OptionsVersion(const APawn* Pawn);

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
	TFunction<void()> AfterRemap;
	TFunction<void()> AfterSettings;
	void SettingsLeft();
	void HideList(); // The game stays stopped

	UCabInputHost* Host() const;
	void UseChoices();
	void ShowScreen(const TSharedRef<SWidget>& Screen);
	void HideScreen(const TSharedPtr<SWidget>& Screen);
	bool HasTheMouse() const;

	UFUNCTION()
	void DeviceChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId Device);
};
