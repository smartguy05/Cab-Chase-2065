#include "CabRoadSign.h"

#include "CabUnits.h"

namespace
{
	bool Leaves(const FCabRouteNetwork& Network, int32 Line, int32 Point, FCabLaneWay& Out)
	{
		const FCabRouteLine& It = Network.Lines()[Line];
		Out = { Line, It.From == Point };
		return It.IsRoad() && Network.IsOpen(Line) && (Out.bForwards || !It.bOneWay);
	}
	int32 End(const FCabRouteNetwork& Network, const FCabLaneWay& Way) { const FCabRouteLine& It = Network.Lines()[Way.Line]; return Way.bForwards ? It.To : It.From; }
	double Heading(const FVector& Way) { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); }
	// Level, at its beginning or at its end
	double HeadingAt(const FCabRouteNetwork& Network, const FCabLaneWay& Way, bool bAtEnd)
	{
		const FCabPath& Path = Network.Lines()[Way.Line].Path;
		FVector Is;
		Path.At(bAtEnd == Way.bForwards ? Path.LengthM() - 1 : 1, &Is);
		return Heading(Way.bForwards ? Is : -Is);
	}
}

FString FCabRoadSign::Leads(const FCabRouteNetwork& Network, const FCabLaneWay& Way, double WithinM, const FString& NotThis)
{
	TMap<int32, double> Least;
	const int32 Start = Way.bForwards ? Network.Lines()[Way.Line].From : Network.Lines()[Way.Line].To;
	TArray<TPair<double, int32>> Open = { { Network.Lines()[Way.Line].Path.LengthM(), End(Network, Way) } };
	Least.Add(Start, 0);
	auto Nearer = [](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; };
	while (Open.Num())
	{
		TPair<double, int32> Now;
		Open.HeapPop(Now, Nearer);
		if (Now.Key > WithinM) { break; }
		if (const double* Was = Least.Find(Now.Value); Was && *Was <= Now.Key) { continue; }
		Least.Add(Now.Value, Now.Key);
		const FCabRoutePoint& Here = Network.Points()[Now.Value];
		if (!Here.District.IsEmpty() && Here.District != NotThis) { return Here.District; }
		for (const int32 Line : Here.Lines)
		{
			FCabLaneWay On;
			const FCabRouteLine& It = Network.Lines()[Line];
			if (It.IsColumn() || !Leaves(Network, Line, Now.Value, On)) { continue; }
			Open.HeapPush({ Now.Key + It.Path.LengthM(), End(Network, On) }, Nearer);
		}
	}
	return FString();
}

FCabRoadSign FCabRoadSign::Before(const FCabRouteNetwork& Network, const FCabLaneWay& Way, double KnownWithinM, int32 MostRows)
{
	FCabRoadSign Out;
	const int32 At = End(Network, Way);
	const FCabRoutePoint& Here = Network.Points()[At];
	const double Came = HeadingAt(Network, Way, true);
	for (const int32 Line : Here.Lines)
	{
		FRow Row;
		if (Line == Way.Line || !Leaves(Network, Line, At, Row.Onto) || Network.IsHard(Way, Row.Onto)) { continue; }
		const FCabRouteLine& It = Network.Lines()[Line];
		const FCabRoutePoint& There = Network.Points()[End(Network, Row.Onto)];
		Row.TurnDeg = FMath::FindDeltaAngleDegrees(Came, HeadingAt(Network, Row.Onto, false));
		Row.Place = There.Name;
		// The level behind the comma is the one they are on
		if (int32 Comma = 0; Row.Place.FindChar(',', Comma)) { Row.Place.LeftInline(Comma); }
		const double Up = There.Place.Z - Here.Place.Z;
		if (It.IsColumn())
		{
			Row.Climbs = Up > 0 ? 1 : -1;
			Row.Floor = FMath::RoundToInt32(There.Place.Z / CabUnits::FloorM);
		}
		else { Row.District = Leads(Network, Row.Onto, KnownWithinM, Here.District); }
		Out.Rows.Add(Row);
	}
	if (Out.Rows.Num() < 2) { Out.Rows.Reset(); return Out; }
	// Two ways to the same district: the straighter one has its name
	Out.Rows.StableSort([](const FRow& A, const FRow& B) { return FMath::Abs(A.TurnDeg) < FMath::Abs(B.TurnDeg); });
	TSet<FString> Named;
	for (FRow& One : Out.Rows)
	{
		if (One.Climbs) { continue; }
		if (!One.District.IsEmpty() && !Named.Contains(One.District)) { Named.Add(One.District); }
		else { One.District.Reset(); }
	}
	// No use to anybody who does not know the plan of the city
	Out.Rows.RemoveAll([](const FRow& One) { return !One.Climbs && One.District.IsEmpty() && One.Place.StartsWith(TEXT("Junction")); });
	Out.Rows.SetNum(FMath::Min(Out.Rows.Num(), MostRows));
	Out.Rows.StableSort([](const FRow& A, const FRow& B) { return A.TurnDeg > B.TurnDeg; });
	return Out;
}
