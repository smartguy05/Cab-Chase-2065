#include "CabGaps.h"

#include "CabContent.h"

namespace
{
	// Where it goes through X = 0, if it does
	bool Crosses(const FVector& From, const FVector& To, FVector& Out)
	{
		if ((From.X < 0) == (To.X < 0)) { return false; }
		Out = FMath::Lerp(From, To, From.X / (From.X - To.X));
		return true;
	}
}

FString CabGaps::Word(const FCabContent& Content, const FString& Id, const TCHAR* Which)
{
	const TSharedPtr<FJsonValue> Its = Content.Value(TEXT("tuning"), TEXT("gaps.those.") + Id + TEXT(".") + Which);
	return Its && Its->Type == EJson::String ? Its->AsString() : FString();
}

bool CabGaps::ThroughSlot(const FVector& From, const FVector& To, double WideM, double HighM)
{
	FVector At;
	return Crosses(From, To, At) && FMath::Abs(At.Y) < WideM / 2 && FMath::Abs(At.Z) < HighM / 2;
}

bool CabGaps::BetweenSpokes(const FVector& From, const FVector& To, int32 Spokes, double HubM, double RimM, double ClearM)
{
	FVector At;
	if (Spokes <= 0 || !Crosses(From, To, At)) { return false; }
	const double Far = FVector2D(At.Y, At.Z).Size(), Angle = FMath::Atan2(At.Z, At.Y), Each = UE_DOUBLE_TWO_PI / Spokes;
	const double Off = FMath::Abs(Angle - FMath::RoundToDouble(Angle / Each) * Each);
	return Far > HubM + ClearM && Far < RimM - ClearM && Far * FMath::Sin(Off) > ClearM;
}

bool CabGaps::FRun::Step(double AlongM, double LongM, double Share, bool bQuick)
{
	if (!bQuick) { bIn = false; return false; }
	if (!bIn) { FromM = ToM = AlongM; }
	bIn = true;
	FromM = FMath::Min(FromM, AlongM);
	ToM = FMath::Max(ToM, AlongM);
	if (ToM - FromM < LongM * Share) { return false; }
	bIn = false;
	return true;
}

bool CabGaps::FWeave::Step(int32 Opening, bool bToFront, int32 Openings, int32 Ends, int32 Skip)
{
	const int32 By = Opening - Last;
	// On to one of the next, the same way along the row, and back to the side that they came from before
	const bool bOn = Last != INDEX_NONE && bToFront != bFront && By != 0 && FMath::Abs(By) <= Skip + 1 && (Way == 0 || (By > 0) == (Way > 0));
	if (bOn)
	{
		Way = By > 0 ? 1 : -1;
		Last = Opening, bFront = bToFront;
		if (Way > 0 ? Opening < Openings - Ends : Opening >= Ends) { return false; }
		Last = INDEX_NONE;
		return true;
	}
	// This may be a new beginning
	const bool bLow = Opening < Ends, bHigh = Opening >= Openings - Ends;
	Last = bLow || bHigh ? Opening : INDEX_NONE;
	Way = bLow ? 1 : -1;
	bFront = bToFront;
	return false;
}

double CabGaps::Joined(bool bSecond, double AlongM, double LongM, double EachM)
{
	return bSecond ? FMath::Min(AlongM, EachM) : FMath::Max(AlongM - LongM, -EachM);
}

bool CabGaps::BetweenTwo(const FVector& FromA, const FVector& FromB, double LongM, double HighM, double AsideM)
{
	auto Beside = [&](const FVector& One) { return FMath::Abs(One.X) < LongM / 2 && FMath::Abs(One.Z) < HighM / 2 && FMath::Abs(One.Y) < AsideM; };
	// They go opposite ways, so whoever is between them is on the same side of both
	return Beside(FromA) && Beside(FromB) && FromA.Y * FromB.Y > 0;
}
