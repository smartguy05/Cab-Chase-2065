#include "CabMapAreas.h"

#include "CabContent.h"
#include "CabProgress.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void CabMapAreas::Draw(FSlateWindowElementList& Out, const FGeometry& Geometry, int32 On, const FCabProgress& Me, const FString& Layer, double Scale, const FVector2D& Pointer, TFunctionRef<FVector2D(const FVector&)> At)
{
	static const FSlateBrush Round = [] { FSlateRoundedBoxBrush One(FLinearColor::White, 1.f); One.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius; return One; }();
	const FLinearColor Gold(0.95f, 0.65f, 0.1f);
	const TSharedRef<const FCabContent> Content = FCabContent::Current();
	// Over the signs of other places, so with a dark edge
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 13);
	Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.01f, 0.01f, 0.01f));
	constexpr double RoomPx = 110;
	const TArray<CabSearch::FArea> All = CabSearch::Areas(*Content, Me);
	const CabSearch::FArea* Under = nullptr;
	for (const CabSearch::FArea& One : All)
	{
		const double Far = FVector2D::Distance(At(One.Centre), Pointer);
		if (One.Layer == Layer && Far < One.RadiusM * Scale && (!Under || Far < FVector2D::Distance(At(Under->Centre), Pointer))) { Under = &One; }
	}
	for (const CabSearch::FArea& One : All)
	{
		if (One.Layer != Layer) { continue; }
		const FVector2D Middle = At(One.Centre);
		const double Half = One.RadiusM * Scale;
		FSlateDrawElement::MakeBox(Out, On, Geometry.ToPaintGeometry(FVector2D(Half * 2, Half * 2), FSlateLayoutTransform(Middle - FVector2D(Half, Half))), &Round, ESlateDrawEffect::None, Gold.CopyWithNewOpacity(0.2f));
		TArray<FVector2D> Edge;
		for (int32 i = 0; i <= 48; ++i) { Edge.Add(Middle + FVector2D(FMath::Cos(i * UE_DOUBLE_PI / 24), FMath::Sin(i * UE_DOUBLE_PI / 24)) * Half); }
		FSlateDrawElement::MakeLines(Out, On + 1, Geometry.ToPaintGeometry(), Edge, ESlateDrawEffect::None, Gold.CopyWithNewOpacity(0.8f), true, 2.f);
		if (&One != Under && Half < RoomPx) { continue; }
		const FString Words = Content->Fill(Content->Text(TEXT("map.search")).Get(FString()), { { TEXT("name"), Content->Text(TEXT("progress.") + One.Set).Get(FString()) }, { TEXT("floor"), FString::FromInt(One.Floor) } });
		FSlateDrawElement::MakeText(Out, On + 8, Geometry.ToPaintGeometry(FVector2D(600, 40), FSlateLayoutTransform(Middle + FVector2D(-Half, Half + 4))), Words, Font, ESlateDrawEffect::None, Gold);
	}
}
