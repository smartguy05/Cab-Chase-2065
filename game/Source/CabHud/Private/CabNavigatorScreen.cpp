#include "CabNavigatorScreen.h"

#include "CabCity.h"
#include "CabContent.h"
#include "CabNavigator.h"
#include "CabTurnSign.h"
#include "CabInputGame.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabUnits.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr double MapSize = 230;
	constexpr double StripWide = 16;
	constexpr double MapGap = 8;
	constexpr double MapM = 400;        // screens.md: lanes within 400 m
	constexpr double SameHeightM = 12;  // More than this above or below is drawn as such
	constexpr double LevelM = 4;        // The goal is higher or lower than this
	constexpr double StripFloors = 60;  // Above and below the cab

	const FLinearColor Back(0.01f, 0.015f, 0.025f, 0.72f), LaneColour(0.55f, 0.65f, 0.75f, 0.75f), RouteColour(0.95f, 0.2f, 1.f, 1.f);

	void Box(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, FVector2D At, FVector2D Size, const FLinearColor& Colour)
	{
		FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, Colour);
	}
	void Line(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const TArray<FVector2D>& Points, const FLinearColor& Colour, float Thick)
	{
		if (Points.Num() > 1) { FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Colour, true, Thick); }
	}

	// The part of a piece inside the square of the map. False if there is none.
	bool Clip(FVector2D& A, FVector2D& B, double Half)
	{
		double From = 0, To = 1;
		const FVector2D D = B - A;
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			const double P = Axis ? A.Y : A.X, V = Axis ? D.Y : D.X;
			if (FMath::Abs(V) < 1e-6)
			{
				if (FMath::Abs(P) > Half) { return false; }
				continue;
			}
			double T0 = (-Half - P) / V, T1 = (Half - P) / V;
			if (T0 > T1) { Swap(T0, T1); }
			From = FMath::Max(From, T0);
			To = FMath::Min(To, T1);
		}
		if (From >= To) { return false; }
		const FVector2D Start = A;
		A = Start + D * From;
		B = Start + D * To;
		return true;
	}

	class SCabMiniMap : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabMiniMap) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const UCabNavigator* InFor)
		{
			For = InFor;
			SetCanTick(false);
			ForceVolatile(true);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(MapSize + MapGap + StripWide, MapSize); }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabNavigator* Me = For.Get();
			const ACabPawn* Cab = Me ? Me->Cab() : nullptr;
			const UCabCity* City = Me ? Me->City() : nullptr;
			const FCabGuide* Guide = Me ? Me->Guide() : nullptr;
			if (!Cab || !Cab->Flight() || !City || !City->IsOpen() || !Guide) { return Layer; }
			const FCabFlightState& State = Cab->Flight()->State;
			const double Half = MapSize / 2, Scale = Half / MapM;
			const double Turn = FMath::DegreesToRadians(State.Nose);
			const FVector2D Ahead(FMath::Cos(Turn), FMath::Sin(Turn)), Right(Ahead.Y, -Ahead.X);
			// The cab's own way is up
			auto At = [&](const FVector& Place)
			{
				const FVector2D To(Place.X - State.Place.X, Place.Y - State.Place.Y);
				return FVector2D(FVector2D::DotProduct(To, Right), -FVector2D::DotProduct(To, Ahead)) * Scale;
			};
			const FVector2D Middle(Half, Half);
			Box(Out, Layer, Geometry, FVector2D::ZeroVector, FVector2D(MapSize, MapSize), Back);

			const FCabRouteNetwork& Network = City->Network();
			auto DrawPath = [&](const FCabPath& Path, double FromM, const FLinearColor& Colour, float Thick, int32 On, bool bByHeight)
			{
				for (int32 i = 1; i < Path.Places.Num(); ++i)
				{
					if (Path.Along[i] < FromM) { continue; }
					const FVector A3 = Path.Along[i - 1] < FromM ? Path.At(FromM) : Path.Places[i - 1], B3 = Path.Places[i];
					FVector2D A = At(A3), B = At(B3);
					if (!Clip(A, B, Half - 2)) { continue; }
					FLinearColor Its = Colour;
					if (bByHeight && FMath::Min(FMath::Abs(A3.Z - State.Place.Z), FMath::Abs(B3.Z - State.Place.Z)) > 60) { Its.A *= 0.25f; }
					Line(Out, On, Geometry, { A + Middle, B + Middle }, Its, Thick);
				}
			};
			for (int32 i = 0; i < Network.Lines().Num(); ++i)
			{
				const FCabRouteLine& One = Network.Lines()[i];
				if (!One.IsRoad() || !Network.IsOpen(i) || One.Around.ComputeSquaredDistanceToPoint(FVector(State.Place.X, State.Place.Y, FMath::Clamp(State.Place.Z, One.Around.Min.Z, One.Around.Max.Z))) > MapM * MapM * 2) { continue; }
				DrawPath(One.Path, 0, LaneColour, 2.f, Layer + 1, true);
			}
			if (Guide->Route().IsSet() && Guide->State() == ECabGuideState::OnRoute) { DrawPath(Guide->Route().Path, Guide->AlongM(), RouteColour, 4.f, Layer + 2, false); }

			// Traffic at your height is a square. Above it is a line on top, below it a line underneath
			if (const ACabTraffic* Traffic = City->Traffic())
			{
				if (const FCabTrafficModel* Model = Traffic->Model())
				{
					for (const FCabTrafficVehicle& One : Model->Vehicles())
					{
						const FVector2D P = At(One.Place);
						const double Up = One.Place.Z - State.Place.Z;
						if (FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) > Half - 3 || FMath::Abs(Up) > 100) { continue; }
						const FVector2D Size = FMath::Abs(Up) <= SameHeightM ? FVector2D(4, 4) : FVector2D(4, 1.5);
						const FVector2D Shift(0, FMath::Abs(Up) <= SameHeightM ? 0 : (Up > 0 ? -2 : 2));
						Box(Out, Layer + 3, Geometry, P + Middle + Shift - Size / 2, Size, FLinearColor(1.f, 0.85f, 0.45f, 0.8f));
					}
				}
			}
			TArray<FCabBlip> Blips;
			for (const TFunction<void(const APawn*, TArray<FCabBlip>&)>& More : City->Blips) { More(Cab, Blips); }
			for (const FCabBlip& One : Blips)
			{
				FVector2D P = At(One.Place);
				const bool bInside = FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)) <= Half - 6;
				if (!bInside && !One.bKeepAtEdge) { continue; }
				if (!bInside) { P *= (Half - 6) / FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y)); }
				TArray<FVector2D> Shape;
				for (const FVector2D& Corner : One.Shape) { Shape.Add(P + Middle + Corner); }
				Line(Out, Layer + 5, Geometry, Shape, One.Colour, 2.5f);
			}
			if (Guide->HasTarget())
			{
				FVector2D P = At(Guide->TargetPlace());
				const double Far = FMath::Max(FMath::Abs(P.X), FMath::Abs(P.Y));
				if (Far > Half - 7) { P *= (Half - 7) / Far; }
				const FVector2D C = P + Middle;
				Line(Out, Layer + 4, Geometry, { C + FVector2D(0, -7), C + FVector2D(7, 0), C + FVector2D(0, 7), C + FVector2D(-7, 0), C + FVector2D(0, -7) }, RouteColour, 3.f);
			}
			Line(Out, Layer + 6, Geometry, { Middle + FVector2D(-6, 7), Middle + FVector2D(0, -8), Middle + FVector2D(6, 7), Middle + FVector2D(0, 3), Middle + FVector2D(-6, 7) }, FLinearColor::White, 2.f);

			// The height strip: the cab in the middle, lanes nearby, borders of the layers and the target's floor
			const double Left = MapSize + MapGap, Floor = State.Place.Z / CabUnits::FloorM;
			Box(Out, Layer, Geometry, FVector2D(Left, 0), FVector2D(StripWide, MapSize), Back);
			auto OnStrip = [&](double ItsFloor) { return Half - FMath::Clamp((ItsFloor - Floor) / StripFloors, -1.0, 1.0) * (Half - 4); };
			for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/districts/layers")))
			{
				const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
				if (!One->Fields->TryGetArrayField(TEXT("floors"), Floors)) { continue; }
				const double Border = (*Floors)[0]->AsNumber();
				if (FMath::Abs(Border - Floor) < StripFloors) { Box(Out, Layer + 1, Geometry, FVector2D(Left, OnStrip(Border)), FVector2D(StripWide, 2), LaneColour); }
			}
			if (Guide->HasTarget()) { Box(Out, Layer + 2, Geometry, FVector2D(Left, OnStrip(Guide->TargetPlace().Z / CabUnits::FloorM) - 3), FVector2D(StripWide, 6), RouteColour); }
			Line(Out, Layer + 3, Geometry, { FVector2D(Left, Half - 6), FVector2D(Left + StripWide, Half), FVector2D(Left, Half + 6), FVector2D(Left, Half - 6) }, FLinearColor::White, 2.f);
			return Layer + 6;
		}

	private:
		TWeakObjectPtr<const UCabNavigator> For;
	};

	// Where the GPS leads, seen through buildings: a diamond with the distance, and an arrow while it is higher or lower.
	// At the edge of the screen while it is out of view
	class SCabGoalMark : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabGoalMark) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const UCabNavigator* InFor)
		{
			For = InFor;
			SetCanTick(false);
			ForceVolatile(true);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabNavigator* Me = For.Get();
			const ACabPawn* Cab = Me ? Me->Cab() : nullptr;
			const FCabGuide* Guide = Me ? Me->Guide() : nullptr;
			const APlayerController* Player = Cab ? Cast<APlayerController>(Cab->GetController()) : nullptr;
			const ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
			if (!Local || !Cab->Flight() || !Guide || !Guide->HasTarget() || Me->IsOff()) { return Layer; }
			const FVector Place = CabUnits::ToUnreal(Guide->TargetPlace());
			const FVector2D Size = Geometry.GetLocalSize(), Middle = Size / 2;
			FVector Eye;
			FRotator Facing;
			Player->GetPlayerViewPoint(Eye, Facing);
			const FVector To = Facing.UnrotateVector(Place - Eye);
			int32 Wide = 0, High = 0;
			Player->GetViewportSize(Wide, High);
			FVector2D Pixel, At;
			if (To.X > 0 && Wide > 0 && High > 0 && Player->ProjectWorldLocationToScreen(Place, Pixel, true)) { At = Pixel / FVector2D(Wide * Local->Size.X, High * Local->Size.Y) * Size; }
			else { At = FVector2D(To.Y < 0 ? 0 : Size.X, Middle.Y); }
			At = FVector2D(FMath::Clamp(At.X, 60.0, Size.X - 60), FMath::Clamp(At.Y, Size.Y * 0.32, Size.Y * 0.72));
			const FLinearColor Dark(0, 0, 0, 0.7f);
			auto Both = [&](const TArray<FVector2D>& Points)
			{
				Line(Out, Layer, Geometry, Points, Dark, 8.f);
				Line(Out, Layer + 1, Geometry, Points, RouteColour, 4.f);
			};
			Both({ At + FVector2D(0, -14), At + FVector2D(14, 0), At + FVector2D(0, 14), At + FVector2D(-14, 0), At + FVector2D(0, -14) });
			const double Up = Guide->TargetPlace().Z - Cab->Flight()->State.Place.Z;
			if (FMath::Abs(Up) > LevelM)
			{
				const double Way = Up > 0 ? -1 : 1;
				Both({ At + FVector2D(-12, Way * 24), At + FVector2D(0, Way * 38), At + FVector2D(12, Way * 24) });
			}
			const TSharedRef<const FCabContent> Content = FCabContent::Current();
			const FString Far = Content->Fill(Content->Text(TEXT("flight.gps_mark")).Get(FString()), { { TEXT("metres"), FString::FromInt(FMath::RoundToInt(FVector::Dist(Guide->TargetPlace(), Cab->Flight()->State.Place))) },
				{ TEXT("floor"), FString::FromInt(FMath::RoundToInt32(Guide->TargetPlace().Z / CabUnits::FloorM)) } });
			// Beside it, on the side with more room
			const FVector2D Beside = At + FVector2D(At.X > Size.X - 260 ? -210 : 24, -12);
			for (const bool bShadow : { true, false })
			{
				FSlateDrawElement::MakeText(Out, Layer + (bShadow ? 0 : 1), Geometry.ToPaintGeometry(FVector2D(240, 30), FSlateLayoutTransform(Beside + (bShadow ? FVector2D(2, 2) : FVector2D::ZeroVector))), Far,
					FCoreStyle::GetDefaultFontStyle("Bold", 18), ESlateDrawEffect::None, bShadow ? Dark : FLinearColor::White);
			}
			return Layer + 1;
		}

	private:
		TWeakObjectPtr<const UCabNavigator> For;
	};

	// A bracket at the edge of the screen, on the side of the danger, with a point towards it. It has a shape as well as a colour
	class SCabWarningMark : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SCabWarningMark) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const UCabNavigator* InFor)
		{
			For = InFor;
			SetCanTick(false);
			ForceVolatile(true);
		}
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const UCabNavigator* Me = For.Get();
			if (!Me || !Me->Warning()) { return Layer; }
			const FCabWarning& Danger = *Me->Warning();
			const FVector2D Size = Geometry.GetLocalSize(), Middle = Size / 2;
			// Straight ahead is shown above the cab, everything else at its own edge
			FVector2D Way(Danger.Towards.Y, -Danger.Towards.Z);
			if (Way.Size() < 0.35) { Way = FVector2D(0, -0.55); }
			else { Way = Way.GetSafeNormal() * 0.8; }
			const FVector2D At = Middle + Way * Middle, Out2 = Way.GetSafeNormal(), Across(-Out2.Y, Out2.X);
			const double Big = 26 + 14 * FMath::Clamp(1 - Danger.InS / 1.5, 0.0, 1.0);
			const FLinearColor Colour(1.f, 0.25f, 0.05f, 0.95f);
			Line(Out, Layer, Geometry, { At - Across * Big, At + Out2 * Big * 0.7, At + Across * Big, At - Across * Big }, Colour, 5.f);
			Line(Out, Layer, Geometry, { At, At + Out2 * Big * 0.35 }, Colour, 5.f);
			return Layer;
		}

	private:
		TWeakObjectPtr<const UCabNavigator> For;
	};
}

TSharedRef<SWidget> CabNavigatorScreen::Make(const UCabNavigator* For)
{
	const TWeakObjectPtr<const UCabNavigator> Weak(For);
	auto Text = [Weak](int32 Size, TFunction<FString(const UCabNavigator&, const FCabContent&)> What)
	{
		return SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", Size)).ShadowOffset(FVector2D(2, 2)).Text_Lambda([Weak, What]
		{
			const UCabNavigator* Me = Weak.Get();
			return Me && Me->Guide() ? FText::FromString(What(*Me, *FCabContent::Current())) : FText::GetEmpty();
		});
	};
	return SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
		+ SOverlay::Slot()[ACabPlayerController::Part(For->GetOwner(), "part_mark", SNew(SCabGoalMark, For))]
		+ SOverlay::Slot()[SNew(SCabWarningMark, For)]
		+ SOverlay::Slot()[CabTurnSign::Make(For, true)]
		// Above the cab, never over it, and on a dark plate so that it can be read against the sky
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0.f, 70.f, 0.f, 0.f)
		[
			SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("GenericWhiteBox")).BorderBackgroundColor(Back).Padding(FMargin(20.f, 8.f))
			.Visibility_Lambda([Weak] { return Weak.IsValid() && (!Weak->Subtitle().IsEmpty() || Weak->TurnSign()) ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 12.f, 0.f)
				[
					SNew(SBox).Visibility_Lambda([Weak] { return Weak.IsValid() && Weak->TurnSign() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })[CabTurnSign::Make(For, false)]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Text(24, [](const UCabNavigator& Me, const FCabContent&) { return Me.SignWords(); })]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(32.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[Text(16, [](const UCabNavigator& Me, const FCabContent& Content) { return Me.IsInLane() ? Content.Text(TEXT("flight.in_lane")).Get(FString()) : FString(); })]
			+ SVerticalBox::Slot().AutoHeight()[Text(16, [](const UCabNavigator& Me, const FCabContent&) { return Me.Guide()->TargetName(); })]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[Text(16, [](const UCabNavigator& Me, const FCabContent& Content)
			{
				const FCabGuide& Guide = *Me.Guide();
				if (Me.IsOff()) { return Content.Text(TEXT("flight.gps_off")).Get(FString()); }
				if (!Guide.HasTarget()) { return FString(); }
				if (Guide.State() == ECabGuideState::NoRoadData) { return Content.Text(TEXT("flight.no_road_data")).Get(FString()); }
				const bool bRoute = Guide.State() == ECabGuideState::OnRoute && Guide.Route().IsSet();
				const double Metres = bRoute ? Guide.MetresLeft() : FVector::Dist(Guide.TargetPlace(), Me.Cab()->Flight()->State.Place);
				const FString Far = FString::FromInt(FMath::RoundToInt(Metres / 10) * 10);
				if (!bRoute) { return Content.Fill(Content.Text(TEXT("flight.gps_far")).Get(FString()), { { TEXT("metres"), Far } }); }
				const int32 Seconds = FMath::RoundToInt(Guide.SecondsLeft());
				return Content.Fill(Content.Text(TEXT("flight.gps_left")).Get(FString()), { { TEXT("metres"), Far }, { TEXT("time"), FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60) } });
			})]
			+ SVerticalBox::Slot().AutoHeight()[ACabPlayerController::Part(For->GetOwner(), "part_map", SNew(SDPIScaler)
				.DPIScale_Lambda([Local = TWeakObjectPtr<const ULocalPlayer>(ACabPlayerController::LocalOf(For->GetOwner()))] { return float(ACabPlayerController::MapTimes(Local.Get())); })
				[SNew(SCabMiniMap, For)])]
		];
}
