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
	Lights = FMath::Max(1, FMath::RoundToInt32(N(TEXT("lights"), 40)));
	ShadeA = N(TEXT("shade"), 0.1);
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
	// Up to the fastest that this cab can go by itself, so that all of the lights have a use. In a faster fall they are all on
	const double Most = FMath::CeilToDouble(Flight->Numbers().BoostTopMs * Kmh / StepKmh) * StepKmh;
	const double Now = FMath::Max(FMath::Abs(S.Speed), FMath::Abs(S.Rise)) * Kmh;
	const double Dt = FMath::Clamp(Args.GetCurrentTime() - LastS, 0.0, 0.25);
	LastS = Args.GetCurrentTime();
	ShownKmh += (Now - ShownKmh) * (1 - FMath::Exp(-Dt / FMath::Max(0.001, FollowS)));
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	double Right = -1, Far = -1; // Where too fast and far too fast begin. Below zero outside a lane
	FLinearColor Colour(1.f, 1.f, 1.f, 0.95f);
	FString Limit;
	if (const TOptional<FCabSpeedSign>& Sign = Me->SpeedSign)
	{
		Right = Sign->NowMs * Kmh;
		Far = Right * Sign->NoticeX;
		const double Ms = FMath::Abs(S.Speed), MostMs = Sign->NowMs + 0.3; // Or it would flicker right at the limit
		Colour = Ms <= MostMs ? CabSignals::Good() : Ms <= MostMs * Sign->NoticeX ? CabSignals::Fair() : CabSignals::Bad();
		// Said in words too, so that colour is not the only sign
		Limit = Content->Fill(Content->Text(Sign->bCurve ? TEXT("flight.curve") : TEXT("flight.limit")).Get(FString()), { { TEXT("speed"), FString::FromInt(FMath::FloorToInt32(Sign->SignMs * Kmh / 10 + 0.01) * 10) } });
	}
	auto Lines = [&](int32 On, const TArray<FVector2D>& Points, const FLinearColor& In, float Thick)
	{
		FSlateDrawElement::MakeLines(Out, Layer + On, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, In, true, Thick);
	};
	auto Words = [&](const FString& Says, int32 Size, double Y, const FLinearColor& In)
	{
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Size);
		const FVector2D Wide(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Says, Font));
		const FVector2D At = Middle + FVector2D(0, Y) - Wide / 2;
		FSlateDrawElement::MakeText(Out, Layer + 5, Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(At + FVector2D(2, 2))), Says, Font, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.8f));
		FSlateDrawElement::MakeText(Out, Layer + 6, Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(At)), Says, Font, ESlateDrawEffect::None, In);
	};

	// A shade that is softer towards its edge, or the numbers would be lost before a bright roof
	static const FSlateRoundedBoxBrush Round(FLinearColor::White); // As round as it can be
	constexpr int32 Rings = 6;
	for (int32 i = 0; i < Rings; ++i)
	{
		const double R = Radius + Rim - i * 5;
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2D(2 * R, 2 * R), FSlateLayoutTransform(Middle - FVector2D(R, R))), &Round, ESlateDrawEffect::None, FLinearColor(0.f, 0.005f, 0.015f, ShadeA));
	}
	for (int32 i = 0; i < Lights; ++i)
	{
		const double Here = (i + 0.5) / Lights * Most, Turn = FMath::DegreesToRadians(-90 + SweepDeg * ((i + 0.5) / Lights - 0.5));
		const FVector2D To(FMath::Cos(Turn), FMath::Sin(Turn));
		const bool bLit = ShownKmh >= Here;
		const TArray<FVector2D> Mark = { Middle + To * (Radius - (bLit ? 20 : 12)), Middle + To * Radius };
		FLinearColor In = Right < 0 ? FLinearColor(1.f, 1.f, 1.f, 0.9f) : Here <= Right ? CabSignals::Good() : Here <= Far ? CabSignals::Fair() : CabSignals::Bad();
		Lines(1, Mark, FLinearColor(0.f, 0.f, 0.f, 0.45f), 7.f);
		if (bLit) { Lines(2, Mark, FLinearColor(In.R, In.G, In.B, 0.25f), 10.f); }
		In.A = bLit ? 1.f : 0.35f;
		Lines(3, Mark, In, 4.f);
	}
	Words(FString::FromInt(FMath::RoundToInt32(Now)), 48, -Radius * 0.12, Colour);
	Words(Content->Text(TEXT("flight.kmh")).Get(FString()), 13, Radius * 0.24, FLinearColor(1.f, 1.f, 1.f, 0.85f));
	Words(Limit, 16, Radius * 0.36 + Under * 0.4, Colour);
	return Layer + 7;
}
