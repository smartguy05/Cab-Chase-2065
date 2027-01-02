#include "CabWantedScreen.h"
#include "CabSofter.h"

#include "CabContent.h"
#include "CabInputGame.h"
#include "CabEdge.h"
#include "CabWanted.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr double RingSize = 110;
	const FLinearColor Red(1.f, 0.12f, 0.1f), Blue(0.2f, 0.45f, 1.f), Dim(0.6f, 0.65f, 0.7f, 0.35f), Amber(1.f, 0.7f, 0.15f);

	void Arc(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, FVector2D Middle, double Radius, double From, double To, const FLinearColor& Colour, float Thick)
	{
		// Shares of a whole turn, from the top, as a clock goes
		TArray<FVector2D> Points;
		const int32 Pieces = FMath::Max(2, FMath::CeilToInt((To - From) * 48));
		for (int32 i = 0; i <= Pieces; ++i)
		{
			const double At = FMath::Lerp(From, To, (double)i / Pieces) * UE_DOUBLE_TWO_PI;
			Points.Add(Middle + FVector2D(FMath::Sin(At), -FMath::Cos(At)) * Radius);
		}
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Colour, true, Thick);
	}

	bool ShowsRing(const UCabWanted* Me) { return Me && Me->Heat() && (Me->Heat()->Heat() > 0 || Me->Heat()->Hunt() != ECabHunt::None || Me->Heat()->bTracksId); }

	class SCabHeatRing : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabHeatRing) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&, const UCabWanted* InFor) { For = InFor; SetCanTick(false); ForceVolatile(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(RingSize, RingSize); }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabWanted* Me = For.Get();
			if (!ShowsRing(Me)) { return Layer; }
			const FCabHeat& Heat = *Me->Heat();
			const FVector2D Middle(RingSize / 2, RingSize / 2);
			const double Radius = RingSize / 2 - 8;
			if (Heat.Hunt() == ECabHunt::Search)
			{
				Arc(Out, Layer, Geometry, Middle, Radius, 0, 1, Dim, 8.f);
				Arc(Out, Layer + 1, Geometry, Middle, Radius, 0, FMath::Clamp(Heat.SearchLeftS() / FMath::Max(0.1, Heat.SearchAllS()), 0.01, 1.0), Amber, 8.f);
				return Layer + 1;
			}
			const bool bChase = Heat.Hunt() == ECabHunt::Pursuit;
			const int32 Turn = FMath::FloorToInt(Args.GetCurrentTime() / CabSofter::Every(1.0 / 3));
			for (int32 i = 0; i < 6; ++i)
			{
				const double From = i / 6.0 + 0.012, To = (i + 1) / 6.0 - 0.012;
				const double Full = FMath::Clamp(Heat.Heat() / 100 * 6 - i, 0.0, 1.0);
				Arc(Out, Layer, Geometry, Middle, Radius, From, To, Dim, 8.f);
				if (Full > 0.02) { Arc(Out, Layer + 1, Geometry, Middle, Radius, From, FMath::Lerp(From, To, Full), bChase && (i + Turn) % 2 ? Blue : Red, 8.f); }
			}
			return Layer + 1;
		}
	private:
		TWeakObjectPtr<const UCabWanted> For;
	};

	// A blurred face that clears as they get surer. A plain head stands in for the passenger's portrait
	class SCabPoster : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabPoster) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&, const UCabWanted* InFor) { For = InFor; SetCanTick(false); ForceVolatile(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return For.IsValid() && For->Heat() && For->Heat()->bTracksId ? FVector2D(84, 100) : FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabWanted* Me = For.Get();
			if (!Me || !Me->Heat() || !Me->Heat()->bTracksId) { return Layer; }
			const double Sure = Me->Heat()->Id() / 100;
			auto Box = [&](FVector2D At, FVector2D Size, const FLinearColor& Colour)
			{
				FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, Colour);
			};
			Box({ 0, 0 }, { 84, 100 }, FLinearColor(0.75f, 0.68f, 0.5f, 0.9f));
			const int32 Copies = 5;
			for (int32 i = 0; i < Copies; ++i)
			{
				const double Off = (i - 2) * 9 * (1 - Sure);
				const FLinearColor Ink(0.05f, 0.04f, 0.04f, FMath::Lerp(0.2, 1.0 / Copies + 0.3, Sure));
				Box({ 27 + Off, 18 + Off * 0.4 }, { 30, 36 }, Ink);
				Box({ 14 + Off, 60 + Off * 0.4 }, { 56, 28 }, Ink);
			}
			const FLinearColor Edge = Me->Heat()->IsMade() ? Red : FLinearColor(0.1f, 0.08f, 0.05f);
			FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), TArray<FVector2D>{ { 1, 1 }, { 83, 1 }, { 83, 99 }, { 1, 99 }, { 1, 1 } }, ESlateDrawEffect::None, Edge, true, Me->Heat()->IsMade() ? 5.f : 2.f);
			return Layer + 1;
		}
	private:
		TWeakObjectPtr<const UCabWanted> For;
	};

	class SCabBoxedRing : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabBoxedRing) {}
		SLATE_END_ARGS()
		void Construct(const FArguments&, const UCabWanted* InFor) { For = InFor; SetCanTick(false); ForceVolatile(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabWanted* Me = For.Get();
			if (!Me || !Me->Heat()) { return Layer; }
			const FCabHeat& Heat = *Me->Heat();
			const bool bCheck = Heat.IsAskedToStop();
			const double Share = bCheck ? Heat.CheckShare() : Heat.BoxedShare();
			if (Share <= 0.01) { return Layer; }
			const FVector2D Size = Geometry.GetLocalSize(), Middle(Size.X / 2, Size.Y * 0.72);
			Arc(Out, Layer, Geometry, Middle, Size.Y * 0.24, 0, 1, Dim, 6.f);
			Arc(Out, Layer + 1, Geometry, Middle, Size.Y * 0.24, 0, Share, bCheck ? Amber : Red, 9.f);
			return Layer + 1;
		}
	private:
		TWeakObjectPtr<const UCabWanted> For;
	};
}

TSharedRef<SWidget> CabWantedScreen::Make(const UCabWanted* For)
{
	const TWeakObjectPtr<const UCabWanted> Weak(For);
	auto Text = [Weak](int32 Size, TFunction<FString(const UCabWanted&, const FCabContent&)> What)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ShadowOffset(FVector2D(2, 2)).Justification(ETextJustify::Center).Text_Lambda([Weak, What]
		{
			const UCabWanted* Me = Weak.Get();
			return Me && Me->Heat() ? FText::FromString(What(*Me, *FCabContent::Current())) : FText::GetEmpty();
		});
	};
	auto Level = [](const UCabWanted& Me, const FCabContent& Content)
	{
		const FCabHeat& Heat = *Me.Heat();
		static const TCHAR* const Words[] = { TEXT("flight.watched"), TEXT("flight.pursuit"), TEXT("flight.hunted"), TEXT("flight.locked_down"), TEXT("flight.everything") };
		// A chase after a refused check can begin below level 2
		const int32 Is = FMath::Max(Heat.Level(), Heat.Hunt() == ECabHunt::Pursuit ? 2 : 0);
		return Is > 0 && Heat.Hunt() != ECabHunt::Search ? Content.Text(Words[Is - 1]).Get(FString()) : FString();
	};
	auto State = [](const UCabWanted& Me, const FCabContent& Content)
	{
		const FCabHeat& Heat = *Me.Heat();
		const TCHAR* Id = nullptr;
		if (Heat.Hunt() == ECabHunt::Caught) { Id = TEXT("failed.busted"); }
		else if (Heat.BoxedShare() > 0.01) { Id = TEXT("flight.boxed_in"); }
		else if (Heat.IsAskedToStop()) { Id = Heat.CheckShare() > 0 ? TEXT("flight.checking") : Heat.CheckWaits() ? TEXT("flight.pull_over_later") : TEXT("flight.pull_over"); }
		else if (Me.IsHidden() && Heat.Hunt() == ECabHunt::Search) { Id = TEXT("flight.hidden"); }
		else if (Me.IsBlending() && Heat.IsHunted()) { Id = TEXT("flight.blending"); }
		else if (Heat.Hunt() == ECabHunt::Search) { Id = TEXT("flight.searching"); }
		return Id ? Content.Text(Id).Get(FString()) : FString();
	};
	// For each button: its name and what is left of it, and a bar that fills, or empties while it works. Brighter at the right moment
	const TSharedRef<SVerticalBox> Gadgets = SNew(SVerticalBox);
	for (int32 i = 0; i < 2; ++i)
	{
		auto It = [Weak, i]() -> const FCabGadget* { return Weak.IsValid() && Weak->Gadgets().IsValidIndex(i) ? &Weak->Gadgets()[i] : nullptr; };
		Gadgets->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 10.f, 0.f, 0.f)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ShadowOffset(FVector2D(1, 1))
			.ColorAndOpacity_Lambda([Weak, It]() -> FSlateColor { const FCabGadget* One = It(); return !One || !Weak->CanUse(*One) ? FLinearColor(0.6f, 0.65f, 0.7f) : Weak->IsHandy(*One) ? FLinearColor(0.4f, 1.f, 1.f) : FLinearColor::White; })
			.Text_Lambda([It]
			{
				const FCabGadget* One = It();
				return !One ? FText::GetEmpty() : FText::FromString(One->Uses > 0 ? FString::Printf(TEXT("%s \u00d7%d"), *One->Name, FMath::Max(0, One->Uses - One->Used)) : One->Name);
			})
		];
		Gadgets->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 4.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(150.f).HeightOverride(8.f)
			[
				SNew(SProgressBar).Visibility_Lambda([It] { return It() ? EVisibility::HitTestInvisible : EVisibility::Hidden; })
				.Percent_Lambda([Weak, It] { const FCabGadget* One = It(); const double Works = One ? Weak->WorkingShare(*One) : 0; return TOptional<float>(!One ? 0 : Works > 0 ? Works : One->Share()); })
				.FillColorAndOpacity_Lambda([Weak, It]() -> FSlateColor { const FCabGadget* One = It(); return One && Weak->WorkingShare(*One) > 0 ? Amber : One && Weak->CanUse(*One) ? FLinearColor(0.2f, 0.9f, 1.f) : FLinearColor(0.35f, 0.38f, 0.42f); })
			]
		];
	}
	// What is left of the bubble, if the cab has one
	auto Shield = [Weak]() -> const FCabDamageModel* { const FCabDamageModel* One = Weak.IsValid() && Weak->Cab() ? Weak->Cab()->Damage() : nullptr; return One && One->HasShield() ? One : nullptr; };
	Gadgets->InsertSlot(0).AutoHeight().HAlign(HAlign_Right)
	[
		SNew(SVerticalBox).Visibility_Lambda([Shield] { return Shield() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).ShadowOffset(FVector2D(1, 1))
			.ColorAndOpacity_Lambda([Shield]() -> FSlateColor { const FCabDamageModel* One = Shield(); return One && One->ShieldShare() > 0 ? FLinearColor::White : FLinearColor(0.6f, 0.65f, 0.7f); })
			.Text_Lambda([] { const FCabItem* One = FCabContent::Current()->Find(TEXT("accessories"), TEXT("bubble")); return One ? FText::FromString(One->Text(TEXT("name"))) : FText::GetEmpty(); })
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 4.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(150.f).HeightOverride(8.f)
			[
				SNew(SProgressBar).Percent_Lambda([Shield] { const FCabDamageModel* One = Shield(); return TOptional<float>(One ? One->ShieldShare() : 0); })
				.FillColorAndOpacity_Lambda([]() -> FSlateColor { return FLinearColor(0.2f, 0.9f, 1.f); })
			]
		]
	];
	// The edge of the city. docs/world/city.md
	auto Edge = [](const UCabWanted& Me, const FCabContent& Content)
	{
		const FCabFlightModel* Flight = Me.Cab() ? Me.Cab()->Flight() : nullptr;
		if (!Flight || (Me.Cab()->Damage() && Me.Cab()->Damage()->IsWrecked())) { return FString(); }
		const CabEdge::FNumbers& Its = CabEdge::Numbers();
		const double Out = CabEdge::OutM(Flight->State.Place), ToM = Its.FullM - Out;
		if (ToM <= 0) { return Content.Text(Out < Its.NoneM ? TEXT("edge.fading") : TEXT("edge.none")).Get(FString()); }
		// Only for somebody who is on the way out
		const double Inward = FMath::DegreesToRadians(CabEdge::Inward(Flight->State.Place));
		const FVector Goes = Flight->State.Velocity();
		if (ToM > Content.Tuning(TEXT("edge.tell_from_m")).Get(0) || Goes.X * FMath::Cos(Inward) + Goes.Y * FMath::Sin(Inward) > -2) { return FString(); }
		return Content.Fill(Content.Text(TEXT("edge.ahead")).Get(FString()), { { TEXT("metres"), FString::FromInt(FMath::CeilToInt(ToM / 10) * 10) } });
	};
	auto Part = [For](FName Id, const TSharedRef<SWidget>& Inside) { return ACabPlayerController::Part(For->GetOwner(), Id, Inside); };
	return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 290.f, 0.f, 0.f)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0.35f, 0.01f, 0.f, 0.8f)).Padding(FMargin(26.f, 10.f))
			.Visibility_Lambda([Weak, Edge] { return Weak.IsValid() && !Edge(*Weak, *FCabContent::Current()).IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[Text(30, Edge)]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 430.f, 32.f)[Part("part_gadgets", Gadgets)]
		+ SOverlay::Slot()[SNew(SCabBoxedRing, For)]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 244.f, 0.f, 0.f)[Text(26, State)]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(32.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				Part("part_heat", SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SCabHeatRing, For)]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Text(20, [](const UCabWanted& Me, const FCabContent&)
				{
					if (!ShowsRing(&Me)) { return FString(); }
					const FCabHeat& Heat = *Me.Heat();
					return FString::FromInt(Heat.Hunt() == ECabHunt::Search ? FMath::CeilToInt(Heat.SearchLeftS()) : FMath::RoundToInt(Heat.Heat()));
				})])
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Part("part_heat", Text(16, Level))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 12.f, 0.f, 0.f)[Part("part_poster", SNew(SCabPoster, For))]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Part("part_poster", Text(16, [](const UCabWanted& Me, const FCabContent& Content)
			{
				const FCabHeat& Heat = *Me.Heat();
				if (!Heat.bTracksId) { return FString(); }
				const FString Id = Content.Fill(Content.Text(TEXT("flight.id")).Get(FString()), { { TEXT("number"), FString::FromInt(FMath::RoundToInt(Heat.Id())) } });
				const TCHAR* More = Heat.IsMade() ? TEXT("flight.made") : Heat.Id() >= Heat.Tuned().FlaggedAt ? TEXT("flight.flagged") : nullptr;
				return More ? Id + TEXT("\n") + Content.Text(More).Get(FString()) : Id;
			}))]
		];
}
