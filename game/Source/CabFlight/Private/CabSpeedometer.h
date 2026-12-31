#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class ACabPawn;

// The speed under the cab, as a large number, with the limit in words. In a lane its scale shows how fast is right, too
// fast and far too fast there. docs/gameplay/flight-feel.md, Speed colours. The developer is choosing between the
// styles in speedometer.styles, so the cab says which one is drawn.
class SCabSpeedometer : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCabSpeedometer) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, const ACabPawn* InCab);
	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override;

private:
	TWeakObjectPtr<const ACabPawn> Cab;
	struct FPen;
	void Dial(const FPen& Pen) const;  // A round one with a needle
	void Arc(const FPen& Pen) const;   // Lights in a bow, and nothing behind them
	void Meter(const FPen& Pen) const; // A taxi meter whose digits roll
	void Strip(const FPen& Pen) const; // A flat scale that slides past a mark

	double Radius = 0, SweepDeg = 0, StepKmh = 0, FollowS = 0;
	mutable double NeedleKmh = 0, LastS = 0;
};
