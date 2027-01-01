#include "CabTurnSign.h"

#include "CabGuide.h"
#include "CabNavigator.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	using FStroke = TArray<FVector2D>;

	// One line and the two sides of its head, in a square from -1 to 1. Left is drawn, and right is its mirror
	TArray<FStroke> Shape(const FCabTurnSign& Sign)
	{
		FStroke Shaft;
		if (Sign.Say == "u_turn")
		{
			Shaft = { { 0.6, 0.9 }, { 0.6, -0.2 } };
			for (int32 i = 1; i <= 12; ++i)
			{
				const double Turned = UE_DOUBLE_PI * i / 12;
				Shaft.Add({ 0.6 * FMath::Cos(Turned), -0.2 - 0.6 * FMath::Sin(Turned) });
			}
			Shaft.Add({ -0.6, 0.55 });
		}
		else if (Sign.Say == "climb_to") { Shaft = { { 0, 0.85 }, { 0, -0.8 } }; }
		else if (Sign.Say == "descend_to") { Shaft = { { 0, -0.85 }, { 0, 0.8 } }; }
		else { Shaft = { { 0.4, 0.85 }, { 0.4, -0.15 }, { -0.8, -0.15 } }; }
		const FVector2D Tip = Shaft.Last(), Back = (Shaft[Shaft.Num() - 2] - Tip).GetSafeNormal();
		TArray<FStroke> Out = { Shaft, { Tip + Back.GetRotated(42) * 0.55, Tip, Tip + Back.GetRotated(-42) * 0.55 } };
		if (!Sign.bLeft) { for (FStroke& One : Out) { for (FVector2D& P : One) { P.X = -P.X; } } }
		return Out;
	}

	class SCabTurnSign : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabTurnSign) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const UCabNavigator* InFor, bool bInBig)
		{
			For = InFor;
			bBig = bInBig;
			SetCanTick(false);
			ForceVolatile(true);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return bBig ? FVector2D::ZeroVector : FVector2D(40, 34); }
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabNavigator* Me = For.Get();
			const FCabTurnSign* Sign = Me ? Me->TurnSign() : nullptr;
			if (!Sign || (bBig && Sign->Say != "u_turn")) { return Layer; }
			const FVector2D Size = Geometry.GetLocalSize();
			// Above the cab and below the words. Its colour is that of the way in the air
			const FVector2D At = bBig ? FVector2D(Size.X / 2, Size.Y * 0.36) : Size / 2;
			const double Half = bBig ? 46 : 15;
			const float Thick = bBig ? 11.f : 4.5f;
			FLinearColor Ink = Me->Guide()->IsShortcut() ? FLinearColor(1.f, 0.42f, 0.04f) : FLinearColor(0.95f, 0.2f, 1.f);
			if (bBig) { Ink.A = float(0.8 + 0.2 * FMath::Sin(Args.GetCurrentTime() * 4)); }
			const TArray<FStroke> Lines = Shape(*Sign);
			for (const bool bEdge : { true, false })
			{
				for (const FStroke& One : Lines)
				{
					TArray<FVector2D> Points;
					for (const FVector2D& P : One) { Points.Add(At + P * Half); }
					FSlateDrawElement::MakeLines(Out, Layer + (bEdge ? 0 : 1), Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, bEdge ? FLinearColor(0.f, 0.f, 0.f, 0.8f) : Ink, true, bEdge ? Thick + (bBig ? 8.f : 3.f) : Thick);
				}
			}
			return Layer + 1;
		}

	private:
		TWeakObjectPtr<const UCabNavigator> For;
		bool bBig = false;
	};
}

TSharedRef<SWidget> CabTurnSign::Make(const UCabNavigator* For, bool bBig)
{
	return SNew(SCabTurnSign, For, bBig);
}
