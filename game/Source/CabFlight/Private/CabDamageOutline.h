#pragma once

#include "CabPawn.h"
#include "Widgets/SLeafWidget.h"

// How far a cab reaches to the left and right of its middle, in slices from its nose to its tail, as shares of its length.
// Made by tools/cab_outlines from the models. Without a cabin, a slice has 0.
struct FCabOutline
{
	TArray<FVector2D> Body, Cabin;

	// Null if there is none, as for a cab from a pack.
	static const FCabOutline* Of(const FString& Cab);
};

// The cab that the player flies, from above and nose upwards, with its six areas.
// A hurt area turns red and its edge crumples, so that colour is not the only sign. docs/gameplay/screens.md
class SCabDamageOutline : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCabDamageOutline) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, const ACabPawn* InCab);
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(100, 170); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override;

private:
	TWeakObjectPtr<const ACabPawn> Cab;
};
