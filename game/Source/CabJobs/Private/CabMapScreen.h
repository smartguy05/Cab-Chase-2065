#pragma once

#include "CabJobModel.h"
#include "CabMap.h"
#include "Widgets/SCompoundWidget.h"

class UCabJobs;

// One job on a small map, beside the board and on its card: where it starts and ends, and where the cab is. Never in front of anything.
class SCabJobMap : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCabJobMap) {}
		SLATE_ARGUMENT(TFunction<const FCabJob*()>, Job) // Asked in every frame, for the one in front. None is fine
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const UCabJobs* InFor);
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(560, 620); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;

private:
	TFunction<const FCabJob*()> Job;
	TWeakObjectPtr<const UCabJobs> For;
};

// Draws the city map over the whole part of the screen of one player. docs/gameplay/screens.md, City map.
class SCabMapScreen : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCabMapScreen) {}
		SLATE_EVENT(FSimpleDelegate, OnChosen)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, TSharedRef<FCabMapMenu> InMenu, const UCabJobs* InFor);
	void Said(const FString& Text) { Words = Text; }

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
	virtual void Tick(const FGeometry& Geometry, const double Now, const float Seconds) override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& Geometry, const FAnalogInputEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnFocusLost(const FFocusEvent& Event) override { Menu->ReleaseAll(); }

private:
	TSharedPtr<FCabMapMenu> Menu;
	TWeakObjectPtr<const UCabJobs> For;
	FSimpleDelegate OnChosen;
	FString Words;
	bool bDown = false;
	double DraggedPx = 0;

	void After();
};
