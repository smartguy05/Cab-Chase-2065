#include "CabAutoDriver.h"

#include "CabCity.h"
#include "CabGuide.h"
#include "CabJobs.h"
#include "CabNavigator.h"
#include "CabPawn.h"
#include "CabTrafficActors.h"
#include "CabUnits.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogCabAuto, Log, All);

namespace
{
	// How a careful player flies. Only for tests, so none of it is in tuning.json
	constexpr double UsualMs = 42, BetweenMs = 20, BallM = 1.6, StuckAfterS = 8, BackForS = 2.5, StopsM = 2, JamAfterS = 60, OverAfterS = 2.5, OverForS = 3;
}

FCabAutoDriver::~FCabAutoDriver() { End(); }

void FCabAutoDriver::Begin(ACabPawn& Cab, double MostS)
{
	End();
	*this = FCabAutoDriver();
	Mine = &Cab;
	MostSeconds = MostS;
	Before = Cab.Flight()->State.Place;
	const UCabJobs* Jobs = UCabJobs::Of(&Cab);
	Job = Jobs && Jobs->Ride() ? Jobs->Ride()->Job().Id : FString();
	Hits = Cab.OnCrash.AddRaw(this, &FCabAutoDriver::Hit);
}

void FCabAutoDriver::End()
{
	if (ACabPawn* Cab = Mine.Get())
	{
		if (Hits.IsValid()) { Cab->OnCrash.Remove(Hits); }
		Cab->Script.Reset();
	}
	Hits.Reset();
	Mine.Reset();
}

void FCabAutoDriver::Hit(ACabPawn* Cab, const FCabPawnHit& What)
{
	++Crashes;
	HealthLost += What.Lost;
	UE_LOG(LogCabAuto, Display, TEXT("CRASH %s %s %s at %s into %.0f km/h, lost %.1f"), *Job, *What.Kind.ToString(), *GetNameSafe(What.What.Get()), *Cab->Flight()->State.Place.ToCompactString(), What.IntoKmh, What.Lost);
}

double FCabAutoDriver::RoomAhead(const ACabPawn& Cab, const FVector& Way, double FarM)
{
	FCollisionQueryParams How(FName("CabAuto"), false, &Cab);
	TArray<AActor*> With;
	Cab.GetAttachedActors(With);
	How.AddIgnoredActors(With);
	FHitResult Found;
	const FVector From = CabUnits::ToUnreal(Cab.Flight()->State.Place), To = CabUnits::ToUnreal(Cab.Flight()->State.Place + Way * FarM);
	if (!Cab.GetWorld()->SweepSingleByChannel(Found, From, To, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(BallM * CabUnits::CmPerM), How)) { Seen.Reset(); return FarM; }
	Seen = GetNameSafe(Found.GetActor()) + TEXT("/") + GetNameSafe(Found.GetComponent());
	return Found.Distance / CabUnits::CmPerM;
}

// Whoever stands in a lane for long without this cab near them is a jam of the traffic's own making
void FCabAutoDriver::CountJams(const ACabPawn& Cab)
{
	const ACabTraffic* Traffic = nullptr;
	for (TActorIterator<ACabTraffic> It(Cab.GetWorld()); It; ++It) { Traffic = *It; }
	if (!Traffic || !Traffic->Model()) { return; }
	TMap<int32, double> Still;
	for (const FCabTrafficVehicle& One : Traffic->Model()->Vehicles())
	{
		if (One.Driver != ECabDriver::Flying || One.SpeedMs > 0.5 || FVector::Dist(One.Place, Cab.Flight()->State.Place) < 40) { continue; }
		const double Since = Stands.Contains(One.Id) ? Stands[One.Id] : ClockS;
		Still.Add(One.Id, Since);
		if (ClockS - Since < JamAfterS || Jammed.Contains(One.Id)) { continue; }
		Jammed.Add(One.Id);
		UE_LOG(LogCabAuto, Display, TEXT("JAM %s: %s stands on line %d, %.0f m along, at %s, %.0f m away"), *Job, *Traffic->Model()->Tuned().Kinds[One.Kind].Id, One.Line, One.AlongM, *One.Place.ToCompactString(), One.AwayM);
	}
	Stands = MoveTemp(Still);
}

bool FCabAutoDriver::Step(double Seconds)
{
	ACabPawn* Cab = Mine.Get();
	if (!Cab || !Cab->Flight()) { return false; }
	const FCabFlightState& State = Cab->Flight()->State;
	const UCabJobs* Jobs = UCabJobs::Of(Cab);
	const UCabNavigator* Nav = UCabNavigator::Of(Cab);
	const FCabGuide* Guide = Nav ? Nav->Guide() : nullptr;
	ClockS += Seconds;
	const double Went = FVector::Dist(Before, State.Place);
	FlownM += Went < 20 ? Went : 0;
	Before = State.Place;
	CountS -= Seconds;
	if (CountS <= 0) { CountS = 1; CountJams(*Cab); }
	const bool bOver = !Jobs || !Jobs->Ride();
	if (bOver || ClockS > MostSeconds)
	{
		UE_LOG(LogCabAuto, Display, TEXT("END %s %s after %.0f s and %.1f km: %d crashes, lost %.0f, %d others jammed, stuck %d times, %.0f s behind others, %.0f s without a way, %.0f s off the route, %.0f s held by lane assist, %d routes, at %s"), *Job,
			bOver ? TEXT("over") : TEXT("TOO LONG"), ClockS, FlownM / 1000, Crashes, HealthLost, Jammed.Num(), Stuck, WaitedS, LostS, OffS, HeldS, Guide ? Guide->NewRoutes() : 0, *State.Place.ToCompactString());
		End();
		return false;
	}

	if (Guide && Guide->HasTarget())
	{
		if (Guide->NewRoutes() > Routes && Routes > 0 && Guide->AlongM() < 50)
		{
			const TArray<FCabRouteLeg>& Legs = Guide->Route().Legs;
			UE_LOG(LogCabAuto, Display, TEXT("ROUTE %s %.0f s: %s, at %s heading %.0f, %.0f km/h, %.0f m left before and %.0f m now, lanes from %.0f m on, line %d%s"), *Job, ClockS, Guide->WhyNew(), *State.Place.ToCompactString(), State.Travel, State.Speed * 3.6,
				LeftBeforeM, Guide->MetresLeft(), Legs.Num() ? Legs[0].FromM : -1, Legs.Num() ? Legs[0].Line : -1, Legs.Num() && Legs[0].bForwards ? TEXT(" forwards") : TEXT(""));
		}
		if (Guide->NewRoutes() != Routes)
		{
			FString First;
			for (int32 i = 0; i < FMath::Min(8, Guide->Route().Path.Places.Num()); ++i) { First += FString::Printf(TEXT(" (%.0f %.0f %.0f)"), Guide->Route().Path.Places[i].X, Guide->Route().Path.Places[i].Y, Guide->Route().Path.Places[i].Z); }
			UE_LOG(LogCabAuto, Display, TEXT("WAY %s to %s:%s"), *Job, *Guide->TargetName(), *First);
		}
		Routes = Guide->NewRoutes();
		LeftBeforeM = Guide->MetresLeft();
	}
	TellS -= Seconds;
	if (TellS <= 0)
	{
		TellS = 10;
		const FCabJobPlace* Next = Jobs->Ride()->Target();
		UE_LOG(LogCabAuto, Display, TEXT("AT %s %.0f s: %s, %.0f km/h, %s, %.0f m from %s, way %d with %.0f m left%s%s, pulls %.1f up and %.1f ahead, goes %.1f m/s up, before it %s"), *Job, ClockS, *State.Place.ToCompactString(), State.Velocity().Size() * 3.6, Jobs->Ride()->Step() ? *Jobs->Ride()->Step()->Id.ToString() : TEXT("no step"),
			Next ? FVector::Dist(Next->Place, State.Place) : 0, Next ? *Next->Id : TEXT("nowhere"), Guide ? int32(Guide->State()) : -1, Guide && Guide->HasTarget() ? Guide->MetresLeft() : 0, Nav && Nav->IsInLane() ? TEXT(", in a lane") : TEXT(""), BackS > 0 ? TEXT(", backs off") : TEXT(""), Cab->Script ? Cab->Script->Climb : 0, Cab->Script ? Cab->Script->Accelerate - Cab->Script->Brake : 0, State.Velocity().Z, *Seen);
	}
	FCabFlightInput In;
	// Backwards out of wherever it sticks
	if (BackS > 0)
	{
		BackS -= Seconds;
		In.Brake = 1;
		In.Climb = Stuck % 2 ? 0.6 : -0.6;
		Cab->Script = In;
		return true;
	}
	const FCabJobPlace* Goal = Jobs->Ride()->Target();
	if (!Guide || !Guide->HasTarget() || !Goal)
	{
		// Nowhere to go, as while the police hunt it
		LostS += Seconds;
		Cab->Script = In;
		return true;
	}
	const FCabPath& Path = Guide->Route().Path;
	const double GoalM = FVector::Dist(Goal->Place, State.Place), Speed = State.Velocity().Size();
	FVector Aim = Goal->Place, Along = FVector::ForwardVector;
	double AwayM = 0;
	if (Path.Places.Num() > 1 && GoalM > 12)
	{
		Aim = Path.At(Guide->AlongM() + FMath::Clamp(Speed * 0.9, 9.0, 45.0), &Along);
		double At = 0;
		AwayM = Path.Nearest(State.Place, At, FMath::Max(0.0, Guide->AlongM() - 30), Guide->AlongM() + 60);
	}
	OffS += AwayM > 25 ? Seconds : 0;
	const FVector Off = Aim - State.Place;
	const double Flat = Off.Size2D(), Turn = Flat > 1 ? FMath::FindDeltaAngleDegrees(State.Nose, FMath::RadiansToDegrees(FMath::Atan2(Off.Y, Off.X))) : 0;
	// In a lane they let go, and lane assist does the rest, also round the corners of the route
	const bool bHeld = Nav->IsInLane() && FMath::Abs(Turn) < 70 && AwayM < 18 && Guide->MetresLeft() > 60 && OverS <= 0;
	HeldS += bHeld ? Seconds : 0;
	if (!bHeld)
	{
		In.Steer = FMath::Clamp(-Turn / 22, -1.0, 1.0);
		In.Climb = FMath::Clamp(Off.Z / FMath::Max(12.0, Flat * 0.4), -1.0, 1.0);
	}
	// As fast as the lane says, slower in a bend and before whatever is in the way, and softly to the stop
	const TOptional<FCabSpeedSign>& Sign = Cab->SpeedSign;
	double Want = Sign ? FMath::Min(Sign->NowMs, 70.0) : Nav->IsInLane() ? UsualMs : BetweenMs;
	if (!bHeld) { Want *= FMath::GetMappedRangeValueClamped(FVector2D(15, 80), FVector2D(1, 0.05), FMath::Abs(Turn)); }
	if (!bHeld && Flat < FMath::Abs(Off.Z) * 0.5) { Want = FMath::Min(Want, Flat * 0.6); }
	Want = FMath::Min(Want, FMath::Max(0.0, GoalM - StopsM) * 0.45);
	const double LookM = 8 + Speed * 1.6, Room = RoomAhead(*Cab, bHeld && Speed > 1 ? State.Velocity() / Speed : Off.GetSafeNormal(), FMath::Min(LookM, FMath::Max(3.0, FMath::Min(Off.Size(), GoalM)))), Free = Room - 5;
	const bool bBlocked = !Seen.IsEmpty();
	if (bBlocked) { Want = FMath::Min(Want, FMath::Max(0.0, Free) * 0.6); WaitedS += Want < 4 ? Seconds : 0; }
	// Over whoever stands there, as everybody does
	BlockedS = bBlocked && Want < 2 && GoalM > 15 && Seen.StartsWith(TEXT("CabTraffic")) ? BlockedS + Seconds : FMath::Max(0.0, BlockedS - Seconds);
	if (BlockedS > OverAfterS) { BlockedS = 0; OverS = OverForS; }
	// Not under a bridge, where it stayed for minutes with its roof against the stone
	if (OverS > 0 && RoomAhead(*Cab, FVector::UpVector, 8) < 6) { OverS = 0; }
	if (OverS > 0) { OverS -= Seconds; In.Climb = 0.8; Want = FMath::Max(Want, 3.0); }
	In.Accelerate = State.Speed < Want ? FMath::Clamp((Want - State.Speed) / 6, 0.1, 1.0) : 0;
	In.Brake = State.Speed > Want + 2 && State.Speed > 0.5 ? FMath::Clamp((State.Speed - Want) / 10, 0.15, 1.0) : 0;
	Cab->Script = In;

	StillS = Speed < 1.5 && GoalM > 10 ? StillS + Seconds : 0;
	if (StillS > StuckAfterS)
	{
		++Stuck;
		UE_LOG(LogCabAuto, Display, TEXT("STUCK %s at %s, %.0f m from the goal, aims at %s, before it %s"), *Job, *State.Place.ToCompactString(), GoalM, *Aim.ToCompactString(), *Seen);
		StillS = 0;
		BackS = BackForS;
	}
	return true;
}
