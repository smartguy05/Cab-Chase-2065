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

// What every style draws with, and what it has to show
struct SCabSpeedometer::FPen
{
	const FGeometry& Geometry;
	FSlateWindowElementList& Out;
	int32 Layer = 0;
	FVector2D Middle; // Of the round ones
	double Most = 0, Now = 0, Needle = 0;
	double Right = -1, Far = -1; // Where too fast and far too fast begin. Below zero outside a lane
	FLinearColor Colour;
	FString Unit, Limit;

	void Lines(int32 On, const TArray<FVector2D>& Points, const FLinearColor& In, float Thick) const
	{
		FSlateDrawElement::MakeLines(Out, Layer + On, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, In, true, Thick);
	}
	void Words(int32 On, const FString& Says, int32 Size, const FVector2D& At, const FLinearColor& In) const
	{
		const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", Size);
		const FVector2D Wide(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Says, Font));
		const FVector2D Corner = At - Wide / 2;
		FSlateDrawElement::MakeText(Out, Layer + On, Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(Corner + FVector2D(2, 2))), Says, Font, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.8f));
		FSlateDrawElement::MakeText(Out, Layer + On + 1, Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(Corner)), Says, Font, ESlateDrawEffect::None, In);
	}
	void Box(int32 On, const FVector2D& Corner, const FVector2D& Size, const FSlateBrush& Brush, const FLinearColor& In) const
	{
		FSlateDrawElement::MakeBox(Out, Layer + On, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Corner)), &Brush, ESlateDrawEffect::None, In);
	}
	FLinearColor At(double Speed) const
	{
		return Right < 0 ? FLinearColor(1.f, 1.f, 1.f, 0.9f) : Speed <= Right ? CabSignals::Good() : Speed <= Far ? CabSignals::Fair() : CabSignals::Bad();
	}
	FVector2D Way(double Speed, double Sweep) const
	{
		const double Turn = FMath::DegreesToRadians(-90 + Sweep * (FMath::Clamp(Speed / Most, 0.0, 1.0) - 0.5));
		return FVector2D(FMath::Cos(Turn), FMath::Sin(Turn));
	}
};

int32 SCabSpeedometer::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	const ACabPawn* Me = Cab.Get();
	const FCabFlightModel* Flight = Me ? Me->Flight() : nullptr;
	if (!Flight) { return Layer; }
	const FCabFlightState& S = Flight->State;
	FPen Pen{ Geometry, Out, Layer, FVector2D(Geometry.GetLocalSize().X / 2, Radius + Rim) };
	// Up to the fastest that this cab can go by itself, so all of the scale has a use. A fall may be faster, and then it stands at the end
	Pen.Most = FMath::CeilToDouble(Flight->Numbers().BoostTopMs * Kmh / StepKmh) * StepKmh;
	Pen.Now = FMath::Max(FMath::Abs(S.Speed), FMath::Abs(S.Rise)) * Kmh;
	const double Dt = FMath::Clamp(Args.GetCurrentTime() - LastS, 0.0, 0.25);
	LastS = Args.GetCurrentTime();
	NeedleKmh += (Pen.Now - NeedleKmh) * (1 - FMath::Exp(-Dt / FMath::Max(0.001, FollowS)));
	Pen.Needle = NeedleKmh;
	Pen.Colour = FLinearColor(1.f, 1.f, 1.f, 0.95f);
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	Pen.Unit = Content->Text(TEXT("flight.kmh")).Get(FString());
	if (const TOptional<FCabSpeedSign>& Sign = Me->SpeedSign)
	{
		Pen.Right = Sign->NowMs * Kmh;
		Pen.Far = Pen.Right * Sign->NoticeX;
		const double Ms = FMath::Abs(S.Speed), MostMs = Sign->NowMs + 0.3; // Or it would flicker right at the limit
		Pen.Colour = Ms <= MostMs ? CabSignals::Good() : Ms <= MostMs * Sign->NoticeX ? CabSignals::Fair() : CabSignals::Bad();
		// Said in words too, so that colour is not the only sign
		Pen.Limit = Content->Fill(Content->Text(Sign->bCurve ? TEXT("flight.curve") : TEXT("flight.limit")).Get(FString()), { { TEXT("speed"), FString::FromInt(FMath::FloorToInt32(Sign->SignMs * Kmh / 10 + 0.01) * 10) } });
	}
	const FName Style = Me->SpeedStyle();
	if (Style == TEXT("arc")) { Arc(Pen); }
	else if (Style == TEXT("meter")) { Meter(Pen); }
	else if (Style == TEXT("strip")) { Strip(Pen); }
	else { Dial(Pen); }
	return Layer + 10;
}

void SCabSpeedometer::Dial(const FPen& Pen) const
{
	auto Bow = [&](int32 On, double From, double To, const FLinearColor& In, float Thick)
	{
		if (To <= From) { return; }
		TArray<FVector2D> Points;
		const int32 Many = FMath::Max(2, FMath::CeilToInt32((To - From) / Pen.Most * 60));
		for (int32 i = 0; i <= Many; ++i) { Points.Add(Pen.Middle + Pen.Way(FMath::Lerp(From, To, double(i) / Many), SweepDeg) * Radius); }
		Pen.Lines(On, Points, In, Thick);
	};
	// Dark behind it, so that it can be read against windows and sky
	static const FSlateRoundedBoxBrush Disc(FLinearColor::White); // As round as it can be
	const FVector2D Whole(2 * (Radius + Rim), 2 * (Radius + Rim));
	Pen.Box(0, Pen.Middle - Whole / 2, Whole, Disc, FLinearColor(0.f, 0.005f, 0.015f, 0.5f));
	Bow(1, 0, Pen.Most, FLinearColor(1.f, 1.f, 1.f, 0.35f), 4.f);
	if (Pen.Right >= 0)
	{
		Bow(2, 0, FMath::Min(Pen.Right, Pen.Most), CabSignals::Good(), 6.f);
		Bow(2, Pen.Right, FMath::Min(Pen.Far, Pen.Most), CabSignals::Fair(), 6.f);
		Bow(2, Pen.Far, Pen.Most, CabSignals::Bad(), 6.f);
	}
	for (int32 i = 0; i * StepKmh / 2 <= Pen.Most + 0.1; ++i)
	{
		const bool bWhole = i % 2 == 0;
		const FVector2D To = Pen.Way(i * StepKmh / 2, SweepDeg);
		Pen.Lines(3, { Pen.Middle + To * (Radius - 5), Pen.Middle + To * (Radius - (bWhole ? 17 : 11)) }, FLinearColor(1.f, 1.f, 1.f, bWhole ? 0.9f : 0.5f), bWhole ? 3.f : 2.f);
	}
	const FVector2D To = Pen.Way(Pen.Needle, SweepDeg);
	Pen.Lines(4, { Pen.Middle + To * (Radius * 0.5), Pen.Middle + To * (Radius - 3) }, FLinearColor(0.f, 0.f, 0.f, 0.7f), 8.f);
	Pen.Lines(5, { Pen.Middle + To * (Radius * 0.5), Pen.Middle + To * (Radius - 3) }, FLinearColor(1.f, 0.42f, 0.04f), 4.f);
	Pen.Words(6, FString::FromInt(FMath::RoundToInt32(Pen.Now)), 40, Pen.Middle + FVector2D(0, -Radius * 0.05), Pen.Colour);
	Pen.Words(6, Pen.Unit, 13, Pen.Middle + FVector2D(0, Radius * 0.3), FLinearColor(1.f, 1.f, 1.f, 0.85f));
	Pen.Words(6, Pen.Limit, 16, Pen.Middle + FVector2D(0, Radius * 0.36 + Under * 0.55), Pen.Colour);
}

void SCabSpeedometer::Arc(const FPen& Pen) const
{
	constexpr int32 Many = 40;
	constexpr double Sweep = 150;
	for (int32 i = 0; i < Many; ++i)
	{
		const double Here = (i + 0.5) / Many * Pen.Most;
		const FVector2D To = Pen.Way(Here, Sweep);
		const bool bLit = Pen.Needle >= Here;
		const TArray<FVector2D> Mark = { Pen.Middle + To * (Radius - (bLit ? 20 : 12)), Pen.Middle + To * Radius };
		FLinearColor In = Pen.At(Here);
		Pen.Lines(0, Mark, FLinearColor(0.f, 0.f, 0.f, 0.45f), 7.f);
		if (bLit) { Pen.Lines(1, Mark, FLinearColor(In.R, In.G, In.B, 0.25f), 10.f); }
		In.A = bLit ? 1.f : 0.3f;
		Pen.Lines(2, Mark, In, 4.f);
	}
	Pen.Words(3, FString::FromInt(FMath::RoundToInt32(Pen.Now)), 48, Pen.Middle + FVector2D(0, -Radius * 0.12), Pen.Colour);
	Pen.Words(3, Pen.Unit, 13, Pen.Middle + FVector2D(0, Radius * 0.24), FLinearColor(1.f, 1.f, 1.f, 0.85f));
	Pen.Words(3, Pen.Limit, 16, Pen.Middle + FVector2D(0, Radius * 0.36 + Under * 0.4), Pen.Colour);
}

void SCabSpeedometer::Meter(const FPen& Pen) const
{
	static const FSlateRoundedBoxBrush Case(FLinearColor::White, 12.f), Glass(FLinearColor::White, 5.f);
	const FVector2D Room = Pen.Geometry.GetLocalSize();
	const FVector2D Size(FMath::Min(Room.X, 196.0), 104), Corner((Room.X - Size.X) / 2, Room.Y - Size.Y - 2);
	Pen.Box(0, Corner, Size, Case, FLinearColor(0.95f, 0.55f, 0.03f, 0.95f)); // The yellow of the cab
	Pen.Box(1, Corner + FVector2D(4, 4), Size - FVector2D(8, 8), Case, FLinearColor(0.008f, 0.01f, 0.014f, 0.94f));
	// Three drums. The last one always rolls, and the others only while the one behind them goes past nine, as in a real meter
	const FVector2D Drum(38, 52);
	const double Left = Corner.X + 14, Top = Corner.Y + 12, Shown = FMath::Clamp(Pen.Needle, 0.0, 999.0);
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 34);
	const FLinearColor Amber = Pen.Right < 0 ? FLinearColor(1.f, 0.5f, 0.06f) : Pen.Colour;
	double Turn = Shown;
	double Turns[3];
	for (int32 i = 2; i >= 0; --i)
	{
		const double Whole = FMath::FloorToDouble(Turn), Part = Turn - Whole;
		Turns[i] = FMath::Fmod(Whole, 10.0) + Part;
		// Hands on a part of a turn only in the last tenth of its own round
		const double Next = Turn / 10, Down = FMath::FloorToDouble(Next);
		Turn = Down + FMath::Max(0.0, (Next - Down - 0.9) * 10);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector2D At(Left + i * (Drum.X + 4), Top);
		Pen.Box(2, At, Drum, Glass, FLinearColor(0.035f, 0.035f, 0.04f, 1.f));
		Pen.Out.PushClip(FSlateClippingZone(Pen.Geometry.ToPaintGeometry(Drum, FSlateLayoutTransform(At))));
		for (int32 Step = 0; Step < 2; ++Step)
		{
			const FString One = FString::FromInt((FMath::FloorToInt32(Turns[i]) + Step) % 10);
			const FVector2D Wide(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(One, Font));
			const FVector2D Place = At + Drum / 2 - Wide / 2 + FVector2D(0, (Step - FMath::Frac(Turns[i])) * Drum.Y);
			const bool bIdle = (i == 0 && Shown < 99) || (i == 1 && Shown < 9); // No bright zeros before the number
			FSlateDrawElement::MakeText(Pen.Out, Pen.Layer + 3, Pen.Geometry.ToPaintGeometry(Wide, FSlateLayoutTransform(Place)), One, Font, ESlateDrawEffect::None, bIdle ? FLinearColor(Amber.R, Amber.G, Amber.B, 0.18f) : Amber);
		}
		Pen.Out.PopClip();
	}
	Pen.Words(4, Pen.Unit, 12, FVector2D(Left + 3 * (Drum.X + 4) + 20, Top + Drum.Y - 12), FLinearColor(1.f, 1.f, 1.f, 0.85f));
	// A lamp for the limit
	static const FSlateRoundedBoxBrush Lamp(FLinearColor::White);
	Pen.Box(4, FVector2D(Left + 3 * (Drum.X + 4) + 13, Top + 6), FVector2D(14, 14), Lamp, Pen.Right < 0 ? FLinearColor(0.12f, 0.12f, 0.12f, 1.f) : Pen.Colour);
	Pen.Words(4, Pen.Limit, 15, FVector2D(Room.X / 2, Top + Drum.Y + 17), Pen.Colour);
}

void SCabSpeedometer::Strip(const FPen& Pen) const
{
	static const FSlateRoundedBoxBrush Plate(FLinearColor::White, 6.f);
	const FVector2D Room = Pen.Geometry.GetLocalSize();
	const double Wide = Room.X, High = 30, Top = Room.Y - Under - High - 4, Half = Wide / 2, Across = StepKmh * 2.4; // As much as is seen of it
	const FVector2D Mark(Half, Top);
	Pen.Box(0, FVector2D(0, Top), FVector2D(Wide, High), Plate, FLinearColor(0.f, 0.005f, 0.015f, 0.6f));
	auto X = [&](double At) { return Half + (At - Pen.Needle) / Across * Wide; };
	auto Piece = [&](double From, double To, const FLinearColor& In)
	{
		const double A = FMath::Clamp(X(From), 3.0, Wide - 3), B = FMath::Clamp(X(To), 3.0, Wide - 3);
		if (B - A > 0.5) { Pen.Lines(1, { FVector2D(A, Top + 3), FVector2D(B, Top + 3) }, In, 5.f); }
	};
	if (Pen.Right >= 0)
	{
		Piece(0, Pen.Right, CabSignals::Good());
		Piece(Pen.Right, Pen.Far, CabSignals::Fair());
		Piece(Pen.Far, 9999, CabSignals::Bad());
	}
	else { Piece(0, 9999, FLinearColor(1.f, 1.f, 1.f, 0.35f)); }
	for (int32 At = FMath::Max(0, FMath::CeilToInt32((Pen.Needle - Across / 2) / 10) * 10); At <= Pen.Needle + Across / 2; At += 10)
	{
		const double Here = X(At);
		const float Seen = FMath::Clamp(1.0 - FMath::Abs(Here - Half) / Half, 0.0, 1.0) * 1.4; // Fades to the sides
		const bool bWhole = At % FMath::Max(10, FMath::RoundToInt32(StepKmh)) == 0;
		Pen.Lines(2, { FVector2D(Here, Top + 7), FVector2D(Here, Top + (bWhole ? 13 : 11)) }, FLinearColor(1.f, 1.f, 1.f, FMath::Min(Seen, 0.9f)), 2.f);
		if (bWhole && Here > 18 && Here < Wide - 18) { Pen.Words(3, FString::FromInt(At), 10, FVector2D(Here, Top + 21), FLinearColor(1.f, 1.f, 1.f, FMath::Min(Seen, 0.9f))); }
	}
	Pen.Lines(5, { Mark + FVector2D(0, -4), Mark + FVector2D(0, High) }, FLinearColor(1.f, 0.42f, 0.04f), 3.f);
	Pen.Words(6, FString::FromInt(FMath::RoundToInt32(Pen.Now)), 42, Mark + FVector2D(0, -36), Pen.Colour);
	Pen.Words(6, Pen.Unit, 12, Mark + FVector2D(74, -24), FLinearColor(1.f, 1.f, 1.f, 0.85f));
	Pen.Words(6, Pen.Limit, 16, FVector2D(Half, Room.Y - Under * 0.55), Pen.Colour);
}
