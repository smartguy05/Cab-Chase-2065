#include "CabJobsScreen.h"

#include "CabContent.h"
#include "CabJobs.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Back(0.01f, 0.015f, 0.025f, 0.72f), Good(0.3f, 0.95f, 0.45f), Fair(1.f, 0.75f, 0.2f), Bad(1.f, 0.25f, 0.15f);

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
	auto Plate = [Weak](TFunction<bool(const UCabJobs&)> When, const TSharedRef<SWidget>& Inside)
	{
		return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(Back).Padding(FMargin(18.f, 8.f))
			.Visibility_Lambda([Weak, When] { return Weak.IsValid() && When(*Weak) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[Inside];
	};
	auto Aboard = [](const UCabJobs& Me) { return Me.Ride() && Me.Ride()->IsAboard() && (Me.Ride()->HasPassenger() || !Me.Ride()->Job().Cargo.IsEmpty()); };

	const TSharedRef<SWidget> Mood = Plate(Aboard, SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Text(17, [](const UCabJobs& Me, const FCabContent& Content)
		{
			const FCabJob& Job = Me.Ride()->Job();
			const FCabItem* Fare = Content.Find(TEXT("fares/fares"), Job.Fare);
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
					return Is >= 45 ? Good : Is > 20 ? Fair : Bad;
				})
			]
		]
		+ SVerticalBox::Slot().AutoHeight()[Text(15, [](const UCabJobs& Me, const FCabContent& Content)
		{
			const double Is = Me.Ride()->Mood();
			return Me.Ride()->HasPassenger() ? Content.Text(MoodWord(Is)).Get(FString()) : Content.Fill(Content.Text(TEXT("job.condition")).Get(FString()), { { TEXT("number"), FString::FromInt(FMath::RoundToInt(Is)) } });
		})]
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
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Text(20, [](const UCabJobs& Me, const FCabContent&) { return Me.Goal(); })]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					// Fills while they get in or out
					SNew(SBox).WidthOverride(260.f).HeightOverride(12.f).Padding(FMargin(0.f, 4.f, 0.f, 0.f)).Visibility_Lambda([Weak] { return Weak.IsValid() && Weak->Ride() && Weak->Ride()->HoldShare() > 0 ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[
						SNew(SProgressBar).FillColorAndOpacity(Good).Percent_Lambda([Weak] { return TOptional<float>(Weak.IsValid() && Weak->Ride() ? Weak->Ride()->HoldShare() : 0); })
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
			Plate([](const UCabJobs& Me) { return (!Me.Offer() || !Me.GarageNear().IsEmpty()) && !Me.Prompt().IsEmpty(); }, Text(17, [](const UCabJobs& Me, const FCabContent&) { return Me.Prompt(); }))
		];

	const TSharedRef<SWidget> Offer = Plate([](const UCabJobs& Me) { return Me.Offer() != nullptr; }, SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Text(19, [](const UCabJobs& Me, const FCabContent& Content)
		{
			return Me.Offer() ? Content.Text(TEXT("job.title")).Get(FString()) + TEXT(": ") + Me.Offer()->Title : FString();
		})]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)[Text(15, [](const UCabJobs& Me, const FCabContent& Content)
		{
			// The same button opens the garage there, and that goes first
			return Me.GarageNear().IsEmpty() ? Me.Prompt() : Content.Text(TEXT("job.after_garage")).Get(FString());
		}, 330.f)]);

	return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(32.f, 64.f, 0.f, 0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[Text(18, [](const UCabJobs& Me, const FCabContent& Content)
			{
				return Content.Fill(Content.Text(TEXT("common.marks")).Get(FString()), { { TEXT("count"), FText::AsNumber(Me.Marks()).ToString() } });
			})]
			+ SVerticalBox::Slot().AutoHeight()[Mood]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 14.f, 0.f, 0.f)[Goal]
		// The GPS speaks between these two
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 128.f, 0.f, 0.f)[Hints]
		// Beside the mini-map, and what they say across the bottom of the picture
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(320.f, 0.f, 0.f, 60.f)[Offer]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 190.f, 0.f, 0.f)
		[
			Plate([](const UCabJobs& Me) { return !Me.Said().IsEmpty(); }, Text(20, [](const UCabJobs& Me, const FCabContent&) { return Me.Said(); }, 900.f))
		];
}
