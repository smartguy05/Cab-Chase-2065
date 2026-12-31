#include "CabSpeedometer.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "CabContent.h"
#include "CabPawn.h"
#include "CabSignals.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr double Kmh = 3.6, Rim = 9, Under = 26; // Under is the room for the limit
}

void SCabSpeedometer::Construct(const FArguments&, const ACabPawn* InCab)
{
	Cab = InCab;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	auto N = [&](const TCHAR* Name, double Or) { return Content->Tuning(FString(TEXT("speedometer.")) + Name).Get(Or); };
	Radius = N(TEXT("radius"), 100);
	SweepDeg = N(TEXT("sweep_deg"), 220);
	StepKmh = FMath::Max(1.0, N(TEXT("step_kmh"), 50));
	FollowS = N(TEXT("follow_s"), 0.1);
	SetCanTick(false);
	ForceVolatile(true);
}

FVector2D SCabSpeedometer::ComputeDesiredSize(float) const { return FVector2D(2 * (Radius + Rim), Radius + Rim + Radius * 0.36 + Under); }

int32 SCabSpeedometer::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	const ACabPawn* Me = Cab.Get();
	const FCabFlightModel* Flight = Me ? Me->Flight() : nullptr;
	if (!Flight) { return Layer; }
	const FCabFlightState& S = Flight->State;
	const FVector2D Middle(Geometry.GetLocalSize().X / 2, Radius + Rim);
	// Up to the fastest that this cab can go by itself, so the needle has a use for all of the dial. A fall may be faster, and then it stands at the end
	const double Most = FMath::CeilToDouble(Flight->Numbers().BoostTopMs * Kmh / StepKmh) * StepKmh;
	const double Now = FMath::Max(FMath::Abs(S.Speed), FMath::Abs(S.Rise)) * Kmh;
	const double Dt = FMath::Clamp(Args.GetCurrentTime() - LastS, 0.0, 0.25);
	LastS = Args.GetCurrentTime();
	NeedleKmh += (Now - NeedleKmh) * (1 - FMath::Exp(-Dt / FMath::Max(0.001, FollowS)));

	auto Way = [&](double At)
	{
		const double Turn = FMath::DegreesToRadians(-90 + SweepDeg * (FMath::Clamp(At / Most, 0.0, 1.0) - 0.5));
		return FVector2D(FMath::Cos(Turn), FMath::Sin(Turn));
	};
	auto Lines = [&](int32 On, const TArray<FVector2D>& Points, const FLinearColor& Colour, float Thick)
	{
		FSlateDrawElement::MakeLines(Out, On, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Colour, true, Thick);
	};
	auto Arc = [&](int32 On, double From, double To, double R, const FLinearColor& Colour, float Thick)
	{
		if (To <= From) { return; }
		TArray<FVector2D> Points;
		const int32 Many = FMath::Max(2, FMath::CeilToInt32((To - From) / Most * 60));
		for (int32 i = 0; i <= Many; ++i) { Points.Add(Middle + Way(FMath::Lerp(From, To, double(i) / Many)) * R); }
		Lines(On, Points, Colour, Thick);
	};
	auto Words = [&](int32 On, const FString& Says, int32 Size, double Y, const FLinearColor& Colour)
	{
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Size);
		const FVector2D Wide(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Says, Font));
		const FVector2D At(Middle.X - Wide.X / 2, Middle.Y + Y - Wide.Y / 2);
		FSlateDrawElement::MakeText(Out, On, Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(At + FVector2D(2, 2))), Says, Font, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.8f));
		FSlateDrawElement::MakeText(Out, On + 1, Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(At)), Says, Font, ESlateDrawEffect::None, Colour);
	};

	// Dark behind it, so that it can be read against windows and sky
	static const FSlateRoundedBoxBrush Disc(FLinearColor::White); // As round as it can be
	const FVector2D Whole(2 * (Radius + Rim), 2 * (Radius + Rim));
	FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Whole, FSlateLayoutTransform(Middle - Whole / 2)), &Disc, ESlateDrawEffect::None, FLinearColor(0.f, 0.005f, 0.015f, 0.5f));
	const TOptional<FCabSpeedSign>& Sign = Me->SpeedSign;
	FLinearColor Colour(1.f, 1.f, 1.f, 0.95f);
	Arc(Layer + 1, 0, Most, Radius, FLinearColor(1.f, 1.f, 1.f, 0.35f), 4.f);
	if (Sign)
	{
		const double Right = Sign->NowMs * Kmh, Far = Right * Sign->NoticeX, Ms = FMath::Abs(S.Speed), MostMs = Sign->NowMs + 0.3; // Or it would flicker right at the limit
		Arc(Layer + 2, 0, FMath::Min(Right, Most), Radius, CabSignals::Good(), 6.f);
		Arc(Layer + 2, Right, FMath::Min(Far, Most), Radius, CabSignals::Fair(), 6.f);
		Arc(Layer + 2, Far, Most, Radius, CabSignals::Bad(), 6.f);
		Colour = Ms <= MostMs ? CabSignals::Good() : Ms <= MostMs * Sign->NoticeX ? CabSignals::Fair() : CabSignals::Bad();
	}
	for (double At = 0; At <= Most + 0.1; At += StepKmh / 2)
	{
		const bool bWhole = FMath::IsNearlyZero(FMath::Fmod(At + 0.1, StepKmh) - 0.1, 0.01);
		Lines(Layer + 3, { Middle + Way(At) * (Radius - 5), Middle + Way(At) * (Radius - (bWhole ? 17 : 11)) }, FLinearColor(1.f, 1.f, 1.f, bWhole ? 0.9f : 0.5f), bWhole ? 3.f : 2.f);
	}
	const FVector2D To = Way(NeedleKmh);
	Lines(Layer + 4, { Middle + To * (Radius * 0.5), Middle + To * (Radius - 3) }, FLinearColor(0.f, 0.f, 0.f, 0.7f), 8.f);
	Lines(Layer + 5, { Middle + To * (Radius * 0.5), Middle + To * (Radius - 3) }, FLinearColor(1.f, 0.42f, 0.04f), 4.f);

	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Words(Layer + 6, FString::FromInt(FMath::RoundToInt32(Now)), 40, -Radius * 0.05, Colour);
	Words(Layer + 6, Content->Text(TEXT("flight.kmh")).Get(FString()), 13, Radius * 0.3, FLinearColor(1.f, 1.f, 1.f, 0.85f));
	// Said in words too, so that colour is not the only sign
	if (Sign)
	{
		Words(Layer + 6, Content->Fill(Content->Text(Sign->bCurve ? TEXT("flight.curve") : TEXT("flight.limit")).Get(FString()), { { TEXT("speed"), FString::FromInt(FMath::FloorToInt32(Sign->SignMs * Kmh / 10 + 0.01) * 10) } }), 16, Radius * 0.36 + Under * 0.55, Colour);
	}
	return Layer + 8;
}
