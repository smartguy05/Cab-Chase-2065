#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class ACabPawn;

// The speed under the cab, as a large number in a bow of lights that fills up, with the limit in words. In a lane the lights
// show how fast is right, too fast and far too fast there. docs/gameplay/flight-feel.md, Speed colours.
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
	float ShadeA = 0;
	int32 Lights = 0;
	mutable double ShownKmh = 0, LastS = 0;
};
