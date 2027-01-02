#include "CabFinds.h"
#include "CabDeadZones.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabLifts.h"
#include "CabCity.h"
#include "CabListScreen.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabWanted.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"

// What to teach a player now, and whether they have done it. docs/gameplay/screens.md, Prompts.

namespace
{
	// Shown only
	constexpr double GoesKmh = 60, TurnsDeg = 45, ClimbsM = 10, HeavyClimbsM = 30, FollowsM = 300, StaysS = 10, LowHealth = 50, IdleS = 120, CoolsBy = 5, NearCatM = 45, NearThingM = 130, WarnsS = 5;

	TArray<FString> Names(const FCabContent& Content, const FString& Path)
	{
		TArray<FString> Out;
		const TSharedPtr<FJsonValue> Its = Content.Value(TEXT("prompts"), Path);
		if (Its && Its->Type == EJson::Array) { for (const TSharedPtr<FJsonValue>& One : Its->AsArray()) { Out.Add(One->AsString()); } }
		return Out;
	}
}

// A prompt in this player's own buttons.
FString UCabJobs::PromptText(const FString& Id, bool bPictures) const
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const ACabPlayerController* Me = Player();
	const FCabItem* Found = Id.IsEmpty() ? nullptr : Content->Find(TEXT("prompts/prompts"), Id);
	UCabInputHost* Host = Me && Me->Cab() && Me->GetGameInstance() ? Me->GetGameInstance()->GetSubsystem<UCabInputHost>() : nullptr;
	if (!Found || !Host || !Host->IsReady() || !Me->GetLocalPlayer()) { return FString(); }
	FString Said = Found->Text(TEXT("text"));
	// controls.csv names the keys, and does not know that the mouse can fly
	const TCHAR* const With = Me->Cab()->MouseFlies() ? TEXT("with_mouse.") : Me->Cab()->LastDevice() == ECabDevice::Gamepad ? TEXT("with_gamepad.") : nullptr;
	if (const TSharedPtr<FJsonValue> Its = With ? Content->Value(TEXT("prompts"), With + Id) : nullptr) { Said = Its->AsString(); }
	// Whichever accessory it is about, and its button
	TMap<FString, FString> Names;
	if (const UCabWanted* Police = Wanted(); Police && Police->Gadgets().IsValidIndex(TaughtGadget))
	{
		Names.Add(TEXT("name"), Police->Gadgets()[TaughtGadget].Name);
		if (TaughtGadget == 1) { Said.ReplaceInline(TEXT("{accessory_1}"), TEXT("{accessory_2}")); }
	}
	return Content->Fill(CabPrompt::Fill(Said, Host->Controls(), Host->Choices().Player(Me->PlayerIndex()), Me->Cab()->LastDevice(), bPictures), Names);
}

void UCabJobs::Teach(double Seconds)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabFlightState& State = Cab()->Flight()->State;
	const double DeadSeenM = Content->Tuning(TEXT("dead_zones.seen_from_m")).Get(0);
	const UCabWanted* Police = Wanted();
	const FCabHeat* Heat = Police ? Police->Heat() : nullptr;
	const UCabNavigator* Nav = Navigator();
	const FCabGuide* Guide = Nav && !Nav->IsOff() ? Nav->Guide() : nullptr;
	const FCabPlayerInput* Hands = Player() ? Player()->Cab() : nullptr;
	if (!Hands || !Teacher.IsSet()) { return; }
	FTaught& T = Taught;
	TArray<FString>& Learned = Owns().Learned;
	TArray<FString> Due;
	auto Lesson = [&](const TCHAR* Id, bool bHelps, bool bDone)
	{
		if (bDone && !Learned.Contains(Id)) { Learned.Add(Id); UE_LOG(LogCabJobs, Log, TEXT("Learned %s"), Id); }
		if (bHelps && !bDone) { Due.Add(Id); }
	};
	// ---- What they have done so far
	const double Kmh = State.Velocity().Size() * 3.6;
	if (T.bStarted)
	{
		T.TurnedDeg += FMath::Abs(FMath::FindDeltaAngleDegrees(T.Nose, State.Nose));
		// A jump, as home after a tow, is no flying
		const double Went = FVector::Dist(T.Place, State.Place);
		if (Went < 20)
		{
			T.ClimbedM += FMath::Abs(State.Place.Z - T.Place.Z);
			if (Guide && Guide->HasTarget() && Guide->State() == ECabGuideState::OnRoute) { T.FollowedM += Went; }
		}
	}
	T.bStarted = true;
	T.Nose = State.Nose;
	T.Place = State.Place;
	T.LaneS = Nav && Nav->IsInLane() ? T.LaneS + Seconds : 0;
	T.IdleS = Now || Waiting ? 0 : T.IdleS + Seconds;
	const bool bHunted = Heat && Heat->IsHunted();
	const double Hot = Heat && !bHunted ? Heat->Heat() : 0;
	T.HotMost = Hot > 0 ? FMath::Max(T.HotMost, Hot) : 0;
	const double Health = Cab()->Damage() ? Cab()->Damage()->Health() : 100;
	const bool bMended = T.Health < LowHealth && Health > T.Health + 20;
	T.Health = Health;
	const bool bAsked = Heat && Heat->IsAskedToStop(), bWasAsked = T.bAsked;
	T.bAsked = bAsked;
	const bool bBoxed = Heat && Heat->Hunt() != ECabHunt::Caught && Heat->BoxedShare() > 0.05, bWasBoxed = T.bBoxed;
	T.bBoxed = bBoxed;
	const bool bSteam = Police && Police->HidingIn() == "steam_vent", bWasInSteam = T.bSteam;
	T.bSteam = bSteam;
	const bool bDead = State.bFalling, bWasDead = T.bDead;
	T.bDead = bDead;
	const double Mood = Now && Now->IsAboard() ? Now->Mood() : 100;
	const bool bLow = Mood < Numbers.MoodWarnAt, bWasLow = T.bLowMood;
	T.bLowMood = bLow;

	// ---- The police first: those cannot wait
	if (Heat)
	{
		Lesson(TEXT("police_check"), bAsked, bWasAsked && !bAsked);
		Lesson(TEXT("boxed_in"), bBoxed, bWasBoxed && !bBoxed && bHunted);
		int32 Handy = INDEX_NONE;
		for (int32 i = 0; i < Police->Gadgets().Num() && Handy == INDEX_NONE; ++i) { if (Police->IsHandy(Police->Gadgets()[i])) { Handy = i; } }
		if (Handy != INDEX_NONE) { TaughtGadget = Handy; }
		const bool bZapper = Handy != INDEX_NONE && Police->Gadgets()[Handy].Id == TEXT("bug_zapper");
		Lesson(TEXT("bug_zapper"), bHunted && bZapper, Police->HasUsed(TEXT("bug_zapper")));
		Lesson(TEXT("accessory"), Handy != INDEX_NONE && !bZapper, Police->HasUsedAny());
		Lesson(TEXT("assist"), CanAsk(), bHelped);
		Lesson(TEXT("made"), Heat->IsMade() && !bPainted, bPainted);
		Lesson(TEXT("break_sight"), Heat->Hunt() == ECabHunt::Pursuit, T.bPursued && Heat->Hunt() == ECabHunt::Search);
		Lesson(TEXT("hiding"), Heat->Hunt() == ECabHunt::Search, bHunted && Police->IsHidden());
		Lesson(TEXT("look_behind"), bHunted, Hands->Get("look_behind").bActive);
		Lesson(TEXT("going_dark"), Heat->Hunt() == ECabHunt::Search, Cab()->IsDark());
		Lesson(TEXT("heat"), Hot > 0, T.HotMost - Hot > CoolsBy);
		Lesson(TEXT("steam"), bSteam, bWasInSteam && !bSteam);
		T.bPursued = Heat->Hunt() == ECabHunt::Pursuit;
	}
	if (!bHunted)
	{
		const bool bHeavy = Cab()->Flight()->Load().IsHeavy();
		Lesson(TEXT("weight"), bHeavy, bHeavy && T.ClimbedM - HeavyFromM > HeavyClimbsM);
		Lesson(TEXT("dead_zones"), CabDeadZones::Near(State.Place, DeadSeenM) != nullptr, bWasDead && !bDead);
		const UCabCity* City = UCabCity::Of(this);
		Lesson(TEXT("freight_lifts"), City && City->Lifts() && City->Lifts()->Near(State.Place, Content->Tuning(TEXT("freight_lift.prompt_m")).Get(0)), bRodeLift);
		Lesson(TEXT("tuck"), Cab()->bGapAhead && State.Tuck < 0.1, State.Tuck > 0.8 && Kmh > GoesKmh);
		// The mark itself is gone in a second, so the words stay for a while after it
		T.WarnS = Nav && Nav->Warning().IsSet() ? WarnsS : T.WarnS - Seconds;
		if (Teacher->Showing() == TEXT("collision")) { T.ToldWarnS += Seconds; }
		Lesson(TEXT("collision"), T.WarnS > 0, T.ToldWarnS > WarnsS - 0.5);
		Lesson(TEXT("low_mood"), bLow, bWasLow && !bLow && Mood < 100);
		Lesson(TEXT("damage"), Health < LowHealth, bMended);
		Lesson(TEXT("headlights"), !Cab()->HasLightsOn() && !Cab()->IsDark(), T.bLightsOff && Cab()->HasLightsOn());
		T.bLightsOff = !Cab()->HasLightsOn() && !Cab()->IsDark();
		const FString Near = Finds ? Finds->NearestSet(State.Place, NearThingM, NearCatM, Owns().HiddenFound) : FString();
		Lesson(TEXT("cat"), Near == TEXT("cats"), Deeds.FoundIn(TEXT("cats"), Owns()) > 0);
		Lesson(TEXT("ordinary"), Hailing.IsSet() && !Now, bHailMet);
		Lesson(TEXT("hidden"), !Near.IsEmpty(), Owns().HiddenFound.Num() > 0);
		// ---- Then how to fly, one thing after another
		const FCabFlightNumbers& Its = Cab()->Flight()->Numbers();
		Lesson(TEXT("accelerate"), true, Kmh > GoesKmh);
		Lesson(TEXT("steer"), true, T.TurnedDeg > TurnsDeg);
		Lesson(TEXT("climb"), true, T.ClimbedM > ClimbsM);
		Lesson(TEXT("look"), true, Hands->LastDevice() == ECabDevice::Gamepad ? Hands->Get("look").Push.Size() > 0.3 : Hands->Get("free_look").bActive || !Hands->MouseFlies());
		Lesson(TEXT("gps"), Guide && Guide->HasTarget(), T.FollowedM > FollowsM);
		Lesson(TEXT("lanes"), Cab()->bInLane, T.LaneS > StaysS);
		Lesson(TEXT("boost"), State.BoostLeftS > Its.BoostSeconds * 0.5 && Kmh > GoesKmh, State.bBoosting);
		Lesson(TEXT("radio"), T.IdleS > IdleS / 2, Player()->CabEvents().ContainsByPredicate([](const FCabInputEvent& One) { return One.Action == "radio" && One.bStarted; }));
		Lesson(TEXT("job_board"), T.IdleS > IdleS, bMapOpened);
	}
	// Nothing new for somebody who hides and waits, and one thing at a time in that place
	const bool bHidesStill = Police && Police->IsHidden() && Kmh < 10 && Heat && bHunted;
	Teacher->Step(Seconds, Due, !Words.IsEmpty() || Queue.Num() > 0 || bHidesStill || Player()->IsInScreen() || ACabPlayerController::OptionOf(Cab(), "prompts") <= 0 || !Label().IsEmpty() || Cab()->Damage()->IsWrecked(), Learned);
}

// "How to fly", from the pause screen: every prompt that can be needed, to read again.
void UCabJobs::OpenHelp(int32 At)
{
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const TCHAR* const Pages[] = { TEXT("flying"), TEXT("more_flying"), TEXT("police"), TEXT("work") };
	FCabListPage Page;
	Page.Title = Content->Text(FString(TEXT("help.")) + Pages[At]).Get(FString());
	for (const FString& One : Names(*Content, FString(TEXT("how_to_fly.")) + Pages[At]))
	{
		const FString Said = PromptText(One);
		if (!Said.IsEmpty()) { Page.Lines.Add(Said); }
	}
	Page.Rows = { Content->Text(TEXT("progress.next_page")).Get(FString()), Content->Text(TEXT("common.back")).Get(FString()) };
	Player()->OpenList(Page, [this, At](int32 Row)
	{
		if (Row == 0) { OpenHelp((At + 1) % (int32)UE_ARRAY_COUNT(Pages)); return; }
		Player()->CloseList();
		Player()->OpenPauseScreen();
	});
}
