#include "CabDeadZones.h"

#include "CabContent.h"
#include "CabUnits.h"

const TArray<FCabDeadZone>& CabDeadZones::All()
{
	static const TArray<FCabDeadZone> Zones = []
	{
		TArray<FCabDeadZone> Made;
		const TSharedRef<const FCabContent> Content = FCabContent::Current();
		const double TallM = Content->Tuning(TEXT("dead_zones.tall_m")).Get(0);
		for (const FCabItem* One : Content->All(TEXT("map/places/places")))
		{
			double X = 0, Y = 0, Floor = 0, Across = 0;
			if (!One->Text(TEXT("kind")).Equals(TEXT("dead_zone")) || !One->Fields) { continue; }
			if (One->Fields->TryGetNumberField(TEXT("x"), X) && One->Fields->TryGetNumberField(TEXT("y"), Y) && One->Fields->TryGetNumberField(TEXT("floor"), Floor) && One->Fields->TryGetNumberField(TEXT("across_m"), Across))
			{
				Made.Add({ One->Id, FVector(X, Y, Floor * CabUnits::FloorM), Across / 2, TallM });
			}
		}
		return Made;
	}();
	return Zones;
}

const FCabDeadZone* CabDeadZones::At(const FVector& Place)
{
	return All().FindByPredicate([&Place](const FCabDeadZone& One) { return One.Holds(Place); });
}

const FCabDeadZone* CabDeadZones::Near(const FVector& Place, double WithinM)
{
	const FCabDeadZone* Best = nullptr;
	for (const FCabDeadZone& One : All())
	{
		const double Away = FMath::Max3(0.0, FVector::Dist2D(Place, One.Middle) - One.RadiusM, FMath::Abs(Place.Z - One.Middle.Z) - One.TallM / 2);
		if (Away <= WithinM) { WithinM = Away; Best = &One; }
	}
	return Best;
}
