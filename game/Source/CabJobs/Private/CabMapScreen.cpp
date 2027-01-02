// The city map and everything it does: opening it, the stops of the GPS, and what the player has found.
#include "CabMapScreen.h"

#include "CabCity.h"
#include "CabHidden.h"
#include "CabBooths.h"
#include "CabContent.h"
#include "CabLedges.h"
#include "CabLifts.h"
#include "CabMapAreas.h"
#include "CabMouths.h"
#include "CabDamageModel.h"
#include "CabGuide.h"
#include "CabInputGame.h"
#include "CabJobs.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabUnits.h"
#include "CabWanted.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr double SideWide = 190, PanelWide = 430, RowHigh = 34, RowsFrom = 250, Gap = 16;

	const FLinearColor Back(0.006f, 0.01f, 0.02f, 0.97f), Panel(0.015f, 0.022f, 0.04f, 1.f), Quiet(0.5f, 0.6f, 0.72f, 1.f), Gold(0.95f, 0.65f, 0.1f, 1.f), Magenta(0.95f, 0.2f, 1.f, 1.f),
		Road(0.42f, 0.54f, 0.68f, 1.f), Way(0.55f, 0.35f, 0.95f, 1.f), Found(0.2f, 0.85f, 0.55f, 1.f), Lift(0.3f, 0.95f, 1.f, 1.f), Dark(0.01f, 0.01f, 0.01f, 1.f);

	FString Word(const FString& Id, const TMap<FString, FString>& Values = {})
	{
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		return Content->Fill(Content->Text(Id).Get(Id), Values);
	}
	FSlateFontInfo Font(int32 Size) { return FCoreStyle::GetDefaultFontStyle("Bold", Size); }

	struct FPen
	{
		FSlateWindowElementList& Out;
		const FGeometry& Geometry;

		void Box(int32 On, const FVector2D& At, const FVector2D& Size, const FLinearColor& Colour) const
		{
			FSlateDrawElement::MakeBox(Out, On, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(At)), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, Colour);
		}
		void Line(int32 On, const TArray<FVector2D>& Points, const FLinearColor& Colour, float Thick) const
		{
			if (Points.Num() > 1) { FSlateDrawElement::MakeLines(Out, On, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Colour, true, Thick); }
		}
		FVector2D Size(const FString& Text, int32 Points) const { return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font(Points)); }
		void Text(int32 On, const FVector2D& At, const FString& Text, int32 Points, const FLinearColor& Colour) const
		{
			FSlateDrawElement::MakeText(Out, On, Geometry.ToPaintGeometry(FVector2D(900, 60), FSlateLayoutTransform(At)), Text, Font(Points), ESlateDrawEffect::None, Colour);
		}
		void Middle(int32 On, const FVector2D& At, const FString& Words, int32 Points, const FLinearColor& Colour) const { Text(On, At - Size(Words, Points) / 2, Words, Points, Colour); }
		// Cut off with dots where it would be too wide
		FString Fit(FString Words, int32 Points, double Wide) const
		{
			if (Size(Words, Points).X <= Wide) { return Words; }
			while (Words.Len() > 1 && Size(Words + TEXT("..."), Points).X > Wide) { Words.LeftChopInline(1); }
			return Words.TrimEnd() + TEXT("...");
		}
	};

	struct FLook { FLinearColor Colour; const TCHAR* Letter; const TCHAR* Kind; };
	FLook LookOf(ECabMapKind Kind)
	{
		switch (Kind)
		{
		case ECabMapKind::Garage: return { Gold, TEXT("G"), TEXT("map.kind.garage") };
		case ECabMapKind::Goal: return { Magenta, TEXT("!"), TEXT("map.kind.goal") };
		case ECabMapKind::Job: return { FLinearColor(0.25f, 0.7f, 1.f), TEXT("J"), TEXT("map.kind.job") };
		case ECabMapKind::Hiding: return { Found, TEXT("H"), TEXT("map.kind.hiding") };
		case ECabMapKind::Booth: return { Found, TEXT("B"), TEXT("map.kind.booth") };
		case ECabMapKind::Parking: return { Found, TEXT("P"), TEXT("map.kind.parking") };
		case ECabMapKind::Hint: return { Gold, TEXT("?"), TEXT("map.kind.hint") };
		case ECabMapKind::Landmark: return { FLinearColor(0.9f, 0.9f, 0.9f), TEXT(""), TEXT("map.kind.landmark") };
		case ECabMapKind::LiftUp: return { Lift, TEXT("+"), TEXT("map.kind.lift") };
		case ECabMapKind::LiftDown: return { Lift, TEXT("-"), TEXT("map.kind.lift") };
		case ECabMapKind::Chute: return { Found, TEXT("C"), TEXT("map.kind.chute") };
		case ECabMapKind::Freight: return { Lift, TEXT("F"), TEXT("map.kind.freight") };
		case ECabMapKind::Marker: return { Magenta, TEXT(""), TEXT("map.kind.marker") };
		default: return { Quiet, TEXT(""), TEXT("map.kind.stop") };
		}
	}
	// An arrow up or down for a lift, and the letter for anything else
	void DrawSign(const FPen& Pen, int32 L, const FVector2D& P, const FLook& Look, ECabMapKind Kind, float Size)
	{
		if (Kind != ECabMapKind::LiftUp && Kind != ECabMapKind::LiftDown) { Pen.Middle(L, P, Look.Letter, Size, Dark); return; }
		const double Up = Kind == ECabMapKind::LiftUp ? -1 : 1, Half = Size * 0.5;
		Pen.Line(L, { P - FVector2D(0, Up * Half), P + FVector2D(0, Up * Half) }, Dark, 3.f);
		Pen.Line(L, { P + FVector2D(-Half * 0.8, Up * Half * 0.1), P + FVector2D(0, Up * Half), P + FVector2D(Half * 0.8, Up * Half * 0.1) }, Dark, 3.f);
	}
	FBox2D MapBox(const FGeometry& Geometry)
	{
		const FVector2D Size = Geometry.GetLocalSize();
		return FBox2D(FVector2D(SideWide, 0), FVector2D(FMath::Max(SideWide + 100, Size.X - PanelWide), Size.Y));
	}
	int32 RowsShown(const FGeometry& Geometry) { return FMath::Max(0, FMath::FloorToInt((Geometry.GetLocalSize().Y - RowsFrom - 330) / RowHigh)); }
	double SideY(const FGeometry& Geometry, double HeightM) { const double High = Geometry.GetLocalSize().Y - 120; return 80 + High * (1 - FMath::Clamp(HeightM / (1000 * CabUnits::FloorM), 0.0, 1.0)); }
	FString Metres(double M) { return M < 1000 ? FString::Printf(TEXT("%d m"), FMath::RoundToInt32(M / 10) * 10) : FString::Printf(TEXT("%.1f km"), M / 1000); }
	FVector PlaceOf(const FCabItem& One) { return FVector(One.Number(TEXT("x")).Get(0), One.Number(TEXT("y")).Get(0), One.Number(TEXT("floor")).Get(0) * CabUnits::FloorM); }
}

void SCabMapScreen::Construct(const FArguments& Args, TSharedRef<FCabMapMenu> InMenu, const UCabJobs* InFor)
{
	Menu = InMenu;
	For = InFor;
	OnChosen = Args._OnChosen;
	ForceVolatile(true);
}

int32 SCabMapScreen::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const
{
	const UCabJobs* Me = For.Get();
	const ACabPawn* Cab = Me ? Cast<ACabPawn>(Me->GetOwner()) : nullptr;
	const UCabCity* City = UCabCity::Of(Me);
	if (!Cab || !Cab->Flight() || !City) { return L; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabProgress& Mine = Me->Progress();
	const FCabFlightState& State = Cab->Flight()->State;
	const FCabRouteNetwork& Network = City->Network();
	const FCabMapLayer& Now = Menu->Layers()[Menu->Layer()];
	const FPen Pen{ Out, Geometry };
	const FBox2D Map = MapBox(Geometry);
	const FVector2D Size = Geometry.GetLocalSize(), Middle = Map.GetCenter();
	Pen.Box(L, FVector2D::ZeroVector, Size, Back);

	// ---- The layer
	Out.PushClip(FSlateClippingZone(Geometry.MakeChild(Map.GetSize(), FSlateLayoutTransform(Map.Min))));
	auto At = [&](const FVector& Place) { return Menu->ToPixels(Place) + Middle; };
	auto InLayer = [&](double Z) { return Z >= Now.LowM - 1 && Z <= Now.HighM + 1; };
	for (const FCabItem* One : Content->All(TEXT("map/districts/districts")))
	{
		if (One->Text(TEXT("layer")) != Now.Id) { continue; }
		const FVector2D Wide(One->Number(TEXT("size_x")).Get(0), One->Number(TEXT("size_y")).Get(0));
		const FVector Corner(One->Number(TEXT("x")).Get(0) - Wide.X / 2, One->Number(TEXT("y")).Get(0) + Wide.Y / 2, 0);
		Pen.Box(L + 1, At(Corner), Wide * Menu->Scale(), FLinearColor(0.03f, 0.05f, 0.09f, 1.f));
		Pen.Text(L + 6, At(Corner) + FVector2D(10, 6), One->Text(TEXT("name")), 14, FLinearColor(0.45f, 0.55f, 0.7f, 0.9f));
	}
	for (int32 i = 0; i < Network.Lines().Num(); ++i)
	{
		const FCabRouteLine& One = Network.Lines()[i];
		const bool bOwn = !One.bOfficial && Mine.Shortcuts.Contains(One.Id);
		if ((!One.bOfficial && !bOwn) || !Network.IsOpen(i) || One.Around.Max.Z < Now.LowM || One.Around.Min.Z > Now.HighM) { continue; }
		TArray<FVector2D> Points;
		for (const FVector& Place : One.Path.Places) { Points.Add(At(Place)); }
		Pen.Line(L + (bOwn ? 4 : 2), Points, bOwn ? Found : One.Kind == TEXT("lane") ? Road : Way, bOwn ? 3.f : One.Kind == TEXT("lane") ? 3.f : 5.f);
	}
	const UCabNavigator* Gps = UCabNavigator::Of(Cab);
	if (const FCabGuide* Guide = Gps ? Gps->Guide() : nullptr; Guide && Guide->Route().IsSet())
	{
		const FCabPath& Path = Guide->Route().Path;
		for (int32 i = 1; i < Path.Places.Num(); ++i)
		{
			if (Path.Along[i] < Guide->AlongM()) { continue; }
			FLinearColor Its = Magenta;
			if (!InLayer((Path.Places[i].Z + Path.Places[i - 1].Z) / 2)) { Its.A = 0.25f; }
			Pen.Line(L + 5, { At(Path.Places[i - 1]), At(Path.Places[i]) }, Its, 6.f);
		}
	}
	const FCabMapPlace* Under = Menu->Under();
	CabMapAreas::Draw(Out, Geometry, L + 4, Mine, Now.Id, Menu->Scale(), Middle + Menu->Pointer(), At);
	for (const FCabMapPlace& One : Menu->Places())
	{
		if (!Menu->IsSeen(One)) { continue; }
		const FLook Look = LookOf(One.Kind);
		const FVector2D P = At(One.Place);
		if (One.IsSmall())
		{
			Pen.Box(L + 7, P - FVector2D(4, 4), FVector2D(8, 8), Look.Colour);
			if (One.Kind == ECabMapKind::Landmark) { Pen.Text(L + 7, P + FVector2D(8, -9), One.Name, 11, FLinearColor(0.75f, 0.75f, 0.75f, 0.9f)); }
			continue;
		}
		Pen.Box(L + 8, P - FVector2D(14, 14), FVector2D(28, 28), Dark);
		Pen.Box(L + 9, P - FVector2D(12, 12), FVector2D(24, 24), Look.Colour);
		DrawSign(Pen, L + 10, P, Look, One.Kind, 15);
	}
	// The player's own stops, with their numbers, joined in their order
	TArray<FVector2D> Trip = { At(State.Place) };
	for (int32 i = 0; i < Mine.Stops.Num(); ++i)
	{
		const FVector2D P = At(Mine.Stops[i].Place);
		if (i > 0) { Pen.Line(L + 4, { At(Mine.Stops[i - 1].Place), P }, FLinearColor(0.95f, 0.2f, 1.f, 0.35f), 2.f); }
		FLinearColor Its = Magenta;
		if (!InLayer(Mine.Stops[i].Place.Z)) { Its.A = 0.4f; }
		const FVector2D Flag = P + FVector2D(0, -30);
		Pen.Line(L + 11, { P, Flag }, Its, 3.f);
		Pen.Box(L + 11, Flag - FVector2D(12, 12), FVector2D(24, 24), Its);
		Pen.Middle(L + 12, Flag, FString::FromInt(i + 1), 14, Dark);
	}
	{
		const double Turn = FMath::DegreesToRadians(State.Nose);
		const FVector2D P = At(State.Place), Ahead(FMath::Cos(Turn), -FMath::Sin(Turn)), Right(-Ahead.Y, Ahead.X);
		const TArray<FVector2D> Arrow = { P + Ahead * 18, P - Ahead * 12 + Right * 12, P - Ahead * 5, P - Ahead * 12 - Right * 12, P + Ahead * 18 };
		Pen.Line(L + 13, Arrow, Dark, 8.f);
		Pen.Line(L + 14, Arrow, FLinearColor::White, 4.f);
		Pen.Text(L + 14, P + FVector2D(18, 6), Word(TEXT("map.you")), 13, FLinearColor::White);
	}
	const FVector2D C = Middle + Menu->Pointer();
	for (const FVector2D& Side : { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
	{
		Pen.Line(L + 15, { C + Side * 8, C + Side * 26 }, Dark, 6.f);
		Pen.Line(L + 16, { C + Side * 9, C + Side * 25 }, Under ? Gold : FLinearColor::White, 3.f);
	}
	Pen.Text(L + 16, Map.Min + FVector2D(20, 16), Now.Name, 26, FLinearColor::White);
	Pen.Text(L + 16, FVector2D(Map.Max.X - 34, 16), Word(TEXT("map.north")), 20, Quiet);
	Pen.Line(L + 16, { FVector2D(Map.Max.X - 27, 74), FVector2D(Map.Max.X - 27, 48), FVector2D(Map.Max.X - 34, 58) }, Quiet, 3.f);
	Out.PopClip();

	// ---- The city from the side
	Pen.Box(L + 17, FVector2D::ZeroVector, FVector2D(SideWide, Size.Y), Panel);
	Pen.Text(L + 18, FVector2D(18, 20), Word(TEXT("map.side")), 15, Quiet);
	for (int32 i = 0; i < Menu->Layers().Num(); ++i)
	{
		const FCabMapLayer& One = Menu->Layers()[i];
		const double Top = SideY(Geometry, One.HighM), Low = SideY(Geometry, One.LowM);
		const bool bNow = i == Menu->Layer();
		Pen.Box(L + 18, FVector2D(14, Top + 2), FVector2D(SideWide - 28, Low - Top - 4), bNow ? Gold : FLinearColor(0.05f, 0.075f, 0.12f, 1.f));
		Pen.Text(L + 19, FVector2D(22, (Top + Low) / 2 - 10), One.Name, 13, bNow ? Dark : FLinearColor::White);
	}
	for (int32 i = 0; i < Mine.Stops.Num(); ++i)
	{
		const FVector2D P(SideWide - 28, SideY(Geometry, Mine.Stops[i].Place.Z));
		Pen.Box(L + 20, P - FVector2D(9, 9), FVector2D(18, 18), Dark);
		Pen.Middle(L + 21, P, FString::FromInt(i + 1), 11, Magenta);
	}
	{
		const double Y = SideY(Geometry, State.Place.Z);
		const TArray<FVector2D> Arrow = { FVector2D(0, Y - 9), FVector2D(16, Y), FVector2D(0, Y + 9) };
		Pen.Line(L + 21, Arrow, Dark, 8.f);
		Pen.Line(L + 22, Arrow, FLinearColor::White, 4.f);
	}

	// ---- What is picked, the places worth going to, and the keys
	const double X = Map.Max.X, Wide = Size.X - X, Left = X + Gap, Room = Wide - Gap * 2;
	Pen.Box(L + 17, FVector2D(X, 0), FVector2D(Wide, Size.Y), Panel);
	const FCabMapPlace Pick = Menu->Picked();
	Pen.Text(L + 18, FVector2D(Left, 20), Word(TEXT("map.title")), 26, FLinearColor::White);
	Pen.Text(L + 18, FVector2D(Left, 76), Pen.Fit(Pick.Kind == ECabMapKind::Marker ? Word(TEXT("map.kind.marker")) : Pick.Name, 19, Room), 19, Gold);
	Pen.Text(L + 18, FVector2D(Left, 108), Word(LookOf(Pick.Kind).Kind) + TEXT(", ") + Word(TEXT("flight.floor"), { { TEXT("floor"), FString::FromInt(FMath::RoundToInt(Pick.Place.Z / CabUnits::FloorM)) } }), 14, FLinearColor::White);
	Pen.Text(L + 18, FVector2D(Left, 132), Metres(FVector::Dist(Pick.Place, State.Place)), 14, FLinearColor::White);
	const int32 Queued = Mine.Stops.IndexOfByPredicate([&](const FCabStop& One) { return One.Id == Pick.Id; });
	if (Queued >= 0) { Pen.Text(L + 18, FVector2D(Left, 156), Word(TEXT("map.is_stop"), { { TEXT("number"), FString::FromInt(Queued + 1) } }), 14, Magenta); }
	else if (!Words.IsEmpty()) { Pen.Text(L + 18, FVector2D(Left, 156), Pen.Fit(Words, 14, Room), 14, Gold); }

	Pen.Text(L + 18, FVector2D(Left, RowsFrom - 38), Word(TEXT("map.places")), 15, Quiet);
	const int32 Rows = FMath::Min(RowsShown(Geometry), Menu->Listed().Num());
	for (int32 i = 0; i < Rows; ++i)
	{
		const FCabMapPlace& One = Menu->Places()[Menu->Listed()[i]];
		const FLook Look = LookOf(One.Kind);
		const double Y = RowsFrom + i * RowHigh;
		const bool bNow = Under && Under->Id == One.Id && Under->Kind == One.Kind;
		if (bNow) { Pen.Box(L + 18, FVector2D(Left - 6, Y), FVector2D(Room + 12, RowHigh - 3), FLinearColor(0.1f, 0.13f, 0.2f, 1.f)); }
		Pen.Box(L + 19, FVector2D(Left, Y + 4), FVector2D(22, 22), Look.Colour);
		DrawSign(Pen, L + 20, FVector2D(Left + 11, Y + 15), Look, One.Kind, 13);
		const FString Far = Metres(FVector::Dist(One.Place, State.Place));
		const double FarWide = Pen.Size(Far, 13).X;
		Pen.Text(L + 19, FVector2D(Left + 32, Y + 6), Pen.Fit(One.Name, 13, Room - 44 - FarWide), 13, FLinearColor::White);
		Pen.Text(L + 19, FVector2D(Left + Room - FarWide, Y + 6), Far, 13, Quiet);
	}
	TArray<FString> Keys;
	Word(Menu->OnGamepad() ? TEXT("map.keys_gamepad") : TEXT("map.keys_keyboard")).ParseIntoArray(Keys, TEXT(". "));
	if (For->CanStartAt(Pick.Id))
	{
		// The same button as towing, so it takes the place of that line
		const FString Start = Word(Menu->OnGamepad() ? TEXT("map.start_gamepad") : TEXT("map.start_keyboard"));
		FString Button;
		Start.Split(TEXT(":"), &Button, nullptr);
		Keys.RemoveAll([&](const FString& Its) { return Its.StartsWith(Button + TEXT(":"), ESearchCase::CaseSensitive); });
		Keys.Insert(Start, 0);
	}
	double Y = Size.Y - 24 - Keys.Num() * 26;
	const int32 Ways = Mine.Shortcuts.Num();
	Pen.Text(L + 18, FVector2D(Left, Y - 66), Word(TEXT("map.found_parking"), { { TEXT("count"), FString::FromInt(Mine.ParkingFound.Num()) } }), 13, Found);
	Pen.Text(L + 18, FVector2D(Left, Y - 44), Word(TEXT("map.found"), { { TEXT("done"), FString::FromInt(Mine.HidesFound.Num()) }, { TEXT("count"), FString::FromInt(Ways) } }), 13, Found);
	for (const FString& One : Keys)
	{
		Pen.Text(L + 18, FVector2D(Left, Y), Pen.Fit(One, 13, Room), 13, Quiet);
		Y += 26;
	}
	return L + 22;
}

// ---- One job on a small map

void SCabJobMap::Construct(const FArguments& Args, const UCabJobs* InFor)
{
	Job = Args._Job;
	For = InFor;
	ForceVolatile(true);
}

int32 SCabJobMap::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 L, const FWidgetStyle&, bool) const
{
	const UCabJobs* Me = For.Get();
	const ACabPawn* Cab = Me ? Cast<ACabPawn>(Me->GetOwner()) : nullptr;
	const UCabCity* City = UCabCity::Of(Me);
	const FVector2D Size = Geometry.GetLocalSize();
	const FPen Pen{ Out, Geometry };
	Pen.Box(L, FVector2D::ZeroVector, Size, FLinearColor(0.01f, 0.015f, 0.03f, 0.92f));
	const FCabJob* Its = Job ? Job() : nullptr;
	if (!Its || !Cab || !Cab->Flight() || !City) { return L; }
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabFlightState& State = Cab->Flight()->State;
	const FCabRouteNetwork& Network = City->Network();
	constexpr double LevelsWide = 96, LegendHigh = 78, Edge = 56;
	const FBox2D Map(FVector2D(0, 0), FVector2D(Size.X - LevelsWide, Size.Y - LegendHigh));

	struct FMark { FVector Place; FString Name; FString Sign; FLinearColor Colour; };
	TArray<FMark> Marks = { { Its->From.Place, Its->From.Name, TEXT("1"), FLinearColor(0.25f, 0.7f, 1.f) } };
	for (const FCabJobPlace& One : Its->Stops) { Marks.Add({ One.Place, One.Name, FString::FromInt(Marks.Num() + 1), Gold }); }
	if (Its->HasEnd()) { Marks.Add({ Its->To.Place, Its->To.Name, FString::FromInt(Marks.Num() + 1), Magenta }); }
	FBox2D All(ForceInit);
	All += FVector2D(State.Place);
	for (const FMark& One : Marks) { All += FVector2D(One.Place); }
	const FVector2D Centre = All.GetCenter();
	const double Zoom = FMath::Min3((Map.GetSize().X - Edge * 2) / FMath::Max(1.0, All.GetSize().X), (Map.GetSize().Y - Edge * 2) / FMath::Max(1.0, All.GetSize().Y), 0.35);
	auto At = [&](const FVector& Place) { return Map.GetCenter() + FVector2D(Place.X - Centre.X, Centre.Y - Place.Y) * Zoom; };

	Out.PushClip(FSlateClippingZone(Geometry.MakeChild(Map.GetSize(), FSlateLayoutTransform(Map.Min))));
	// The roads of the level where it starts
	const FString Layer = Network.LayerAt(Its->From.Place.Z);
	double LowM = 0, HighM = 0;
	TArray<TTuple<FString, double, double>> Levels;
	for (const FCabItem* One : Content->All(TEXT("map/districts/layers")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (!One->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2) { continue; }
		Levels.Emplace(Word(TEXT("layer.") + One->Id), (*Floors)[0]->AsNumber() * CabUnits::FloorM, (*Floors)[1]->AsNumber() * CabUnits::FloorM);
		if (One->Id == Layer) { LowM = Levels.Last().Get<1>(); HighM = Levels.Last().Get<2>(); }
	}
	for (const FCabItem* One : Content->All(TEXT("map/districts/districts")))
	{
		if (One->Text(TEXT("layer")) != Layer) { continue; }
		const FVector2D Wide(One->Number(TEXT("size_x")).Get(0), One->Number(TEXT("size_y")).Get(0));
		const FVector2D Corner = At(FVector(One->Number(TEXT("x")).Get(0) - Wide.X / 2, One->Number(TEXT("y")).Get(0) + Wide.Y / 2, 0));
		Pen.Box(L + 1, Corner, Wide * Zoom, FLinearColor(0.03f, 0.05f, 0.09f, 1.f));
		Pen.Text(L + 3, Corner + FVector2D(8, 5), One->Text(TEXT("name")), 11, FLinearColor(0.45f, 0.55f, 0.7f, 0.9f));
	}
	for (int32 i = 0; i < Network.Lines().Num(); ++i)
	{
		const FCabRouteLine& One = Network.Lines()[i];
		if (!One.bOfficial || !Network.IsOpen(i) || One.Around.Max.Z < LowM || One.Around.Min.Z > HighM) { continue; }
		TArray<FVector2D> Points;
		for (const FVector& Place : One.Path.Places) { Points.Add(At(Place)); }
		Pen.Line(L + 2, Points, One.Kind == TEXT("lane") ? FLinearColor(0.25f, 0.33f, 0.43f, 1.f) : Way, 2.f);
	}
	// To the start, and then the job itself, with a tip where it goes
	Pen.Line(L + 4, { At(State.Place), At(Marks[0].Place) }, FLinearColor(1.f, 1.f, 1.f, 0.35f), 2.f);
	for (int32 i = 1; i < Marks.Num(); ++i)
	{
		const FVector2D A = At(Marks[i - 1].Place), B = At(Marks[i].Place), Goes = (B - A).GetSafeNormal(), Beside(-Goes.Y, Goes.X), Tip = (A + B) / 2 + Goes * 7;
		Pen.Line(L + 5, { A, B }, FLinearColor::White, 3.f);
		if ((B - A).Size() > 60) { Pen.Line(L + 5, { Tip - Goes * 14 + Beside * 9, Tip, Tip - Goes * 14 - Beside * 9 }, FLinearColor::White, 3.f); }
	}
	auto Sign = [&](const FVector2D& P, const FMark& One, double Half)
	{
		Pen.Box(L + 7, P - FVector2D(Half + 2, Half + 2), FVector2D(Half + 2, Half + 2) * 2, Dark);
		Pen.Box(L + 8, P - FVector2D(Half, Half), FVector2D(Half, Half) * 2, One.Colour);
		Pen.Middle(L + 9, P, One.Sign, FMath::RoundToInt32(Half * 1.15), Dark);
	};
	for (const FMark& One : Marks) { Sign(At(One.Place), One, 12); }
	auto Cabin = [&](const FVector2D& P, double Turn)
	{
		const FVector2D Ahead(FMath::Cos(Turn), -FMath::Sin(Turn)), Right(-Ahead.Y, Ahead.X);
		const TArray<FVector2D> Arrow = { P + Ahead * 14, P - Ahead * 9 + Right * 9, P - Ahead * 4, P - Ahead * 9 - Right * 9, P + Ahead * 14 };
		Pen.Line(L + 10, Arrow, Dark, 7.f);
		Pen.Line(L + 11, Arrow, FLinearColor::White, 3.f);
	};
	Cabin(At(State.Place), FMath::DegreesToRadians(State.Nose));
	Out.PopClip();

	// How high each is
	const double Left = Map.Max.X, High = Map.GetSize().Y - 24;
	auto Y = [&](double Z) { return 12 + High * (1 - FMath::Clamp(Z / (1000 * CabUnits::FloorM), 0.0, 1.0)); };
	for (const auto& One : Levels)
	{
		const double Top = Y(One.Get<2>()), Low = Y(One.Get<1>());
		Pen.Box(L + 6, FVector2D(Left + 8, Top + 1), FVector2D(LevelsWide - 16, Low - Top - 2), FLinearColor(0.05f, 0.075f, 0.12f, 1.f));
		Pen.Text(L + 7, FVector2D(Left + 13, Top + 4), One.Get<0>(), 9, Quiet);
	}
	Cabin(FVector2D(Left + 24, Y(State.Place.Z)), 0);
	for (int32 i = 0; i < Marks.Num(); ++i) { Sign(FVector2D(Left + LevelsWide - 22 - (i % 2 == 0 && Marks.Num() > 1 ? 20 : 0), Y(Marks[i].Place.Z)), Marks[i], 8); }

	// Which is which. Only the first and the last have room for a name
	for (int32 i = 0; i < 2; ++i)
	{
		if (i == 1 && Marks.Num() < 2) { continue; }
		const FMark& One = i ? Marks.Last() : Marks[0];
		const double Row = Map.Max.Y + 10 + i * 32;
		const FString Floor = Word(TEXT("flight.floor"), { { TEXT("floor"), FString::FromInt(FMath::RoundToInt32(One.Place.Z / CabUnits::FloorM)) } });
		const double FloorWide = Pen.Size(Floor, 14).X;
		Sign(FVector2D(24, Row + 11), One, 10);
		Pen.Text(L + 7, FVector2D(44, Row), Pen.Fit(One.Name, 14, Size.X - 44 - 32 - FloorWide), 14, FLinearColor::White);
		Pen.Text(L + 7, FVector2D(Size.X - 16 - FloorWide, Row), Floor, 14, Quiet);
	}
	return L + 11;
}

// The one who hears of it may close this screen
void SCabMapScreen::After()
{
	const TSharedRef<SWidget> Keep = AsShared();
	OnChosen.ExecuteIfBound();
}

void SCabMapScreen::Tick(const FGeometry&, const double, const float Seconds) { Menu->Tick(FMath::Min(Seconds, 0.1f)); }

FReply SCabMapScreen::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Down(Event.GetKey(), Event.IsRepeat());
	Words.Reset();
	return FReply::Handled(); // Everything, so that nothing flies the cab from here
}
FReply SCabMapScreen::OnKeyUp(const FGeometry&, const FKeyEvent& Event)
{
	Menu->Up(Event.GetKey());
	After();
	return FReply::Handled();
}
FReply SCabMapScreen::OnAnalogValueChanged(const FGeometry&, const FAnalogInputEvent& Event)
{
	Menu->Axis(Event.GetKey(), Event.GetAnalogValue());
	return FReply::Handled();
}
FReply SCabMapScreen::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	bDown = Event.GetEffectingButton() == EKeys::LeftMouseButton;
	DraggedPx = 0;
	return FReply::Handled().CaptureMouse(SharedThis(this));
}
FReply SCabMapScreen::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2D P = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()), By = P - FVector2D(Geometry.AbsoluteToLocal(Event.GetLastScreenSpacePosition()));
	const FBox2D Map = MapBox(Geometry);
	if (By.IsZero()) { return FReply::Handled(); }
	if (bDown)
	{
		DraggedPx += By.Size();
		if (DraggedPx > 6) { Menu->Drag(By); }
	}
	if (Map.IsInside(P)) { Menu->Point(P - Map.GetCenter()); }
	return FReply::Handled();
}
FReply SCabMapScreen::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const FVector2D P = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
	const FBox2D Map = MapBox(Geometry);
	const bool bLeft = Event.GetEffectingButton() == EKeys::LeftMouseButton, bRight = Event.GetEffectingButton() == EKeys::RightMouseButton;
	const bool bClick = DraggedPx <= 6 && (bLeft || bRight);
	bDown = false;
	Words.Reset();
	if (bClick && Map.IsInside(P))
	{
		Menu->Point(P - Map.GetCenter());
		Menu->Click(bRight);
	}
	else if (bClick && P.X < SideWide)
	{
		for (int32 i = 0; i < Menu->Layers().Num(); ++i)
		{
			if (P.Y >= SideY(Geometry, Menu->Layers()[i].HighM) && P.Y < SideY(Geometry, Menu->Layers()[i].LowM)) { Menu->ClickLayer(i); }
		}
	}
	else if (bClick && P.Y >= RowsFrom)
	{
		const int32 Row = FMath::FloorToInt((P.Y - RowsFrom) / RowHigh);
		if (Row < RowsShown(Geometry)) { Menu->ClickRow(Row); }
	}
	After();
	return FReply::Handled().ReleaseMouseCapture();
}
FReply SCabMapScreen::OnMouseWheel(const FGeometry&, const FPointerEvent& Event)
{
	Menu->Wheel(Event.GetWheelDelta());
	return FReply::Handled();
}

// ---- What it does

void UCabJobs::OpenMap()
{
	ACabPlayerController* Me = Player();
	const UCabCity* City = UCabCity::Of(this);
	if (!Me || !bReady || !City || !City->IsOpen() || !Cab() || !Cab()->Flight()) { return; }
	bMapOpened = true;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	const FCabProgress& Mine = Owns();
	TArray<FCabMapLayer> Layers;
	for (const FCabItem* One : Content->All(TEXT("map/districts/layers")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (!One->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2) { continue; }
		FCabMapLayer Layer{ One->Id, Word(TEXT("layer.") + One->Id), (*Floors)[0]->AsNumber() * CabUnits::FloorM, (*Floors)[1]->AsNumber() * CabUnits::FloorM };
		double Lane = 0;
		Layer.LaneM = One->Fields->TryGetNumberField(TEXT("main_lane_floor"), Lane) ? Lane * CabUnits::FloorM : (Layer.LowM + Layer.HighM) / 2;
		Layers.Add(Layer);
	}
	if (Layers.IsEmpty()) { return; }
	TArray<FCabMapPlace> Places;
	if (Now && Now->Target()) { Places.Add({ Now->Target()->Id, Now->Target()->Name, Now->Target()->Layer, Now->Target()->Place, ECabMapKind::Goal }); }
	if (!Now)
	{
		const TArray<FCabJob>& Jobs = Pinned->Jobs();
		for (int32 i = 0; i < Jobs.Num(); ++i) { Places.Add({ Jobs[i].From.Id, Jobs[i].Title, Jobs[i].From.Layer, Jobs[i].From.Place, ECabMapKind::Job, i }); }
	}
	for (const FCabItem* One : Content->All(TEXT("map/places/places")))
	{
		const FString Kind = One->Text(TEXT("kind"));
		ECabMapKind Is = ECabMapKind::Stop;
		if (Kind == TEXT("garage")) { Is = ECabMapKind::Garage; }
		else if (Kind == TEXT("hiding") && Mine.HidesFound.Contains(One->Id)) { Is = ECabMapKind::Hiding; }
		else if (Kind == TEXT("landmark")) { Is = ECabMapKind::Landmark; }
		else if (Kind != TEXT("stop") && Kind != TEXT("passenger_stop")) { continue; }
		Places.Add({ One->Id, One->Text(TEXT("name")), One->Text(TEXT("layer")), PlaceOf(*One), Is });
	}
	// They open after mission 2, when the police learn to look for faces
	if (Numbers.TrialMissions >= 2)
	{
		for (const FCabLedge& One : CabLedges::Booths())
		{
			const FCabItem* Its = Content->Find(TEXT("map/places/places"), One.Stop);
			if (Its) { Places.Add({ One.Stop, Its->Text(TEXT("name")), Its->Text(TEXT("layer")), ACabBooths::WayIn(One), ECabMapKind::Booth }); }
		}
	}
	for (const FCabHidden& One : CabHidden::All())
	{
		if (Mine.Hints.Contains(One.Id) && !Mine.HiddenFound.Contains(One.Id)) { Places.Add({ One.Id, Word(TEXT("map.hint")), City->Network().LayerAt(One.Place.Z), One.Place + One.Out * 8, ECabMapKind::Hint }); }
	}
	for (const FCabMouth& One : CabMouths::All())
	{
		// A little way in, so that the GPS leads through the opening
		if (One.bOpen && Mine.ParkingFound.Contains(One.Id())) { Places.Add({ One.Id(), NameOf(One), City->Network().LayerAt(One.Place.Z), One.Place - One.Out * 4, ECabMapKind::Parking }); }
	}
	for (const FCabRouteLine& One : City->Network().Lines())
	{
		if (!One.IsColumn()) { continue; }
		const FVector From = One.Path.Places[0], Middle = One.Path.At((One.ColumnFromM + One.ColumnToM) / 2), To = One.Path.Places.Last();
		const bool bUp = To.Z > From.Z;
		Places.Add({ One.Id, Word(bUp ? TEXT("map.lift_up") : TEXT("map.lift_down"), { { TEXT("name"), Word(TEXT("layer.") + City->Network().LayerAt(To.Z)) } }), City->Network().LayerAt(From.Z), FVector(Middle.X, Middle.Y, From.Z), bUp ? ECabMapKind::LiftUp : ECabMapKind::LiftDown });
	}
	// The chutes that are built. Nobody finds a hole in a dark corner of the market by chance
	TArray<FString> Chutes = { Content->TuningText(TEXT("tubes.linen.in")).Get(FString()).TrimQuotes() };
	if (const TSharedPtr<FJsonValue> Those = Content->Value(TEXT("tuning"), TEXT("map.chutes")); Those && Those->Type == EJson::Array)
	{
		for (const TSharedPtr<FJsonValue>& Its : Those->AsArray()) { Chutes.Add(Its->AsString()); }
	}
	for (const FString& Its : Chutes)
	{
		const FCabRouteLine* One = City->Network().Lines().FindByPredicate([&](const FCabRouteLine& Line) { return Line.Id == Its; });
		if (!One) { continue; }
		const FVector Mouth = One->Path.Places[0] + FVector(0, 0, Content->Tuning(TEXT("map.chute_above_m")).Get(0));
		Places.Add({ One->Id, One->Name, City->Network().LayerAt(Mouth.Z), Mouth, ECabMapKind::Chute });
	}
	for (int32 i = 0; City->Lifts() && i < City->Lifts()->All().Num(); ++i)
	{
		const ACabLifts::FLift& Its = City->Lifts()->All()[i];
		for (int32 k = 0; k < Its.Floors.Num(); ++k)
		{
			double Heading;
			const FVector Doors = City->Lifts()->Before(i, k, Content->Tuning(TEXT("map.freight_before_m")).Get(0), Heading);
			Places.Add({ FString::Printf(TEXT("%s_%d"), *Its.Id, Its.Floors[k]), Word(TEXT("map.freight"), { { TEXT("name"), Its.Name }, { TEXT("floor"), FString::FromInt(Its.Floors[k]) } }), City->Network().LayerAt(Doors.Z), Doors, ECabMapKind::Freight });
		}
	}
	const TSharedRef<FCabMapMenu> Menu = MakeShared<FCabMapMenu>(MapNumbers, City->Network(), MoveTemp(Layers), MoveTemp(Places), Cab()->Flight()->State.Place, Me->KeysOf("city_map"));
	Menu->SetGamepad(Me->Cab()->LastDevice() == ECabDevice::Gamepad);
	const TSharedRef<SCabMapScreen> Screen = SNew(SCabMapScreen, Menu, this).OnChosen(FSimpleDelegate::CreateWeakLambda(this, [this, Menu] { MapChose(*Menu); }));
	if (Me->OpenOwn(Screen, FSimpleDelegate::CreateLambda([Menu] { Menu->ReleaseAll(); }))) { MapShown = Screen; }
}

void UCabJobs::MapChose(FCabMapMenu& Menu)
{
	using EKind = FCabMapChoice::EKind;
	const TOptional<FCabMapChoice> Chosen = Menu.Next();
	ACabPlayerController* Me = Player();
	if (!Chosen || !Me) { return; }
	TArray<FCabStop>& Stops = Owns().Stops;
	const FCabStop One{ Chosen->Place.Id, Chosen->Place.Kind == ECabMapKind::Marker ? Word(TEXT("map.kind.marker")) : Chosen->Place.Name, Chosen->Place.Place };
	auto Leave = [&]
	{
		MapShown.Reset();
		Me->CloseOwn();
	};
	switch (Chosen->Kind)
	{
	case EKind::Back: Leave(); return;
	case EKind::Garage: GoTo(TEXT("last_call")); Leave(); return;
	case EKind::Tow:
		if (!CanTow())
		{
			if (const TSharedPtr<SCabMapScreen> Screen = StaticCastSharedPtr<SCabMapScreen>(MapShown.Pin())) { Screen->Said(Word(TEXT("tow.not_now"))); }
			return;
		}
		MapShown.Reset();
		Me->CloseOwn();
		AskToTow(Chosen->Place.Id);
		return;
	case EKind::Jobs:
		MapShown.Reset();
		Me->CloseOwn();
		OpenBoard();
		return;
	case EKind::Clear:
		Stops.Reset();
		Follow();
		return;
	case EKind::Add:
	{
		const int32 Had = Stops.IndexOfByPredicate([&](const FCabStop& Its) { return Its.Id == One.Id; });
		if (Had >= 0) { Stops.RemoveAt(Had); }
		else if (Stops.Num() < MapNumbers.StopsMost) { Stops.Add(One); }
		else if (const TSharedPtr<SCabMapScreen> Screen = StaticCastSharedPtr<SCabMapScreen>(MapShown.Pin())) { Screen->Said(Word(TEXT("map.full"), { { TEXT("count"), FString::FromInt(MapNumbers.StopsMost) } })); }
		Follow();
		return;
	}
	case EKind::Go:
		if (Chosen->Place.Kind == ECabMapKind::Job && Pinned->Jobs().IsValidIndex(Chosen->Place.Job))
		{
			MapShown.Reset();
			Me->CloseOwn();
			ShowJob(FCabJob(Pinned->Jobs()[Chosen->Place.Job]), Chosen->Place.Job);
			return;
		}
		Stops.Reset();
		// Where the job goes anyway needs no stop of its own
		if (Chosen->Place.Kind != ECabMapKind::Goal) { Stops.Add(One); }
		Follow();
		Leave();
		return;
	}
}

// Not out of a job or away from the police, or it would be the easy way out of both
bool UCabJobs::CanTow() const
{
	return bReady && !Now && Cab() && Cab()->Flight() && !(Cab()->Damage() && Cab()->Damage()->IsWrecked()) && !(Wanted() && Wanted()->Heat() && Wanted()->Heat()->Hunt() != ECabHunt::None);
}

// Driver rank 12. As long as no licence keeps the cab out of a layer, all of them are open
bool UCabJobs::CanStartAt(const FString& Stop) const
{
	FVector Place;
	double Heading;
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	return CanTow() && CabGarage::HasReward(*Content, Owns(), TEXT("choose_start")) && CabStarts::At(*Content, Stop, Place, Heading);
}

bool UCabJobs::StartAt(const FString& Stop)
{
	FVector Place;
	double Heading;
	if (!CanStartAt(Stop) || !CabStarts::At(*FCabContent::Current(), Stop, Place, Heading)) { return false; }
	// Two players may choose the same one
	constexpr double ApartM = 7;
	const double Turned = FMath::DegreesToRadians(Heading);
	Cab()->PutAt(Place - FVector(FMath::Cos(Turned), FMath::Sin(Turned), 0) * ApartM * Player()->PlayerIndex(), Heading);
	Owns().Stops.Reset();
	Follow();
	UE_LOG(LogCabJobs, Log, TEXT("Started at %s"), *Stop);
	return true;
}

void UCabJobs::AskToTow(const FString& Stop)
{
	if (CanStartAt(Stop))
	{
		FCabListPage Choice;
		Choice.Title = FCabContent::Current()->Find(TEXT("map/places/places"), Stop)->Text(TEXT("name"));
		Choice.Text = Word(TEXT("map.start_ask"));
		Choice.Rows = { Word(TEXT("map.start_here")), Word(TEXT("tow.go")), Word(TEXT("pause.resume")) };
		Player()->OpenList(Choice, [this, Stop](int32 Row)
		{
			Close();
			if (Row == 0) { StartAt(Stop); }
			if (Row == 1) { Tow(); }
		});
		return;
	}
	FCabListPage Page;
	Page.Title = Word(TEXT("tow.go"));
	Page.Text = Word(TEXT("tow.ask"));
	Page.Rows = { Word(TEXT("tow.go")), Word(TEXT("pause.resume")) };
	Player()->OpenList(Page, [this](int32 Row)
	{
		Close();
		if (Row == 0) { Tow(); }
	});
}

bool UCabJobs::Tow()
{
	if (!CanTow() || !OnTow.IsBound()) { return false; }
	OnTow.Broadcast(Cab());
	Owns().Stops.Reset(); // They led somewhere from where the cab was
	Follow();
	Tell(Word(TEXT("tow.done")));
	UE_LOG(LogCabJobs, Log, TEXT("Towed home"));
	return true;
}

void UCabJobs::GoTo(const FString& PlaceId)
{
	const FCabItem* One = FCabContent::Current()->Find(TEXT("map/places/places"), PlaceId);
	if (!One) { return; }
	Owns().Stops = { { One->Id, One->Text(TEXT("name")), PlaceOf(*One) } };
	Follow();
}

// The player's own stops come before the job
void UCabJobs::Follow()
{
	if (!Navigator() || !Cab() || !Cab()->Flight()) { return; }
	TArray<FCabStop>& Stops = Owns().Stops;
	FString Reached;
	const FCabStops::EDo Do = Leading.Step(Stops, Cab()->Flight()->State.Place, Now.IsValid(), MapNumbers, Reached);
	if (!Reached.IsEmpty())
	{
		UE_LOG(LogCabJobs, Log, TEXT("Reached %s, %d stops to go"), *Reached, Stops.Num());
		News.Add(Word(TEXT("flight.stop_reached"), { { TEXT("place"), Reached } }));
	}
	if (Do == FCabStops::EDo::Go) { Navigator()->GoTo(Stops[0].Id, Stops[0].Place, Stops[0].Name); }
	else if (Do == FCabStops::EDo::Job) { GoingTo.Reset(); }
	else if (Do == FCabStops::EDo::Nowhere) { Navigator()->GoNowhere(); }
}

// The few that passengers wait in have a name of their own
FString UCabJobs::NameOf(const FCabMouth& Garage) const
{
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
	{
		bool bIn = false;
		if (One->Fields->TryGetBoolField(TEXT("in_garage"), bIn) && bIn && CabMouths::Within(PlaceOf(*One), MapNumbers.RoomM) == &Garage) { return One->Text(TEXT("name")); }
	}
	return Word(TEXT("map.parking"), { { TEXT("floor"), FString::FromInt(FMath::RoundToInt(Garage.Place.Z / CabUnits::FloorM)) } });
}

// Places that nobody tells them about go on the map once they have been there
void UCabJobs::Explore(double Seconds)
{
	ExploreInS -= Seconds;
	if (ExploreInS > 0) { return; }
	ExploreInS = 0.2;
	if (const FString In = GarageNear(); !In.IsEmpty()) { Owns().Garage = In; }
	const FVector Here = Cab()->Flight()->State.Place;
	const FCabRouteNetwork& Network = UCabCity::Of(this)->Network();
	auto Find = [&](TArray<FString>& All, const FString& Id, const TCHAR* Text, const FString& Name)
	{
		if (All.Contains(Id)) { return; }
		All.Add(Id);
		UE_LOG(LogCabJobs, Log, TEXT("Found %s"), *Id);
		News.Add(Word(Text, { { TEXT("name"), Name } }));
	};
	for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("kind")) == TEXT("hiding") && FVector::Dist(PlaceOf(*One), Here) <= MapNumbers.HidingWithinM) { Find(Owns().HidesFound, One->Id, TEXT("flight.found_hiding"), One->Text(TEXT("name"))); }
	}
	if (const FCabMouth* In = CabMouths::Within(Here, MapNumbers.RoomM)) { Find(Owns().ParkingFound, In->Id(), TEXT("flight.found_parking"), NameOf(*In)); }
	LookForHidden(Here);
	const int32 Line = Ways.Step(Network, Here, MapNumbers);
	if (Line != INDEX_NONE) { Find(Owns().Shortcuts, Network.Lines()[Line].Id, TEXT("flight.found_shortcut"), Network.Lines()[Line].Name.IsEmpty() ? Word(TEXT("flight.no_name")) : Network.Lines()[Line].Name); }
}
