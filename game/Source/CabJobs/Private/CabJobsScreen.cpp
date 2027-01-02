#include "CabJobsScreen.h"

#include "CabContent.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabWords.h"
#include "CabSignals.h"
#include "Engine/LocalPlayer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Back(0.01f, 0.015f, 0.025f, 0.72f);

	// The words are the signal, and the colour only helps
	const TCHAR* MoodWord(double Mood) { return Mood >= 80 ? TEXT("job.mood.high") : Mood >= 45 ? TEXT("job.mood.fine") : Mood > 20 ? TEXT("job.mood.low") : TEXT("job.mood.awful"); }
}

TSharedRef<SWidget> CabJobsScreen::Make(const UCabJobs* For)
{
	const TWeakObjectPtr<const UCabJobs> Weak(For);
	using FWhat = TFunction<FString(const UCabJobs&, const FCabContent&)>;
	auto Text = [Weak](int32 Size, FWhat What, float Wide = 0)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ShadowOffset(FVector2D(2, 2)).WrapTextAt(Wide)
			.Text_Lambda([Weak, What] { return Weak.IsValid() ? FText::FromString(What(*Weak, *FCabContent::Current())) : FText::GetEmpty(); });
	};
	// The same with pictures of buttons
	auto Words = [Weak](int32 Size, FWhat What, float Wide = 0)
	{
		return SNew(SCabWords).Size(Size).Wide(Wide).Text_Lambda([Weak, What] { return Weak.IsValid() ? FText::FromString(What(*Weak, *FCabContent::Current())) : FText::GetEmpty(); });
	};
	auto Plate = [Weak](TFunction<bool(const UCabJobs&)> When, const TSharedRef<SWidget>& Inside)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(Back).Padding(FMargin(18.f, 8.f))
			.Visibility_Lambda([Weak, When] { return Weak.IsValid() && When(*Weak) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Inside];
	};
	auto Aboard = [](const UCabJobs& Me) { return Me.Ride() && Me.Ride()->IsAboard() && (Me.Ride()->HasPassenger() || !Me.Ride()->Job().Cargo.IsEmpty()); };

	const TSharedRef<SWidget> Mood = Plate(Aboard, SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Text(17, [](const UCabJobs& Me, const FCabContent& Content)
		{
			const FCabItem* Fare = UCabJobs::FareItem(Me.Ride()->Job().Fare);
			return Fare ? Fare->Text(TEXT("name")) : Content.Text(TEXT("job.cargo")).Get(FString());
		})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f)
		[
			SNew(SBox).WidthOverride(230.f).HeightOverride(10.f)
			[
				SNew(SProgressBar).Percent_Lambda([Weak] { return TOptional<float>(Weak.IsValid() && Weak->Ride() ? Weak->Ride()->Mood() / 100 : 0); })
				.FillColorAndOpacity_Lambda([Weak]() -> FSlateColor
				{
					const double Is = Weak.IsValid() && Weak->Ride() ? Weak->Ride()->Mood() : 0;
					return Is >= 45 ? CabSignals::Good() : Is > 20 ? CabSignals::Fair() : CabSignals::Bad();
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[Text(15, [](const UCabJobs& Me, const FCabContent& Content)
		{
			const double Is = Me.Ride()->Mood();
			return Me.Ride()->HasPassenger() ? Content.Text(MoodWord(Is)).Get(FString()) : Content.Fill(Content.Text(TEXT("job.condition")).Get(FString()), { { TEXT("number"), FString::FromInt(FMath::RoundToInt(Is)) } });
		})]
		+ SVerticalBox::Slot().AutoHeight()[Text(15, [](const UCabJobs& Me, const FCabContent& Content)
		{
			const double Left = Me.Ride()->BatteryLeftS();
			return Left < 0 ? FString() : Left > 0 ? Content.Fill(Content.Text(TEXT("cargo.battery")).Get(FString()), { { TEXT("seconds"), FString::FromInt(FMath::CeilToInt(Left)) } }) : Content.Text(TEXT("cargo.battery_flat")).Get(FString());
		})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 8.f, 0.f, 0.f)
		[
			// How ordinary this cab looks
			SNew(SVerticalBox).Visibility_Lambda([Weak] { return Weak.IsValid() && Weak->Ride() && Weak->Ride()->HasCover() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			+ SVerticalBox::Slot().AutoHeight()[Text(17, [](const UCabJobs&, const FCabContent& Content) { return Content.Text(TEXT("cover.name")).Get(FString()); })]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 5.f)
			[
				SNew(SBox).WidthOverride(230.f).HeightOverride(10.f)
				[
					SNew(SProgressBar).Percent_Lambda([Weak] { return TOptional<float>(Weak.IsValid() && Weak->Ride() ? Weak->Ride()->Cover() : 0); })
					.FillColorAndOpacity_Lambda([Weak]() -> FSlateColor
					{
						const double Is = Weak.IsValid() && Weak->Ride() ? Weak->Ride()->Cover() : 0;
						return Is >= 0.5 ? CabSignals::Good() : Is > 0.25 ? CabSignals::Fair() : CabSignals::Bad();
					})
				]
			]
			+ SVerticalBox::Slot().AutoHeight()[Text(15, [](const UCabJobs& Me, const FCabContent& Content)
			{
				const TCHAR* Words[] = { TEXT("cover.good"), TEXT("cover.off"), TEXT("cover.fast"), TEXT("cover.gone"), TEXT("cover.chased") };
				return Me.Ride() ? Content.Text(Words[(int32)Me.Ride()->Slip()]).Get(FString()) : FString();
			})]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 6.f, 0.f, 0.f)[Text(17, [](const UCabJobs& Me, const FCabContent& Content)
		{
			const double Left = Me.TimeLeftS();
			if (Left < 0) { return FString(); }
			const int32 Whole = FMath::CeilToInt(Left);
			return Content.Fill(Content.Text(Left > 0 ? TEXT("job.time_left") : TEXT("job.time_over")).Get(FString()), { { TEXT("time"), FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60) } });
		})]);

	const TSharedRef<SWidget> Goal = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			Plate([](const UCabJobs& Me) { return Me.Ride() != nullptr; }, SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					// Beside each other, because what the GPS says comes right below
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Text(20, [](const UCabJobs& Me, const FCabContent&) { return Me.Goal(); })]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
					[
						SNew(SBox).Visibility_Lambda([Weak] { return Weak.IsValid() && !Weak->GoalFloor().IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
						[Text(17, [](const UCabJobs& Me, const FCabContent&) { return Me.GoalFloor(); })]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					// Fills while they get in or out
					SNew(SBox).WidthOverride(260.f).HeightOverride(12.f).Padding(FMargin(0.f, 4.f, 0.f, 0.f)).Visibility_Lambda([Weak] { return Weak.IsValid() && Weak->Ride() && Weak->Ride()->HoldShare() > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[
						SNew(SProgressBar).FillColorAndOpacity_Lambda([] { return FSlateColor(CabSignals::Good()); }).Percent_Lambda([Weak] { return TOptional<float>(Weak.IsValid() && Weak->Ride() ? Weak->Ride()->HoldShare() : 0); })
					]
				])
		];
	const TSharedRef<SWidget> Hints = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 6.f)
		[
			Plate([](const UCabJobs& Me) { return !Me.Notice().IsEmpty(); }, Text(20, [](const UCabJobs& Me, const FCabContent&) { return Me.Notice(); }))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			Plate([](const UCabJobs& Me) { return !Me.Prompt().IsEmpty(); }, Words(17, [](const UCabJobs& Me, const FCabContent&) { return Me.Prompt(); }))
		];

	const TSharedRef<SWidget> Offer = Plate([](const UCabJobs& Me) { return Me.Offer() != nullptr; }, SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Text(19, [](const UCabJobs& Me, const FCabContent& Content)
		{
			return Me.Offer() ? Content.Text(TEXT("job.title")).Get(FString()) + TEXT(": ") + Me.Offer()->Title : FString();
		})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[Words(15, [](const UCabJobs& Me, const FCabContent& Content)
		{
			// The same button opens the garage there, and that goes first
			return Me.GarageNear().IsEmpty() ? Me.PromptText(TEXT("job_offer")) : Content.Text(TEXT("job.after_garage")).Get(FString());
		}, 330.f)]);

	auto Part = [For](FName Id, const TSharedRef<SWidget>& Inside) { return ACabPlayerController::Part(For->GetOwner(), Id, Inside); };
	const TSharedRef<SOverlay> Whole = SNew(SOverlay).Visibility(EVisibility::HitTestInvisible);
	// Beside the small map, which has its own size. Above it where the card would reach the speed in the middle, as in half a picture
	auto CardAt = [Local = TWeakObjectPtr<const ULocalPlayer>(ACabPlayerController::LocalOf(For->GetOwner())), All = TWeakPtr<SWidget>(Whole)]
	{
		constexpr double Edge = 32, Gap = 34, MapWide = 254, MapHigh = 230, CardWide = 366, HalfSpeed = 270, Names = 118;
		const double Times = ACabPlayerController::MapTimes(Local.Get()), Beside = Edge + Gap + MapWide * Times;
		const double Wide = All.IsValid() ? All.Pin()->GetTickSpaceGeometry().GetLocalSize().X : 0;
		return Wide <= 0 || Beside + CardWide <= Wide / 2 - HalfSpeed ? FMargin(float(Beside), 0.f, 0.f, 60.f) : FMargin(float(Edge), 0.f, 0.f, float(Edge + MapHigh * Times + Names));
	};
	Whole->AddSlot()
	[
		SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(32.f, 64.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[Part("part_fare", Text(18, [](const UCabJobs& Me, const FCabContent& Content)
			{
				return Content.Fill(Content.Text(TEXT("common.marks")).Get(FString()), { { TEXT("count"), FText::AsNumber(Me.Marks()).ToString() } });
			}))]
			+ SVerticalBox::Slot().AutoHeight()[Part("part_fare", Mood)]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 14.f, 0.f, 0.f)[Part("part_goal", Goal)]
		// The GPS speaks between these two
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 128.f, 0.f, 0.f)[Hints]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(TAttribute<FMargin>::CreateLambda(CardAt))[Offer]
		// What they say
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 190.f, 0.f, 0.f)
		[
			Plate([](const UCabJobs& Me) { return !Me.Said().IsEmpty(); }, Text(20, [](const UCabJobs& Me, const FCabContent&) { return Me.Said(); }, 900.f))
		]
	];
	return Whole;
}
