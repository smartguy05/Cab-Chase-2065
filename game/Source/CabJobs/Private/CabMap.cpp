#include "CabMap.h"
#include "CabUnits.h"
#include "CabMouths.h"
#include "CabLedges.h"

#include "CabContent.h"
#include "CabRouteNetwork.h"

bool FCabMapNumbers::Read(const FCabContent& Content, FCabMapNumbers& Out, FString& OutProblem)
{
	TArray<FString> Missing;
	auto G = [&](const TCHAR* Name)
	{
		const FString Path = FString(TEXT("map.")) + Name;
		const TOptional<double> Found = Content.Tuning(Path);
		if (!Found) { Missing.Add(Path); }
		return Found.Get(0);
	};
	FCabMapNumbers T;
	T.StopsMost = FMath::RoundToInt(G(TEXT("stops_most")));
	T.ArrivedM = G(TEXT("arrived_m"));
	T.SnapM = G(TEXT("snap_m"));
	T.HidingWithinM = G(TEXT("hiding_within_m"));
	T.ShortcutShare = G(TEXT("shortcut_share"));
	T.PickPixels = G(TEXT("pick_pixels"));
	T.ZoomLeast = G(TEXT("zoom_least"));
	T.ZoomMost = G(TEXT("zoom_most"));
	T.ZoomFirst = G(TEXT("zoom_first"));
	T.NamesFrom = G(TEXT("names_from"));
	T.MovePixels = G(TEXT("move_pixels"));
	T.ZoomTimes = G(TEXT("zoom_times"));
	const TArray<double> Room = Content.TuningList(TEXT("traffic.garages.room_m"));
	if (Room.Num() == 3) { T.RoomM = FVector(Room[0], Room[1], Room[2]); } else { Missing.Add(TEXT("traffic.garages.room_m")); }
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = T;
	return true;
}

FCabStops::EDo FCabStops::Step(TArray<FCabStop>& Stops, const FVector& Cab, bool bJob, const FCabMapNumbers& Numbers, FString& Reached)
{
	if (Stops.Num() && FVector::Dist(Stops[0].Place, Cab) <= Numbers.ArrivedM)
	{
		Reached = Stops[0].Name;
		Stops.RemoveAt(0);
	}
	if (Stops.Num())
	{
		if (To == Stops[0].Id) { return EDo::Nothing; }
		To = Stops[0].Id;
		return EDo::Go;
	}
	if (To.IsEmpty()) { return EDo::Nothing; }
	Forget();
	return bJob ? EDo::Job : EDo::Nowhere;
}

int32 FCabShortcuts::Step(const FCabRouteNetwork& Network, const FVector& Cab, const FCabMapNumbers& Numbers)
{
	auto Fits = [&](const FCabLaneSpot& Spot) { return Spot.IsSet() && Spot.AwayM <= Network.Lines()[Spot.Line].WidthM / 2 + 2; };
	// The one they are in counts for as long as they are in it, also where it crosses another
	FCabLaneSpot Spot = Line == INDEX_NONE ? FCabLaneSpot() : Network.Nearest(Cab, [this](int32 One) { return One == Line; }, 60);
	if (!Fits(Spot))
	{
		Line = INDEX_NONE;
		Spot = Network.Nearest(Cab, [&](int32 One) { return !Network.Lines()[One].IsRoad(); }, 60);
		if (!Fits(Spot)) { return INDEX_NONE; }
		Line = Spot.Line;
		FromM = ToM = Spot.AlongM;
	}
	FromM = FMath::Min(FromM, Spot.AlongM);
	ToM = FMath::Max(ToM, Spot.AlongM);
	return ToM - FromM >= Network.Lines()[Line].Path.LengthM() * Numbers.ShortcutShare ? Line : INDEX_NONE;
}

bool CabStarts::At(const FCabContent& Content, const FString& Stop, FVector& Place, double& Heading)
{
	const FCabItem* One = Content.Find(TEXT("map/places/places"), Stop);
	if (!One || One->Text(TEXT("kind")) != TEXT("passenger_stop")) { return false; }
	Place = FVector(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM);
	const TArray<double> Room = Content.TuningList(TEXT("traffic.garages.room_m"));
	if (const FCabMouth* Garage = Room.Num() == 3 ? CabMouths::Within(Place, FVector(Room[0], Room[1], Room[2])) : nullptr)
	{
		Heading = Garage->Yaw;
		return true;
	}
	// The edge is on the right, as it is for everybody who stops there
	constexpr double WithinM = 70;
	const FCabLedge* Edge = CabLedges::OfStop(Stop);
	double Best = WithinM;
	auto See = [&](const FCabLedge& Its)
	{
		const double Away = FVector::Dist(Its.Place, Place);
		if (Away < Best && FMath::Abs(Its.Place.Z - Place.Z) < 5) { Best = Away; Edge = &Its; }
	};
	if (!Edge)
	{
		for (const FCabPlatform& Its : CabLedges::Platforms()) { See(Its.Edge); }
		for (const FCabLedge& Its : CabLedges::All()) { See(Its); }
	}
	if (!Edge) { return false; }
	Heading = Edge->Yaw - 90;
	return true;
}

FCabMapMenu::FCabMapMenu(const FCabMapNumbers& InNumbers, const FCabRouteNetwork& InNetwork, TArray<FCabMapLayer> InLayers, TArray<FCabMapPlace> InPlaces, const FVector& Cab, TSet<FKey> InOwnKeys)
	: Numbers(InNumbers), Network(InNetwork), LayerList(MoveTemp(InLayers)), PlaceList(MoveTemp(InPlaces)), OwnKeys(MoveTemp(InOwnKeys)), Centre(Cab.X, Cab.Y), Zoom(InNumbers.ZoomFirst)
{
	const FString Here = Network.LayerAt(Cab.Z);
	Shown = FMath::Max(0, LayerList.IndexOfByPredicate([&](const FCabMapLayer& One) { return One.Id == Here; }));
	for (int32 i = 0; i < PlaceList.Num(); ++i) { if (!PlaceList[i].IsSmall() && (!PlaceList[i].IsLift() || PlaceList[i].Layer == Here)) { RowList.Add(i); } }
	// Where the job goes, then the garages, then whatever is near
	RowList.Sort([&](int32 A, int32 B)
	{
		auto Rank = [&](int32 One) { const ECabMapKind Kind = PlaceList[One].Kind; return Kind == ECabMapKind::Goal ? 0 : Kind == ECabMapKind::Garage ? 1 : Kind == ECabMapKind::Job ? 2 : 3; };
		return Rank(A) != Rank(B) ? Rank(A) < Rank(B) : FVector::DistSquared(PlaceList[A].Place, Cab) < FVector::DistSquared(PlaceList[B].Place, Cab);
	});
}

const FCabMapPlace* FCabMapMenu::Under() const
{
	const FCabMapPlace* Best = nullptr;
	double BestAway = Numbers.PickPixels;
	for (const FCabMapPlace& One : PlaceList)
	{
		if (!IsSeen(One)) { continue; }
		// A big one wins over a small one beside it
		const double Away = FVector2D::Distance(ToPixels(One.Place), At) * (One.IsSmall() ? 1.5 : 1);
		if (Away > BestAway) { continue; }
		Best = &One;
		BestAway = Away;
	}
	return Best;
}

FCabMapPlace FCabMapMenu::Picked() const
{
	if (const FCabMapPlace* One = Under()) { return *One; }
	const FVector2D Where = ToMetres(At);
	const FCabMapLayer& Layer = LayerList[Shown];
	FCabMapPlace Out;
	Out.Kind = ECabMapKind::Marker;
	Out.Layer = Layer.Id;
	Out.Place = FVector(Where, Layer.LaneM);
	// On the road beside it, at the height of that road, so that a marker is seldom inside a building
	double Best = Numbers.SnapM;
	for (const FCabRouteLine& Line : Network.Lines())
	{
		if (!Line.bOfficial || Line.Layer != Layer.Id || Line.Kind != TEXT("lane")) { continue; }
		for (int32 i = 1; i < Line.Path.Places.Num(); ++i)
		{
			const FVector A = Line.Path.Places[i - 1], B = Line.Path.Places[i];
			const FVector2D Way(B - A);
			const double Share = Way.SizeSquared() > 0 ? FMath::Clamp(FVector2D::DotProduct(Where - FVector2D(A), Way) / Way.SizeSquared(), 0.0, 1.0) : 0;
			const FVector There = FMath::Lerp(A, B, Share);
			const double Away = FVector2D::Distance(FVector2D(There), Where);
			if (Away >= Best) { continue; }
			Best = Away;
			Out.Place = There;
		}
	}
	Out.Id = FString::Printf(TEXT("marker_%d_%d_%d"), FMath::RoundToInt32(Out.Place.X), FMath::RoundToInt32(Out.Place.Y), FMath::RoundToInt32(Out.Place.Z));
	return Out;
}

void FCabMapMenu::Move(const FVector2D& Pixels)
{
	constexpr double Edge = 2500; // The city's
	Centre.X = FMath::Clamp(Centre.X + Pixels.X / Zoom, -Edge, Edge);
	Centre.Y = FMath::Clamp(Centre.Y - Pixels.Y / Zoom, -Edge, Edge);
	Row = -1;
}

// What is under the pointer stays there
void FCabMapMenu::ZoomBy(double Times)
{
	const FVector2D Before = ToMetres(At);
	Zoom = FMath::Clamp(Zoom * Times, Numbers.ZoomLeast, Numbers.ZoomMost);
	const FVector2D After = ToMetres(At);
	Centre += Before - After;
}

void FCabMapMenu::ToRow(int32 Which)
{
	if (RowList.IsEmpty()) { return; }
	Row = (Which + RowList.Num()) % RowList.Num();
	const FCabMapPlace& One = PlaceList[RowList[Row]];
	Centre = FVector2D(One.Place);
	At = FVector2D::ZeroVector;
	ClickLayer(LayerList.IndexOfByPredicate([&](const FCabMapLayer& Mine) { return Mine.Id == One.Layer; }));
}

void FCabMapMenu::Click(bool bAdd) { Waiting = FCabMapChoice{ bAdd ? FCabMapChoice::EKind::Add : FCabMapChoice::EKind::Go, Picked() }; }

void FCabMapMenu::ClickRow(int32 Which)
{
	if (!RowList.IsValidIndex(Which)) { return; }
	if (Row != Which) { ToRow(Which); return; } // The first click shows it
	Waiting = FCabMapChoice{ FCabMapChoice::EKind::Go, PlaceList[RowList[Which]] };
}

void FCabMapMenu::Down(FKey Key, bool bRepeat)
{
	using EKind = FCabMapChoice::EKind;
	if (Key.IsGamepadKey() != bGamepad)
	{
		bGamepad = Key.IsGamepadKey();
		if (bGamepad) { At = FVector2D::ZeroVector; } // The sticks move the map under its middle
	}
	const bool bWas = Held.Contains(Key);
	Held.Add(Key);
	if (Key == EKeys::Gamepad_DPad_Up || Key == EKeys::PageUp) { ClickLayer(Shown - 1); return; }
	if (Key == EKeys::Gamepad_DPad_Down || Key == EKeys::PageDown) { ClickLayer(Shown + 1); return; }
	if (Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Tab) { ToRow(Row + 1); return; }
	if (Key == EKeys::Gamepad_DPad_Left) { ToRow(Row < 0 ? -1 : Row - 1); return; }
	if (bRepeat || bWas) { return; }
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right || OwnKeys.Contains(Key)) { Waiting = FCabMapChoice{ EKind::Back }; }
	else if (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom) { Click(false); }
	else if (Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Left) { Click(true); }
	else if (Key == EKeys::G || Key == EKeys::Gamepad_FaceButton_Top) { Waiting = FCabMapChoice{ EKind::Garage }; }
	else if (Key == EKeys::J || Key == EKeys::Gamepad_LeftShoulder) { Waiting = FCabMapChoice{ EKind::Jobs }; }
	else if (Key == EKeys::T || Key == EKeys::Gamepad_RightShoulder) { Waiting = FCabMapChoice{ EKind::Tow, Picked() }; }
	else if (Key == EKeys::C || Key == EKeys::Gamepad_Special_Right) { Waiting = FCabMapChoice{ EKind::Clear }; }
}

void FCabMapMenu::Axis(FKey Key, double Value)
{
	constexpr double Loose = 0.2;
	const double Much = FMath::Abs(Value) < Loose ? 0 : (Value - FMath::Sign(Value) * Loose) / (1 - Loose);
	if (Key == EKeys::Gamepad_LeftX) { Stick.X = Much; }
	else if (Key == EKeys::Gamepad_LeftY) { Stick.Y = Much; }
	else if (Key == EKeys::Gamepad_RightY) { ZoomStick = Much; }
	if (Much != 0 && !bGamepad)
	{
		bGamepad = true;
		At = FVector2D::ZeroVector;
	}
}

void FCabMapMenu::Tick(double Seconds)
{
	auto Is = [this](const FKey& One, const FKey& Other) { return Held.Contains(One) || Held.Contains(Other) ? 1.0 : 0.0; };
	const FVector2D Way(Stick.X + Is(EKeys::D, EKeys::Right) - Is(EKeys::A, EKeys::Left), -Stick.Y + Is(EKeys::S, EKeys::Down) - Is(EKeys::W, EKeys::Up));
	if (!Way.IsZero()) { Move(Way * Numbers.MovePixels * Seconds); }
	const double In = ZoomStick + Is(EKeys::Equals, EKeys::Add) - Is(EKeys::Hyphen, EKeys::Subtract);
	if (In != 0) { ZoomBy(FMath::Pow(Numbers.ZoomTimes, In * Seconds)); }
}

TOptional<FCabMapChoice> FCabMapMenu::Next()
{
	if (!Waiting || !Held.IsEmpty()) { return {}; }
	const TOptional<FCabMapChoice> Out = Waiting;
	Waiting.Reset();
	return Out;
}
