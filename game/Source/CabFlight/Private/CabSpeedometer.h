#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class ACabPawn;

// A dial under the cab: a needle, the speed as a number, and under it the limit in words. In a lane its rim shows
// how fast is right, too fast and far too fast there. docs/gameplay/flight-feel.md, Speed colours.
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
	double Radius = 0, SweepDeg = 0, StepKmh = 0, FollowS = 0;
	mutable double NeedleKmh = 0, LastS = 0;
};
