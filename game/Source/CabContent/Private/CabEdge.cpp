#include "CabEdge.h"

#include "CabContent.h"

const CabEdge::FNumbers& CabEdge::Numbers()
{
	static const FNumbers Read = []
	{
		auto N = [](const TCHAR* Name) { return FCabContent::Current()->Tuning(FString(TEXT("edge.")) + Name).Get(0); };
		FNumbers T;
		// Without numbers there is no edge, rather than one in the middle of the city
		if (N(TEXT("full_m")) <= 0 || N(TEXT("none_m")) <= N(TEXT("full_m"))) { return T; }
		T.FullM = N(TEXT("full_m"));
		T.NoneM = N(TEXT("none_m"));
		T.WallM = FMath::Max(T.NoneM, N(TEXT("wall_m")));
		T.GasM = N(TEXT("gas_m"));
		T.PullMs2 = N(TEXT("pull_ms2"));
		T.DropMs = N(TEXT("drop_ms"));
		T.LostS = N(TEXT("lost_s"));
		T.BackFromM = N(TEXT("back_from_m"));
		T.TurnedWithinM = N(TEXT("turned_within_m"));
		T.PoliceStopM = N(TEXT("police_stop_m"));
		return T;
	}();
	return Read;
}

double CabEdge::Grid(const FVector& Place)
{
	const FNumbers& Its = Numbers();
	return 1 - FMath::Clamp((OutM(Place) - Its.FullM) / (Its.NoneM - Its.FullM), 0.0, 1.0);
}

double CabEdge::Inward(const FVector& Place)
{
	return FMath::Abs(Place.X) > FMath::Abs(Place.Y) ? (Place.X > 0 ? 180 : 0) : (Place.Y > 0 ? -90 : 90);
}

FVector CabEdge::Inside(const FVector& Place, double ShortM)
{
	const double Most = Numbers().FullM - ShortM;
	return FVector(FMath::Clamp(Place.X, -Most, Most), FMath::Clamp(Place.Y, -Most, Most), Place.Z);
}
