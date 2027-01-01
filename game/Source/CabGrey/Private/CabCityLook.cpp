#include "CabCityLook.h"

#include "CabHidden.h"
#include "CabLedges.h"
#include "CabMouths.h"
#include "CabContent.h"
#include "CabGreyDistrict.h"
#include "CabUnits.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr double NearM = 50, BayM = 4, HoldM = 1.6; // A piece this far out from a wall is held by it

	// A number from 0 to 1 that is always the same for the same place
	double Pick(uint32 A, uint32 B, uint32 C = 0, uint32 D = 0)
	{
		uint32 H = HashCombineFast(HashCombineFast(A * 2654435761u, B * 2246822519u + 374761393u), HashCombineFast(C * 3266489917u + 668265263u, D * 1597334677u + 97u));
		H ^= H >> 15; H *= 2246822519u; H ^= H >> 13; H *= 3266489917u; H ^= H >> 16;
		return H / 4294967296.0;
	}

	uint32 IdOf(const FCabGreyBlock& Block)
	{
		// Pieces of one tower share it
		return HashCombineFast(FMath::RoundToInt32(Block.Centre.X * 4) * 73856093u, FMath::RoundToInt32(Block.Centre.Y * 4) * 19349663u);
	}

	FName OneOf(const FCabLayerLook::FMix& Mix, double At)
	{
		double Sum = 0;
		for (const TPair<FName, double>& One : Mix) { Sum += One.Value; }
		At *= Sum;
		for (const TPair<FName, double>& One : Mix)
		{
			At -= One.Value;
			if (At <= 0) { return One.Key; }
		}
		return Mix.Num() ? Mix.Last().Key : NAME_None;
	}

	// Its front, which is minus y in a model file, looks along Yaw. Degrees from east towards north, metres
	FTransform Facing(const FVector& Place, double Yaw, const FVector& Scale = FVector::OneVector)
	{
		return FTransform(FRotator(0, -Yaw - 90, 0), CabUnits::ToUnreal(Place), Scale);
	}
}

static constexpr double MouthsNearM = 60;
static constexpr int32 LedgeMark = 2; // Among the mouths, where 1 is an open garage

bool FCabCityLookNumbers::Read(const FCabContent& Content, FCabCityLookNumbers& Out, FString& OutProblem)
{
	FCabCityLookNumbers T;
	TArray<FString> Missing;
	auto G = [&](const FString& Path)
	{
		const TOptional<double> Value = Content.Tuning(TEXT("city_look.") + Path);
		if (!Value) { Missing.Add(Path); }
		return Value.Get(0);
	};
	auto Pair = [&](const FString& Path, double& A, double& B)
	{
		const TArray<double> List = Content.TuningList(TEXT("city_look.") + Path);
		if (List.Num() == 2) { A = List[0]; B = List[1]; }
		else { Missing.Add(Path); }
	};
	auto Mix = [&](const FString& Path)
	{
		FCabLayerLook::FMix Made;
		// ../ is for what is not part of city_look
		const TSharedPtr<FJsonValue> Value = Content.Value(TEXT("tuning"), Path.StartsWith(TEXT("../")) ? Path.RightChop(3) : TEXT("city_look.") + Path);
		const TSharedPtr<FJsonObject>* Fields = nullptr;
		if (!Value || !Value->TryGetObject(Fields)) { Missing.Add(Path); }
		else { for (const auto& One : (*Fields)->Values) { Made.Emplace(FName(*FString(One.Key)), One.Value->AsNumber()); } }
		return Made;
	};
	auto Names = [&](const FString& Path)
	{
		TArray<FName> Made;
		const TSharedPtr<FJsonValue> Value = Content.Value(TEXT("tuning"), TEXT("city_look.") + Path);
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Value || !Value->TryGetArray(List)) { Missing.Add(Path); }
		else { for (const TSharedPtr<FJsonValue>& One : *List) { Made.Add(FName(*One->AsString())); } }
		return Made;
	};
	Pair(TEXT("panel_m"), T.PanelWideM, T.PanelHighM);
	T.PanelOutM = G(TEXT("panel_out_m"));
	T.PanelOpenM = G(TEXT("panel_open_m"));
	T.PieceOpenM = G(TEXT("piece_open_m"));
	T.BoardsOpenM = G(TEXT("boards_open_m"));
	T.BoardSlotM = G(TEXT("board_slot_m"));
	for (const bool bWide : { true, false }) { for (const FName One : Names(bWide ? TEXT("adverts.wide") : TEXT("adverts.tall"))) { T.Adverts.Add({ One, bWide }); } }
	auto Green = [&](const FString& Path)
	{
		const TOptional<double> Value = Content.Tuning(TEXT("greenery.") + Path);
		if (!Value) { Missing.Add(TEXT("greenery.") + Path); }
		return Value.Get(0);
	};
	T.TreeEveryM2 = Green(TEXT("tree_every_m2"));
	T.TreeApartM = Green(TEXT("tree_apart_m"));
	T.ShrubEveryM2 = Green(TEXT("shrub_every_m2"));
	T.BedEveryM2 = Green(TEXT("bed_every_m2"));
	T.BenchEveryM2 = Green(TEXT("bench_every_m2"));
	T.TuftEveryM2 = Green(TEXT("tuft_every_m2"));
	T.IvyShare = Green(TEXT("ivy_share"));
	T.LiftAwayM = G(TEXT("lift_boards.away_m"));
	T.LiftEndsM = G(TEXT("lift_boards.ends_m"));
	T.LiftLongM = G(TEXT("lift_boards.long_m"));
	for (const FCabItem* One : Content.All(TEXT("map/routes/lines")))
	{
		const TSharedPtr<FJsonObject>* Column = nullptr;
		if (!One->Fields->TryGetObjectField(TEXT("column"), Column)) { continue; }
		const FCabItem* From = Content.Find(TEXT("map/routes/points"), One->Text(TEXT("from")));
		const FCabItem* To = Content.Find(TEXT("map/routes/points"), One->Text(TEXT("to")));
		double Towards = 0, AwayM = 0;
		if (!From || !To || !(*Column)->TryGetNumberField(TEXT("towards_deg"), Towards) || !(*Column)->TryGetNumberField(TEXT("out_m"), AwayM)) { Missing.Add(One->Id + TEXT(".column")); continue; }
		const double A = From->Number(TEXT("floor")).Get(0) * CabUnits::FloorM, B = To->Number(TEXT("floor")).Get(0) * CabUnits::FloorM;
		const FVector Foot = FVector(From->Number(TEXT("x")).Get(0), From->Number(TEXT("y")).Get(0), FMath::Min(A, B)) + FRotator(0, Towards, 0).Vector() * AwayM;
		T.Lifts.Add({ Foot, FMath::Max(A, B), Towards });
	}
	T.MuralM = G(TEXT("mural_m"));
	const double TubeAwayM = G(TEXT("pipes_clear_m"));
	for (const FCabItem* One : Content.All(TEXT("map/routes/lines")))
	{
		const FCabItem* From = One->Text(TEXT("type")) == TEXT("pipe") ? Content.Find(TEXT("map/routes/points"), One->Text(TEXT("from"))) : nullptr;
		const FCabItem* To = From ? Content.Find(TEXT("map/routes/points"), One->Text(TEXT("to"))) : nullptr;
		if (!To) { continue; }
		auto Place = [](const FCabItem& Its) { return FVector(Its.Number(TEXT("x")).Get(0), Its.Number(TEXT("y")).Get(0), Its.Number(TEXT("floor")).Get(0) * CabUnits::FloorM); };
		FTube& Its = T.Tubes.AddDefaulted_GetRef();
		Its.AwayM = One->Number(TEXT("width_m")).Get(0) / 2 + TubeAwayM;
		Its.Places.Add(Place(*From));
		const TArray<TSharedPtr<FJsonValue>>* Via = nullptr;
		if (One->Fields->TryGetArrayField(TEXT("via"), Via))
		{
			for (const TSharedPtr<FJsonValue>& Each : *Via) { const TSharedPtr<FJsonObject> At = Each->AsObject(); Its.Places.Add(FVector(At->GetNumberField(TEXT("x")), At->GetNumberField(TEXT("y")), At->GetNumberField(TEXT("floor")) * CabUnits::FloorM)); }
		}
		Its.Places.Add(Place(*To));
	}
	// Nor does anything hang into a room that an alley goes through, or through the walls of a zigzag
	for (const TCHAR* File : { TEXT("Grey/rooms.json"), TEXT("Grey/alleys.json"), TEXT("Grey/hides.json"), TEXT("Grey/streets.json") })
	{
		FString Text;
		TSharedPtr<FJsonObject> All;
		if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / File)) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), All) || !All) { Missing.Add(File); continue; }
		const TArray<TSharedPtr<FJsonValue>>* Clear = nullptr;
		if (!All->TryGetArrayField(TEXT("clear"), Clear)) { Missing.Add(FString(File) + TEXT(".clear")); continue; }
		for (const TSharedPtr<FJsonValue>& One : *Clear)
		{
			const TArray<TSharedPtr<FJsonValue>>& N = One->AsArray();
			T.Clear.Add({ FVector(N[0]->AsNumber(), N[1]->AsNumber(), N[2]->AsNumber()), FVector(N[3]->AsNumber(), N[4]->AsNumber(), N[5]->AsNumber()), N[6]->AsNumber() });
			const FClear& Its = T.Clear.Last();
			const double Reach = Its.Half.Size2D() + 1;
			for (int32 X = FMath::FloorToInt32((Its.Middle.X - Reach) / MouthsNearM); X <= FMath::FloorToInt32((Its.Middle.X + Reach) / MouthsNearM); ++X)
			{
				for (int32 Y = FMath::FloorToInt32((Its.Middle.Y - Reach) / MouthsNearM); Y <= FMath::FloorToInt32((Its.Middle.Y + Reach) / MouthsNearM); ++Y) { T.ClearNear.FindOrAdd({ X, Y }).Add(T.Clear.Num() - 1); }
			}
		}
	}
	for (const FCabItem* One : Content.All(TEXT("map/places/places")))
	{
		if (One->Text(TEXT("set")) != TEXT("murals")) { continue; }
		T.Murals.Add({ FVector(One->Number(TEXT("x")).Get(0), One->Number(TEXT("y")).Get(0), One->Number(TEXT("floor")).Get(0) * CabUnits::FloorM), One->Number(TEXT("faces")).Get(0), FMath::RoundToInt32(One->Number(TEXT("picture")).Get(1)) - 1 });
	}
	const TArray<double> Mouth = Content.TuningList(TEXT("traffic.garages.mouth_m"));
	if (Mouth.Num() != 3) { Missing.Add(TEXT("traffic.garages.mouth_m")); }
	else
	{
		T.MouthWideM = Mouth[0] + 2;
		T.MouthHighM = Mouth[1] + 2;
		for (const FCabMouth& One : CabMouths::All()) { T.Mouths.FindOrAdd({ FMath::FloorToInt32(One.Place.X / MouthsNearM), FMath::FloorToInt32(One.Place.Y / MouthsNearM) }).Add({ One.Place, One.Yaw, One.bOpen ? 1 : 0 }); }
		// The middle of the wall behind each drop-off place
		for (const FCabLedge& One : CabLedges::All()) { if (One.Stop.IsEmpty()) { T.Mouths.FindOrAdd({ FMath::FloorToInt32(One.Place.X / MouthsNearM), FMath::FloorToInt32(One.Place.Y / MouthsNearM) }).Add({ One.At(0, 4, 1), One.Yaw, LedgeMark }); } }
		for (const FCabHidden& One : CabHidden::All()) { T.Mouths.FindOrAdd({ FMath::FloorToInt32(One.Place.X / MouthsNearM), FMath::FloorToInt32(One.Place.Y / MouthsNearM) }).Add({ One.Place + FVector(0, 0, 1), One.Yaw, LedgeMark }); }
		// Nothing on the walls inside either
		const TArray<double> Room = Content.TuningList(TEXT("traffic.garages.room_m"));
		if (Room.Num() != 3) { Missing.Add(TEXT("traffic.garages.room_m")); } else { T.RoomDeepM = Room[2] + 1; T.RoomHighM = Room[1]; }
	}
	T.Heaps = FMath::RoundToInt32(G(TEXT("litter.heaps")));
	double Few = 0, Many = 0;
	Pair(TEXT("litter.in_heap"), Few, Many);
	T.HeapLow = FMath::RoundToInt32(Few);
	T.HeapHigh = FMath::RoundToInt32(Many);
	T.HeapM = G(TEXT("litter.heap_m"));
	T.Loose = FMath::RoundToInt32(G(TEXT("litter.loose")));
	T.Wrecks = G(TEXT("litter.wrecks"));
	T.Litter = Mix(TEXT("litter.pieces"));
	T.WrecksOf = Names(TEXT("litter.wrecks_of"));
	for (const FCabItem* One : Content.All(TEXT("map/districts/layers")))
	{
		FCabLayerLook& L = T.Layers.AddDefaulted_GetRef();
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (!One->Fields || !One->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2) { Missing.Add(One->Id + TEXT(".floors")); continue; }
		L.LowM = (*Floors)[0]->AsNumber() * CabUnits::FloorM;
		L.HighM = (*Floors)[1]->AsNumber() * CabUnits::FloorM;
		const FString In = TEXT("layers.") + One->Id + TEXT(".");
		L.Panels = Mix(In + TEXT("panels"));
		L.Fronts = Mix(In + TEXT("fronts"));
		L.Extras = Mix(In + TEXT("extras"));
		L.Roofs = Mix(In + TEXT("roofs"));
		L.RoofGardens = Green(TEXT("layers.") + One->Id + TEXT(".roof_gardens"));
		L.Trees = Mix(TEXT("../greenery.layers.") + One->Id + TEXT(".trees"));
		L.PanelShare = G(In + TEXT("panel_share"));
		L.FrontShare = G(In + TEXT("front_share"));
		L.RoofEveryM2 = G(In + TEXT("roof_every_m2"));
		L.BoardShare = G(In + TEXT("boards.share"));
		L.BoardBroken = G(In + TEXT("boards.broken"));
		L.BoardDead = G(In + TEXT("boards.dead"));
		L.LiftEveryM = G(In + TEXT("boards.lift_every_m"));
		Pair(In + TEXT("boards.size_m"), L.BoardLowM, L.BoardHighM);
		for (int32 i = 0; i < T.Adverts.Num(); ++i)
		{
			// The easter eggs hang in one layer, and some only once a mission is over, which nothing can say yet
			const FCabItem* Egg = Content.Find(TEXT("billboards/easter_eggs"), T.Adverts[i].Id.ToString());
			if (!Egg || (Egg->Text(TEXT("where")) == One->Id && Egg->Text(TEXT("after")).IsEmpty())) { L.Adverts.Add(i); }
		}
	}
	T.Layers.Sort([](const FCabLayerLook& A, const FCabLayerLook& B) { return A.LowM < B.LowM; });
	for (const TPair<FName, double>& One : Mix(TEXT("boards_in")))
	{
		const FCabItem* District = Content.Find(TEXT("map/districts/districts"), One.Key.ToString());
		const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr;
		if (!District || !District->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2) { Missing.Add(TEXT("boards_in.") + One.Key.ToString()); continue; }
		const FVector2D Middle(District->Number(TEXT("x")).Get(0), District->Number(TEXT("y")).Get(0)), Half(District->Number(TEXT("size_x")).Get(0) / 2, District->Number(TEXT("size_y")).Get(0) / 2);
		T.BoardsIn.Add({ FBox(FVector(Middle - Half, (*Floors)[0]->AsNumber() * CabUnits::FloorM), FVector(Middle + Half, (*Floors)[1]->AsNumber() * CabUnits::FloorM)), One.Value });
	}
	const TSharedPtr<FJsonValue> Styles = Content.Value(TEXT("tuning"), TEXT("city_look.districts")), Shifts = Content.Value(TEXT("tuning"), TEXT("city_look.shift_m"));
	const TSharedPtr<FJsonObject>* Named = nullptr;
	if (!Shifts || !Shifts->TryGetObject(Named)) { Missing.Add(TEXT("shift_m")); }
	else
	{
		for (const auto& One : (*Named)->Values)
		{
			const TArray<TSharedPtr<FJsonValue>>* By = nullptr;
			if (One.Value->TryGetArray(By) && By->Num() == 2) { T.Shifts.Add(FName(*FString(One.Key)), FVector2D((*By)[0]->AsNumber(), (*By)[1]->AsNumber())); }
			else { Missing.Add(TEXT("shift_m.") + FString(One.Key)); }
		}
	}
	if (!Styles || !Styles->TryGetObject(Named)) { Missing.Add(TEXT("districts")); }
	else
	{
		for (const auto& One : (*Named)->Values)
		{
			const FString Name(One.Key);
			const FCabItem* District = Content.Find(TEXT("map/districts/districts"), Name);
			const TArray<TSharedPtr<FJsonValue>>* Floors = nullptr, * Rows = nullptr;
			const TSharedPtr<FJsonObject>* Its = nullptr;
			FCabCityLookNumbers::FStyle Style;
			if (!District || !District->Fields->TryGetArrayField(TEXT("floors"), Floors) || Floors->Num() != 2 || !One.Value->TryGetObject(Its) || !(*Its)->TryGetNumberField(TEXT("share"), Style.Share) || !(*Its)->TryGetArrayField(TEXT("rows"), Rows)) { Missing.Add(TEXT("districts.") + Name); continue; }
			const FVector2D Middle(District->Number(TEXT("x")).Get(0), District->Number(TEXT("y")).Get(0)), Half(District->Number(TEXT("size_x")).Get(0) / 2, District->Number(TEXT("size_y")).Get(0) / 2);
			Style.Around = FBox(FVector(Middle - Half, (*Floors)[0]->AsNumber() * CabUnits::FloorM), FVector(Middle + Half, (*Floors)[1]->AsNumber() * CabUnits::FloorM));
			for (const TSharedPtr<FJsonValue>& Row : *Rows)
			{
				TArray<TArray<TArray<FName>>>& Bays = Style.Rows.AddDefaulted_GetRef();
				for (const TSharedPtr<FJsonValue>& Bay : Row->AsArray())
				{
					// "drain_tile|concrete ladder": one of two walls, and a ladder on it
					TArray<FString> Words, Any;
					Bay->AsString().ParseIntoArrayWS(Words);
					TArray<TArray<FName>>& Hung = Bays.AddDefaulted_GetRef();
					for (const FString& Word : Words) { Word.ParseIntoArray(Any, TEXT("|")); TArray<FName>& Some = Hung.AddDefaulted_GetRef(); for (const FString& Each : Any) { Some.Add(FName(*Each)); } }
				}
				if (Bays.IsEmpty()) { Missing.Add(TEXT("districts.") + Name + TEXT(".rows")); }
			}
			if (Style.Rows.IsEmpty() || StyleFloors % Style.Rows.Num()) { Missing.Add(FString::Printf(TEXT("districts.%s.rows, a number that %d can be divided by"), *Name, StyleFloors)); continue; }
			T.Styles.Add(MoveTemp(Style));
		}
	}
	if (T.Layers.IsEmpty() || T.PanelWideM <= 0 || T.PanelHighM <= 0 || T.BoardSlotM <= 0) { Missing.Add(TEXT("layers and sizes")); }
	if (!Missing.IsEmpty())
	{
		OutProblem = TEXT("These numbers are missing in city_look: ") + FString::Join(Missing, TEXT(", "));
		return false;
	}
	Out = MoveTemp(T);
	return true;
}

const FCabLayerLook* FCabCityLookNumbers::LayerAt(double Z) const
{
	for (const FCabLayerLook& One : Layers) { if (Z < One.HighM) { return &One; } }
	return Layers.Num() ? &Layers.Last() : nullptr;
}

bool FCabCityLookNumbers::IsOnMural(const FVector& At, double MoreM) const
{
	for (const FTube& One : Tubes)
	{
		for (int32 i = 1; i < One.Places.Num(); ++i) { if (FMath::PointDistToSegmentSquared(At, One.Places[i - 1], One.Places[i]) < FMath::Square(One.AwayM + MoreM)) { return true; } }
	}
	const FIntPoint Square(FMath::FloorToInt32(At.X / MouthsNearM), FMath::FloorToInt32(At.Y / MouthsNearM));
	const TArray<int32>* Close = ClearNear.Find(Square);
	for (int32 i = 0; Close && i < Close->Num(); ++i)
	{
		const FClear& One = Clear[(*Close)[i]];
		// A large piece on the outside of the same house may stay
		const FVector Off = FVector(FVector2D(At - One.Middle).GetRotated(-One.Yaw), At.Z - One.Middle.Z).GetAbs() - One.Half - FVector(FMath::Min(MoreM, 1.0));
		if (Off.GetMax() < 0) { return true; }
	}
	for (int32 X = -1; X <= 1; ++X)
	{
		for (int32 Y = -1; Y <= 1; ++Y)
		{
			const TArray<FMural>* Here = Mouths.Find(Square + FIntPoint(X, Y));
			if (Here && Here->ContainsByPredicate([&](const FMural& One)
			{
				const FVector2D Off = FVector2D(At - One.Place).GetRotated(-One.Yaw);
				if (One.Picture == LedgeMark) { return FMath::Abs(Off.X) < 5 && FMath::Abs(Off.Y) < 5.5 + MoreM && FMath::Abs(At.Z - One.Place.Z) < 3.5 + MoreM; }
				return Off.X < 4 && Off.X > (One.Picture ? -RoomDeepM : -4) && FMath::Abs(Off.Y) < MouthWideM / 2 + MoreM && FMath::Abs(At.Z - One.Place.Z) < MouthHighM / 2 + MoreM;
			})) { return true; }
		}
	}
	return Murals.ContainsByPredicate([&](const FMural& One)
	{
		const FVector2D Off = FVector2D(At - One.Place).GetRotated(-One.Yaw);
		return FMath::Abs(Off.X) < 3 && FMath::Abs(Off.Y) < MuralM / 2 + MoreM && FMath::Abs(At.Z - One.Place.Z) < MuralM / 2 + MoreM;
	});
}

TArray<float, TInlineAllocator<4>> FCabCityLook::WallData(const FCabGreyBlock& Block)
{
	return { float(Block.Half.X * 2), float(Block.Half.Y * 2), Block.Paint >= 0 ? Block.Paint : float(Pick(IdOf(Block), 1)), Block.Kind == "tower" ? 0.f : 1.f };
}

void FCabCityLook::PaintAlike(TArray<FCabGreyBlock>& All)
{
	// Which one each belongs to. Follow it to the end to find the first of its group
	TArray<int32> Of;
	for (int32 i = 0; i < All.Num(); ++i) { Of.Add(i); }
	auto First = [&](int32 i) { while (Of[i] != i) { i = Of[i] = Of[Of[i]]; } return i; };
	auto Around = [](const FCabGreyBlock& B)
	{
		const double Turn = FMath::DegreesToRadians(B.Yaw), C = FMath::Abs(FMath::Cos(Turn)), S = FMath::Abs(FMath::Sin(Turn));
		const FVector Reach(B.Half.X * C + B.Half.Y * S + 0.1, B.Half.X * S + B.Half.Y * C + 0.1, B.Half.Z + 0.1);
		return FBox(B.Centre - Reach, B.Centre + Reach);
	};
	constexpr double CellM = 40;
	TMap<FIntPoint, TArray<int32>> Cells;
	for (int32 i = 0; i < All.Num(); ++i)
	{
		if (All[i].Kind == "tower" || All[i].Kind == "ground" || All[i].Kind == "park") { continue; }
		const FBox Mine = Around(All[i]);
		for (int32 X = FMath::FloorToInt32(Mine.Min.X / CellM); X <= FMath::FloorToInt32(Mine.Max.X / CellM); ++X)
		{
			for (int32 Y = FMath::FloorToInt32(Mine.Min.Y / CellM); Y <= FMath::FloorToInt32(Mine.Max.Y / CellM); ++Y)
			{
				TArray<int32>& Here = Cells.FindOrAdd(FIntPoint(X, Y));
				for (const int32 Other : Here) { if (First(Other) != First(i) && Mine.Intersect(Around(All[Other]))) { Of[FMath::Max(First(i), First(Other))] = FMath::Min(First(i), First(Other)); } }
				Here.Add(i);
			}
		}
	}
	for (int32 i = 0; i < All.Num(); ++i) { if (const int32 One = First(i); One != i) { All[i].Paint = float(Pick(IdOf(All[One]), 1)); } }
}

FCabCityLook::FCabCityLook(const FCabCityLookNumbers& InNumbers, const TArray<FCabGreyBlock>& InBlocks) : Numbers(InNumbers), Blocks(InBlocks)
{
	for (int32 i = 0; i < Blocks.Num(); ++i)
	{
		const FCabGreyBlock& B = Blocks[i];
		if (B.Kind == "ground") { continue; }
		const double Turn = FMath::DegreesToRadians(B.Yaw), C = FMath::Abs(FMath::Cos(Turn)), S = FMath::Abs(FMath::Sin(Turn));
		const FVector2D Reach(B.Half.X * C + B.Half.Y * S, B.Half.X * S + B.Half.Y * C);
		for (int32 X = FMath::FloorToInt32((B.Centre.X - Reach.X) / NearM); X <= FMath::FloorToInt32((B.Centre.X + Reach.X) / NearM); ++X)
		{
			for (int32 Y = FMath::FloorToInt32((B.Centre.Y - Reach.Y) / NearM); Y <= FMath::FloorToInt32((B.Centre.Y + Reach.Y) / NearM); ++Y) { Near.FindOrAdd({ X, Y }).Add(i); }
		}
	}
	HangBillboards();
	HangBesideLifts();
}

bool FCabCityLook::IsBlocked(const FVector& Place) const
{
	const TArray<int32>* Some = Near.Find({ FMath::FloorToInt32(Place.X / NearM), FMath::FloorToInt32(Place.Y / NearM) });
	if (!Some) { return false; }
	for (const int32 i : *Some)
	{
		const FCabGreyBlock& B = Blocks[i];
		if (FMath::Abs(Place.Z - B.Centre.Z) > B.Half.Z) { continue; }
		const FVector2D Off = FVector2D(Place - B.Centre).GetRotated(-B.Yaw);
		if (FMath::Abs(Off.X) <= B.Half.X && FMath::Abs(Off.Y) <= B.Half.Y) { return true; }
	}
	return false;
}

FCabCityLook::FFace FCabCityLook::FaceOf(const FCabGreyBlock& Block, int32 Which)
{
	FFace Face;
	const bool bX = Which % 2 == 0;
	Face.Yaw = Block.Yaw + Which * 90;
	const double Turn = FMath::DegreesToRadians(Face.Yaw);
	Face.Out = FVector2D(FMath::Cos(Turn), FMath::Sin(Turn));
	// To the right for somebody who looks at it from outside
	Face.Right = FVector2D(-Face.Out.Y, Face.Out.X);
	Face.Middle = Block.Centre + FVector(Face.Out * (bX ? Block.Half.X : Block.Half.Y), 0);
	Face.WideM = 2 * (bX ? Block.Half.Y : Block.Half.X);
	return Face;
}

bool FCabCityLook::IsOpen(const FFace& Face, double AcrossM, double Z, double AwayM) const
{
	const FVector From = FVector(FVector2D(Face.Middle) + Face.Right * AcrossM, Z);
	for (double Out = 0.35; ; Out = FMath::Min(AwayM, Out + 3))
	{
		if (IsBlocked(From + FVector(Face.Out * Out, 0))) { return false; }
		if (Out >= AwayM) { return true; }
	}
}

const FCabCityLookNumbers::FStyle* FCabCityLook::StyleAt(const FCabGreyBlock& Block, int32 Which, double Z) const
{
	for (const FCabCityLookNumbers::FStyle& One : Numbers.Styles)
	{
		if (!One.Around.IsInsideOrOn(FVector(Block.Centre.X, Block.Centre.Y, Z))) { continue; }
		return Pick(IdOf(Block), Which, FMath::FloorToInt32(Z / CabUnits::FloorM / FCabCityLookNumbers::StyleFloors), 51) < One.Share ? &One : nullptr;
	}
	return nullptr;
}

FName FCabCityLook::PanelAt(const FCabGreyBlock& Block, const FFace& Face, int32 Which, int32 Column, int32 Row) const
{
	const int32 Columns = FMath::FloorToInt32(Face.WideM / Numbers.PanelWideM);
	if (Columns < 1 || Column < 0 || Column >= Columns) { return NAME_None; }
	const double Low = Row * Numbers.PanelHighM, High = Low + Numbers.PanelHighM;
	if (Low < Block.Centre.Z - Block.Half.Z || High > Block.Centre.Z + Block.Half.Z) { return NAME_None; }
	if (StyleAt(Block, Which, Low + 0.1) || StyleAt(Block, Which, High - 0.1)) { return NAME_None; }
	const FCabLayerLook* Layer = Numbers.LayerAt(Low + 0.1);
	const uint32 Id = IdOf(Block);
	// Whole stretches of a wall have them, not one here and one there
	if (!Layer || Pick(Id, Which * 7 + 3, FMath::FloorToInt32(Row / 3.0)) >= Layer->PanelShare) { return NAME_None; }
	const double Across = (Column - (Columns - 1) / 2.0) * Numbers.PanelWideM;
	for (const double Side : { -0.45, 0.0, 0.45 })
	{
		for (const double Up : { 0.1, 0.5, 0.9 }) { if (!IsOpen(Face, Across + Side * Numbers.PanelWideM, Low + Up * Numbers.PanelHighM, Numbers.PanelOpenM)) { return NAME_None; } }
	}
	return OneOf(Layer->Panels, Pick(Id, Which, 41));
}

void FCabCityLook::AddBoard(const FCabBillboard& Board)
{
	BoardsNear.FindOrAdd({ FMath::FloorToInt32(Board.Place.X / NearM), FMath::FloorToInt32(Board.Place.Y / NearM) }).Add(Boards.Add(Board));
}

// Something to look at on the way up or down. They hover at all four corners, each a quarter of the way further up, so that the level ways in and out stay free
void FCabCityLook::HangBesideLifts()
{
	for (const FCabCityLookNumbers::FLift& Lift : Numbers.Lifts)
	{
		const uint32 Id = HashCombineFast(FMath::RoundToInt32(Lift.Foot.X) * 73856093u, FMath::RoundToInt32(Lift.Foot.Y) * 19349663u);
		int32 Count = 0;
		for (double Z = Lift.Foot.Z + Numbers.LiftEndsM; Z <= Lift.TopZ - Numbers.LiftEndsM; ++Count)
		{
			const FCabLayerLook* Layer = Numbers.LayerAt(Z);
			if (!Layer) { break; }
			if (Layer->LiftEveryM <= 0 || Layer->Adverts.IsEmpty()) { Z += 20; continue; }
			FCabBillboard One;
			One.Advert = Layer->Adverts[(int32(Pick(Id, 31) * 1000) + Count * 5) % Layer->Adverts.Num()];
			const bool bWide = Numbers.Adverts[One.Advert].bWide;
			One.WideM = bWide ? Numbers.LiftLongM : Numbers.LiftLongM / 1.5;
			One.HighM = bWide ? Numbers.LiftLongM / 1.5 : Numbers.LiftLongM;
			const double Corner = Lift.Yaw + 45 + 90 * (Count % 4);
			const FVector Out = FRotator(0, Corner, 0).Vector(), Across(-Out.Y, Out.X, 0);
			One.Place = FVector(Lift.Foot.X, Lift.Foot.Y, Z) + Out * Numbers.LiftAwayM;
			One.Yaw = Corner + 180;
			One.Seed = float(Pick(Id, Count, 32));
			const double Luck = Pick(Id, Count, 33);
			One.State = Luck < Layer->BoardDead ? 2 : Luck < Layer->BoardDead + Layer->BoardBroken ? 1 : 0;
			bool bOpen = true;
			for (const double Side : { -0.5, 0.0, 0.5 }) { for (const double Up : { -0.5, 0.0, 0.5 }) { for (const double Back : { 0.0, 1.5 }) { bOpen = bOpen && !IsBlocked(One.Place + Across * Side * One.WideM + FVector(0, 0, Up * One.HighM) + Out * Back); } } }
			if (bOpen)
			{
				AddBoard(One);
				// Nobody who pays for it leaves the back empty
				FCabBillboard Back = One;
				for (int32 Next = 1; Next < Layer->Adverts.Num(); ++Next)
				{
					Back.Advert = Layer->Adverts[(int32(Pick(Id, Count, 34) * 1000) + Next) % Layer->Adverts.Num()];
					if (Back.Advert != One.Advert && Numbers.Adverts[Back.Advert].bWide == bWide) { break; }
				}
				Back.Place = One.Place + Out * 1.14;
				Back.Yaw = Corner;
				Back.Seed = float(Pick(Id, Count, 35));
				AddBoard(Back);
			}
			Z += Layer->LiftEveryM / 4;
		}
	}
}

void FCabCityLook::HangBillboards()
{
	for (const FCabGreyBlock& B : Blocks)
	{
		if (B.Kind != "tower") { continue; }
		const uint32 Id = IdOf(B);
		for (int32 Which = 0; Which < 4; ++Which)
		{
			const FFace Face = FaceOf(B, Which);
			for (int32 Slot = FMath::CeilToInt32((B.Centre.Z - B.Half.Z) / Numbers.BoardSlotM); (Slot + 1) * Numbers.BoardSlotM <= B.Centre.Z + B.Half.Z; ++Slot)
			{
				const double Middle = (Slot + 0.5) * Numbers.BoardSlotM;
				const FCabLayerLook* Layer = Numbers.LayerAt(Middle);
				if (!Layer || Layer->Adverts.IsEmpty()) { continue; }
				double Share = Layer->BoardShare;
				for (const FCabCityLookNumbers::FArea& One : Numbers.BoardsIn) { if (One.Around.IsInsideOrOn(FVector(B.Centre.X, B.Centre.Y, Middle))) { Share = One.Share; } }
				if (Pick(Id, Which, Slot, 11) >= Share) { continue; }
				FCabBillboard One;
				// Next to each other they never sell the same
				One.Advert = Layer->Adverts[(int32(Pick(Id, 12) * 1000) + Slot * 5 + Which * 3 + 10000) % Layer->Adverts.Num()];
				const bool bWide = Numbers.Adverts[One.Advert].bWide;
				double Long = FMath::Lerp(Layer->BoardLowM, Layer->BoardHighM, FMath::Square(Pick(Id, Which, Slot, 13)));
				Long = FMath::Min(Long, FMath::Min(Numbers.BoardSlotM - 2, (Face.WideM - 1) * (bWide ? 1.0 : 1.5)));
				if (Long < Layer->BoardLowM * 0.8) { continue; }
				One.WideM = bWide ? Long : Long / 1.5;
				One.HighM = bWide ? Long / 1.5 : Long;
				const double Spare = FMath::Max(0.0, Face.WideM - 1 - One.WideM) / 2, Across = Spare * (2 * Pick(Id, Which, Slot, 14) - 1);
				bool bOpen = true;
				for (const double Side : { -0.5, 0.0, 0.5 }) { for (const double Up : { -0.5, 0.0, 0.5 }) { bOpen = bOpen && IsOpen(Face, Across + Side * One.WideM, Middle + Up * One.HighM, Side == 0 && Up == 0 ? Numbers.BoardsOpenM : 5); } }
				if (!bOpen) { continue; }
				One.Place = FVector(FVector2D(Face.Middle) + Face.Right * Across + Face.Out * 1.1, Middle);
				if (Numbers.IsOnMural(One.Place, FMath::Max(One.WideM, One.HighM) / 2)) { continue; }
				One.Yaw = Face.Yaw;
				One.Seed = float(Pick(Id, Which, Slot, 15));
				const double Luck = Pick(Id, Which, Slot, 16);
				One.State = Luck < Layer->BoardDead ? 2 : Luck < Layer->BoardDead + Layer->BoardBroken ? 1 : 0;
				AddBoard(One);
			}
		}
	}
}

bool FCabCityLook::IsGarageFloor(const FCabGreyBlock& Block) const
{
	const double Top = Block.Centre.Z + Block.Half.Z, Reach = FMath::Max(Block.Half.X, Block.Half.Y) * 1.5;
	for (int32 X = FMath::FloorToInt32((Block.Centre.X - Reach) / MouthsNearM); X <= FMath::FloorToInt32((Block.Centre.X + Reach) / MouthsNearM); ++X)
	{
		for (int32 Y = FMath::FloorToInt32((Block.Centre.Y - Reach) / MouthsNearM); Y <= FMath::FloorToInt32((Block.Centre.Y + Reach) / MouthsNearM); ++Y)
		{
			const TArray<FCabCityLookNumbers::FMural>* Here = Numbers.Mouths.Find({ X, Y });
			if (Here && Here->ContainsByPredicate([&](const FCabCityLookNumbers::FMural& One)
			{
				const FVector2D Off = FVector2D(One.Place - Block.Centre).GetRotated(-Block.Yaw);
				return One.Picture == 1 && FMath::Abs(One.Place.Z - Numbers.RoomHighM / 2 - Top) < 0.2 && FMath::Abs(Off.X) < Block.Half.X + 0.5 && FMath::Abs(Off.Y) < Block.Half.Y + 0.5;
			})) { return true; }
		}
	}
	return false;
}

bool FCabCityLook::HasGarden(const FCabGreyBlock& Block) const
{
	const double Top = Block.Centre.Z + Block.Half.Z;
	const FCabLayerLook* Layer = Numbers.LayerAt(Top - 0.1);
	return Block.Kind == "tower" && Layer && FMath::Min(Block.Half.X, Block.Half.Y) > 6 && Pick(IdOf(Block), 61) < Layer->RoofGardens && !IsGarageFloor(Block) && !IsBlocked(FVector(Block.Centre.X, Block.Centre.Y, Top + 1.5)) && !Numbers.IsOnMural(FVector(Block.Centre.X, Block.Centre.Y, Top + 1.5), 0);
}

TMap<FName, TArray<FTransform>> FCabCityLook::Greenery() const
{
	TMap<FName, TArray<FTransform>> Out;
	for (const FCabGreyBlock& One : Blocks)
	{
		const bool bPark = One.Kind == "park";
		if (bPark || HasGarden(One)) { Plant(One, bPark, Out); }
	}
	return Out;
}

// Hedges and lamps along the edge, something to meet at in the middle, paths to it, and trees where there is room
void FCabCityLook::Plant(const FCabGreyBlock& Under, bool bPark, TMap<FName, TArray<FTransform>>& Out) const
{
	const uint32 Id = HashCombineFast(IdOf(Under), 4177);
	uint32 Count = 0;
	auto Next = [&] { return Pick(Id, ++Count, 71); };
	constexpr double LawnM = 0.4, InsetM = 1.2;
	const double A = Under.Half.X - (bPark ? 0 : InsetM), B = Under.Half.Y - (bPark ? 0 : InsetM), Area = 4 * A * B;
	const double Top = Under.Centre.Z + Under.Half.Z + (bPark ? 0 : LawnM);
	const FCabLayerLook* Layer = Numbers.LayerAt(Top);
	if (!Layer) { return; }
	auto At = [&](double X, double Y, double Up = 0) { return FVector(FVector2D(Under.Centre) + FVector2D(X, Y).GetRotated(Under.Yaw), Top + Up); };
	auto IsFree = [&](double X, double Y, double RoomM, double HighM)
	{
		for (const FVector2D& Side : { FVector2D(0, 0), FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) })
		{
			for (const double Up : { 0.6, HighM }) { if (IsBlocked(At(X + Side.X * RoomM, Y + Side.Y * RoomM, Up))) { return false; } }
		}
		return true;
	};
	if (!bPark) { Out.FindOrAdd("lawn").Add(FTransform(FRotator(0, -Under.Yaw, 0), CabUnits::ToUnreal(At(0, 0, -LawnM / 2)), FVector(A * 2, B * 2, LawnM))); }
	// ---- Along the edges
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const bool bX = Side % 2 == 0;
		const double Sign = Side < 2 ? 1 : -1, Long = bX ? B : A, Away = bX ? A : B;
		const double Yaw = Under.Yaw + Side * 90;
		const int32 Many = FMath::FloorToInt32((Long * 2 - 2) / 4.3);
		for (int32 i = 0; i < Many; ++i)
		{
			const double Along = (i - (Many - 1) / 2.0) * 4.3;
			auto Edge = [&](double OutM) { return bX ? FVector2D(Sign * (Away + OutM), Along) : FVector2D(Along, Sign * (Away + OutM)); };
			const FVector2D In = Edge(-0.9), Beyond = Edge(1.5);
			// Where a tower holds it there is no edge
			if (IsBlocked(At(In.X, In.Y, 0.6)) || IsBlocked(At(Beyond.X, Beyond.Y, 0.6))) { continue; }
			if (bPark && i % 5 == 2) { Out.FindOrAdd("park_lamp").Add(Facing(At(In.X, In.Y), Yaw)); }
			else { Out.FindOrAdd("hedge").Add(Facing(At(In.X, In.Y), Yaw)); }
			if (bPark && Next() < Numbers.IvyShare) { const FVector2D Rim = Edge(0); Out.FindOrAdd("ivy").Add(Facing(At(Rim.X, Rim.Y, -0.1), Yaw, FVector(1.1, 1, 0.6 + 0.8 * Next()))); }
		}
	}
	// ---- In the middle, with the paths that the material draws
	const bool bPaths = Area > 1000;
	const bool bMiddle = bPark && bPaths && IsFree(0, 0, 4.5, 5);
	if (bMiddle) { Out.FindOrAdd(Next() < 0.6 ? FName("fountain") : FName("bandstand")).Add(Facing(At(0, 0), Under.Yaw)); }
	TArray<FVector2D> Trees;
	auto Anywhere = [&](double RimM) { const double X = Next() * 2 - 1, Y = Next() * 2 - 1; return FVector2D(X * FMath::Max(0.0, A - RimM), Y * FMath::Max(0.0, B - RimM)); };
	auto OnPath = [&](const FVector2D& P, double More) { return bPaths && (FMath::Min(FMath::Abs(P.X), FMath::Abs(P.Y)) < 3 + More || P.Size() < 7 + More); };
	const int32 Want = FMath::RoundToInt32(Area / Numbers.TreeEveryM2);
	for (int32 i = 0; i < Want * 3 && Trees.Num() < Want; ++i)
	{
		const FVector2D P = Anywhere(3);
		const FName What = OneOf(Layer->Trees, Next());
		const double Scale = 0.7 + 0.5 * Next(), Turn = Next() * 360;
		if (OnPath(P, 0.3) || Trees.ContainsByPredicate([&](const FVector2D& Other) { return FVector2D::Distance(P, Other) < Numbers.TreeApartM; }) || !IsFree(P.X, P.Y, 2.6, 7)) { continue; }
		Trees.Add(P);
		Out.FindOrAdd(What).Add(Facing(At(P.X, P.Y), Turn, FVector(Scale)));
	}
	auto Scatter = [&](FName What, double EveryM2, double RoomM, bool bStraight)
	{
		for (int32 i = FMath::FloorToInt32(Area / EveryM2 + Next()); i > 0; --i)
		{
			const FVector2D P = Anywhere(2.5);
			const double Turn = bStraight ? Under.Yaw + FMath::FloorToInt32(Next() * 4) * 90 : Next() * 360, Scale = bStraight ? 1 : 0.8 + 0.5 * Next();
			if (OnPath(P, RoomM - 1) || !IsFree(P.X, P.Y, RoomM, 1.5) || Trees.ContainsByPredicate([&](const FVector2D& Other) { return FVector2D::Distance(P, Other) < RoomM + 0.4; })) { continue; }
			Out.FindOrAdd(What).Add(Facing(At(P.X, P.Y), Turn, FVector(Scale)));
		}
	};
	Scatter("shrub", Numbers.ShrubEveryM2, 1, false);
	Scatter("flower_bed", Numbers.BedEveryM2, 2.2, true);
	Scatter("meadow_tuft", Numbers.TuftEveryM2, 1, false);
	if (bPark && bPaths)
	{
		// Benches stand beside the paths
		for (int32 i = FMath::FloorToInt32(Area / Numbers.BenchEveryM2); i > 0; --i)
		{
			const bool bX = Next() < 0.5;
			const double Sign = Next() < 0.5 ? 1 : -1, Along = (Next() * 2 - 1) * ((bX ? A : B) - 4);
			const FVector2D P = bX ? FVector2D(Along, Sign * 3.9) : FVector2D(Sign * 3.9, Along);
			if (FMath::Abs(Along) > 8 && IsFree(P.X, P.Y, 1, 1.5)) { Out.FindOrAdd("park_bench").Add(Facing(At(P.X, P.Y), Under.Yaw + (bX ? (Sign > 0 ? -90 : 90) : (Sign > 0 ? 180 : 0)))); }
		}
	}
}

void FCabCityLook::Litter(const FBox& Part, TMap<FName, TArray<FTransform>>& Out) const
{
	if (Part.Min.Z > 0 || Part.Max.Z <= 0) { return; }
	const uint32 X = FMath::RoundToInt32(Part.Min.X), Y = FMath::RoundToInt32(Part.Min.Y);
	const FVector Size = Part.GetSize();
	uint32 Count = 0;
	auto Next = [&] { return Pick(X, Y, ++Count, 77); };
	auto Drop = [&](FName What, const FVector2D& At, double Up, double MostTilt, double Scale)
	{
		if (!Part.IsInsideXY(FVector(At, 0)) || IsBlocked(FVector(At, 0.5))) { return; }
		// Some lie on their side
		const double Tilt = Next() < 0.4 ? 90 : (Next() * 2 - 1) * MostTilt;
		Out.FindOrAdd(What).Add(FTransform(FRotator(Tilt, Next() * 360, (Next() * 2 - 1) * MostTilt), CabUnits::ToUnreal(FVector(At, Up + (Tilt > 60 ? 0.35 : 0))), FVector(Scale)));
	};
	auto Anywhere = [&] { const double A = Next(), B = Next(); return FVector2D(Part.Min.X + A * Size.X, Part.Min.Y + B * Size.Y); };
	for (int32 i = 0; i < Numbers.Heaps; ++i)
	{
		const FVector2D Middle = Anywhere();
		const int32 Many = Numbers.HeapLow + FMath::FloorToInt32(Next() * (Numbers.HeapHigh - Numbers.HeapLow + 1));
		for (int32 k = 0; k < Many; ++k)
		{
			const double Away = FMath::Square(Next()) * Numbers.HeapM, Turn = Next() * UE_TWO_PI;
			Drop(OneOf(Numbers.Litter, Next()), Middle + FVector2D(FMath::Cos(Turn), FMath::Sin(Turn)) * Away, FMath::Max(0.0, 1.1 - Away * 0.7) * Next(), 40, 0.9 + 0.7 * Next());
		}
	}
	for (int32 i = 0; i < Numbers.Loose; ++i) { const FVector2D At = Anywhere(); Drop(OneOf(Numbers.Litter, Next()), At, 0, 25, 0.8 + 0.7 * Next()); }
	// What fell from above, and nobody came for
	const int32 Wrecks = Numbers.WrecksOf.Num() ? FMath::FloorToInt32(Numbers.Wrecks + Next()) : 0;
	for (int32 i = 0; i < Wrecks; ++i)
	{
		const FVector2D At = Anywhere();
		const FName What = Numbers.WrecksOf[FMath::Min(Numbers.WrecksOf.Num() - 1, FMath::FloorToInt32(Next() * Numbers.WrecksOf.Num()))];
		bool bRoom = Part.IsInsideXY(FVector(At, 0));
		for (const FVector2D& Side : { FVector2D(4, 0), FVector2D(-4, 0), FVector2D(0, 4), FVector2D(0, -4) }) { bRoom = bRoom && !IsBlocked(FVector(At + Side, 1)); }
		if (bRoom) { Out.FindOrAdd(What).Add(FTransform(FRotator((Next() - 0.5) * 36, Next() * 360, (Next() - 0.5) * 50), CabUnits::ToUnreal(FVector(At, 0.5)))); }
	}
}

TMap<FName, TArray<FTransform>> FCabCityLook::PiecesIn(const FBox& Part) const
{
	TMap<FName, TArray<FTransform>> Out;
	Litter(Part, Out);
	// A tower whose middle is outside may still have walls in here
	TArray<int32> Some;
	for (int32 X = FMath::FloorToInt32(Part.Min.X / NearM); X <= FMath::FloorToInt32(Part.Max.X / NearM); ++X)
	{
		for (int32 Y = FMath::FloorToInt32(Part.Min.Y / NearM); Y <= FMath::FloorToInt32(Part.Max.Y / NearM); ++Y)
		{
			if (const TArray<int32>* Here = Near.Find({ X, Y })) { for (const int32 i : *Here) { if (Blocks[i].Kind == "tower") { Some.AddUnique(i); } } }
		}
	}
	TArray<int32> Signs;
	for (int32 X = FMath::FloorToInt32(Part.Min.X / NearM) - 1; X <= FMath::FloorToInt32(Part.Max.X / NearM) + 1; ++X)
	{
		for (int32 Y = FMath::FloorToInt32(Part.Min.Y / NearM) - 1; Y <= FMath::FloorToInt32(Part.Max.Y / NearM) + 1; ++Y)
		{
			if (const TArray<int32>* Here = BoardsNear.Find({ X, Y })) { for (const int32 i : *Here) { if (Boards[i].Place.Z + 30 > Part.Min.Z && Boards[i].Place.Z - 30 < Part.Max.Z) { Signs.Add(i); } } }
		}
	}
	auto IsMine = [&](const FVector& At) { return At.X >= Part.Min.X && At.X < Part.Max.X && At.Y >= Part.Min.Y && At.Y < Part.Max.Y && At.Z >= Part.Min.Z && At.Z < Part.Max.Z; };
	auto IsBehindSign = [&](const FVector& At, double MoreM)
	{
		if (Numbers.IsOnMural(At, MoreM)) { return true; }
		for (const int32 i : Signs)
		{
			const FVector2D Off = FVector2D(At - Boards[i].Place).GetRotated(-Boards[i].Yaw);
			if (FMath::Abs(Off.X) < 2 && FMath::Abs(Off.Y) < Boards[i].WideM / 2 + MoreM && FMath::Abs(At.Z - Boards[i].Place.Z) < Boards[i].HighM / 2 + MoreM) { return true; }
		}
		return false;
	};
	for (const int32 i : Some)
	{
		const FCabGreyBlock& B = Blocks[i];
		const double Low = B.Centre.Z - B.Half.Z, High = B.Centre.Z + B.Half.Z;
		if (High < Part.Min.Z || Low > Part.Max.Z) { continue; }
		const uint32 Id = IdOf(B);
		for (int32 Which = 0; Which < 4; ++Which)
		{
			const FFace Face = FaceOf(B, Which);
			// ---- Large pieces of wall
			const int32 Columns = FMath::FloorToInt32(Face.WideM / Numbers.PanelWideM);
			TMap<FIntPoint, FName> Panels;
			auto Panel = [&](int32 Column, int32 Row)
			{
				if (const FName* Known = Panels.Find({ Column, Row })) { return *Known; }
				FName Its = PanelAt(B, Face, Which, Column, Row);
				if (!Its.IsNone())
				{
					const FVector Middle(FVector2D(Face.Middle) + Face.Right * ((Column - (Columns - 1) / 2.0) * Numbers.PanelWideM), (Row + 0.5) * Numbers.PanelHighM);
					if (IsBehindSign(Middle, Numbers.PanelWideM / 2)) { Its = NAME_None; }
				}
				return Panels.Add({ Column, Row }, Its);
			};
			for (int32 Row = FMath::FloorToInt32(Part.Min.Z / Numbers.PanelHighM) - 1; Row * Numbers.PanelHighM < Part.Max.Z; ++Row)
			{
				for (int32 Column = 0; Column < Columns; ++Column)
				{
					const FVector At(FVector2D(Face.Middle) + Face.Right * ((Column - (Columns - 1) / 2.0) * Numbers.PanelWideM), (Row + 0.5) * Numbers.PanelHighM);
					if (!IsMine(At)) { continue; }
					const FName What = Panel(Column, Row);
					if (!What.IsNone()) { Out.FindOrAdd(What).Add(Facing(At + FVector(Face.Out * Numbers.PanelOutM, 0), Face.Yaw)); }
				}
			}
			// ---- Windows, balconies and pipes, one storey and one bay at a time, just as the wall's own picture has them
			const int32 Bays = FMath::Max(1, FMath::RoundToInt32(Face.WideM / BayM));
			const double Each = Face.WideM / Bays;
			if (Each < 2.6) { continue; }
			for (int32 Floor = FMath::CeilToInt32(FMath::Max(Low, Part.Min.Z) / CabUnits::FloorM); Floor * CabUnits::FloorM < FMath::Min(High - CabUnits::FloorM, Part.Max.Z); ++Floor)
			{
				const double Z = Floor * CabUnits::FloorM;
				const FCabLayerLook* Layer = Numbers.LayerAt(Z);
				if (!Layer) { continue; }
				if (const FCabCityLookNumbers::FStyle* Style = StyleAt(B, Which, Z + 0.1))
				{
					// Each wall begins somewhere else in the pattern, or a whole street would be in step
					const int32 Later = FMath::FloorToInt32(Pick(Id, Which, 50) * 64);
					const TArray<TArray<TArray<FName>>>& Row = Style->Rows[(Floor + Later / 8) % Style->Rows.Num()];
					for (int32 Bay = 0; Bay < Bays; ++Bay)
					{
						const double Across = (Bay + 0.5) * Each - Face.WideM / 2;
						const FVector At(FVector2D(Face.Middle) + Face.Right * Across, Z);
						const TArray<TArray<FName>>& Hung = Row[(Bay + Later) % Row.Num()];
						if (Hung.IsEmpty() || !IsMine(At) || IsBehindSign(At + FVector(0, 0, CabUnits::FloorM / 2), 1) || !IsOpen(Face, Across, Z + CabUnits::FloorM / 2, HoldM)) { continue; }
						const bool bFree = IsOpen(Face, Across, Z + CabUnits::FloorM / 2, Numbers.PieceOpenM);
						for (int32 k = 0; k < Hung.Num() && (k == 0 || bFree); ++k)
						{
							const FName What = Hung[k][FMath::Min(int32(Pick(Id, Which, Floor * 311 + Bay, 52 + k) * Hung[k].Num()), Hung[k].Num() - 1)];
							if (What == "-") { continue; } // Nothing, now and then
							const FVector2D By = Numbers.Shifts.FindRef(What);
							Out.FindOrAdd(What).Add(Facing(At + FVector(Face.Right * By.X * Each / BayM + Face.Out * By.Y, 0), Face.Yaw, FVector(Each / BayM, 1, 1)));
						}
					}
					continue;
				}
				for (int32 Bay = 0; Bay < Bays; ++Bay)
				{
					const double Across = (Bay + 0.5) * Each - Face.WideM / 2;
					const FVector At(FVector2D(Face.Middle) + Face.Right * Across, Z);
					if (!IsMine(At)) { continue; }
					const bool bFront = Pick(Id, Which, Floor * 311 + Bay, 1) < Layer->FrontShare;
					FName Extra;
					double Luck = Pick(Id, Which, Floor * 311 + Bay, 2);
					for (const TPair<FName, double>& One : Layer->Extras)
					{
						Luck -= One.Value;
						if (Luck < 0) { Extra = One.Key; break; }
					}
					if (!bFront && Extra.IsNone()) { continue; }
					const int32 Column = FMath::FloorToInt32(Across / Numbers.PanelWideM + Columns / 2.0);
					if (Columns && !Panel(Column, FMath::FloorToInt32((Z + 1) / Numbers.PanelHighM)).IsNone()) { continue; }
					if (IsBehindSign(At + FVector(0, 0, CabUnits::FloorM / 2), 1) || !IsOpen(Face, Across, Z + CabUnits::FloorM / 2, HoldM)) { continue; }
					const FTransform Place = Facing(At, Face.Yaw, FVector(Each / BayM, 1, 1));
					if (bFront)
					{
						// Most homes of one tower look alike
						const bool bUsual = Pick(Id, Which, Floor * 311 + Bay, 3) < 0.7;
						Out.FindOrAdd(OneOf(Layer->Fronts, bUsual ? Pick(Id, 5) : Pick(Id, Which, Floor * 311 + Bay, 4))).Add(Place);
					}
					if (!Extra.IsNone() && IsOpen(Face, Across, Z + CabUnits::FloorM / 2, Numbers.PieceOpenM)) { Out.FindOrAdd(Extra).Add(Place); }
				}
			}
		}
		// ---- On its roof
		if (High < Part.Min.Z || High >= Part.Max.Z) { continue; }
		const FCabLayerLook* Layer = Numbers.LayerAt(High - 0.1);
		if (HasGarden(B) || IsGarageFloor(B) || !Layer || Layer->Roofs.IsEmpty() || Layer->RoofEveryM2 <= 0) { continue; }
		const int32 Many = FMath::Min(40, FMath::FloorToInt32(4 * B.Half.X * B.Half.Y / Layer->RoofEveryM2));
		for (int32 k = 0; k < Many; ++k)
		{
			const FVector2D In((Pick(Id, k, 21) * 2 - 1) * (B.Half.X - 1), (Pick(Id, k, 22) * 2 - 1) * (B.Half.Y - 1));
			const FVector At(FVector2D(B.Centre) + In.GetRotated(B.Yaw), High);
			if (!IsMine(At) || IsBlocked(At + FVector(0, 0, 1)) || Numbers.IsOnMural(At + FVector(0, 0, 1), 0)) { continue; }
			Out.FindOrAdd(OneOf(Layer->Roofs, Pick(Id, k, 23))).Add(Facing(At, B.Yaw + FMath::FloorToInt32(Pick(Id, k, 24) * 4) * 90 + (Pick(Id, k, 25) - 0.5) * 20));
		}
	}
	return Out;
}
