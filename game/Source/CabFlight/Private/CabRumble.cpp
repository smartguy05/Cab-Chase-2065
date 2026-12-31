#include "CabRumble.h"

#include "CabContent.h"
#include "Dom/JsonObject.h"

bool FCabRumble::Read(const FCabContent& Content)
{
	Kinds.Reset();
	const TSharedPtr<FJsonValue> Its = Content.Value(TEXT("tuning"), TEXT("rumble"));
	const TSharedPtr<FJsonObject>* All = nullptr;
	if (!Its || !Its->TryGetObject(All)) { return false; }
	for (const auto& Pair : (*All)->Values)
	{
		const TArray<TSharedPtr<FJsonValue>>* Three = nullptr;
		if (!Pair.Value || !Pair.Value->TryGetArray(Three) || Three->Num() != 3) { return false; }
		Kinds.Add(FName(Pair.Key.ToView()), FVector((*Three)[0]->AsNumber(), (*Three)[1]->AsNumber(), (*Three)[2]->AsNumber()));
	}
	return true;
}

void FCabRumble::Tap(FName What, double Share, double Side)
{
	const FVector* Its = Kinds.Find(What);
	if (!Its || Its->Z <= 0 || Share <= 0) { return; }
	// The heavy motor sits on the left and the light one on the right, so the side that was not hit gets less
	const FVector2D Much = FVector2D(Its->X * (1 - 0.7 * FMath::Max(0.0, Side)), Its->Y * (1 - 0.7 * FMath::Max(0.0, -Side))) * FMath::Min(1.0, Share);
	Taps.Add({ Much, Its->Z, Its->Z });
}

void FCabRumble::Hold(FName What, double Share)
{
	if (const FVector* Its = Kinds.Find(What)) { Held = FVector2D::Max(Held, FVector2D(Its->X, Its->Y) * FMath::Clamp(Share, 0.0, 1.0)); }
}

FVector2D FCabRumble::Step(double Seconds)
{
	FVector2D Sum = Held;
	Held = FVector2D::ZeroVector;
	for (FTap& One : Taps)
	{
		// The strongest counts, or a scrape along a wall would add up. Each fades towards its end
		Sum = FVector2D::Max(Sum, One.Much * FMath::Sqrt(FMath::Max(0.0, One.LeftS / One.WholeS)));
		One.LeftS -= Seconds;
	}
	Taps.RemoveAll([](const FTap& One) { return One.LeftS <= 0; });
	return FVector2D(FMath::Clamp(Sum.X, 0.0, 1.0), FMath::Clamp(Sum.Y, 0.0, 1.0));
}
