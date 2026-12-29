#include "CabDamageOutline.h"

#include "Dom/JsonObject.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Serialization/JsonSerializer.h"
#include "Styling/CoreStyle.h"

namespace
{
	constexpr double OutlineS = 5;       // screens.md
	constexpr double FullAtPercent = 45; // Where the last damage shape is fully on
	constexpr double EndShare = 0.22;    // How much of the cab is its front, and how much its rear
	constexpr double GapPx = 2;
	constexpr double Crumple = 0.3;      // Of the width
}

const FCabOutline* FCabOutline::Of(const FString& Cab)
{
	static const TMap<FString, FCabOutline> All = []
	{
		TMap<FString, FCabOutline> Out;
		FString Text;
		TSharedPtr<FJsonObject> Root;
		FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("Outlines/cabs.json")));
		if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root) { return Out; }
		for (const auto& One : Root->Values)
		{
			const TSharedPtr<FJsonObject>* Parts = nullptr;
			if (!One.Value->TryGetObject(Parts)) { continue; }
			auto Read = [&](const TCHAR* Name)
			{
				TArray<FVector2D> Slices;
				const TArray<TSharedPtr<FJsonValue>>* Found = nullptr;
				if (!(*Parts)->TryGetArrayField(Name, Found)) { return Slices; }
				for (const TSharedPtr<FJsonValue>& Slice : *Found)
				{
					const TArray<TSharedPtr<FJsonValue>>* Sides = nullptr;
					Slices.Add(Slice->TryGetArray(Sides) && Sides->Num() == 2 ? FVector2D((*Sides)[0]->AsNumber(), (*Sides)[1]->AsNumber()) : FVector2D::ZeroVector);
				}
				return Slices;
			};
			FCabOutline Made{ Read(TEXT("body")), Read(TEXT("cabin")) };
			if (Made.Body.Num() > 4 && Made.Body.Num() == Made.Cabin.Num()) { Out.Add(FString(One.Key), MoveTemp(Made)); }
		}
		return Out;
	}();
	// Somebody's own cab is shown as the Hackney
	const FCabOutline* Found = All.Find(Cab);
	return Found ? Found : All.Find(TEXT("hackney"));
}

void SCabDamageOutline::Construct(const FArguments&, const ACabPawn* InCab)
{
	Cab = InCab;
	SetCanTick(false);
	ForceVolatile(true);
}

int32 SCabDamageOutline::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	const ACabPawn* Me = Cab.Get();
	const FCabDamageModel* Hurt = Me ? Me->Damage() : nullptr;
	const FCabOutline* Shape = Me && Me->Flight() ? FCabOutline::Of(Me->Flight()->Numbers().Cab) : nullptr;
	if (!Hurt || !Shape || (Hurt->IsUnscratched() && Me->SinceHurt() > OutlineS)) { return Layer; }

	const int32 Count = Shape->Body.Num(), End = FMath::RoundToInt(Count * EndShare);
	const double Long = Geometry.GetLocalSize().Y, Middle = Geometry.GetLocalSize().X / 2, Step = Long / Count;
	auto Bad = [&](ECabArea Area) { return FMath::Clamp(Hurt->At(Area) / FullAtPercent, 0.0, 1.0); };
	auto Paint = [&](ECabArea Area) { return FMath::Lerp(FLinearColor(0.75f, 0.8f, 0.86f, 0.6f), FLinearColor(1.f, 0.1f, 0.02f, 1.f), Bad(Area)); };
	// The same bump always, or the picture would tremble
	auto Bump = [](int32 Slice, int32 Side) { return FMath::Frac(FMath::Sin(Slice * 12.9898 + Side * 78.233) * 43758.5453); };

	// The edges of slice k: outer left, inner left, inner right and outer right
	struct FEdges { double L, IL, IR, R; };
	auto At = [&](int32 k)
	{
		k = FMath::Clamp(k, 0, Count - 1);
		const ECabArea Ends = k < End ? ECabArea::Front : ECabArea::Rear;
		const bool bEnd = k < End || k >= Count - End;
		const FVector2D& B = Shape->Body[k];
		const FVector2D& C = Shape->Cabin[k];
		const double BadL = Bad(bEnd ? Ends : ECabArea::Left), BadR = Bad(bEnd ? Ends : ECabArea::Right);
		// A van is all cabin, but its sides must still show
		auto Inner = [&](double Reach, double Wide) { return FMath::Min(Reach > 0 ? Reach : Wide * 0.55, Wide * 0.68) * Long; };
		return FEdges{ Middle - B.X * Long * (1 - Crumple * BadL * Bump(k, 0)), Middle - Inner(C.X, B.X), Middle + Inner(C.Y, B.Y), Middle + B.Y * Long * (1 - Crumple * BadR * Bump(k, 1)) };
	};

	TArray<FSlateVertex> Corners;
	TArray<SlateIndex> Order;
	const FSlateRenderTransform Where = Geometry.ToPaintGeometry().GetAccumulatedRenderTransform();
	auto Quad = [&](double X0, double X1, double Y0, double U0, double U1, double Y1, const FLinearColor& Colour)
	{
		const SlateIndex First = Corners.Num();
		const FColor Is = Colour.ToFColor(true);
		for (const FVector2f& One : { FVector2f(X0, Y0), FVector2f(X1, Y0), FVector2f(U0, Y1), FVector2f(U1, Y1) })
		{
			Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Where, One, FVector2f(0.5f, 0.5f), Is));
		}
		for (const int32 i : { 0, 1, 2, 2, 1, 3 }) { Order.Add(First + i); }
	};
	for (int32 k = 0; k < Count; ++k)
	{
		const FEdges A = At(k), B = At(k + 1);
		// A small gap where one area ends
		const double Y0 = k * Step + (k == End || k == Count - End ? GapPx : 0), Y1 = (k + 1) * Step;
		if (k < End || k >= Count - End)
		{
			// The line between them must not lean over to the sides' own edge
			const FEdges& Next = k == End - 1 || k == Count - 1 ? A : B;
			Quad(A.L, A.R, Y0, Next.L, Next.R, Y1, Paint(k < End ? ECabArea::Front : ECabArea::Rear));
			continue;
		}
		const FEdges& Next = k == Count - End - 1 ? A : B;
		Quad(A.L, A.IL - GapPx, Y0, Next.L, Next.IL - GapPx, Y1, Paint(ECabArea::Left));
		Quad(A.IR + GapPx, A.R, Y0, Next.IR + GapPx, Next.R, Y1, Paint(ECabArea::Right));
		// The roof lies higher, so it is lighter
		FLinearColor Roof = Paint(ECabArea::Roof);
		Roof.A = FMath::Min(1.f, Roof.A + 0.25f);
		Quad(A.IL, A.IR, Y0, Next.IL, Next.IR, Y1, Roof);
	}
	const FSlateResourceHandle White = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("GenericWhiteBox"));
	FSlateDrawElement::MakeCustomVerts(Out, Layer + 1, White, Corners, Order, nullptr, 0, 0);

	// The underside cannot be seen from above. It is the line around the cab, which gets thicker
	TArray<FVector2D> Round;
	for (int32 k = 0; k < Count; ++k) { Round.Add(FVector2D(At(k).L - 4, (k + 0.5) * Step)); }
	for (int32 k = Count - 1; k >= 0; --k) { Round.Add(FVector2D(At(k).R + 4, (k + 0.5) * Step)); }
	Round[0].Y = Round.Last().Y = -4;
	Round[Count - 1].Y = Round[Count].Y = Long + 4;
	const FVector2D Start = Round[0];
	Round.Add(Start);
	FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Round, ESlateDrawEffect::None, FLinearColor(0, 0, 0, 0.5f), true, 5.f + 4.f * Bad(ECabArea::Underside));
	FSlateDrawElement::MakeLines(Out, Layer + 1, Geometry.ToPaintGeometry(), Round, ESlateDrawEffect::None, Paint(ECabArea::Underside), true, 1.5f + 4.f * Bad(ECabArea::Underside));
	return Layer + 1;
}
