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
	T.StickSideDegS = N(TEXT("flight.stick.side_deg_per_s"), 720);
	T.StickUpDegS = N(TEXT("flight.stick.up_deg_per_s"), 720);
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

FVector2D FCabPointNumbers::Pixels(FVector2D Stick, double Seconds) const
{
	auto Shape = [this](double Push) { return FMath::Sign(Push) * FMath::Pow(FMath::Min(1.0, FMath::Abs(Push)), StickPower); };
	return FVector2D(Shape(Stick.X) * StickSideDegS, Shape(Stick.Y) * StickUpDegS) * Seconds / DegPerPixel;
}

void FCabPointer::Reset(const FCabFlightState& Cab)
{
	Heading = Cab.Nose;
	Pitch = 0;
	Around = FVector2D::ZeroVector;
	bClimbsByKey = bSteersByKey = false;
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
	const double NewSide = FMath::Clamp(Side + Turn.X, -Point.SideDeg, Point.SideDeg);
	Heading = FMath::UnwindDegrees(Cab.Nose + NewSide);
	// Falling is straight down whatever you point at, so it only steers
	if (!Cab.bDropping && !Cab.bCatching) { Pitch = FMath::Clamp(Pitch + Turn.Y, -Point.DownDeg, Point.UpDeg); }
	return FVector2D(NewSide - Side, Pitch - OldPitch);
}

void FCabPointer::Fly(FCabFlightInput& Input, bool bSteerKey, bool bClimbKey, const FCabFlightState& Cab, const FCabFlightNumbers& Flight, const FCabPointNumbers& Point)
{
	bSteersByKey = bSteerKey;
	if (bSteerKey) { Heading = Cab.Nose; }
	else
	{
		const double Side = FMath::Clamp(CabFlight::TurnBetween(Cab.Nose, Heading), -Point.SideDeg, Point.SideDeg);
		Heading = FMath::UnwindDegrees(Cab.Nose + Side);
		// Full turn until it is nearly there, then gently, so that it stops where you point and does not swing past
		const double Rate = Flight.TurnRate(Cab.Speed) * (Cab.DriftCapMs >= 0 ? Flight.DriftTurn : 1);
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
