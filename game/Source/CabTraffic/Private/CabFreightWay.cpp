#include "CabFreightWay.h"

#include "CabContent.h"
#include "CabUnits.h"

bool FCabFreightWay::Read(const FCabContent& Content, const FCabItem& Item, FCabFreightWay& Out, FString& OutProblem)
{
	FCabFreightWay T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const TOptional<double> Found = Content.Tuning(Name);
		if (!Found || *Found <= 0) { Missing.Add(Name); }
		return Found.Get(0);
	};
	// Trains say for themselves how fast they are and how wide they turn
	T.SpeedMs = Item.Number(TEXT("speed_kmh")).Get(G(TEXT("giants.speed_kmh"))) / 3.6;
	T.BendM = Item.Number(TEXT("turn_radius_m")).Get(G(TEXT("giants.turn_radius_m")));
	T.SlowMs2 = G(TEXT("giants.locks.slow_ms2"));
	T.WaitS = G(TEXT("giants.locks.wait_s"));
	T.RiseS = G(TEXT("giants.locks.rise_s"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	T.Z = Item.Number(TEXT("floor")).Get(0) * CabUnits::FloorM;
	auto PlaceOf = [](const TSharedPtr<FJsonValue>& One) { return FVector(One->AsObject()->GetNumberField(TEXT("x")), One->AsObject()->GetNumberField(TEXT("y")), 0); };
	const TArray<TSharedPtr<FJsonValue>>* Bends = nullptr;
	const TArray<TSharedPtr<FJsonValue>>* Its = nullptr;
	if (Item.Fields->TryGetArrayField(TEXT("bends"), Bends)) { for (const TSharedPtr<FJsonValue>& One : *Bends) { T.Flat.Add(PlaceOf(One)); } }
	if (T.Flat.Places.Num() < 3)
	{
		OutProblem = FString::Printf(TEXT("The freight way %s needs three bends."), *Item.Id);
		return false;
	}
	T.Flat.Add(FVector(T.Flat.Places[0]));
	if (Item.Fields->TryGetArrayField(TEXT("locks"), Its))
	{
		double Now = T.Z;
		for (const TSharedPtr<FJsonValue>& One : *Its)
		{
			FCabLock Lock;
			const int32 After = One->AsObject()->GetIntegerField(TEXT("after_bend")) - 1;
			if (!T.Flat.Along.IsValidIndex(After + 1))
			{
				OutProblem = FString::Printf(TEXT("A lock of the freight way %s is after a bend that does not exist."), *Item.Id);
				return false;
			}
			T.Flat.Nearest(PlaceOf(One), Lock.AlongM, T.Flat.Along[After], T.Flat.Along[After + 1]);
			Lock.FromZ = Now;
			Lock.ToZ = Now = One->AsObject()->GetNumberField(TEXT("to_floor")) * CabUnits::FloorM;
			Lock.Place = T.Flat.At(Lock.AlongM, &Lock.Way) + FVector(0, 0, Lock.FromZ);
			T.LockList.Add(Lock);
		}
	}
	const int32 Count = T.LockList.Num();
	T.Period = T.Flat.LengthM() / T.SpeedMs + Count * (T.SpeedMs / T.SlowMs2 + 2 * T.WaitS + T.RiseS);
	Out = MoveTemp(T);
	return true;
}

FVector FCabFreightWay::On(double AlongM) const
{
	const double Length = Flat.LengthM();
	return Flat.At(FMath::Fmod(FMath::Fmod(AlongM, Length) + Length, Length));
}

FVector FCabFreightWay::At(double TimeS, FVector& OutFacing, FVector& OutVelocity, int32& OutLock) const
{
	double T = FMath::Fmod(FMath::Fmod(TimeS, Period) + Period, Period);
	double Along = T * SpeedMs, Height = Z, Fast = SpeedMs, Rise = 0;
	OutLock = INDEX_NONE;
	for (int32 k = 0; k < LockList.Num(); ++k)
	{
		const FCabLock& Lock = LockList[k];
		const double Inside = 2 * WaitS + RiseS;
		Along = Lock.AlongM;
		if (T < Inside)
		{
			const double U = FMath::Clamp((T - WaitS) / RiseS, 0.0, 1.0);
			OutLock = k;
			Fast = 0;
			Height = FMath::Lerp(Lock.FromZ, Lock.ToZ, U * U * (3 - 2 * U));
			Rise = (Lock.ToZ - Lock.FromZ) * 6 * U * (1 - U) / RiseS;
			break;
		}
		T -= Inside;
		Height = Lock.ToZ;
		// Off slowly, along at its speed, and slowing down for the next lock
		double Far = LockList[(k + 1) % LockList.Num()].AlongM - Lock.AlongM;
		if (Far <= 0) { Far += Flat.LengthM(); }
		const double UpS = SpeedMs / SlowMs2, Whole = Far / SpeedMs + UpS;
		if (T < Whole)
		{
			const double Rest = Whole - T;
			Along += T < UpS ? SlowMs2 * T * T / 2 : Rest < UpS ? Far - SlowMs2 * Rest * Rest / 2 : SpeedMs * (T - UpS / 2);
			Fast = FMath::Min3(SpeedMs, SlowMs2 * T, SlowMs2 * Rest);
			break;
		}
		T -= Whole;
	}
	// Rounded bends: the middle of a piece of the way as long as the turn is wide
	const FVector Behind = On(Along - BendM), Ahead = On(Along + BendM);
	OutFacing = (Ahead - Behind).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	OutVelocity = OutFacing * Fast + FVector(0, 0, Rise);
	return (Behind + On(Along) * 2 + Ahead) / 4 + FVector(0, 0, Height);
}
