#include "CabBlockLoader.h"

#include "CabContent.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CabLoading)

bool FCabLoadNumbers::Read(const FCabContent& Content, FCabLoadNumbers& Out, FString& OutProblem)
{
	FCabLoadNumbers T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Path)
	{
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found || *Found <= 0) { Missing.Add(Path); }
		return Found.Get(0);
	};
	const TArray<double> Size = Content.TuningList(TEXT("city_loading.block_m"));
	if (Size.Num() == 3 && Size[0] > 0 && Size[1] > 0 && Size[2] > 0) { T.BlockM = FVector(Size[0], Size[1], Size[2]); }
	else { Missing.Add(TEXT("city_loading.block_m")); }
	T.FullM = G(TEXT("city_loading.full_m"));
	T.SimpleM = G(TEXT("city_loading.simple_m"));
	T.KeepM = G(TEXT("city_loading.keep_m"));
	T.AheadS = G(TEXT("city_loading.ahead_s"));
	T.LateM = G(TEXT("city_loading.late_m"));
	T.BudgetMs = G(TEXT("city_loading.budget_ms"));
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

int32 FCabBlockLoader::Add(const FBox& Around, double WithinM)
{
	FPart& One = Parts.AddDefaulted_GetRef();
	One.Around = Around;
	One.WithinM = WithinM;
	return Parts.Num() - 1;
}

void FCabBlockLoader::Think(TConstArrayView<FCabLoadSource> Players)
{
	constexpr int32 Looks = 8; // Along the way ahead, so that nothing is flown over
	struct FWish { FJob Job; double Order = 0; };
	TArray<FWish> Wishes;
	LateNow = 0;
	for (int32 i = 0; i < Parts.Num(); ++i)
	{
		const FPart& One = Parts[i];
		double Here = UE_DOUBLE_BIG_NUMBER, Ahead = UE_DOUBLE_BIG_NUMBER;
		for (const FCabLoadSource& Who : Players)
		{
			Here = FMath::Min(Here, FMath::Sqrt(One.Around.ComputeSquaredDistanceToPoint(Who.Place)));
			for (int32 k = 1; k <= Looks; ++k) { Ahead = FMath::Min(Ahead, FMath::Sqrt(One.Around.ComputeSquaredDistanceToPoint(Who.Place + Who.Velocity * (Numbers.AheadS * k / Looks)))); }
		}
		const double Least = FMath::Min(Here, Ahead);
		if (!One.bLoaded && Least <= One.WithinM)
		{
			if (Here <= FMath::Min(Numbers.LateM, One.WithinM)) { ++LateNow; }
			// What the cab will meet goes before what is just as near but beside or behind it
			Wishes.Add({ { i, true }, Ahead + Here * 0.25 });
		}
		else if (One.bLoaded && Least > One.WithinM + Numbers.KeepM) { Wishes.Add({ { i, false }, 1e9 - Least }); }
	}
	Wishes.Sort([](const FWish& A, const FWish& B) { return A.Order > B.Order; });
	Queue.Reset();
	for (const FWish& One : Wishes) { Queue.Add(One.Job); }
}

TOptional<FCabBlockLoader::FJob> FCabBlockLoader::Next()
{
	if (Queue.IsEmpty()) { return {}; }
	const FJob Job = Queue.Pop(EAllowShrinking::No);
	Parts[Job.Part].bLoaded = Job.bLoad;
	Loaded += Job.bLoad ? 1 : -1;
	return Job;
}
