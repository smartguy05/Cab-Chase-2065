#include "CabRouteNetwork.h"

#include "Algo/Reverse.h"
#include "CabLaneAssist.h"
#include "CabContent.h"
#include "CabFlightModel.h"
#include "CabUnits.h"

namespace
{
	double HeadingOf(const FVector& Way) { return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X)); }

	bool PlaceOf(const TSharedPtr<FJsonObject>& Fields, FVector& Out)
	{
		double X = 0, Y = 0, Floor = 0;
		if (!Fields || !Fields->TryGetNumberField(TEXT("x"), X) || !Fields->TryGetNumberField(TEXT("y"), Y) || !Fields->TryGetNumberField(TEXT("floor"), Floor)) { return false; }
		Out = FVector(X, Y, Floor * CabUnits::FloorM);
		return true;
	}

	// How roads lead from one level to another: level out to the column, straight up or down, and level back to the point
	// right above or below. content/map/map_shapes.py does the same.
	bool AddColumn(const FJsonObject& About, const FVector& From, const FVector& To, FCabRouteLine& Line)
	{
		double Towards = 0, Out = 0, Turn = 0;
		if (!About.TryGetNumberField(TEXT("towards_deg"), Towards) || !About.TryGetNumberField(TEXT("out_m"), Out) || !About.TryGetNumberField(TEXT("turn_m"), Turn)
			|| !About.TryGetNumberField(TEXT("speed_kmh"), Line.ColumnMs) || Line.ColumnMs <= 0 || Turn <= 0 || Out <= Turn || FMath::Abs(To.Z - From.Z) <= Turn * 2) { return false; }
		const FVector Way(FMath::Cos(FMath::DegreesToRadians(Towards)), FMath::Sin(FMath::DegreesToRadians(Towards)), 0);
		const double Up = To.Z > From.Z ? 1 : -1;
		constexpr int32 Pieces = 26; // Too fine to feel a bend
		auto Add = [&](double Far, double Z) { Line.Path.Add(FVector(From.X, From.Y, Z) + Way * Far); };
		for (int32 i = 0; i <= Pieces; ++i)
		{
			const double T = UE_DOUBLE_HALF_PI * i / Pieces;
			Add(Out - Turn * (1 - FMath::Sin(T)), From.Z + Up * Turn * (1 - FMath::Cos(T)));
		}
		Line.ColumnTurnM = Turn;
		Line.ColumnMs /= 3.6;
		Line.ColumnFromM = Line.Path.LengthM();
		for (int32 i = 0; i <= Pieces; ++i)
		{
			const double T = UE_DOUBLE_HALF_PI * i / Pieces;
			Add(Out - Turn * (1 - FMath::Cos(T)), To.Z - Up * Turn * (1 - FMath::Sin(T)));
			if (i == 0) { Line.ColumnToM = Line.Path.LengthM(); }
		}
		return true;
	}
}

// ---- A way

void FCabPath::Add(const FVector& Place)
{
	if (Places.Num() && Places.Last().Equals(Place, 0.01)) { return; }
	Along.Add(Places.Num() ? Along.Last() + FVector::Dist(Places.Last(), Place) : 0);
	Places.Add(Place);
}

FVector FCabPath::At(double AlongM, FVector* OutWay) const
{
	if (Places.Num() < 2)
	{
		if (OutWay) { *OutWay = FVector::ForwardVector; }
		return Places.Num() ? Places[0] : FVector::ZeroVector;
	}
	const int32 After = FMath::Clamp(Algo::UpperBound(Along, AlongM), 1, Places.Num() - 1);
	const FVector A = Places[After - 1], B = Places[After];
	const double Length = Along[After] - Along[After - 1];
	if (OutWay) { *OutWay = (B - A) / Length; }
	return FMath::Lerp(A, B, FMath::Clamp((AlongM - Along[After - 1]) / Length, 0.0, 1.0));
}

double FCabPath::Nearest(const FVector& Place, double& OutAlongM, double FromM, double ToM) const
{
	double Best = UE_DOUBLE_BIG_NUMBER;
	OutAlongM = FMath::Clamp(FromM, 0.0, LengthM());
	for (int32 i = 1; i < Places.Num(); ++i)
	{
		if (Along[i] < FromM || Along[i - 1] > ToM) { continue; }
		const double Length = Along[i] - Along[i - 1];
		const FVector Way = (Places[i] - Places[i - 1]) / Length;
		const double S = FMath::Clamp(FVector::DotProduct(Place - Places[i - 1], Way), FMath::Max(0.0, FromM - Along[i - 1]), FMath::Min(Length, ToM - Along[i - 1]));
		const double Away = FVector::Dist(Place, Places[i - 1] + Way * S);
		if (Away < Best)
		{
			Best = Away;
			OutAlongM = Along[i - 1] + S;
		}
	}
	return Best;
}

double FCabRouteLine::RiseM(bool bForwards, double AlongM) const
{
	const double* Ends = Rises[bForwards ? 0 : 1];
	// A short one goes from one height straight to the other
	if (bShort) { return FMath::Lerp(Ends[0], Ends[1], FMath::SmoothStep(HoldM, Path.LengthM() - HoldM, AlongM)); }
	auto Share = [this](double FromEndM) { return EaseM > HoldM ? 1 - FMath::SmoothStep(HoldM, EaseM, FromEndM) : 0; };
	return Ends[0] * Share(FMath::Max(0.0, AlongM)) + Ends[1] * Share(FMath::Max(0.0, Path.LengthM() - AlongM));
}

// ---- The network

bool FCabRouteNetwork::Read(const FCabContent& Content, FCabRouteNetwork& Out, FString& OutProblem)
{
	FCabRouteNetwork Made;
	const TOptional<double> Radius = Content.Tuning(TEXT("ramps.radius_m")), Loose = Content.Tuning(TEXT("ramps.loose_m")), Sharp = Content.Tuning(TEXT("ramps.sharp_deg")),
		Hold = Content.Tuning(TEXT("ramps.rise_hold_m")), Ease = Content.Tuning(TEXT("ramps.rise_ease_m")), Gentle = Content.Tuning(TEXT("ramps.gentle_m"));
	if (!Radius || !Loose || !Sharp || !Hold || !Ease || !Gentle)
	{
		OutProblem = TEXT("The numbers of the ramps are missing.");
		return false;
	}
	Made.RampNumbers = { *Radius, *Loose, *Sharp, *Hold, *Ease, *Gentle };
	TMap<FString, int32> ById;
	for (const FCabItem* Item : Content.All(TEXT("map/routes/points")))
	{
		FCabRoutePoint Point;
		Point.Id = Item->Id;
		Point.Name = Item->Text(TEXT("name"));
		Point.Layer = Item->Text(TEXT("layer"));
		Point.District = Item->Text(TEXT("district"));
		if (!PlaceOf(Item->Fields, Point.Place))
		{
			OutProblem = FString::Printf(TEXT("The route point %s needs x, y and floor."), *Item->Id);
			return false;
		}
		ById.Add(Point.Id, Made.PointList.Add(Point));
	}
	for (const FCabItem* Item : Content.All(TEXT("map/routes/lines")))
	{
		FCabRouteLine Line;
		Line.Id = Item->Id;
		Line.Name = Item->Text(TEXT("name"));
		Line.Kind = Item->Text(TEXT("kind"));
		const int32* From = ById.Find(Item->Text(TEXT("from")));
		const int32* To = ById.Find(Item->Text(TEXT("to")));
		bool bOpen = true;
		if (!From || !To || !Item->Fields->TryGetBoolField(TEXT("official"), Line.bOfficial))
		{
			OutProblem = FString::Printf(TEXT("The route line %s needs two known points and official."), *Item->Id);
			return false;
		}
		Item->Fields->TryGetBoolField(TEXT("old_road"), Line.bOldRoad);
		Item->Fields->TryGetBoolField(TEXT("one_way"), Line.bOneWay);
		Item->Fields->TryGetBoolField(TEXT("open"), bOpen);
		Line.From = *From;
		Line.To = *To;
		Line.SpeedMs = Item->Number(TEXT("speed_kmh")).Get(0) / 3.6;
		Line.WidthM = Item->Number(TEXT("width_m")).Get(0);
		Line.HeightM = Item->Number(TEXT("height_m")).Get(0);
		Line.Layer = Made.PointList[*From].Layer;
		Line.Path.Add(Made.PointList[*From].Place);
		const TSharedPtr<FJsonObject>* Column = nullptr;
		if (Item->Fields->TryGetObjectField(TEXT("column"), Column) && (!Line.bOneWay || !AddColumn(**Column, Made.PointList[*From].Place, Made.PointList[*To].Place, Line)))
		{
			OutProblem = FString::Printf(TEXT("The column of the route line %s needs one_way, towards_deg, out_m, turn_m and speed_kmh, and room for both corners."), *Item->Id);
			return false;
		}
		if (Line.IsRoad() && !Line.bOneWay && Line.Kind == TEXT("lane"))
		{
			Line.Rows = FMath::Clamp(FMath::RoundToInt32(Content.Tuning(FString(TEXT("traffic.rows.")) + Line.Layer).Get(1)), 1, 2);
			Line.RowM = Content.Tuning(TEXT("traffic.row_m")).Get(0);
		}
		Line.AverageMs = Line.SpeedMs;
		if (Line.IsColumn() && Line.SpeedMs > 0)
		{
			const double Whole = Line.Path.LengthM() + FVector::Dist(Line.Path.Places.Last(), Made.PointList[*To].Place), Upright = Line.ColumnToM - Line.ColumnFromM;
			Line.AverageMs = Whole / ((Whole - Upright) / Line.SpeedMs + Upright / Line.ColumnMs);
		}
		const TArray<TSharedPtr<FJsonValue>>* Via = nullptr;
		if (Item->Fields->TryGetArrayField(TEXT("via"), Via))
		{
			for (const TSharedPtr<FJsonValue>& One : *Via)
			{
				FVector Bend;
				if (PlaceOf(One->AsObject(), Bend)) { Line.Path.Add(Bend); }
			}
		}
		Line.Path.Add(Made.PointList[*To].Place);
		if (Line.Path.Places.Num() < 2)
		{
			OutProblem = FString::Printf(TEXT("The route line %s has no length."), *Item->Id);
			return false;
		}
		Line.Around = FBox(Line.Path.Places);
		Line.HoldM = FMath::Min(*Hold, Line.Path.LengthM() * 0.3);
		Line.EaseM = *Ease;
		Line.bShort = Line.Path.LengthM() < *Ease * 2;
		const TSharedPtr<FJsonObject>* Rise = nullptr;
		if (Item->Fields->TryGetObjectField(TEXT("rise_m"), Rise))
		{
			for (int32 Back = 0; Back < 2; ++Back)
			{
				const TArray<TSharedPtr<FJsonValue>>* Ends = nullptr;
				if (!(*Rise)->TryGetArrayField(Back ? TEXT("against") : TEXT("with"), Ends) || Ends->Num() != 2 || !(*Ends)[0]->TryGetNumber(Line.Rises[Back][0]) || !(*Ends)[1]->TryGetNumber(Line.Rises[Back][1]))
				{
					OutProblem = FString::Printf(TEXT("rise_m of the route line %s needs with and against, two numbers each."), *Item->Id);
					return false;
				}
			}
			Line.Around = Line.Around.ExpandBy(FVector(0, 0, FMath::Max(FMath::Max(FMath::Abs(Line.Rises[0][0]), FMath::Abs(Line.Rises[0][1])), FMath::Max(FMath::Abs(Line.Rises[1][0]), FMath::Abs(Line.Rises[1][1])))));
		}
		const int32 Index = Made.LineList.Add(Line);
		Made.Open.Add(bOpen);
		Made.PointList[*From].Lines.Add(Index);
		Made.PointList[*To].Lines.Add(Index);
	}
	for (const FCabItem* Item : Content.All(TEXT("map/routes/closed_turns")))
	{
		const int32* At = ById.Find(Item->Text(TEXT("at")));
		const int32 A = Made.FindLine(Item->Text(TEXT("from"))), B = Made.FindLine(Item->Text(TEXT("to")));
		if (!At || A == INDEX_NONE || B == INDEX_NONE)
		{
			OutProblem = TEXT("A closed turn of the map has an unknown point or line.");
			return false;
		}
		Made.Closed.Add(CabLane::TurnKey({ A, Made.LineList[A].To == *At }, { B, Made.LineList[B].From == *At }));
	}
	for (const FCabItem* Layer : Content.All(TEXT("map/districts/layers")))
	{
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (Layer->Fields && Layer->Fields->TryGetArrayField(TEXT("floors"), Floors) && Floors->Num() == 2)
		{
			Made.Layers.Emplace((*Floors)[0]->AsNumber() * CabUnits::FloorM, Layer->Id);
		}
	}
	Made.Layers.Sort([](const TPair<double, FString>& A, const TPair<double, FString>& B) { return A.Key > B.Key; });
	if (Made.LineList.IsEmpty() || Made.Layers.IsEmpty())
	{
		OutProblem = TEXT("The map has no route lines or no layers.");
		return false;
	}
	Out = MoveTemp(Made);
	return true;
}

int32 FCabRouteNetwork::FindPoint(FStringView Id) const { return PointList.IndexOfByPredicate([Id](const FCabRoutePoint& One) { return Id.Equals(One.Id, ESearchCase::CaseSensitive); }); }
int32 FCabRouteNetwork::FindLine(FStringView Id) const { return LineList.IndexOfByPredicate([Id](const FCabRouteLine& One) { return Id.Equals(One.Id, ESearchCase::CaseSensitive); }); }

FCabLaneSpot FCabRouteNetwork::Nearest(const FVector& Place, TFunctionRef<bool(int32)> Want, double WithinM, bool bFlat) const
{
	FCabLaneSpot Best;
	Best.AwayM = WithinM;
	for (int32 i = 0; i < LineList.Num(); ++i)
	{
		if (LineList[i].Around.ComputeSquaredDistanceToPoint(Place) > FMath::Square(FMath::Min(Best.AwayM, 1e9)) || !Want(i)) { continue; }
		double Along = 0;
		double Away = LineList[i].Path.Nearest(Place, Along);
		if (!bFlat && LineList[i].HasRise())
		{
			// As far as from the way on this side, wherever that is
			FVector Way;
			const FVector Middle = LineList[i].Path.At(Along, &Way);
			Away = FVector::Dist(Place, Middle + FVector(0, 0, LineList[i].RiseM(LineList[i].bOneWay || FVector::DotProduct(Place - Middle, CabLane::Right(Way)) >= 0, Along)));
		}
		if (Away <= Best.AwayM) { Best = { i, Along, Away }; }
	}
	return Best;
}

FCabLaneSpot FCabRouteNetwork::NearestOfficial(const FVector& Place, double WithinM, bool bFlat) const
{
	return Nearest(Place, [this](int32 Line) { return LineList[Line].bOfficial && Open[Line]; }, WithinM, bFlat);
}

FString FCabRouteNetwork::LayerAt(double HeightM) const
{
	for (const TPair<double, FString>& One : Layers) { if (HeightM >= One.Key) { return One.Value; } }
	return Layers.Num() ? Layers.Last().Value : FString();
}

// ---- Searching

double FCabRoute::SecondsLeft(double AlongM) const
{
	if (Path.Places.Num() < 2) { return 0; }
	const int32 After = FMath::Clamp(Algo::UpperBound(Path.Along, AlongM), 1, Path.Places.Num() - 1);
	const double Share = FMath::Clamp((AlongM - Path.Along[After - 1]) / (Path.Along[After] - Path.Along[After - 1]), 0.0, 1.0);
	return Seconds() - FMath::Lerp(SecondsAt[After - 1], SecondsAt[After], Share);
}

bool FCabRouteFinder::Read(const FCabContent& Content, FCabRouteFinder& Out, FString& OutProblem)
{
	FCabRouteFinder T;
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const TOptional<double> Found = Content.Tuning(FString(TEXT("gps.")) + Name);
		if (!Found) { Missing.Add(FString(TEXT("gps.")) + Name); }
		return Found.Get(0);
	};
	T.TurnCostS = G(TEXT("turn_cost_s"));
	T.SharpCostS = G(TEXT("sharp_cost_s"));
	T.UTurnCostS = G(TEXT("u_turn_cost_s"));
	T.TurnFromDeg = G(TEXT("turn_from_deg"));
	T.JoinWithinM = G(TEXT("join_within_m"));
	T.OffLaneMs = FMath::Max(1.0, G(TEXT("off_lane_kmh")) / 3.6);
	T.StraightWithinM = G(TEXT("straight_within_m"));
	T.ClimbFromM = G(TEXT("climb_from_floors")) * CabUnits::FloorM;
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

TArray<FVector> CabFindAirWay(const FVector& From, const FVector& To, const FCabAirTest& Clear)
{
	if (!Clear || Clear(From, To)) { return { From, To }; }
	if (!Clear(From, From))
	{
		// Beside a wall, as at every stop, nothing is clear. First a step away from it, on this side of the wall
		// Level if it can, because straight up or down it would only come back to go round something
		for (const TPair<double, bool>& Try : { TPair<double, bool>(6, false), TPair<double, bool>(10, false), TPair<double, bool>(16, false), TPair<double, bool>(6, true), TPair<double, bool>(10, true), TPair<double, bool>(16, true), TPair<double, bool>(24, false) })
		{
			const double StepM = Try.Key;
			TOptional<FVector> Best;
			for (int32 i = Try.Value ? 8 : 0; i < (Try.Value ? 10 : 8); ++i)
			{
				const FVector Way = i < 8 ? FVector(1, 0, 0).RotateAngleAxis(45 * i, FVector::UpVector) : FVector(0, 0, i == 8 ? 1 : -1), There = From + Way * StepM;
				if (Clear(There, From + Way * StepM * 0.6) && (!Best || FVector::Dist(There, To) < FVector::Dist(*Best, To))) { Best = There; }
			}
			if (!Best) { continue; }
			TArray<FVector> Out = CabFindAirWay(*Best, To, Clear);
			if (Out.Num()) { Out.Insert(From, 0); }
			return Out;
		}
		return {};
	}
	constexpr double CellM = 12, CloseM = 18, NearM = 60, UpCosts = 1.5; // Streets first, then up or down
	struct FTry { double Eager; int32 Steps; };
	struct FNode { double Cost = UE_DOUBLE_BIG_NUMBER; FIntVector Before; bool bDone = false; };
	TMap<FIntVector, FNode> Nodes;
	TMap<FIntVector, bool> Free;
	auto At = [&From](const FIntVector& C) { return From + FVector(C.X, C.Y, C.Z) * CellM; };
	auto IsFree = [&](const FIntVector& C)
	{
		if (const bool* Known = Free.Find(C)) { return *Known; }
		return Free.Add(C, C == FIntVector::ZeroValue || Clear(At(C), At(C)));
	};
	using FEntry = TPair<double, FIntVector>;
	auto Sooner = [](const FEntry& A, const FEntry& B) { return A.Key < B.Key; };
	TArray<FEntry> Open;
	TOptional<FIntVector> End;
	FIntVector Nearest = FIntVector::ZeroValue;
	// First a short way. If that takes too long, as down between the towers to the Sump, any way
	for (const FTry& Try : { FTry{ 1.3, 2500 }, FTry{ 4, 5000 } })
	{
		if (End) { break; }
		Nodes.Reset();
		Open.Reset();
		Nodes.Add(FIntVector::ZeroValue).Cost = 0;
		Open.HeapPush({ 0, FIntVector::ZeroValue }, Sooner);
		for (int32 Step = 0; Step < Try.Steps && Open.Num() && !End; ++Step)
		{
			FEntry Now;
			Open.HeapPop(Now, Sooner);
			FNode& Here = Nodes[Now.Value];
			if (Here.bDone) { continue; }
			Here.bDone = true;
			const double Cost = Here.Cost;
			// Places to stop are on ledges, where nothing is quite clear, so the last few metres are not tested
			if (FVector::Dist(At(Now.Value), To) <= CloseM) { End = Now.Value; break; }
			if (!Nodes.Contains(Nearest) || FVector::DistSquared(At(Now.Value), To) < FVector::DistSquared(At(Nearest), To)) { Nearest = Now.Value; }
			for (int32 X = -1; X <= 1; ++X)
			{
				for (int32 Y = -1; Y <= 1; ++Y)
				{
					for (int32 Z = -1; Z <= 1; ++Z)
					{
						const FIntVector Next = Now.Value + FIntVector(X, Y, Z);
						if ((!X && !Y && !Z) || !IsFree(Next)) { continue; }
						const double Whole = Cost + FVector(X, Y, Z * UpCosts).Size() * CellM;
						FNode& There = Nodes.FindOrAdd(Next);
						if (There.bDone || Whole >= There.Cost || !Clear(At(Now.Value), At(Next))) { continue; }
						There.Cost = Whole;
						There.Before = Now.Value;
						// What is left costs as much upwards as what is done. Without that, a stop far above its lane was never found
						const FVector Left = To - At(Next);
						Open.HeapPush({ Whole + FVector(Left.X, Left.Y, Left.Z * UpCosts).Size() * Try.Eager, Next }, Sooner);
					}
				}
			}
		}
	}
	// A place that is shut in: as near as it gets, and the rest straight
	if (!End && FVector::Dist(At(Nearest), To) < NearM) { End = Nearest; }
	// A long way that ended behind a building goes on from there, as a new search
	TArray<FVector> Rest;
	if (!End && FVector::Dist(At(Nearest), To) < FVector::Dist(From, To) / 2)
	{
		// Backwards, because a gap that is hardly wider than a cab is right before the stop, and the steps have to meet it
		Rest = CabFindAirWay(To, At(Nearest), Clear);
		Algo::Reverse(Rest);
		if (Rest.Num()) { End = Nearest; }
	}
	if (!End) { return {}; }
	TArray<FVector> Steps;
	if (Rest.IsEmpty()) { Steps.Add(To); }
	for (FIntVector C = *End; C != FIntVector::ZeroValue; C = Nodes[C].Before) { Steps.Add(At(C)); }
	Steps.Add(From);
	Algo::Reverse(Steps);
	// Leave out every corner that is not needed
	TArray<FVector> Out = { Steps[0] };
	for (int32 i = 0; i < Steps.Num() - 1;)
	{
		int32 Next = Steps.Num() - 1;
		while (Next > i + 1 && !Clear(Steps[i], Steps[Next])) { --Next; }
		Out.Add(Steps[Next]);
		i = Next;
	}
	for (int32 i = 1; i < Rest.Num(); ++i) { Out.Add(Rest[i]); }
	return Out;
}

FCabRoute FCabRouteFinder::Find(const FCabRouteNetwork& Network, const FVector& From, TOptional<double> Heading, const FVector& To, const FCabAirTest& Clear) const
{
	FCabRoute Out;
	double Seconds = 0;
	auto Go = [&](const FVector& Place, double SpeedMs)
	{
		const double Before = Out.Path.LengthM();
		const int32 Count = Out.Path.Places.Num();
		Out.Path.Add(Place);
		if (Out.Path.Places.Num() == Count) { return; }
		Seconds += SpeedMs > 0 ? (Out.Path.LengthM() - Before) / SpeedMs : 0;
		Out.SecondsAt.Add(Seconds);
	};
	// Close by, a lane would only be a detour
	if (Clear && FVector::Dist(From, To) < StraightWithinM)
	{
		const TArray<FVector> Air = CabFindAirWay(From, To, Clear);
		for (const FVector& One : Air) { Go(One, OffLaneMs); }
		if (Out.IsSet() && Out.Path.LengthM() < StraightWithinM * 2)
		{
			CabLane::Round(Out, Network, Clear);
			return Out;
		}
		Out = FCabRoute();
		Seconds = 0;
	}
	const FCabLaneSpot Start = Network.NearestOfficial(From, UE_DOUBLE_BIG_NUMBER, true), 
		// Nobody has to go up or down a column only to stop beside it
		End = Network.Nearest(To, [&](int32 One) { return Network.Lines()[One].bOfficial && Network.IsOpen(One) && !Network.Lines()[One].IsColumn(); }, UE_DOUBLE_BIG_NUMBER, true);
	if (!Start.IsSet() || !End.IsSet()) { return Out; }
	const TArray<FCabRouteLine>& Lines = Network.Lines();

	// A state is a line and a way along it: line × 2, plus 1 for backwards
	auto WayInto = [&](int32 State) { FVector W; const FCabPath& P = Lines[State / 2].Path; P.At(State % 2 ? P.LengthM() : 0, &W); return State % 2 ? -W : W; };
	auto WayOut = [&](int32 State) { FVector W; const FCabPath& P = Lines[State / 2].Path; P.At(State % 2 ? 0 : P.LengthM(), &W); return State % 2 ? -W : W; };
	auto Bend = [](const FVector& A, const FVector& B) { return A.Size2D() < 0.05 || B.Size2D() < 0.05 ? 0 : CabFlight::TurnBetween(HeadingOf(A), HeadingOf(B)); };
	auto Allowed = [&](int32 State) { const FCabRouteLine& L = Lines[State / 2]; return L.bOfficial && Network.IsOpen(State / 2) && L.SpeedMs > 0 && !(L.bOneWay && State % 2); };

	struct FBest { double Seconds = UE_DOUBLE_BIG_NUMBER; int32 Before = INDEX_NONE; bool bDone = false; };
	TArray<FBest> Best;
	Best.SetNum(Lines.Num() * 2);
	using FEntry = TPair<double, int32>;
	auto Sooner = [](const FEntry& A, const FEntry& B) { return A.Key < B.Key; };
	TArray<FEntry> Open;
	// Seconds are counted to the end of the line, so the first line costs only its rest
	double Quickest = UE_DOUBLE_BIG_NUMBER;
	int32 Last = INDEX_NONE, LastBefore = INDEX_NONE;
	double LastJoinM = 0;
	TMap<int32, double> JoinM; // Where each first line is joined
	auto StartOn = [&](const FCabLaneSpot& Spot)
	{
		const FCabRouteLine& Line = Lines[Spot.Line];
		const double Length = Line.Path.LengthM();
		for (int32 Back = 0; Back < 2; ++Back)
		{
			const int32 State = Spot.Line * 2 + Back;
			if (!Allowed(State)) { continue; }
			FVector Way;
			Line.Path.At(Spot.AlongM, &Way);
			if (Back) { Way = -Way; }
			const double Facing = Heading && Way.Size2D() > 0.3 ? FMath::Abs(CabFlight::TurnBetween(*Heading, HeadingOf(Way))) : 0;
			// A lane to the side is joined further on, not square
			const bool bBeside = Clear && Spot.AwayM > Line.WidthM;
			const double Shift = bBeside ? FMath::Min(Spot.AwayM, Back ? Spot.AlongM : Length - Spot.AlongM) : 0;
			double Join = Spot.AlongM + (Back ? -Shift : Shift);
			auto Reach = [&](double At)
			{
				double Cost = Facing > 90 ? UTurnCostS : 0;
				if (!bBeside) { return Cost; }
				const FVector There = Line.Path.At(At) - From;
				if (Heading && There.Size2D() > Line.WidthM && FMath::Abs(CabFlight::TurnBetween(*Heading, HeadingOf(There))) > 90) { Cost = UTurnCostS; }
				return Cost + There.Size() / OffLaneMs;
			};
			// Straight there, if the place is on this line and further on
			if (Spot.Line == End.Line && (Back ? End.AlongM <= Spot.AlongM : End.AlongM >= Spot.AlongM))
			{
				const double At = Back ? FMath::Max(Join, End.AlongM) : FMath::Min(Join, End.AlongM);
				const double There = Reach(At) + FMath::Abs(End.AlongM - At) / Line.AverageMs;
				if (There < Quickest)
				{
					Quickest = There;
					Last = State;
					LastJoinM = At;
				}
			}
			const double Whole = Reach(Join) + (Back ? Join : Length - Join) / Line.AverageMs;
			JoinM.Add(State, Join);
			Best[State].Seconds = Whole;
			Open.HeapPush({ Whole, State }, Sooner);
		}
	};
	StartOn(Start);
	if (Clear)
	{
		for (int32 i = 0; i < Lines.Num(); ++i)
		{
			if (i == Start.Line || Lines[i].Around.ComputeSquaredDistanceToPoint(From) > FMath::Square(Start.AwayM + JoinWithinM) || !Lines[i].bOfficial || !Network.IsOpen(i)) { continue; }
			FCabLaneSpot Spot{ i, 0, 0 };
			Spot.AwayM = Lines[i].Path.Nearest(From, Spot.AlongM);
			if (Spot.AwayM <= Start.AwayM + JoinWithinM) { StartOn(Spot); }
		}
	}

	while (Open.Num())
	{
		FEntry Now;
		Open.HeapPop(Now, Sooner);
		FBest& Here = Best[Now.Value];
		if (Here.bDone) { continue; }
		Here.bDone = true;
		if (Here.Seconds >= Quickest) { break; }
		const FCabRouteLine& Line = Lines[Now.Value / 2];
		const int32 Point = Now.Value % 2 ? Line.From : Line.To;
		for (const int32 Next : Network.Points()[Point].Lines)
		{
			const FCabRouteLine& Onto = Lines[Next];
			if (Next == Now.Value / 2) { continue; }
			const int32 State = Next * 2 + (Onto.From == Point ? 0 : 1);
			if (!Allowed(State)) { continue; }
			const FCabLaneWay Mine{ Now.Value / 2, Now.Value % 2 == 0 }, Its{ Next, State % 2 == 0 };
			// A turn that is closed to traffic has a curve all the same, but others are better
			const bool bSharp = Network.BendDeg(Mine, Its) > Network.RampTuning().SharpDeg, bClosed = !bSharp && Network.IsHard(Mine, Its);
			const double Turn = bSharp ? SharpCostS : bClosed ? TurnCostS * 2 : FMath::Abs(Bend(WayOut(Now.Value), WayInto(State))) >= TurnFromDeg ? TurnCostS : 0;
			const double Base = Here.Seconds + Turn;
			if (Next == End.Line)
			{
				const double There = Base + (State % 2 ? Onto.Path.LengthM() - End.AlongM : End.AlongM) / Onto.AverageMs;
				// The last line is not finished, so what came before it is kept apart from its own best
				if (There < Quickest)
				{
					Quickest = There;
					Last = State;
					LastBefore = Now.Value; // Apart, because this line may also be the first
				}
			}
			const double Whole = Base + Onto.Path.LengthM() / Onto.AverageMs;
			if (!Best[State].bDone && Whole < Best[State].Seconds)
			{
				Best[State].Seconds = Whole;
				Best[State].Before = Now.Value;
				Open.HeapPush({ Whole, State }, Sooner);
			}
		}
	}
	if (Last == INDEX_NONE) { return Out; }

	TArray<int32> States = { Last };
	for (int32 S = LastBefore; S != INDEX_NONE && States.Num() <= Best.Num(); S = Best[S].Before) { States.Add(S); }
	Algo::Reverse(States);
	const double FirstM = States.Num() == 1 ? LastJoinM : JoinM.FindRef(States[0]);
	if (Clear)
	{
		// From the cab to its lane. If nothing leads there, the route starts at the lane
		const FCabRouteLine& Line = Lines[States[0] / 2];
		if (FVector::Dist(From, Line.Path.At(FirstM)) > Line.WidthM)
		{
			for (const FVector& One : CabFindAirWay(From, Line.Path.At(FirstM), Clear)) { Go(One, OffLaneMs); }
		}
	}

	for (int32 i = 0; i < States.Num(); ++i)
	{
		const FCabRouteLine& Line = Lines[States[i] / 2];
		const bool bBack = States[i] % 2 != 0;
		double A = bBack ? Line.Path.LengthM() : 0, B = Line.Path.LengthM() - A;
		if (i == 0) { A = FirstM; }
		if (i == States.Num() - 1) { B = End.AlongM; }
		if (i > 0)
		{
			const double Angle = Bend(WayOut(States[i - 1]), WayInto(States[i]));
			if (FMath::Abs(Angle) >= TurnFromDeg)
			{
				Seconds += TurnCostS;
				Out.Turns.Add({ Out.Path.LengthM(), Angle > 0 ? FName("turn_left") : FName("turn_right"), 0 });
			}
		}
		const double LegFrom = Out.Path.LengthM();
		const FVector First = Line.Path.At(A), Final = Line.Path.At(B);
		if (FMath::Abs(Final.Z - First.Z) >= ClimbFromM)
		{
			// At a column it is said for the column itself, not for the road there
			const double At = Line.IsColumn() ? LegFrom + FMath::Max(0.0, Line.ColumnFromM - Line.ColumnTurnM * UE_DOUBLE_HALF_PI - A) : LegFrom;
			Out.Turns.Add({ At, Final.Z > First.Z ? FName("climb_to") : FName("descend_to"), FMath::RoundToInt(Final.Z / CabUnits::FloorM) });
		}
		Go(First, Line.AverageMs);
		const TArray<double>& Along = Line.Path.Along;
		for (int32 k = bBack ? Along.Num() - 1 : 0; Along.IsValidIndex(k); k += bBack ? -1 : 1)
		{
			if (Along[k] > FMath::Min(A, B) && Along[k] < FMath::Max(A, B)) { Go(Line.Path.Places[k], Line.AverageMs); }
		}
		Go(Final, Line.AverageMs);
		Out.Legs.Add({ States[i] / 2, !bBack, LegFrom, Out.Path.LengthM(), bBack ? Line.Path.LengthM() - A : A });
	}
	// From the lane to the place itself. If nothing leads there, the route ends at the lane
	if (Clear) { for (const FVector& One : CabFindAirWay(Lines[End.Line].Path.At(End.AlongM), To, Clear)) { Go(One, OffLaneMs); } }
	else { Go(To, Lines[End.Line].SpeedMs); }
	CabLane::Round(Out, Network, Clear);
	return Out;
}
