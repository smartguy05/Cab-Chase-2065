// The title screen and the three save slots. docs/gameplay/screens.md, Title.
#include "CabTitleScreen.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CabCity.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabPawn.h"
#include "CabSaves.h"
#include "CabUnits.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	FString Word(const TCHAR* Id, const TMap<FString, FString>& Values = {})
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		return Content->Fill(Content->Text(Id).Get(FString()), Values);
	}
	double N(const TCHAR* Name) { return FCabContent::Current()->Tuning(FString(TEXT("title.")) + Name).Get(0); }
}

void SCabTitleScreen::Open(const FCabTitlePage& InPage)
{
	Page = InPage;
	Menu = MakeShared<FCabListMenu>(Page.Rows.Num(), Page.Focus);
	const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Chosen(0.95f, 0.65f, 0.1f, 1.f), Dark(0.01f, 0.01f, 0.01f, 1.f);
	auto Words = [](const FString& Text, int32 Size, const FLinearColor& Colour)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ColorAndOpacity(Colour).AutoWrapText(true).ShadowOffset(FVector2D(2, 2)).ShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.7f)).Text(FText::FromString(Text));
	};
	const TSharedRef<SVerticalBox> List = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 40.f)[Words(Word(TEXT("title.game")), 60, Chosen)];
	if (!Page.Note.IsEmpty()) { List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)[Words(Page.Note, 20, FLinearColor::White)]; }
	const TWeakPtr<SCabTitleScreen> Weak = SharedThis(this);
	for (int32 i = 0; i < Page.Rows.Num(); ++i)
	{
		const TSharedRef<FCabListMenu> Mine = Menu.ToSharedRef();
		const TSharedRef<SVerticalBox> Inside = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 22)).Text(FText::FromString(Page.Rows[i].Text))
				.ColorAndOpacity_Lambda([Mine, i, Dark] { return FSlateColor(Mine->Focus() == i ? Dark : FLinearColor::White); })
			];
		if (!Page.Rows[i].Small.IsEmpty())
		{
			Inside->AddSlot().AutoHeight()
			[
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 14)).Text(FText::FromString(Page.Rows[i].Small))
				.ColorAndOpacity_Lambda([Mine, i, Dark] { return FSlateColor(Mine->Focus() == i ? Dark : FLinearColor(0.62f, 0.7f, 0.8f)); })
			];
		}
		List->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			// It never takes the focus, because this widget must keep it
			SNew(SButton).IsFocusable(false).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(0.f)
			.OnClicked_Lambda([Weak, i]
			{
				if (const TSharedPtr<SCabTitleScreen> Self = Weak.Pin())
				{
					Self->Menu->Click(i);
					Self->After();
				}
				return FReply::Handled();
			})
			[
				SNew(SBorder).BorderImage(White).Padding(FMargin(20.f, 10.f))
				.BorderBackgroundColor_Lambda([Mine, i, Chosen] { return Mine->Focus() == i ? Chosen : FLinearColor(0.02f, 0.03f, 0.05f, 0.8f); })[Inside]
			]
		];
	}
	ChildSlot[SNew(SBox).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(90.f, 0.f))[SNew(SBox).WidthOverride(700.f)[List]]];
}

void SCabTitleScreen::After()
{
	const TSharedRef<SWidget> Keep = AsShared();
	const TOptional<int32> Row = Menu ? Menu->Choice() : TOptional<int32>();
	if (!Row) { return; }
	// What is done may open another page over this one
	const TFunction<void()> Do = *Row == FCabListMenu::Back ? Page.Back : Page.Rows[*Row].Do;
	Menu = MakeShared<FCabListMenu>(Page.Rows.Num());
	Open(FCabTitlePage(Page));
	if (Do) { Do(); }
}

FReply SCabTitleScreen::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	if (Menu && Page.Rows.Num()) { Menu->Down(Event.GetKey(), Event.IsRepeat()); }
	return FReply::Handled();
}

FReply SCabTitleScreen::OnKeyUp(const FGeometry&, const FKeyEvent& Event)
{
	if (!Page.Rows.Num()) { return FReply::Handled(); } // Nothing to choose while it waits
	if (Menu) { Menu->Up(Event.GetKey()); }
	After();
	return FReply::Handled();
}

// ---- What it does

void UCabJobs::StayAtTitle(double Seconds)
{
	ACabPlayerController* Me = Player();
	if (!Me || !Me->PlayerCameraManager) { return; }
	TitleS += Seconds;
	if (!TitleView)
	{
		// The city goes on behind it, seen from above the street where the game begins. The cab waits there unseen, so that the city is loaded around it
		TitleHeading = Cab()->Flight()->State.Nose;
		TitlePlace = Cab()->Flight()->State.Place + FVector(0, 0, N(TEXT("up_m")));
		TitleView = GetWorld()->SpawnActor<ACameraActor>();
		TitleView->GetCameraComponent()->SetConstraintAspectRatio(false);
		TitleView->GetCameraComponent()->SetFieldOfView(N(TEXT("view_deg")));
		Cab()->SetActorHiddenInGame(true);
		Cab()->SetActorEnableCollision(false);
		Me->SetViewTarget(TitleView);
		Me->PlayerCameraManager->SetManualCameraFade(1, FLinearColor::Black, false);
	}
	Cab()->PutAt(TitlePlace, TitleHeading);
	const double Turn = TitleHeading + N(TEXT("pan_deg")) * FMath::Sin(2 * UE_DOUBLE_PI * TitleS / FMath::Max(1.0, N(TEXT("pan_s"))));
	TitleView->SetActorLocationAndRotation(CabUnits::ToUnreal(TitlePlace), FRotator(-N(TEXT("down_deg")), -Turn, 0)); // Unreal's Y points south
	if (!bPrepared)
	{
		// The first time that a version runs on a computer, the picture would stutter for some seconds
		CalmS = UCabCity::PicturesLeft() ? 0 : CalmS + Seconds;
		// About two seconds after the start, Unreal's physics stands still once for half a second. Better here than when somebody flies.
		// Where the computer is so quick that nobody would see it, the wait ends by itself
		bStoodStill |= TitleS > N(TEXT("still_from_s")) && FApp::GetDeltaTime() > N(TEXT("still_s"));
		bPrepared = (CalmS >= N(TEXT("calm_s")) && (bStoodStill || TitleS > N(TEXT("still_most_s")))) || TitleS > N(TEXT("prepare_most_s"));
		if (bPrepared)
		{
			UE_LOG(LogCabJobs, Display, TEXT("The title is ready after %.1f s, with %d pictures left"), TitleS, UCabCity::PicturesLeft());
			Me->PlayerCameraManager->StartCameraFade(1, 0, N(TEXT("fade_s")), FLinearColor::Black);
			if (Title.IsValid()) { TitleMain(); }
		}
		else if (Title.IsValid() && TitleS >= N(TEXT("prepare_says_s")) && TitleS - Seconds < N(TEXT("prepare_says_s"))) { TitleMain(); }
	}
	if (!Me->IsInScreen()) { OpenTitle(); }
}

void UCabJobs::OpenTitle()
{
	const TSharedRef<SCabTitleScreen> Screen = SNew(SCabTitleScreen);
	Title = Screen;
	TitleMain();
	Player()->OpenOwn(Screen, FSimpleDelegate::CreateWeakLambda(this, [this] { if (const TSharedPtr<SCabTitleScreen> Its = Title.Pin()) { Its->LetGo(); } }), false);
}

namespace
{
	FString SlotName(int32 Slot) { return Word(TEXT("title.slot"), { { TEXT("number"), FString::FromInt(Slot) } }); }
	FString SlotSays(const FCabSaveSlot& Is)
	{
		if (Is.State == FCabSaveFile::EFound::Nothing) { return Word(TEXT("title.slot_empty")); }
		if (Is.State == FCabSaveFile::EFound::TooNew) { return Word(TEXT("title.slot_new")); }
		if (!Is.IsGood()) { return Word(TEXT("title.slot_bad")); }
		return Word(TEXT("title.slot_free"), { { TEXT("rank"), FString::FromInt(Is.Rank) }, { TEXT("count"), FString::FromInt(Is.JobsDone) }, { TEXT("hours"), FString::Printf(TEXT("%.1f"), Is.PlayedS / 3600) } });
	}
}

void UCabJobs::TitleMain()
{
	const TSharedPtr<SCabTitleScreen> Screen = Title.Pin();
	const UCabSaves* Saves = UCabSaves::Of(this);
	if (!Screen || !Saves) { return; }
	FCabTitlePage Page;
	if (!bPrepared)
	{
		if (TitleS >= N(TEXT("prepare_says_s"))) { Page.Note = Word(TEXT("title.preparing")); } // Most of the time it is done before that
		Screen->Open(Page);
		return;
	}
	// Before anything else, once for each computer. Whichever they choose is kept, and that is how it is known
	UCabInputHost* Host = Player()->GetGameInstance()->GetSubsystem<UCabInputHost>();
	if (Host && !Host->OptionSet(FCabControlSettings::Shared, "flashing"))
	{
		Page.Note = Word(TEXT("title.flashing"));
		for (const double Softer : { 1.0, 0.0 })
		{
			Page.Rows.Add({ Word(Softer > 0 ? TEXT("title.soften") : TEXT("title.as_is")), {}, [this, Host, Softer]
			{
				Host->SetOption(FCabControlSettings::Shared, "flashing", Softer);
				TitleMain();
			} });
		}
		Screen->Open(Page);
		return;
	}
	const int32 Newest = Saves->Newest();
	if (Newest > 0)
	{
		Page.Rows.Add({ Word(TEXT("title.continue")), SlotName(Newest) + TEXT(": ") + SlotSays(Saves->Look(Newest)), [this, Newest] { Begin(Newest, false); } });
	}
	Page.Rows.Add({ Word(TEXT("title.new")), {}, [this] { TitleSlots(true); } });
	if (Newest > 0) { Page.Rows.Add({ Word(TEXT("title.load")), {}, [this] { TitleSlots(false); } }); }
	Page.Rows.Add({ Word(TEXT("title.settings")), {}, [this]
	{
		// The title comes back by itself once that screen is shut
		Player()->CloseOwn();
		Player()->OpenSettings(nullptr);
	} });
	Page.Rows.Add({ Word(TEXT("title.quit")), {}, [this] { UKismetSystemLibrary::QuitGame(this, Player(), EQuitPreference::Quit, false); } });
	Screen->Open(Page);
}

void UCabJobs::TitleSlots(bool bNew)
{
	const TSharedPtr<SCabTitleScreen> Screen = Title.Pin();
	const UCabSaves* Saves = UCabSaves::Of(this);
	if (!Screen || !Saves) { return; }
	FCabTitlePage Page;
	Page.Note = Word(bNew ? TEXT("title.which_new") : TEXT("title.which_load"));
	Page.Back = [this] { TitleMain(); };
	for (int32 Slot = 1; Slot <= UCabSaves::Slots; ++Slot)
	{
		const FCabSaveSlot Is = Saves->Look(Slot);
		// A save from a newer version of the game is left alone
		if (!bNew && !Is.IsGood()) { continue; }
		if (bNew && Is.State == FCabSaveFile::EFound::TooNew) { continue; }
		Page.Rows.Add({ SlotName(Slot), SlotSays(Is), [this, Slot, bNew, bTaken = Is.State != FCabSaveFile::EFound::Nothing]
		{
			if (!bNew) { Begin(Slot, false); return; }
			if (!bTaken) { TitleHowHard(Slot); return; }
			const TSharedPtr<SCabTitleScreen> Its = Title.Pin();
			FCabTitlePage Ask;
			Ask.Note = Word(TEXT("title.overwrite"));
			Ask.Back = [this] { TitleSlots(true); };
			Ask.Rows.Add({ Word(TEXT("title.overwrite_no")), {}, [this] { TitleSlots(true); } });
			Ask.Rows.Add({ Word(TEXT("title.overwrite_yes")), {}, [this, Slot] { TitleHowHard(Slot); } });
			if (Its) { Its->Open(Ask); }
		} });
	}
	Page.Rows.Add({ Word(TEXT("title.back")), {}, Page.Back });
	Screen->Open(Page);
}

// The last thing before a new game. It is this player's own setting, so it can be changed at any time.
void UCabJobs::TitleHowHard(int32 Slot)
{
	const TSharedPtr<SCabTitleScreen> Screen = Title.Pin();
	UCabInputHost* Host = Player()->GetGameInstance()->GetSubsystem<UCabInputHost>();
	const FCabOption* Hard = Host ? Host->OptionList().Find("difficulty") : nullptr;
	if (!Screen || !Hard) { Begin(Slot, true); return; }
	const int32 Me = Player()->PlayerIndex();
	FCabTitlePage Page;
	Page.Note = Word(TEXT("new.difficulty")) + TEXT(" ") + Word(TEXT("difficulty.note"));
	Page.Back = [this] { TitleSlots(true); };
	for (const double Value : Hard->Values)
	{
		if (Value == Host->Option(Me, "difficulty")) { Page.Focus = Page.Rows.Num(); }
		Page.Rows.Add({ Hard->Says(Value), Hard->Tells(Value), [this, Host, Me, Slot, Value]
		{
			Host->SetOption(Me, "difficulty", Value);
			Begin(Slot, true);
		} });
	}
	Page.Rows.Add({ Word(TEXT("title.back")), {}, Page.Back });
	Screen->Open(Page);
}

void UCabJobs::Begin(int32 Slot, bool bNew)
{
	UCabSaves::Of(this)->Use(Slot, bNew);
	bAtTitle = false;
	Player()->CloseOwn();
	Cab()->SetActorHiddenInGame(false);
	Cab()->SetActorEnableCollision(true);
	Arrive();
	OnBegin.Broadcast(Cab()); // Puts the cab where it starts
	Player()->SetViewTarget(Cab());
	Player()->PlayerCameraManager->StartCameraFade(1, 0, N(TEXT("fade_s")), FLinearColor::Black);
	if (TitleView) { TitleView->Destroy(); }
	TitleView = nullptr;
}
