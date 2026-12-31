#include "CabSmog.h"

#include "CabContent.h"
#include "CabUnits.h"

double CabSmog::TopM()
{
	static const double Top = []
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		for (const FCabItem* One : FCabContent::Current()->All(TEXT("map/districts/layers")))
		{
			if (One->Id == "sump" && One->Fields && One->Fields->TryGetArrayField(TEXT("floors"), Floors) && Floors->Num() == 2) { return (*Floors)[1]->AsNumber() * CabUnits::FloorM; }
		}
		return 0.0;
	}();
	return Top;
}

const CabSmog::FNumbers& CabSmog::Numbers()
{
	static const FNumbers Read = []
	{
		auto N = [](const TCHAR* Path) { return FCabContent::Current()->Tuning(FString(TEXT("smog.")) + Path).Get(0); };
		FNumbers T;
		T.Loses = 1 - N(TEXT("speed_and_acceleration"));
		T.InS = FMath::Max(0.1, N(TEXT("builds_up_s")));
		T.OutS = FMath::Max(0.1, N(TEXT("wears_off_s")));
		T.FromMs = N(TEXT("trail.from_kmh")) / 3.6;
		T.FullMs = FMath::Max(T.FromMs + 1, N(TEXT("trail.full_kmh")) / 3.6);
		T.NoticedM = N(TEXT("trail.noticed_from_m"));
		T.NoticedFullM = N(TEXT("trail.noticed_full_m"));
		T.LastsS = N(TEXT("trail.lasts_s"));
		return T;
	}();
	return Read;
}

double CabSmog::Clog(double Before, bool bIn, double Seconds)
{
	return FMath::Clamp(Before + (bIn ? Seconds / Numbers().InS : -Seconds / Numbers().OutS), 0.0, 1.0);
}

double CabSmog::Trail(double SpeedMs)
{
	const FNumbers& N = Numbers();
	return SpeedMs < N.FromMs ? -1 : FMath::Min(1.0, (SpeedMs - N.FromMs) / (N.FullMs - N.FromMs));
}
