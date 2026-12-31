#include "CabWords.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FLinearColor Dark(0.012f, 0.016f, 0.022f, 1.f), Edge(0.8f, 0.85f, 0.9f, 1.f), Lit(1.f, 0.75f, 0.1f, 1.f);
	constexpr float HighPerPoint = 1.9f; // Of a picture, for each point of the letters

	// A stick or a D-pad, and which way to push it
	class SCabPad : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabPad) : _High(30), _Points(12), _Way(FVector2D::ZeroVector), _bStick(false) {}
			SLATE_ARGUMENT(float, High)
			SLATE_ARGUMENT(int32, Points)
			SLATE_ARGUMENT(FVector2D, Way) // Right and down are positive, as on the screen
			SLATE_ARGUMENT(bool, bStick)
			SLATE_ARGUMENT(FString, Letter)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			High = Args._High;
			Points = Args._Points;
			Way = Args._Way;
			bStick = Args._bStick;
			Letter = Args._Letter;
			Round = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White); // As round as its half height
			SetCanTick(false);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(bStick && !Way.IsZero() ? High * 1.35 : High, High); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool) const override
		{
			const FVector2D Middle = FVector2D(Geometry.GetLocalSize()) / 2;
			auto Box = [&](const FVector2D& At, const FVector2D& Its, const FLinearColor& Colour, const FSlateBrush* With)
			{
				FSlateDrawElement::MakeBox(Out, Layer++, Geometry.ToPaintGeometry(Its, FSlateLayoutTransform(At - Its / 2)), With, ESlateDrawEffect::None, Colour * Style.GetColorAndOpacityTint());
			};
			const FSlateBrush* Plain = FCoreStyle::Get().GetBrush("WhiteBrush");
			if (bStick)
			{
				const FVector2D All(High, High);
				Box(Middle, All, Edge, Round.Get());
				Box(Middle, All - FVector2D(3, 3), Dark, Round.Get());
				const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Points);
				const FVector2D Needs(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Letter, Font));
				FSlateDrawElement::MakeText(Out, Layer++, Geometry.ToPaintGeometry(Needs, FSlateLayoutTransform(Middle - Needs / 2)), Letter, Font, ESlateDrawEffect::None, FLinearColor::White * Style.GetColorAndOpacityTint());
				if (!Way.IsZero()) { Box(Middle + Way * High * 0.5, All * 0.4, Lit, Round.Get()); }
			}
			else
			{
				const double Long = High * 0.9, Thick = High * 0.32;
				// Lighter than a ring's inside, or the arms would be lost on a dark plate
				const FLinearColor Cross(0.09f, 0.11f, 0.14f, 1.f);
				for (const double Grown : { 3.0, 0.0 })
				{
					Box(Middle, FVector2D(Long, Thick) + Grown, Grown > 0 ? Edge : Cross, Plain);
					Box(Middle, FVector2D(Thick, Long) + Grown, Grown > 0 ? Edge : Cross, Plain);
				}
				Box(Middle, FVector2D(Long, Thick), Cross, Plain);
				const double Arm = (Long - Thick) / 2;
				Box(Middle + Way * (Thick + Arm) / 2, FVector2D(Way.X != 0 ? Arm : Thick, Way.X != 0 ? Thick : Arm), Lit, Plain);
			}
			return Layer;
		}

	private:
		float High = 30;
		int32 Points = 12;
		FVector2D Way = FVector2D::ZeroVector;
		bool bStick = false;
		FString Letter;
		TSharedPtr<FSlateRoundedBoxBrush> Round;
	};
}

TSharedRef<SWidget> SCabWords::Picture(const FString& Id, const FString& Name, int32 Size)
{
	const float High = Size * HighPerPoint;
	const FString Pad = TEXT("Gamepad_");
	if (Id.StartsWith(Pad))
	{
		const FString Its = Id.RightChop(Pad.Len());
		const TPair<const TCHAR*, FVector2D> Arms[] = { { TEXT("DPad_Up"), FVector2D(0, -1) }, { TEXT("DPad_Down"), FVector2D(0, 1) }, { TEXT("DPad_Left"), FVector2D(-1, 0) }, { TEXT("DPad_Right"), FVector2D(1, 0) } };
		for (const auto& [Arm, Way] : Arms) { if (Its == Arm) { return SNew(SCabPad).High(High).Way(Way); } }
		// Which stick is what the letter says. A button of the shoulders and triggers has its own name
		for (const TCHAR* Stick : { TEXT("Left"), TEXT("Right") })
		{
			const TPair<const TCHAR*, FVector2D> Ways[] = { { TEXT("Thumbstick"), FVector2D(0, 0) }, { TEXT("X_less"), FVector2D(-1, 0) }, { TEXT("X_more"), FVector2D(1, 0) }, { TEXT("Y_less"), FVector2D(0, 1) }, { TEXT("Y_more"), FVector2D(0, -1) } };
			for (const auto& [End, Way] : Ways) { if (Its == FString(Stick) + End) { return SNew(SCabPad).High(High).Points(FMath::RoundToInt32(Size * 0.8)).bStick(true).Way(Way).Letter(FString(Stick).Left(1)); } }
		}
	}
	const bool bRound = Id.StartsWith(TEXT("Gamepad_FaceButton_"));
	// A border only points at its brush, so it is kept as long as the game runs. There are few sizes
	static TMap<TPair<int32, bool>, TSharedPtr<FSlateRoundedBoxBrush>> Brushes;
	TSharedPtr<FSlateRoundedBoxBrush>& Brush = Brushes.FindOrAdd({ Size, bRound });
	if (!Brush) { Brush = MakeShared<FSlateRoundedBoxBrush>(Dark, bRound ? High / 2 : Size * 0.35f, Edge, 1.6f); }
	return SNew(SBox).HeightOverride(High).MinDesiredWidth(High)
	[
		SNew(SBorder).BorderImage(Brush.Get()).Padding(FMargin(bRound ? 0.f : Size * 0.45f, 0.f)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", FMath::RoundToInt32(Size * (bRound ? 0.95 : 0.82)))).Text(FText::FromString(Name)).ColorAndOpacity(FLinearColor::White)
		]
	];
}

void SCabWords::Construct(const FArguments& Args)
{
	const int32 Size = Args._Size;
	FTextBlockStyle Style = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");
	Style.SetFont(FCoreStyle::GetDefaultFontStyle("Bold", Size)).SetShadowOffset(FVector2D(2, 2)).SetShadowColorAndOpacity(FLinearColor(0, 0, 0, 1)).SetColorAndOpacity(Args._Colour.Get(FLinearColor::White));
	const FSlateFontInfo Font = Style.Font;
	auto Key = [Size, Font](const FTextRunInfo& Run, const ISlateStyle*)
	{
		// In the middle of the height of the letters
		const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		const double Under = (Size * HighPerPoint - Measure->GetMaxCharacterHeight(Font)) / 2 - Measure->GetBaseline(Font);
		return FSlateWidgetRun::FWidgetRunInfo(SNew(SBox).Padding(FMargin(Size * 0.15f, 0.f))[Picture(Run.MetaData.FindRef(TEXT("id")), Run.Content.ToString(), Size)], int16(-FMath::RoundToInt32(Under)));
	};
	ChildSlot
	[
		SNew(SRichTextBlock).Text(Args._Text).TextStyle(&Style).WrapTextAt(FMath::Max(0.f, Args._Wide)).AutoWrapText(Args._Wide < 0)
		+ SRichTextBlock::WidgetDecorator(TEXT("key"), FWidgetDecorator::FCreateWidget::CreateLambda(Key))
	];
}
