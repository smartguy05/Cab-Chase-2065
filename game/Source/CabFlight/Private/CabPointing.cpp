#include "CabPointing.h"

#include "CabContent.h"

bool FCabPointNumbers::Read(const FCabContent& Content, FCabPointNumbers& Out, FString& OutProblem)
{
	TArray<FString> Bad;
	auto N = [&Content, &Bad](const TCHAR* Path, double Most)
	{
		const double Found = Content.Tuning(Path).Get(0);
		if (!(Found > 0 && Found <= Most)) { Bad.Add(Path); }
		return Found;
	};
	FCabPointNumbers T;
	T.DegPerPixel = N(TEXT("flight.mouse.deg_per_pixel"), 10);
	T.SideDeg = N(TEXT("flight.mouse.side_deg"), 170);
	T.UpDeg = N(TEXT("flight.mouse.up_deg"), 80); // Straight up has no heading
	T.DownDeg = N(TEXT("flight.mouse.down_deg"), 85);
	T.SettleS = N(TEXT("flight.mouse.settle_s"), 5);
	T.LookSideDeg = N(TEXT("camera.look_deg"), 180);
	T.LookUpDeg = N(TEXT("flight.mouse.look_up_deg"), 80);
	T.StickLeadDeg = N(TEXT("flight.stick.lead_deg"), 60);
	T.StickUpDeg = N(TEXT("flight.stick.up_deg"), 80);
	T.StickDownDeg = N(TEXT("flight.stick.down_deg"), 85);
	T.StickEaseS = N(TEXT("flight.stick.ease_s"), 1);
	T.StickStraight = N(TEXT("flight.stick.straight"), 0.9);
	T.StickLevelDeg = N(TEXT("flight.stick.level_within_deg"), 30);
	T.StickUpDegS = N(TEXT("flight.stick.up_deg_per_s"), 720);
	T.StickLookDegS = N(TEXT("flight.stick.look_deg_per_s"), 720);
	T.StickLooksFrom = N(TEXT("flight.stick.looks_from"), 1);
	T.StickPower = N(TEXT("flight.stick.power"), 4);
	T.StickTakesOver = N(TEXT("flight.stick.takes_over"), 0.9);
	if (T.DownDeg < T.UpDeg) { Bad.Add(TEXT("flight.mouse.down_deg (below up_deg)")); }
	if (!Bad.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing or cannot work: ") + FString::Join(Bad, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

void FCabPointer::Reset(const FCabFlightState& Cab)
{
	Heading = Cab.Nose;
	Pitch = 0;
	Around = Push = FVector2D::ZeroVector;
	bClimbsByKey = bSteersByKey = bLooks = false;
}

FVector2D FCabPointer::Move(FVector2D Pixels, bool bLookAround, const FCabFlightState& Cab, const FCabPointNumbers& Point)
{
	// Right makes a heading smaller
	const FVector2D Turn(-Pixels.X * Point.DegPerPixel, Pixels.Y * Point.DegPerPixel);
	if (bLookAround)
	{
		const FVector2D Before = Around;
		Around.X = FMath::Clamp(Around.X + Turn.X, -Point.LookSideDeg, Point.LookSideDeg);
		Around.Y = FMath::Clamp(Around.Y + Turn.Y, -Point.LookUpDeg, Point.LookUpDeg);
		return Around - Before;
	}
	Around = FVector2D::ZeroVector;
	const double Side = CabFlight::TurnBetween(Cab.Nose, Heading), OldPitch = Pitch;
	const double NewSide = bLooks ? Side + Turn.X : FMath::Clamp(Side + Turn.X, -Point.SideDeg, Point.SideDeg);
	Heading = FMath::UnwindDegrees(Cab.Nose + NewSide);
	// Falling is straight down whatever you point at, so it only steers
	if (!Cab.bDropping && !Cab.bCatching) { Pitch = FMath::Clamp(Pitch + Turn.Y, -Point.DownDeg, Point.UpDeg); }
	return FVector2D(NewSide - Side, Pitch - OldPitch);
}

FVector2D FCabPointer::Stick(FVector2D Held, double Seconds, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabPointNumbers& Point)
{
	const double X = FMath::Abs(Held.X), Y = FMath::Abs(Held.Y);
	if (Y < X * Point.StickStraight) { Held.Y = 0; }
	else if (X < Y * Point.StickStraight) { Held.X = 0; }
	auto Shape = [&Point](double Much) { return FMath::Sign(Much) * FMath::Pow(FMath::Min(1.0, FMath::Abs(Much)), Point.StickPower); };
	Push.X = CabFlight::Ease(Push.X, Shape(Held.X), Seconds, Point.StickEaseS);
	Push.Y = CabFlight::Ease(Push.Y, Shape(Held.Y), Seconds, Point.StickEaseS);
	if (Held.IsZero() && Push.Size() < 0.01) { Push = FVector2D::ZeroVector; }

	const double Side = CabFlight::TurnBetween(Cab.Nose, Heading), OldPitch = Pitch;
	double NewSide = Side;
	if (Push.X != 0)
	{
		const double Rate = bLooks ? Point.StickLookDegS : Flight.TurnRate(Cab, Push.X);
		// What a mouse pointed further away is not pulled back
		const double Most = bLooks ? 360 : FMath::Max(Point.StickLeadDeg, FMath::Abs(Side));
		NewSide = FMath::Clamp(Side - Push.X * Rate * Seconds, -Most, Most);
		Heading = FMath::UnwindDegrees(Cab.Nose + NewSide);
	}
	if (!Cab.bDropping && !Cab.bCatching)
	{
		if (Push.Y != 0) { Pitch = FMath::Clamp(Pitch + Push.Y * Point.StickUpDegS * Seconds, FMath::Min(Pitch, -Point.StickDownDeg), FMath::Max(Pitch, Point.StickUpDeg)); }
		else if (FMath::Abs(Pitch) < Point.StickLevelDeg) { Pitch = CabFlight::Ease(Pitch, 0, Seconds, Point.StickEaseS * 3); }
	}
	return FVector2D(NewSide - Side, Pitch - OldPitch);
}

void FCabPointer::Fly(FCabFlightInput& Input, bool bSteerKey, bool bClimbKey, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabPointNumbers& Point)
{
	bSteersByKey = bSteerKey;
	if (bSteerKey) { Heading = Cab.Nose; }
	else
	{
		const double Side = FMath::Clamp(CabFlight::TurnBetween(Cab.Nose, Heading), -Point.SideDeg, Point.SideDeg);
		if (!bLooks) { Heading = FMath::UnwindDegrees(Cab.Nose + Side); }
		// Full turn until it is nearly there, then gently, so that it stops where you point and does not swing past
		const double Rate = Flight.TurnRate(Cab, -Side);
		Input.Steer = FMath::Clamp(-Side / FMath::Max(0.01, Rate * FMath::Max(Point.SettleS, Flight.StepS)), -1.0, 1.0);
	}

	bClimbsByKey = bClimbKey;
	if (bClimbKey || Cab.bDropping || Cab.bCatching) { Pitch = 0; } // Straight up or down, so the cab faces level again
	else
	{
		// As much height as it takes to fly at this angle, which is none at a hover
		const double Rise = FMath::Max(0.0, Cab.Speed) * FMath::Tan(FMath::DegreesToRadians(Pitch));
		const double Most = Rise < 0 ? Flight.DiveMs : (Cab.bBoosting ? Flight.BoostClimbMs : Flight.ClimbMs) * Flight.Lift(Cab.Place.Z);
		Input.Climb = FMath::Clamp(Rise / FMath::Max(0.01, Most), -1.0, 1.0);
		// Diving is no quicker than with a key, so a steep dive needs less speed forward to go down at that angle
		if (-Pitch > Point.UpDeg)
		{
			const double Steep = (-Pitch - Point.UpDeg) / (Point.DownDeg - Point.UpDeg);
			const double Steepest = Flight.DiveMs / FMath::Tan(FMath::DegreesToRadians(Point.DownDeg));
			Input.MostForwardMs = FMath::Lerp(Flight.BoostTopMs, Steepest, Steep);
		}
	}
}
