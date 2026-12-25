#include "CabDebugSources.h"

#include "CabUnits.h"
#include "GameFramework/Pawn.h"

bool CabDebug::TeleportPawn(APawn* Pawn, const FVector& Metres, FString& Why)
{
	if (!Pawn)
	{
		Why = TEXT("debug.no_pawn");
		return false;
	}
	// Without a sweep, or it would stop at the first wall on the way
	const bool bMoved = Pawn->SetActorLocation(CabUnits::ToUnreal(Metres), false, nullptr, ETeleportType::TeleportPhysics);
	if (!bMoved) { Why = TEXT("debug.cannot_move"); }
	return bMoved;
}

FCabDebugFrameTimes::FCabDebugFrameTimes(int32 InKeep) : Keep(FMath::Max(1, InKeep)) {}

void FCabDebugFrameTimes::Add(double Seconds)
{
	if (!FMath::IsFinite(Seconds) || Seconds <= 0) { return; }
	if (Times.Num() == Keep) { Times.RemoveAt(0, EAllowShrinking::No); }
	Times.Add(Seconds);
}

FCabDebugFrames FCabDebugFrameTimes::Get() const
{
	FCabDebugFrames Out;
	Out.Count = Times.Num();
	for (const double Seconds : Times)
	{
		Out.AverageMs += Seconds * 1000 / Times.Num();
		Out.WorstMs = FMath::Max(Out.WorstMs, Seconds * 1000);
	}
	return Out;
}
