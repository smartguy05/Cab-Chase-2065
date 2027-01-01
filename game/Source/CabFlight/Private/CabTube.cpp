#include "CabTube.h"
#include "CabContent.h"

namespace
{
	double Heading(const FVector& Way) { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); }
	FVector Level(const FVector& Way) { return FVector(Way.X, Way.Y, 0); }
	constexpr double Pushes = 0.3;
	constexpr double StopsMs2 = 180; // Of a cab that comes down on a chute
}

bool FCabTubeNumbers::Read(const FCabContent& Content, FCabTubeNumbers& Out, FString& OutProblem)
{
	TArray<FString> Missing;
	auto N = [&](const TCHAR* Name)
	{
		const TOptional<double> Found = Content.Tuning(FString(TEXT("tubes.")) + Name);
		if (!Found) { Missing.Add(FString(TEXT("tubes.")) + Name); }
		return Found.Get(0);
	};
	Out.CatchM = N(TEXT("catch_m"));
	Out.AboveM = N(TEXT("above_m"));
	Out.HoverM = N(TEXT("hover_m"));
	Out.WithinM = N(TEXT("within_m"));
	Out.AlignMs = N(TEXT("align_ms"));
	Out.EnterMs = N(TEXT("enter_ms"));
	Out.DownMs = N(TEXT("down_ms"));
	Out.OutMs = N(TEXT("out_ms"));
	Out.SlowMs2 = N(TEXT("slow_ms2"));
	Out.KeepM = N(TEXT("keep_m"));
	Out.LipM = N(TEXT("lip_m"));
	Out.PipeLeastMs = N(TEXT("pipe_least_ms"));
	Out.BendMs = N(TEXT("bend_ms"));
	Out.PipeMostMs = N(TEXT("pipe_most_ms"));
	Out.PipeBoostMs = N(TEXT("pipe_boost_ms"));
	if (Missing.Num()) { OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", ")); }
	return Missing.IsEmpty();
}

void FCabTubeRide::Rest(FCabFlightInput& In)
{
	bRests &= In.Climb < -Pushes || In.bHardDrop;
	if (!bRests) { return; }
	In.Climb = 0;
	In.bHardDrop = false;
}

bool FCabTubeRide::Step(const FCabTube& Tube, const FCabTubeNumbers& N, bool bOnNose, double Dt, FCabFlightState& S, FCabFlightInput& In)
{
	auto TurnTo = [&](double To, double Seconds)
	{
		S.Nose = FMath::UnwindDegrees(S.Nose + CabFlight::TurnBetween(S.Nose, To) * (1 - FMath::Exp(-Dt / Seconds)));
	};
	auto Aside = [&](const FVector& Ms) { In.Draw = S.Drawn = Ms; };
	// So that it can still get slower in time
	auto By = [&](double Ms, double LeftM) { return FMath::Sqrt(Ms * Ms + 2 * N.SlowMs2 * FMath::Max(0.0, LeftM)); };
	if (Tube.bChute)
	{
		bAlong = bEnters = bInside = false;
		const FVector Off = Level(Tube.Middle - S.Place);
		const double Above = -Tube.AlongM;
		// Also a cab that is nose down already goes in only over the middle
		if (Above > (bOnNose ? -1 : -3))
		{
			if (In.Climb > Pushes || Off.Size() > N.CatchM || Above > N.AboveM) { Leave(); return false; }
			bCaught |= In.Climb < -Pushes || In.bHardDrop;
			if (!bCaught) { return false; }
			bOver = Off.Size() < N.WithinM * (bOver ? 2 : 1);
			bEnters = bOver;
			// What it brought along is gone at once, or a touch of the rim would count as a crash at that speed
			S.Speed = 0;
			// The rim stands up around the opening, so whoever is low beside it goes up first
			constexpr double RimM = 4, FreeM = 2;
			if (!bOver) { S.Rise = FMath::Max(S.Rise, -FMath::Sqrt(2 * StopsMs2 * FMath::Max(0.0, Above - RimM))); }
			const double Over = Off.Size() < N.WithinM * 2 ? 1 : FMath::Clamp((Above - RimM) / FreeM, 0.0, 1.0);
			Aside((Off * 3).GetClampedToMaxSize(N.AlignMs) * Over - Level(S.Velocity()));
			TurnTo(Heading(Tube.Out), 0.4);
			In.LiftMs = bOver ? -N.EnterMs : FMath::Clamp((N.HoverM - Above) * 2, -N.AlignMs, N.AlignMs / 2);
			In.LiftMs2 = StopsMs2 / 3; // Height() slows three times as hard as it speeds up
			In.Steer = In.Climb = In.Accelerate = In.Brake = 0;
			In.bHardDrop = In.bBoost = In.bDrift = false;
			In.bLift = true;
			return true;
		}
		// Whoever flies past below the mouth is not in the chute
		if (Tube.bStops && !bCaught && !bOnNose && Tube.LeftM <= N.LipM) { Leave(); return false; }
		bCaught = bOver = true;
		// Between its walls the cab keeps to the middle line, also where a chute leans. Without that it scraped down one side
		bEnters = bInside = Tube.LeftM > N.LipM;
		bRests = Tube.bStops && !bInside;
		TurnTo(Heading(Tube.Out), 0.4);
		if (bInside)
		{
			S.Speed = 0;
			Aside((Off * 6).GetClampedToMaxSize(N.AlignMs) + Level(Tube.Way) * (S.Rise / FMath::Min(-0.5, Tube.Way.Z)));
		}
		else { S.Speed *= FMath::Exp(-4 * Dt); }
		In.Steer = In.Accelerate = 0;
		In.bBoost = In.bDrift = false;
		constexpr double RestsMs = 1, RestsM = 2; // So slow, and so far before the end, it lets go
		const double End = Tube.bStops ? By(RestsMs, Tube.LeftM - RestsM) : By(N.OutMs, Tube.LeftM);
		if (bRests) { In.bHardDrop = false; }
		// Whoever lets go of everything falls faster, and waits for nothing
		if (In.bHardDrop && -S.Rise < End) { return true; }
		In.bHardDrop = false;
		if (In.Climb > Pushes) { return true; }
		const double Wait = Tube.FreeM < UE_DOUBLE_BIG_NUMBER ? By(0, Tube.FreeM - N.KeepM) : UE_DOUBLE_BIG_NUMBER;
		In.LiftMs = -FMath::Min3(N.DownMs, End, Wait) * (1 - In.Brake);
		In.LiftMs2 = N.SlowMs2 * 1.5;
		In.Climb = In.Brake = 0;
		return true;
	}

	bCaught = bOver = bEnters = bInside = false;
	const double Flat = Level(Tube.Way).Size();
	if (Flat < 0.2) { bAlong = false; return false; }
	const double To = Heading(Tube.Way), Turned = FMath::Abs(CabFlight::TurnBetween(S.Nose, To));
	const FVector Off = Tube.Middle - S.Place;
	const FVector Across = Off - Tube.Way * FVector::DotProduct(Off, Tube.Way);
	constexpr double MouthM = 11, ThereM = 1.5;
	if (!bAlong && Tube.bUnderChute && Tube.AlongM < MouthM && Across.Size() > ThereM)
	{
		// Out of a chute, or beside the mouth. First to the middle, whatever the player pushes, or it would miss the pipe
		const FVector Ms = Off.GetSafeNormal() * N.OutMs;
		TurnTo(To, 0.3);
		S.Speed = 0;
		S.Rise = In.LiftMs = Ms.Z;
		In.LiftMs2 = 200;
		Aside(Level(Ms));
		In.Steer = In.Climb = In.Accelerate = In.Brake = 0;
		In.bHardDrop = In.bBoost = In.bDrift = false;
		return true;
	}
	// Out of its near end, or before it and on the way to somewhere else
	if (!Tube.bUnderChute && Tube.AlongM <= 0 && (bAlong ? Goes < 0 : Turned > 90)) { bAlong = false; return false; }
	if (!bAlong)
	{
		// Before a funnel somebody may only look at it
		constexpr double PullsMs = 2;
		if (Tube.bFunnel && Tube.AlongM <= 0 && In.Accelerate < 0.1 && FVector::DotProduct(S.Velocity(), Tube.Way) < PullsMs) { return false; }
		// Whoever only passes its mouth, or turns round there, is left alone
		constexpr double EndsM = 15, AcrossDeg = 60;
		if (!Tube.bUnderChute && FMath::Min(Tube.AlongM, Tube.LeftM) < EndsM && FMath::Abs(Turned - 90) < 90 - AcrossDeg) { return false; }
		// Whoever comes out of a chute goes on with the speed of the fall
		constexpr double StartM = 25;
		const bool bFell = Tube.bUnderChute && Tube.AlongM < StartM;
		Goes = bFell || Turned < 90 ? 1 : -1;
		if (bFell) { S.Speed = FMath::Max(S.Speed, FMath::Max(N.OutMs, S.Velocity().Size()) * Flat); }
		bAlong = true;
		MostMs = N.PipeMostMs;
	}
	// Nearly at a standstill they may turn round
	constexpr double StandsMs = 3;
	const bool bTurns = FMath::Abs(S.Speed) < StandsMs && FMath::Abs(In.Steer) > 0.5;
	if (bTurns) { Goes = Turned < 90 ? 1 : -1; }
	else
	{
		TurnTo(Goes > 0 ? To : To + 180, 0.1);
		S.Travel = S.Nose;
		In.Steer = 0;
	}
	if (Goes < 0 && Tube.BlowsMs > 0)
	{
		constexpr double BlowsMs2 = 30;
		In.Accelerate = In.Brake = 0;
		In.bBoost = false;
		S.Speed = FMath::Max(-Tube.BlowsMs, S.Speed - BlowsMs2 * Dt);
	}
	else if (In.Brake < 0.05 && S.Speed < FMath::Min(N.PipeLeastMs, N.BendMs) && !bTurns) { In.Accelerate = FMath::Max(In.Accelerate, 0.7); }
	// Into a narrow mouth nobody goes faster than they get to the middle of it
	const double Aims = Goes > 0 && Tube.AlongM < 0 && Across.Size() > 0.3 ? FMath::Max(N.EnterMs / 2, -Tube.AlongM * N.AlignMs / Across.Size() / 2) : UE_DOUBLE_BIG_NUMBER;
	if (Tube.bFunnel) { S.Speed = FMath::Min(S.Speed, Aims); }
	const double Room = FMath::Min(By(N.BendMs, Tube.BendM), By(N.OutMs, Goes > 0 ? Tube.LeftM : FMath::Max(0.0, Tube.AlongM)));
	// No boost where the cab must slow down, or it would look faster than it is
	if (Room < N.PipeMostMs) { In.bBoost = false; }
	MostMs = In.bBoost && S.bBoosting ? N.PipeBoostMs : FMath::Max(N.PipeMostMs, MostMs - N.SlowMs2 * Dt);
	In.MostTurnMs = FMath::Min(MostMs, Room);
	Aside((Across * 6).GetClampedToMaxSize(N.AlignMs));
	S.Rise = S.Speed * Goes * Tube.Way.Z / Flat;
	In.LiftMs = S.Rise;
	In.LiftMs2 = 200;
	In.Climb = 0;
	In.bHardDrop = In.bDrift = false;
	return true;
}
